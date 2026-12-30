#!/usr/bin/env bash
# rdr2menu builder — toolchain = illusionyy (فيه libSceLibcInternal.a / libkernel.a / libSceSysmodule.a)
set -Eeuo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"

NAME="rdr2menu"
TC_URL="https://github.com/illusionyy/OpenOrbis-PS4-Toolchain/releases/latest/download/toolchain.tar.gz"
SDK_REPO="https://github.com/GoldHEN/GoldHEN_Plugins_SDK.git"

step(){ echo; echo "==> $*"; }
die(){ echo; echo "❌ BUILD FAILED: $*"; exit 1; }
trap 'echo; echo "❌ BUILD FAILED at line $LINENO: $BASH_COMMAND"' ERR

step "[1/8] tools"
for t in clang ld.lld llvm-ar git curl tar grep awk; do
  command -v "$t" >/dev/null 2>&1 || die "missing tool: $t"
done
clang --version | head -n1

step "[2/8] source"
SRC="source/$NAME.c"
[ -f "$SRC" ] || die "missing source/$NAME.c"
wc -l "$SRC"

step "[3/8] toolchain tarball (illusionyy) — فلترة stubs"
mkdir -p .tc
TARBALL=".tc/toolchain.tar.gz"
has_stubs(){
  local list
  list="$(tar -tzf "$1" 2>/dev/null || true)"
  echo "$list" | grep -q 'libSceLibcInternal\.a' \
  && echo "$list" | grep -q 'libkernel\.a' \
  && echo "$list" | grep -q 'libSceSysmodule\.a' \
  && echo "$list" | grep -q 'link\.x$'
}
if [ -s "$TARBALL" ] && ! has_stubs "$TARBALL"; then
  echo "cached tarball ناقص (ما فيه السّتب) → حذفه"
  rm -f "$TARBALL"
fi
if [ ! -s "$TARBALL" ]; then
  OK=0
  for i in 1 2 3; do
    echo "download attempt $i"
    rm -f "$TARBALL"
    if curl -L --fail --retry 3 --retry-delay 2 -o "$TARBALL" "$TC_URL"; then
      if has_stubs "$TARBALL"; then OK=1; break; fi
      echo "tarball downloaded لكن بدون stubs → رفض"
    fi
    rm -f "$TARBALL"; sleep 3
  done
  [ "$OK" -eq 1 ] || die "toolchain download failed / missing libSceLibcInternal.a"
fi
ls -lh "$TARBALL"
echo "--- stubs in tarball ---"
tar -tzf "$TARBALL" | grep -E 'libSceLibcInternal\.a|libkernel\.a|libSceSysmodule\.a|/link\.x$' | head -n 10

step "[4/8] extract + locate libs"
rm -rf .tc/x && mkdir -p .tc/x
tar -xzf "$TARBALL" -C .tc/x
LINKX="$(find .tc/x -type f -name link.x | awk '{print length"\t"$0}' | sort -n | head -n1 | cut -f2-)"
[ -n "$LINKX" ] || die "link.x not found in tarball"
TC_SRC="$(dirname "$LINKX")"
echo "link.x → $LINKX"
rm -rf "$ROOT/OpenOrbis"
mv "$TC_SRC" "$ROOT/OpenOrbis"
rm -rf .tc/x
export OO_PS4_TOOLCHAIN="$ROOT/OpenOrbis"
TC="$OO_PS4_TOOLCHAIN"
echo "OO_PS4_TOOLCHAIN=$TC"

[ -f "$TC/include/orbis/libkernel.h" ] || [ -f "$TC/include/libkernel.h" ] || die "libkernel.h missing in $TC/include"
TC_INC="$TC/include"
STUB="$(find "$TC" -name libSceLibcInternal.a | head -n1 | grep . || true)"
[ -n "$STUB" ] || { echo "--- .a في التوولتشين ---"; find "$TC" -name '*.a' | head -n 60; die "libSceLibcInternal.a missing after extract"; }
TC_LIB="$(dirname "$STUB")"
echo "TC_LIB=$TC_LIB"
ls "$TC_LIB" | grep -Ei 'libSce|libkernel' | head -n 20
[ -f "$TC_LIB/libkernel.a" ] || die "libkernel.a missing in $TC_LIB"
[ -f "$TC_LIB/libSceSysmodule.a" ] || die "libSceSysmodule.a missing in $TC_LIB"

