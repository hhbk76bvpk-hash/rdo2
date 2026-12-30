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
if [ ! -f "$SRC" ]; then SRC="$(ls source/*.c 2>/dev/null | head -n1 || true)"; fi
[ -n "$SRC" ] && [ -f "$SRC" ] || die "no .c file under source/"
echo "compiling: $SRC"
wc -l "$SRC"

extract_toolchain(){
  rm -rf "$ROOT/.tc/x" && mkdir -p "$ROOT/.tc/x"
  tar -xzf "$ROOT/.tc/toolchain.tar.gz" -C "$ROOT/.tc/x"
  local linkx
  linkx="$(find "$ROOT/.tc/x" -type f -name link.x | awk -F/ '{print NF"\t"$0}' | sort -n | head -n1 | cut -f2-)"
  [ -n "$linkx" ] || die "link.x not found inside toolchain tarball"
  echo "found link.x: $linkx"
  rm -rf "$ROOT/OpenOrbis"
  mv "$(dirname "$linkx")" "$ROOT/OpenOrbis"
}

step "[3/7] OpenOrbis toolchain"
TC="${OO_PS4_TOOLCHAIN:-}"
if [ -n "$TC" ] && [ ! -f "$TC/link.x" ]; then TC=""; fi
if [ -z "$TC" ] && [ -f "$ROOT/OpenOrbis/link.x" ]; then
  if [ -z "$(find "$ROOT/OpenOrbis" -name '*.a' -print -quit 2>/dev/null || true)" ]; then
    echo "cached OpenOrbis has no libs -> re-extracting"
  else
    TC="$ROOT/OpenOrbis"
  fi
fi
if [ -z "$TC" ]; then
  mkdir -p "$ROOT/.tc"
  if [ ! -s "$ROOT/.tc/toolchain.tar.gz" ]; then
    echo "downloading toolchain (~160MB)..."
    rm -f "$ROOT/.tc/toolchain.tar.gz"
    curl -L --fail --retry 3 -o "$ROOT/.tc/toolchain.tar.gz" \
      "https://github.com/illusionyy/OpenOrbis-PS4-Toolchain/releases/latest/download/toolchain.tar.gz" \
    || curl -L --fail --retry 3 -o "$ROOT/.tc/toolchain.tar.gz" \
      "https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases/latest/download/toolchain.tar.gz" \
    || die "toolchain download failed"
  fi
  ls -lh "$ROOT/.tc/toolchain.tar.gz"
  extract_toolchain
  TC="$ROOT/OpenOrbis"
fi
export OO_PS4_TOOLCHAIN="$TC"

LIBK="$(find "$TC" -name libkernel.h | head -n1)"
if [ -z "$LIBK" ]; then find "$TC" -maxdepth 2 | head -n 60; die "orbis/libkernel.h not found under $TC"; fi
TC_INC="$(dirname "$(dirname "$LIBK")")"

TC_LIBDIRS=()
while IFS= read -r d; do
  if [ -n "$d" ]; then TC_LIBDIRS+=("$d"); fi
done < <(find "$TC" -name '*.a' -printf '%h\n' 2>/dev/null | sort -u)

echo "TC       = $TC"
echo "TC_INC   = $TC_INC"
echo "lib dirs = ${TC_LIBDIRS[*]:-none}"
if [ "${#TC_LIBDIRS[@]}" -eq 0 ]; then
  echo "---- toolchain tree ----"
  find "$TC" -maxdepth 3 | head -n 80
  die "no .a libraries found in toolchain"
fi
echo "---- lib files ----"
find "$TC" -name '*.a' -printf '%f\n' | sort | head -n 40

step "[4/7] GoldHEN Plugin SDK"
export GOLDHEN_SDK="${GOLDHEN_SDK:-$ROOT/SDK}"
SDK="$GOLDHEN_SDK"
if [ ! -s "$SDK/libGoldHEN_Hook.a" ] || [ ! -s "$SDK/build/crtprx.o" ] || [ ! -f "$SDK/include/Common.h" ]; then
  if [ ! -d "$SDK/.git" ]; then
    rm -rf "$SDK"
    git clone --depth=1 https://github.com/GoldHEN/GoldHEN_Plugins_SDK.git "$SDK"
  fi
  make -C "$SDK" PRINTF=1
fi
SDK_INC="$SDK/include"
CRT="$SDK/build/crtprx.o"
HOOKLIB="$SDK/libGoldHEN_Hook.a"
[ -f "$SDK_INC/Common.h" ] || die "Common.h missing in $SDK_INC"
[ -s "$CRT" ] || die "crtprx.o missing in $SDK/build"
[ -s "$HOOKLIB" ] || die "libGoldHEN_Hook.a missing in $SDK"
ls -lh "$CRT" "$HOOKLIB"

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
LFLAGS=()
for d in "${TC_LIBDIRS[@]}"; do LFLAGS+=("-L$d"); done
LFLAGS+=("-L$SDK")

: > link.log
try_link(){
  echo "try: $*" >> link.log
  ld.lld -m elf_x86_64 -pie --script "$TC/link.x" -e _init --eh-frame-hdr \
    "${LFLAGS[@]}" "$CRT" "build/$NAME.o" "$@" -o "bin/$NAME.elf" >> link.log 2>&1
}

LINKED=0
if try_link -lGoldHEN_Hook -lSceLibcInternal -lkernel -lSceSysmodule; then
  LINKED=1; echo "link ok: GoldHEN_Hook + SceLibcInternal + kernel + sysmodule"
elif try_link -lGoldHEN_Hook -lc -lkernel -lSceSysmodule; then
  LINKED=1; echo "link ok: GoldHEN_Hook + libc + kernel + sysmodule"
elif try_link -lGoldHEN_Hook -lSceLibcInternal -lc -lkernel -lSceSysmodule; then
  LINKED=1; echo "link ok: GoldHEN_Hook + SceLibcInternal + libc + kernel + sysmodule"
elif try_link -lGoldHEN_Hook -lc -lkernel -lSceSysmodule -lSceLibcInternal; then
  LINKED=1; echo "link ok: GoldHEN_Hook + libc + kernel + sysmodule + SceLibcInternal"
else
  ARCHIVES=()
  while IFS= read -r a; do
    if [ -n "$a" ]; then ARCHIVES+=("$a"); fi
  done < <(find "$TC" -name '*.a' | sort)
  if try_link "$HOOKLIB" --start-group "${ARCHIVES[@]}" --end-group; then
    LINKED=1; echo "link ok: brute-force all toolchain archives"
  fi
fi
if [ "$LINKED" -ne 1 ]; then
  echo "----- link.log -----"
  cat link.log
  echo "--------------------"
  die "link error (no library set matched)"
fi
ls -lh "bin/$NAME.elf"

step "[7/7] create PRX"
CFS="$(find "$TC" -type f -name 'create-fself*' | grep -m1 '/linux/' || true)"
if [ -z "$CFS" ]; then CFS="$(find "$TC" -type f -name 'create-fself*' | head -n1 || true)"; fi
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
sha256sum "bin/$NAME.prx" || shasum -a 256 "bin/$NAME.prx" || true
echo
echo "✅ DONE -> bin/$NAME.prx"
