\#!/usr/bin/env bash
# rdr2menu builder v6 — نفس وصفة cowboy-menu: مكتبات PS4 الحقيقية + libGoldHEN_Hook
set -Eeuo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"

TC="${OO_PS4_TOOLCHAIN:-$HOME/OpenOrbis/PS4Toolchain}"
SDK="${GOLDHEN_SDK:-$ROOT/GoldHEN_Plugins_SDK}"
step(){ echo; echo "==> $*"; }
die(){ echo; echo "❌ BUILD FAILED: $*"; exit 1; }

step "[1/6] tools"
for t in clang ld.lld make git curl tar; do
  command -v "$t" >/dev/null 2>&1 || die "missing tool: $t"
done
clang --version | head -n1

step "[2/6] OpenOrbis toolchain (illusion0001)"
if [ ! -f "$TC/link.x" ]; then
  echo "extracting toolchain -> $TC"
  curl -sL https://github.com/illusion0001/OpenOrbis-PS4-Toolchain/releases/latest/download/toolchain.tar.gz \
    | tar xz -C "$HOME"
fi
export OO_PS4_TOOLCHAIN="$TC"
[ -f "$TC/link.x" ] || die "link.x missing in $TC"

ls "$TC/lib" > "$ROOT/tc_lib.txt" 2>/dev/null || die "no lib dir in $TC"
echo "--- PS4 stub libs found ---"
grep -Ei 'SceLibcInternal|libkernel|SceSysmodule' "$ROOT/tc_lib.txt" | head -n 12 || true
grep -q 'libSceLibcInternal' "$ROOT/tc_lib.txt" || { head -n 40 "$ROOT/tc_lib.txt"; die "libSceLibcInternal missing in $TC/lib"; }

step "[3/6] GoldHEN Plugins SDK"
if [ ! -f "$SDK/Makefile" ]; then
  git clone --depth 1 https://github.com/GoldHEN/GoldHEN_Plugins_SDK.git "$SDK"
fi
make -C "$SDK" > "$ROOT/sdk.log" 2>&1 || { tail -n 30 "$ROOT/sdk.log"; die "SDK build failed"; }
make -C "$SDK" install > "$ROOT/sdk_install.log" 2>&1 || { tail -n 30 "$ROOT/sdk_install.log"; die "SDK install failed"; }
cp -f "$SDK/build/crtprx.o" "$TC/lib/crtprx.o"
[ -f "$TC/include/GoldHEN/Common.h" ] || die "GoldHEN headers missing in $TC/include/GoldHEN"
[ -f "$TC/lib/libGoldHEN_Hook.a" ] || die "libGoldHEN_Hook.a missing in $TC/lib"
[ -f "$TC/lib/crtprx.o" ] || die "crtprx.o missing"

step "[4/6] compile source/rdr2menu.c"
rm -rf build && mkdir -p build bin
clang --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -mstackrealign -fno-strict-aliasing -c -O2 \
  -isysroot "$TC" -isystem "$TC/include" -isystem "$TC/include/GoldHEN" \
  -Isource -o build/rdr2menu.o source/rdr2menu.c > compile.log 2>&1 \
  || { cat compile.log; die "compile error"; }
grep -m 5 -E 'warning:|error:' compile.log || true
ls -l build/rdr2menu.o

step "[5/6] link (real libs — ممنوع stubs)"
ld.lld build/rdr2menu.o "$TC/lib/crtprx.o" -o build/rdr2menu.elf \
  -m elf_x86_64 -pie --script "$TC/link.x" -e _init --eh-frame-hdr \
  -L"$TC/lib" -lSceLibcInternal -lkernel -lSceSysmodule -lGoldHEN_Hook \
  > link.log 2>&1 || { cat link.log; die "link error"; }
ls -lh build/rdr2menu.elf
if command -v readelf >/dev/null 2>&1; then
  echo "--- NEEDED ---"
  readelf -d build/rdr2menu.elf | grep -i needed || true
fi

step "[6/6] create PRX"
CFS="$TC/bin/linux/create-fself"
if [ ! -x "$CFS" ]; then
  CFS="$(find "$TC" -type f -name create-fself | head -n 1)"
  chmod +x "$CFS" 2>/dev/null || true
fi
[ -n "$CFS" ] || die "create-fself not found"
rm -f bin/rdr2menu.prx
"$CFS" -in=build/rdr2menu.elf -out=build/rdr2menu.oelf \
  --lib=bin/rdr2menu.prx --paid 0x3800000000000011 > prx.log 2>&1 \
  || { cat prx.log; die "create-fself error"; }
[ -s bin/rdr2menu.prx ] || { cat prx.log; die "prx not created"; }

ls -lh bin/rdr2menu.prx
sha256sum bin/rdr2menu.prx || true
echo
echo "✅ DONE -> bin/rdr2menu.prx"
