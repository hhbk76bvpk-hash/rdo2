#!/usr/bin/env bash
# rdr2menu builder v3 — OpenOrbis الرسمي (فيه مكتبات PS4) + GoldHEN SDK من السورس
set -Eeuo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"

NAME="rdr2menu"
SDK_REPO="https://github.com/GoldHEN/GoldHEN_Plugins_SDK.git"
TC_URL="https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases/download/v0.5.4/toolchain-llvm-18.tar.gz"

step(){ echo; echo "==> $*"; }
die(){ echo; echo "❌ BUILD FAILED: $*"; exit 1; }
trap 'echo; echo "❌ BUILD FAILED at line $LINENO: $BASH_COMMAND"' ERR
need(){ [ -e "$1" ] || die "missing: $1"; }

have_stubs(){
  local f
  f="$(find "$1" -name 'libSceLibcInternal.a' -print -quit 2>/dev/null || true)"
  [ -n "$f" ]
}

step "[1/8] tools"
for t in clang ld.lld llvm-ar git curl tar; do
  command -v "$t" >/dev/null 2>&1 || die "missing tool: $t"
done
clang --version | head -n1

step "[2/8] source"
SRC="source/$NAME.c"
[ -f "$SRC" ] || SRC="$(ls source/*.c 2>/dev/null | head -n1 || true)"
[ -n "$SRC" ] && [ -f "$SRC" ] || die "no .c file under source/"
echo "source: $SRC"
wc -l "$SRC"

step "[3/8] OpenOrbis toolchain (official v0.5.4 — فيه libSceLibcInternal)"
TC="${OO_PS4_TOOLCHAIN:-}"
if [ -n "$TC" ]; then
  if [ ! -f "$TC/link.x" ] || ! have_stubs "$TC"; then TC=""; fi
fi
if [ -z "$TC" ] && [ -f "$ROOT/OpenOrbis/link.x" ] && have_stubs "$ROOT/OpenOrbis"; then
  TC="$ROOT/OpenOrbis"
fi

mkdir -p "$ROOT/.tc"
if [ -z "$TC" ]; then
  if [ -s "$ROOT/.tc/toolchain.tar.gz" ]; then
    tar -tzf "$ROOT/.tc/toolchain.tar.gz" > "$ROOT/.tc/list.txt" 2>/dev/null || true
    if ! grep -q 'libSceLibcInternal.a' "$ROOT/.tc/list.txt"; then
      echo "cached tarball has no PS4 stub libs -> deleting"
      rm -f "$ROOT/.tc/toolchain.tar.gz"
    fi
  fi
  if [ ! -s "$ROOT/.tc/toolchain.tar.gz" ]; then
    echo "downloading official toolchain (~160MB)..."
    curl -L --fail --retry 3 --retry-delay 2 -o "$ROOT/.tc/toolchain.tar.gz" "$TC_URL" \
      || die "toolchain download failed"
  fi
  ls -lh "$ROOT/.tc/toolchain.tar.gz"
  rm -rf "$ROOT/.tc/x" && mkdir -p "$ROOT/.tc/x"
  tar -xzf "$ROOT/.tc/toolchain.tar.gz" -C "$ROOT/.tc/x"
  LINKX="$(find "$ROOT/.tc/x" -type f -name link.x | awk '{print length"\t"$0}' | sort -n | head -n1 | cut -f2-)"
  [ -n "$LINKX" ] || die "link.x not found in tarball"
  echo "found link.x: $LINKX"
  rm -rf "$ROOT/OpenOrbis"
  mv "$(dirname "$LINKX")" "$ROOT/OpenOrbis"
  TC="$ROOT/OpenOrbis"
fi
export OO_PS4_TOOLCHAIN="$TC"
echo "TC = $TC"

if ! have_stubs "$TC"; then
  echo "---- .a files in toolchain ----"
  find "$TC" -name '*.a' | head -n 80
  die "PS4 stub libs missing (libSceLibcInternal.a)"
fi

TC_INC="$TC/include"
LIBK="$(find "$TC/include" -name 'libkernel.h' -print -quit 2>/dev/null || true)"
[ -n "$LIBK" ] || die "libkernel.h not found under $TC/include"
TC_LIB="$TC/lib"
if [ ! -e "$TC_LIB/libSceLibcInternal.a" ]; then
  TC_LIB="$(dirname "$(find "$TC" -name 'libSceLibcInternal.a' -print -quit)")"
fi
echo "TC_INC=$TC_INC"
echo "TC_LIB=$TC_LIB"
ls "$TC_LIB" | grep -Ei 'Sce|kernel' | head -n 25

