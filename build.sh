#!/usr/bin/env bash
# rdr2menu builder — GitHub Actions / Ubuntu / WSL
set -Eeuo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"

NAME="rdr2menu"
step(){ echo; echo "==> $*"; }
die(){ echo; echo "❌ BUILD FAILED: $*"; exit 1; }
trap 'echo; echo "❌ BUILD FAILED at line $LINENO: $BASH_COMMAND"' ERR

step "[1/7] tools"
for t in clang ld.lld llvm-ar make git curl tar; do
  command -v "$t" >/dev/null 2>&1 || die "missing tool: $t"
done
clang --version | head -n1

step "[2/7] source"
SRC="source/$NAME.c"
if [ ! -f "$SRC" ]; then
  SRC="$(ls source/*.c 2>/dev/null | head -n1 || true)"
fi
[ -n "$SRC" ] && [ -f "$SRC" ] || die "no .c file under source/"
echo "compiling: $SRC"
wc -l "$SRC"

step "[3/7] OpenOrbis toolchain"
TC="${OO_PS4_TOOLCHAIN:-}"
[ -n "$TC" ] && [ -f "$TC/link.x" ] || TC=""
if [ -z "$TC" ] && [ -f "$ROOT/OpenOrbis/link.x" ]; then TC="$ROOT/OpenOrbis"; fi
if [ -z "$TC" ]; then
  mkdir -p .tc
  if [ ! -s .tc/toolchain.tar.gz ]; then
    echo "downloading toolchain (~160MB)..."
    curl -L --fail --retry 3 -o .tc/toolchain.tar.gz \
      "https://github.com/illusionyy/OpenOrbis-PS4-Toolchain/releases/latest/download/toolchain.tar.gz" \
    || curl -L --fail --retry 3 -o .tc/toolchain.tar.gz \
      "https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases/download/v0.5.4/toolchain-llvm-18.tar.gz" \
    || die "toolchain download failed"
  fi
  ls -lh .tc/toolchain.tar.gz
  rm -rf .tc/x && mkdir -p .tc/x
  tar -xzf .tc/toolchain.tar.gz -C .tc/x
  LINKX="$(find .tc/x -type f -name link.x | head -n1)"
  if [ -z "$LINKX" ]; then find .tc/x -maxdepth 3 | head -n 30; die "link.x not found in toolchain"; fi
  rm -rf "$ROOT/OpenOrbis"
  mv "$(dirname "$LINKX")" "$ROOT/OpenOrbis"
  TC="$ROOT/OpenOrbis"
fi
export OO_PS4_TOOLCHAIN="$TC"

LIBK="$(find "$TC" -type f -path '*/orbis/libkernel.h' | head -n1)"
[ -n "$LIBK" ] || die "orbis/libkernel.h not found under $TC"
TC_INC="$(dirname "$(dirname "$LIBK")")"

LIBC="$(find "$TC" -type f -name 'libSceLibcInternal.a' | head -n1)"
[ -n "$LIBC" ] || die "libSceLibcInternal.a not found under $TC"
TC_LIB="$(dirname "$LIBC")"
echo "TC=$TC"; echo "TC_INC=$TC_INC"; echo "TC_LIB=$TC_LIB"

step "[4/7] GoldHEN Plugin SDK"
SDK="${GOLDHEN_SDK:-$ROOT/SDK}"
if [ ! -s "$SDK/libGoldHEN_Hook.a" ] || [ ! -s "$SDK/build/crtprx.o" ] || [ ! -f "$SDK/include/Common.h" ]; then
  [ -d "$SDK/.git" ] || git clone --depth=1 https://github.com/GoldHEN/GoldHEN_Plugins_SDK.git "$SDK"
  make -C "$SDK" PRINTF=1
fi
SDK_INC="$SDK/include"
CRT="$SDK/build/crtprx.o"
[ -f "$SDK_INC/Common.h" ] || die "Common.h missing in $SDK_INC"
[ -s "$CRT" ] || die "crtprx.o missing"
[ -s "$SDK/libGoldHEN_Hook.a" ] || die "libGoldHEN_Hook.a missing"
ls -lh "$CRT" "$SDK/libGoldHEN_Hook.a"

step "[5/7] compile"
rm -rf build && mkdir -p build bin
CFLAGS=(--target=x86_64-pc-freebsd12-elf -fPIC -O2 -funwind-tables -c
  -D__FINAL__=1 -D__USE_PRINTF__
  -isysroot "$TC" -isystem "$TC_INC" -I"$SDK_INC" -Isource
  -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-but-set-variable
  -Wno-int-conversion -Wno-incompatible-pointer-types -Wno-implicit-function-declaration)
echo "clang ${CFLAGS[*]} -o build/$NAME.o $SRC"
set +e
clang "${CFLAGS[@]}" -o "build/$NAME.o" "$SRC" > compile.log 2>&1
RC=$?
set -e
if [ $RC -ne 0 ]; then
  echo "----- clang output -----"
  cat compile.log
  echo "------------------------"
  die "compile error"
fi
ls -l "build/$NAME.o"

step "[6/7] link"
set +e
ld.lld -m elf_x86_64 -pie --script "$TC/link.x" -e _init --eh-frame-hdr \
  -L"$TC_LIB" -L"$SDK" "build/$NAME.o" "$CRT" \
  -lGoldHEN_Hook -lSceLibcInternal -lkernel -lSceSysmodule \
  -o "bin/$NAME.elf" > link.log 2>&1
RC=$?
set -e
if [ $RC -ne 0 ]; then cat link.log; die "link error"; fi
ls -lh "bin/$NAME.elf"

step "[7/7] create PRX"
CFS="$(find "$TC" -type f -name create-fself | grep -m1 '/linux/' || true)"
[ -n "$CFS" ] || CFS="$(find "$TC" -type f -name create-fself | head -n1)"
[ -n "$CFS" ] || die "create-fself not found"
chmod +x "$CFS" 2>/dev/null || true
rm -f "bin/$NAME.prx"
set +e
"$CFS" -in="bin/$NAME.elf" -out="bin/$NAME.oelf" --lib="bin/$NAME.prx" --paid 0x3800000000000011 > prx.log 2>&1
RC=$?
set -e
if [ $RC -ne 0 ]; then cat prx.log; die "create-fself error"; fi
[ -s "bin/$NAME.prx" ] || die "prx not produced"

ls -lh "bin/$NAME.prx"
sha256sum "bin/$NAME.prx" || true
echo
echo "✅ DONE -> bin/$NAME.prx"
