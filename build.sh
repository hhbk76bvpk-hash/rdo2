#!/usr/bin/env bash
# rdr2menu builder v5 — يعمل حتى لو التوولتشين ما فيه libSce*.so (يولّد stubs.so تلقائياً)
set -Eeuo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"

NAME="rdr2menu"
step(){ echo; echo "==> $*"; }
die(){ echo; echo "❌ BUILD FAILED: $*"; exit 1; }
trap 'echo; echo "❌ BUILD FAILED at line $LINENO: $BASH_COMMAND"' ERR

NM=""
for c in llvm-nm nm; do
  if command -v "$c" >/dev/null 2>&1; then NM="$c"; break; fi
done

step "[1/8] tools"
for t in clang ld.lld git curl tar; do
  command -v "$t" >/dev/null 2>&1 || die "missing tool: $t"
done
[ -n "$NM" ] || die "missing llvm-nm / nm"
clang --version | head -n1

step "[2/8] source"
[ -f "source/$NAME.c" ] || die "missing source/$NAME.c"
wc -l "source/$NAME.c"

step "[3/8] toolchain tarball"
mkdir -p .tc
TARBALL=".tc/toolchain.tar.gz"
URL="https://github.com/illusionyy/OpenOrbis-PS4-Toolchain/releases/latest/download/toolchain.tar.gz"
sz=0
if [ -f "$TARBALL" ]; then sz=$(stat -c%s "$TARBALL" 2>/dev/null || echo 0); fi
if [ "$sz" -lt 50000000 ]; then
  echo "downloading: $URL"
  rm -f "$TARBALL"
  curl -L --fail --retry 3 --retry-delay 2 --connect-timeout 20 -o "$TARBALL" "$URL" || die "download failed"
fi
ls -lh "$TARBALL"

step "[4/8] extract + locate"
if [ ! -f "$ROOT/OpenOrbis/link.x" ]; then
  rm -rf .tc/x && mkdir -p .tc/x
  tar -xzf "$TARBALL" -C .tc/x
  LINKX="$(find .tc/x -type f -name link.x | awk '{print length"\t"$0}' | sort -n | head -n1 | cut -f2-)"
  [ -n "$LINKX" ] || die "link.x not found in toolchain"
  echo "link.x -> $LINKX"
  rm -rf "$ROOT/OpenOrbis"
  mv "$(dirname "$LINKX")" "$ROOT/OpenOrbis"
  rm -rf .tc/x
fi
TC="$ROOT/OpenOrbis"
export OO_PS4_TOOLCHAIN="$TC"

LK="$(find "$TC" -path '*/orbis/libkernel.h' -print -quit 2>/dev/null || true)"
[ -n "$LK" ] || die "orbis/libkernel.h not found in toolchain"
TC_INC="$(dirname "$(dirname "$LK")")"

STUB="$(find "$TC" \( -name 'libSceLibcInternal.so' -o -name 'libSceLibcInternal.a' \) -print -quit 2>/dev/null || true)"
TC_LIB=""
if [ -n "$STUB" ]; then
  TC_LIB="$(dirname "$STUB")"
else
  TC_LIB="$(find "$TC" -maxdepth 3 -type d -name lib -print -quit 2>/dev/null || true)"
fi
echo "TC=$TC"
echo "TC_INC=$TC_INC"
echo "TC_LIB=${TC_LIB:-none}"
if [ -n "$TC_LIB" ]; then
  echo "--- stubs in TC_LIB ---"
  ls "$TC_LIB" | grep -Ei 'SceLibcInternal|libkernel|SceSysmodule|ScePad' | head -n 15 || true
fi
echo "--- libs sample ---"
find "$TC" \( -name '*.a' -o -name '*.so' \) 2>/dev/null | head -n 20 || true

step "[5/8] GoldHEN Plugin SDK"
SDK="$ROOT/SDK"
if [ ! -f "$SDK/include/Common.h" ] || [ ! -f "$SDK/crt/crtprx.c" ] || [ ! -f "$SDK/source/Detour.c" ]; then
  rm -rf "$SDK"
  git clone --depth=1 https://github.com/GoldHEN/GoldHEN_Plugins_SDK.git "$SDK" || die "SDK clone failed"
fi
rm -rf "$SDK/build" && mkdir -p "$SDK/build"

