#!/usr/bin/env bash
# rdr2menu v5.1 builder — GitHub Actions / Ubuntu / WSL
set -Eeuo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"

TARGET="${TARGET:-rdr2menu-v5}"
SHORT="rdr2menu"

trap 'echo; echo "❌ BUILD FAILED at line $LINENO: $BASH_COMMAND"; exit 1' ERR
step(){ echo; echo "==> $*"; }
need(){ [ -e "$1" ] || { echo "missing: $1"; exit 1; }; }

step "[1/7] tools"
for t in clang ld.lld llvm-ar git curl tar; do
  command -v "$t" >/dev/null 2>&1 || { echo "missing tool: $t"; exit 1; }
done
clang --version | head -n1
ld.lld --version | head -n1

step "[2/7] source"
need source/rdr2menu.c
wc -l source/rdr2menu.c

step "[3/7] OpenOrbis toolchain"
TC="${OO_PS4_TOOLCHAIN:-}"
if [ -z "$TC" ] || [ ! -f "$TC/link.x" ]; then
  if [ -f "$ROOT/OpenOrbis/link.x" ]; then
    TC="$ROOT/OpenOrbis"
  else
    mkdir -p .tc
    if [ ! -s .tc/toolchain.tar.gz ]; then
      echo "downloading toolchain (~160MB)..."
      curl -L --fail --retry 3 --retry-delay 2 -o .tc/toolchain.tar.gz \
        "https://github.com/illusionyy/OpenOrbis-PS4-Toolchain/releases/latest/download/toolchain.tar.gz" || \
      curl -L --fail --retry 3 --retry-delay 2 -o .tc/toolchain.tar.gz \
        "https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases/download/v0.5.4/toolchain-llvm-18.tar.gz"
      ls -lh .tc/toolchain.tar.gz
    fi
    rm -rf .tc/x && mkdir -p .tc/x
    tar -xzf .tc/toolchain.tar.gz -C .tc/x
    LINKX="$(find .tc/x -type f -name link.x | head -n1)"
    [ -n "$LINKX" ] || { echo "link.x not found after extract:"; find .tc/x -maxdepth 3 | head -n 40; exit 1; }
    rm -rf "$ROOT/OpenOrbis"
    mv "$(dirname "$LINKX")" "$ROOT/OpenOrbis"
    TC="$ROOT/OpenOrbis"
  fi
fi
export OO_PS4_TOOLCHAIN="$TC"
need "$OO_PS4_TOOLCHAIN/link.x"
ls "$OO_PS4_TOOLCHAIN" | head -n 20
echo "OO_PS4_TOOLCHAIN=$OO_PS4_TOOLCHAIN"

step "[4/7] GoldHEN Plugin SDK"
export GOLDHEN_SDK="${GOLDHEN_SDK:-$ROOT/SDK}"
if [ ! -s "$GOLDHEN_SDK/libGoldHEN_Hook.a" ] || [ ! -s "$GOLDHEN_SDK/build/crtprx.o" ]; then
  if [ ! -d "$GOLDHEN_SDK/.git" ]; then
    git clone --depth=1 https://github.com/GoldHEN/GoldHEN_Plugins_SDK.git "$GOLDHEN_SDK"
  fi
  make -C "$GOLDHEN_SDK" PRINTF=1
fi
CRT="$GOLDHEN_SDK/build/crtprx.o"
HOOKLIB="$GOLDHEN_SDK/libGoldHEN_Hook.a"
need "$CRT"; need "$HOOKLIB"
ls -lh "$CRT" "$HOOKLIB"

step "[5/7] compile"
rm -rf build && mkdir -p build bin
CFLAGS=(--target=x86_64-pc-freebsd12-elf -fPIC -O2 -funwind-tables -c
  -D__FINAL__=1 -D__USE_PRINTF__
  -isysroot "$OO_PS4_TOOLCHAIN" -isystem "$OO_PS4_TOOLCHAIN/include"
  -I"$GOLDHEN_SDK/include" -Isource
  -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-but-set-variable
  -Wno-int-conversion -Wno-incompatible-pointer-types -Wno-implicit-function-declaration)
clang "${CFLAGS[@]}" -o build/rdr2menu.o source/rdr2menu.c
ls -l build/rdr2menu.o

step "[6/7] link"
ld.lld -m elf_x86_64 -pie --script "$OO_PS4_TOOLCHAIN/link.x" -e _init --eh-frame-hdr \
  -L"$OO_PS4_TOOLCHAIN/lib" -L"$GOLDHEN_SDK" \
  "$CRT" build/rdr2menu.o \
  -lGoldHEN_Hook -lSceLibcInternal -lkernel -lSceSysmodule \
  -o "bin/$SHORT.elf"
ls -lh "bin/$SHORT.elf"

step "[7/7] create prx"
CFS="$(find "$OO_PS4_TOOLCHAIN" -type f -name create-fself | head -n1)"
[ -n "$CFS" ] || { echo "create-fself not found"; exit 1; }
chmod +x "$CFS" 2>/dev/null || true
"$CFS" -in="bin/$SHORT.elf" -out="bin/$TARGET.oelf" --lib="bin/$TARGET.prx" --paid 0x3800000000000011
cp -f "bin/$TARGET.prx" "bin/$SHORT.prx"

ls -lh "bin/$TARGET.prx" "bin/$SHORT.prx"
sha256sum "bin/$TARGET.prx" || true
echo
echo "OK -> bin/$TARGET.prx  (+ bin/$SHORT.prx)"
