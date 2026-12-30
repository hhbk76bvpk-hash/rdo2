#!/usr/bin/env bash
# rdr2menu builder v4 — يبحث عن libSceLibcInternal.(so|a)
set -Eeuo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"

NAME="rdr2menu"
step(){ echo; echo "==> $*"; }
die(){ echo; echo "❌ BUILD FAILED: $*"; exit 1; }
trap 'echo; echo "❌ BUILD FAILED at line $LINENO: $BASH_COMMAND"' ERR

step "[1/8] tools"
for t in clang ld.lld llvm-ar git curl tar find sort grep stat; do
  command -v "$t" >/dev/null 2>&1 || die "missing tool: $t"
done
clang --version | head -n1

step "[2/8] source"
SRC="source/$NAME.c"
[ -f "$SRC" ] || die "missing $SRC"
wc -l "$SRC"

STUB_RE='libSceLibcInternal\.(so|a)'
has_stubs(){
  if [ -d "$1" ]; then
    find "$1" -name 'libSceLibcInternal.*' -print -quit | grep -q .
  else
    tar -tzf "$1" 2>/dev/null | grep -Eq "$STUB_RE"
  fi
}

step "[3/8] toolchain tarball"
mkdir -p .tc
TARBALL=".tc/toolchain.tar.gz"
URLS=(
  "https://github.com/illusionyy/OpenOrbis-PS4-Toolchain/releases/latest/download/toolchain.tar.gz"
  "https://github.com/illusion0001/OpenOrbis-PS4-Toolchain/releases/latest/download/toolchain.tar.gz"
  "https://github.com/illusionyy/OpenOrbis-PS4-Toolchain/releases/download/0.0.1.560-66f503f/toolchain.tar.gz"
)

if [ -s "$TARBALL" ] && ! has_stubs "$TARBALL"; then
  echo "cached tarball without libSceLibcInternal.(so|a) -> deleting"
  rm -f "$TARBALL"
fi

got=0
if [ -s "$TARBALL" ]; then got=1; echo "using cached tarball"; fi
if [ "$got" -eq 0 ]; then
  for u in "${URLS[@]}"; do
    echo "GET $u"
    rm -f "$TARBALL"
    rc=0
    curl -L --fail --retry 3 --retry-delay 2 --connect-timeout 20 -o "$TARBALL" "$u" || rc=$?
    if [ "$rc" -ne 0 ]; then echo "  curl exit=$rc"; continue; fi
    sz=$(stat -c%s "$TARBALL" 2>/dev/null || echo 0)
    echo "  downloaded bytes=$sz"
    if [ "$sz" -lt 20000000 ]; then echo "  too small -> reject"; continue; fi
    if has_stubs "$TARBALL"; then echo "  OK: archive has libSceLibcInternal"; got=1; break; fi
    echo "  archive has no libSceLibcInternal.(so|a) -> reject"
  done
fi
[ "$got" -eq 1 ] || die "no toolchain archive with libSceLibcInternal.so/.a"

step "[4/8] extract + locate"
if [ -f "$ROOT/OpenOrbis/link.x" ] && find "$ROOT/OpenOrbis" -name 'libSceLibcInternal.*' -print -quit | grep -q .; then
  echo "using existing OpenOrbis/"
else
  rm -rf .tc/x && mkdir -p .tc/x
  tar -xzf "$TARBALL" -C .tc/x
  LINKX="$(find .tc/x -type f -name link.x | awk '{print length"\t"$0}' | sort -n | head -n1 | cut -f2-)"
  [ -n "$LINKX" ] || die "link.x not found in tarball"
  echo "link.x -> $LINKX"
  rm -rf "$ROOT/OpenOrbis"
  mv "$(dirname "$LINKX")" "$ROOT/OpenOrbis"
  rm -rf .tc/x
fi
TC="$ROOT/OpenOrbis"
export OO_PS4_TOOLCHAIN="$TC"

if [ -f "$TC/include/orbis/libkernel.h" ]; then
  TC_INC="$TC/include"
else
  LK="$(find "$TC" -name libkernel.h | head -n1)"
  [ -n "$LK" ] || die "orbis/libkernel.h not found in toolchain"
  TC_INC="$(dirname "$(dirname "$LK")")"
  echo "TC_INC computed from $LK"
fi

STUB="$(find "$TC" \( -name 'libSceLibcInternal.so' -o -name 'libSceLibcInternal.a' \) | head -n1)"
[ -n "$STUB" ] || { echo "--- tree ---"; find "$TC" -maxdepth 3 | head -n 80; die "libSceLibcInternal.so/.a missing after extract"; }
TC_LIB="$(dirname "$STUB")"

echo "TC     = $TC"
echo "TC_INC = $TC_INC"
echo "TC_LIB = $TC_LIB"
echo "--- stubs found ---"
ls -lh "$TC_LIB" | grep -Ei 'libSceLibcInternal|libkernel\.|libSceSysmodule' || true

[ -f "$TC/link.x" ] || die "link.x missing in $TC"
[ -f "$TC_LIB/libkernel.so" ] || [ -f "$TC_LIB/libkernel.a" ] || die "libkernel.so/.a missing in $TC_LIB"