clang -target x86_64-pc-linux-gnu -ffreestanding -nostdlib -fno-builtin -fPIC \
  -isysroot "$TC" -isystem "$TC_INC" -c "$SDK/crt/crtprx.c" -o "$SDK/build/crtprx.o" \
  || die "crtprx compile failed"

SDK_OBJS=()
for f in "$SDK"/source/*.c; do
  o="$SDK/build/$(basename "${f%.c}").o"
  echo "  SDK CC $(basename "$f")"
  clang --target=x86_64-pc-freebsd12-elf -fPIC -O2 -funwind-tables -c \
    -DDEBUG=0 -D__USE_PRINTF__ -isysroot "$TC" -isystem "$TC_INC" -I"$SDK/include" -w \
    "$f" -o "$o" || die "SDK compile failed: $f"
  SDK_OBJS+=("$o")
done
ls -l "$SDK/build"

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
clang "${CFLAGS[@]}" -o "build/$NAME.o" "source/$NAME.c" > compile.log 2>&1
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
: > link.log
LINK_FLAGS=(-m elf_x86_64 -pie --script "$TC/link.x" -e _init --eh-frame-hdr)
if [ -n "$TC_LIB" ]; then LINK_L=("-L$TC_LIB"); else LINK_L=("-L$TC"); fi
ALL_OBJS=("$SDK/build/crtprx.o" "build/$NAME.o" "${SDK_OBJS[@]}")

try(){
  echo "try: $*" >> link.log
  if ld.lld "${LINK_FLAGS[@]}" "${LINK_L[@]}" -L"$SDK" "${ALL_OBJS[@]}" "$@" -o "bin/$NAME.elf" >> link.log 2>&1; then
    return 0
  else
    return 1
  fi
}

linked=0
if [ -n "$STUB" ]; then
  if try -lSceLibcInternal -lkernel -lSceSysmodule; then linked=1; echo "link OK: toolchain stubs"; fi
  if [ "$linked" -eq 0 ] && try -lGoldHEN_Hook -lSceLibcInternal -lkernel -lSceSysmodule; then linked=1; echo "link OK: toolchain stubs + hook lib"; fi
fi

if [ "$linked" -eq 0 ]; then
  echo "toolchain stubs غير متوفرة → توليد stubs.so تلقائياً من الرموز الناقصة"
  "$NM" -u "${ALL_OBJS[@]}" 2>/dev/null | awk '{print $NF}' | grep -E '^[A-Za-z_][A-Za-z0-9_]*$' | sort -u > build/undef.txt || true
  "$NM" --defined-only --extern-only "${ALL_OBJS[@]}" 2>/dev/null | awk '{print $NF}' | grep -E '^[A-Za-z_][A-Za-z0-9_]*$' | sort -u > build/def.txt || true
  comm -23 build/undef.txt build/def.txt \
    | grep -Ev '^(_GLOBAL_OFFSET_TABLE_|__bss_start|_edata|_end|_DYNAMIC|_init|_fini)$' \
    > build/stub_syms.txt || true
  echo "undefined symbols to stub: $(wc -l < build/stub_syms.txt)"
  head -n 40 build/stub_syms.txt

  {
    echo ".text"
    while IFS= read -r s; do
      [ -n "$s" ] || continue
      echo ".globl $s"
      echo ".type $s,@function"
      echo "$s:"
      echo "  xor %eax, %eax"
      echo "  ret"
    done < build/stub_syms.txt
  } > build/stubs.S

  clang -target x86_64-pc-linux-gnu -c build/stubs.S -o build/stubs.o || die "stubs.S compile failed"
  ld.lld -shared build/stubs.o -o build/stubs.so || die "stubs.so link failed"
  if try build/stubs.so; then linked=1; echo "link OK: auto stubs ($(wc -l < build/stub_syms.txt) symbols)"; fi
fi

if [ "$linked" -eq 0 ]; then
  echo "----- link.log (tail) -----"
  tail -n 60 link.log
  echo "---------------------------"
  die "link error"
fi
ls -lh "bin/$NAME.elf"

step "[8/8] create PRX"
CFS="$(find "$TC" -type f -name 'create-fself*' | grep -m1 '/linux/' || true)"
if [ -z "$CFS" ]; then CFS="$(find "$TC" -type f -name 'create-fself*' | head -n1 || true)"; fi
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
