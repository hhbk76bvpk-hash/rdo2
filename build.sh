#!/usr/bin/env bash
# rdr2menu v5 builder — Linux / WSL-Ubuntu / GitHub Actions
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"

TARGET="${TARGET:-rdr2menu-v5}"
SHORT="rdr2menu"

echo "==> [1/6] tools"
for t in clang ld.lld llvm-ar make git curl; do
  command -v "$t" >/dev/null 2>&1 || { echo "missing: $t"; exit 1; }
done

echo "==> [2/6] source"
[ -f source/rdr2menu.c ] || { echo "missing source/rdr2menu.c"; exit 1; }

echo "==> [3/6] OpenOrbis toolchain"
if [ -n "${OO_PS4_TOOLCHAIN:-}" ] && [ -f "$OO_PS4_TOOLCHAIN/link.x" ]; then
  echo "    using env OO_PS4_TOOLCHAIN=$OO_PS4_TOOLCHAIN"
elif [ -f "$ROOT/OpenOrbis/link.x" ]; then
  export OO_PS4_TOOLCHAIN="$ROOT/OpenOrbis"
else
  curl -L --fail --retry 3 -o /tmp/oo.tar.gz \
    "https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases/download/v0.5.4/toolchain-llvm-18.tar.gz"
  rm -rf /tmp/oo && mkdir -p /tmp/oo
  tar -xzf /tmp/oo.tar.gz -C /tmp/oo
  LINKX="$(find /tmp/oo -name link.x | head -n1)"
  [ -n "$LINKX" ] || { echo "link.x not found in toolchain"; exit 1; }
  rm -rf "$ROOT/OpenOrbis"
  mv "$(dirname "$LINKX")" "$ROOT/OpenOrbis"
  export OO_PS4_TOOLCHAIN="$ROOT/OpenOrbis"
fi
[ -f "$OO_PS4_TOOLCHAIN/link.x" ] || { echo "bad OO_PS4_TOOLCHAIN"; exit 1; }

echo "==> [4/6] GoldHEN Plugin SDK"
export GOLDHEN_SDK="${GOLDHEN_SDK:-$ROOT/SDK}"
if [ ! -f "$GOLDHEN_SDK/libGoldHEN_Hook.a" ] || [ ! -f "$GOLDHEN_SDK/build/crtprx.o" ]; then
  [ -d "$GOLDHEN_SDK/.git" ] || git clone --depth=1 https://github.com/GoldHEN/GoldHEN_Plugins_SDK.git "$GOLDHEN_SDK"
  make -C "$GOLDHEN_SDK" PRINTF=1
fi
CRT="$(find "$GOLDHEN_SDK" -name crtprx.o | head -n1)"
HOOKLIB="$(find "$GOLDHEN_SDK" -maxdepth 2 -name libGoldHEN_Hook.a | head -n1)"
[ -n "$CRT" ] && [ -n "$HOOKLIB" ] || { echo "SDK artifacts missing"; exit 1; }

echo "==> [5/6] compile + link"
rm -rf build && mkdir -p build bin
CFLAGS=(--target=x86_64-pc-freebsd12-elf -fPIC -O2 -funwind-tables -c
  -D__FINAL__=1 -D__USE_PRINTF__
  -isysroot "$OO_PS4_TOOLCHAIN" -isystem "$OO_PS4_TOOLCHAIN/include"
  -I"$GOLDHEN_SDK/include" -Isource
  -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-but-set-variable)
clang "${CFLAGS[@]}" -o build/rdr2menu.o source/rdr2menu.c

ld.lld -m elf_x86_64 -pie --script "$OO_PS4_TOOLCHAIN/link.x" -e _init --eh-frame-hdr \
  -L"$OO_PS4_TOOLCHAIN/lib" -L"$GOLDHEN_SDK" \
  build/rdr2menu.o "$CRT" "$HOOKLIB" \
  -lSceLibcInternal -lkernel -lSceSysmodule \
  -o "bin/$SHORT.elf"

CFS="$(find "$OO_PS4_TOOLCHAIN" -type f -name create-fself -path '*linux*' | head -n1)"
[ -n "$CFS" ] || CFS="$(find "$OO_PS4_TOOLCHAIN" -type f -name create-fself | head -n1)"
[ -n "$CFS" ] || { echo "create-fself not found"; exit 1; }

"$CFS" -in="bin/$SHORT.elf" -out="bin/$TARGET.oelf" \
  --lib="bin/$TARGET.prx" --paid 0x3800000000000011
cp -f "bin/$TARGET.prx" "bin/$SHORT.prx"

echo "==> [6/6] result"
ls -lh "bin/$TARGET.prx" "bin/$SHORT.prx"
if command -v sha256sum >/dev/null 2>&1; then
  sha256sum "bin/$TARGET.prx"
else
  shasum -a 256 "bin/$TARGET.prx"
fi
echo "OK -> bin/$TARGET.prx  (+ bin/$SHORT.prx)"