step "[5/8] GoldHEN SDK"
SDK="$ROOT/SDK"
if [ ! -f "$SDK/include/Common.h" ] || [ ! -f "$SDK/crt/crtprx.c" ]; then
  rm -rf "$SDK"
  git clone --depth=1 https://github.com/GoldHEN/GoldHEN_Plugins_SDK.git "$SDK" || die "SDK clone failed"
fi
export GOLDHEN_SDK="$SDK"
if ! make -C "$SDK" PRINTF=1 DEBUGFLAGS=1 > sdk.log 2>&1; then
  echo "SDK make failed -> manual build per file"
  tail -n 20 sdk.log || true
fi
mkdir -p "$SDK/build"

CRT="$SDK/build/crtprx.o"
if [ ! -s "$CRT" ]; then
  clang -target x86_64-pc-linux-gnu -ffreestanding -nostdlib -fno-builtin -fPIC \
    -isysroot "$TC" -isystem "$TC_INC" -c "$SDK/crt/crtprx.c" -o "$CRT" \
    || die "crtprx.c compile failed"
fi

SDK_OBJS=()
for f in "$SDK"/source/*.c; do
  base="$(basename "${f%.c}")"
  o="$SDK/build/$base.o"
  if [ ! -s "$o" ]; then
    echo "  SDK CC $base.c"
    clang --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -c -DDEBUG=0 -D__USE_PRINTF__ \
      -isysroot "$TC" -isystem "$TC_INC" -I"$SDK/include" -w "$f" -o "$o" \
      || die "SDK compile failed: $f"
  fi
  SDK_OBJS+=("$o")
done
[ -s "$CRT" ] || die "crtprx.o missing"
[ "${#SDK_OBJS[@]}" -gt 0 ] || die "no SDK objects"
echo "--- SDK objs ---"
ls -lh "$CRT" "${SDK_OBJS[@]}" | head -n 20

step "[6/8] compile $NAME"
rm -rf build && mkdir -p build bin
CFLAGS=(--target=x86_64-pc-freebsd12-elf -fPIC -O2 -funwind-tables -c
  -DDEBUG=0 -D__USE_PRINTF__
  -isysroot "$TC" -isystem "$TC_INC" -I"$SDK/include" -Isource
  -Wall -Wno-unknown-warning-option
  -Wno-unused-function -Wno-unused-variable -Wno-unused-but-set-variable
  -Wno-int-conversion -Wno-incompatible-pointer-types -Wno-incompatible-function-pointer-types
  -Wno-implicit-function-declaration -Wno-format)
set +e
clang "${CFLAGS[@]}" -o "build/$NAME.o" "$SRC" > compile.log 2>&1
RC=$?
set -e
if [ "$RC" -ne 0 ]; then
  echo "----- clang output -----"; cat compile.log; echo "------------------------"
  die "compile error"
fi
ls -l "build/$NAME.o"

step "[7/8] link"
: > link.log
try_link(){
  echo "try: $*" >> link.log
  ld.lld -m elf_x86_64 -pie --script "$TC/link.x" -e _init --eh-frame-hdr \
    -L"$TC_LIB" -L"$SDK" \
    "$CRT" "build/$NAME.o" "$@" \
    -o "bin/$NAME.elf" >> link.log 2>&1
}
LINKED=0
if try_link "${SDK_OBJS[@]}" -lSceLibcInternal -lkernel -lSceSysmodule; then
  LINKED=1; echo "link ok: SceLibcInternal + kernel + SceSysmodule"
elif try_link "${SDK_OBJS[@]}" -lSceLibcInternal -lkernel; then
  LINKED=1; echo "link ok: SceLibcInternal + kernel"
elif try_link "${SDK_OBJS[@]}" -lSceLibcInternal -lkernel -lSceSysmodule -lc; then
  LINKED=1; echo "link ok: + libc"
elif [ -s "$SDK/libGoldHEN_Hook.a" ] && try_link "$SDK/libGoldHEN_Hook.a" -lSceLibcInternal -lkernel -lSceSysmodule; then
  LINKED=1; echo "link ok: via libGoldHEN_Hook.a"
fi
if [ "$LINKED" -ne 1 ]; then
  echo "--- link.log ---"; tail -n 40 link.log; echo "---------------"
  die "link error"
fi
ls -lh "bin/$NAME.elf"

step "[8/8] create PRX"
CFS="$(find "$TC" -type f -name 'create-fself*' | grep -m1 '/linux/' || true)"
[ -n "$CFS" ] || CFS="$(find "$TC" -type f -name 'create-fself*' | head -n1 || true)"
[ -n "$CFS" ] || die "create-fself not found"
chmod +x "$CFS" 2>/dev/null || true
rm -f "bin/$NAME.prx"
set +e
"$CFS" -in="bin/$NAME.elf" -out="bin/$NAME.oelf" --lib="bin/$NAME.prx" --paid 0x3800000000000011 > prx.log 2>&1
RC=$?
set -e
if [ "$RC" -ne 0 ]; then cat prx.log; die "create-fself error"; fi
[ -s "bin/$NAME.prx" ] || { cat prx.log; die "prx not produced"; }

ls -lh "bin/$NAME.prx"
sha256sum "bin/$NAME.prx" || true
echo
echo "✅ DONE -> bin/$NAME.prx"