step "[4/8] GoldHEN SDK source (يُبنى مع المود — بدون make)"
SDK="${GOLDHEN_SDK:-$ROOT/SDK}"
if [ ! -f "$SDK/include/Common.h" ] || [ ! -f "$SDK/crt/crtprx.c" ] || ! ls "$SDK"/source/*.c >/dev/null 2>&1; then
  rm -rf "$SDK"
  OK=0
  for i in 1 2 3; do
    echo "git clone attempt $i"
    if git clone --depth=1 "$SDK_REPO" "$SDK"; then OK=1; break; fi
    rm -rf "$SDK"; sleep 3
  done
  [ "$OK" -eq 1 ] || die "GoldHEN SDK clone failed"
fi
need "$SDK/include/Common.h"
need "$SDK/crt/crtprx.c"
ls "$SDK/source"

step "[5/8] compile"
rm -rf build && mkdir -p build bin
PS4FLAGS=(--target=x86_64-pc-freebsd12-elf -fPIC -O2 -funwind-tables -c
  -D__FINAL__=1 -D__USE_PRINTF__
  -isysroot "$TC" -isystem "$TC_INC" -I"$SDK/include" -Isource
  -Wno-int-conversion -Wno-incompatible-pointer-types -Wno-implicit-function-declaration)

echo "  CC crtprx.c"
clang -target x86_64-pc-linux-gnu -ffreestanding -nostdlib -fno-builtin -fPIC \
  -isysroot "$TC" -isystem "$TC_INC" \
  -c "$SDK/crt/crtprx.c" -o build/crtprx.o

for f in "$SDK"/source/*.c; do
  o="build/sdk_$(basename "$f" .c).o"
  echo "  CC SDK: $(basename "$f")"
  clang "${PS4FLAGS[@]}" -DDEBUG=0 -w -o "$o" "$f" || die "SDK compile failed: $f"
done

echo "  CC $SRC"
set +e
clang "${PS4FLAGS[@]}" -Wall \
  -Wno-unused-function -Wno-unused-variable -Wno-unused-but-set-variable \
  -o "build/$NAME.o" "$SRC" > compile.log 2>&1
RC=$?
set -e
if [ "$RC" -ne 0 ]; then
  echo "----- clang output -----"
  cat compile.log
  echo "------------------------"
  die "compile error"
fi
ls -l build/*.o

step "[6/8] link"
OBJS=(build/crtprx.o "build/$NAME.o" build/sdk_*.o)
: > link.log
try_link(){
  echo "try: $*" >> link.log
  ld.lld -m elf_x86_64 -pie --script "$TC/link.x" -e _init --eh-frame-hdr \
    -L"$TC_LIB" "${OBJS[@]}" "$@" -o "bin/$NAME.elf" >> link.log 2>&1
}

LINKED=0
if try_link -lSceLibcInternal -lkernel -lSceSysmodule; then
  LINKED=1; echo "link ok: -lSceLibcInternal -lkernel -lSceSysmodule"
elif try_link -lSceLibcInternal -lSceSysmodule -lkernel; then
  LINKED=1; echo "link ok: reordered"
elif try_link -lSceLibcInternal -lkernel -lSceSysmodule -lc; then
  LINKED=1; echo "link ok: +libc"
elif try_link -lc -lSceLibcInternal -lkernel -lSceSysmodule; then
  LINKED=1; echo "link ok: libc first"
else
  ARCHIVES=()
  while IFS= read -r a; do [ -n "$a" ] && ARCHIVES+=("$a"); done < <(find "$TC_LIB" -name '*.a' | sort)
  if try_link --start-group "${ARCHIVES[@]}" --end-group; then
    LINKED=1; echo "link ok: brute-force archives"
  fi
fi
if [ "$LINKED" -ne 1 ]; then
  echo "----- link.log -----"
  cat link.log
  echo "--------------------"
  die "link error"
fi
ls -lh "bin/$NAME.elf"

step "[7/8] create PRX"
CFS="$(find "$TC" -type f -name 'create-fself*' | grep -m1 '/linux/' || true)"
if [ -z "$CFS" ]; then
  CFS="$(find "$TC" -type f -name 'create-fself*' | head -n1 || true)"
fi
[ -n "$CFS" ] || die "create-fself not found"
chmod +x "$CFS" 2>/dev/null || true
rm -f "bin/$NAME.prx"
set +e
"$CFS" -in="bin/$NAME.elf" -out="bin/$NAME.oelf" --lib="bin/$NAME.prx" --paid 0x3800000000000011 > prx.log 2>&1
RC=$?
set -e
if [ "$RC" -ne 0 ]; then cat prx.log; die "create-fself error"; fi
[ -s "bin/$NAME.prx" ] || { cat prx.log; die "prx not produced"; }

step "[8/8] result"
ls -lh "bin/$NAME.prx"
sha256sum "bin/$NAME.prx" || shasum -a 256 "bin/$NAME.prx" || true
echo
echo "✅ DONE -> bin/$NAME.prx"