step "[5/8] GoldHEN Plugin SDK"
SDK="$ROOT/SDK"
if [ ! -f "$SDK/include/Common.h" ] || [ ! -f "$SDK/crt/crtprx.c" ]; then
  rm -rf "$SDK"
  git clone --depth=1 "$SDK_REPO" "$SDK" || die "SDK clone failed"
fi
[ -f "$SDK/include/Common.h" ] || die "SDK include/Common.h missing"
[ -f "$SDK/crt/crtprx.c" ] || die "SDK crt/crtprx.c missing"

if ! ( make -C "$SDK" clean >/dev/null 2>&1 || true; make -C "$SDK" PRINTF=1 DEBUGFLAGS=1 > sdk.log 2>&1 ); then
  echo "SDK make فشل → نكمبل سورس الـ SDK يدويًا"
  tail -n 25 sdk.log || true
  rm -rf "$SDK/build" && mkdir -p "$SDK/build"
  clang -target x86_64-pc-linux-gnu -ffreestanding -nostdlib -fno-builtin -fPIC -c \
    -isysroot "$TC" -isystem "$TC_INC" "$SDK/crt/crtprx.c" -o "$SDK/build/crtprx.o" \
    || die "crtprx.c compile failed"
  SDK_FLAGS=(--target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -c -DDEBUG=0 -D__USE_PRINTF__
             -isysroot "$TC" -isystem "$TC_INC" -I"$SDK/include" -w)
  for f in "$SDK"/source/*.c; do
    echo "  SDK CC $(basename "$f")"
    clang "${SDK_FLAGS[@]}" "$f" -o "$SDK/build/$(basename "${f%.c}").o" || die "SDK compile failed: $f"
  done
fi
CRT="$SDK/build/crtprx.o"
[ -s "$CRT" ] || die "crtprx.o missing after SDK build"
echo "--- SDK objects ---"
ls -l "$SDK/build"/*.o | head -n 15

step "[6/8] compile $NAME"
rm -rf build && mkdir -p build bin
PS4CFLAGS=(--target=x86_64-pc-freebsd12-elf -fPIC -O2 -funwind-tables -c
  -DDEBUG=0 -D__USE_PRINTF__
  -isysroot "$TC" -isystem "$TC_INC" -I"$SDK/include" -Isource
  -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-but-set-variable
  -Wno-int-conversion -Wno-incompatible-pointer-types -Wno-implicit-function-declaration)
set +e
clang "${PS4CFLAGS[@]}" -o "build/$NAME.o" "$SRC" > compile.log 2>&1
RC=$?
set -e
if [ "$RC" -ne 0 ]; then
  echo "----- clang output -----"
  cat compile.log
  echo "------------------------"
  die "compile error"
fi
ls -l "build/$NAME.o"

step "[7/8] link"
SDK_OBJS=()
while IFS= read -r o; do
  [ -n "$o" ] && SDK_OBJS+=("$o")
done < <(find "$SDK/build" -maxdepth 1 -name '*.o' | sort)
[ "${#SDK_OBJS[@]}" -gt 0 ] || die "no SDK .o found"
: > link.log
try_link(){
  echo "try: $*" >> link.log
  ld.lld -m elf_x86_64 -pie --script "$TC/link.x" -e _init --eh-frame-hdr \
    -L"$TC_LIB" -L"$TC" "$CRT" "build/$NAME.o" "${SDK_OBJS[@]}" "$@" \
    -o "bin/$NAME.elf" >> link.log 2>&1
}

LINKED=0
if try_link -lSceLibcInternal -lkernel -lSceSysmodule; then LINKED=1; echo "link ok: SceLibcInternal + kernel + SceSysmodule";
elif try_link -lSceLibcInternal -lSceSysmodule -lkernel; then LINKED=1; echo "link ok: reordered";
elif try_link -lSceLibcInternal -lkernel -lSceSysmodule -lc; then LINKED=1; echo "link ok: +libc";
elif try_link -lSceLibcInternal -lSceSysmodule -lkernel -lc; then LINKED=1; echo "link ok: reordered +libc";
else
  ARCHIVES=()
  while IFS= read -r a; do [ -n "$a" ] && ARCHIVES+=("$a"); done < <(find "$TC_LIB" -maxdepth 1 -name '*.a' | sort)
  if try_link --start-group "${ARCHIVES[@]}" --end-group; then LINKED=1; echo "link ok: all archives"; fi
fi
if [ "$LINKED" -ne 1 ]; then
  echo "----- link.log -----"
  cat link.log
  echo "--------------------"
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
