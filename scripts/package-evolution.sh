#!/bin/bash
# Builds the OPL Evolution test package in dist-out/.
# Run after:  make clean && make evolution && make -C boot
set -euo pipefail
cd "$(dirname "$0")/.."

version=$(sed -n 's/^#define OPL_EVO_VERSION  *"\(.*\)"/\1/p' include/evo_ui.h)
name="OPL-EVOLUTION-$version"
out="dist-out/$name"

make -C boot test TEST_ELFS="$PWD/OPL-EVOLUTION.ELF $PWD/boot/OPL-EVO-BOOT.ELF"

rm -rf "$out" "$out.zip"
mkdir -p "$out/USB" "$out/MEMORY-CARD/OPL-EVO"
cp OPL-EVOLUTION.ELF "$out/USB/"
cp boot/OPL-EVO-BOOT.ELF boot/OPL-EVO-BOOT.CFG "$out/MEMORY-CARD/OPL-EVO/"
cp docs/EXTERNAL_STORAGE_BOOT.md "$out/INSTALL.txt"
cp docs/EVOLUTION_CHANGELOG.md "$out/CHANGELOG.txt"
cp LICENSE CREDITS "$out/"
(cd "$out" && sha256sum USB/* MEMORY-CARD/OPL-EVO/* > SHA256SUMS.txt)
(cd dist-out && zip -qr "$name.zip" "$name")

echo "Sizes in bytes:"
stat -c '%s  %n' "$out"/USB/* "$out"/MEMORY-CARD/OPL-EVO/*
[ ! -f opl.elf ] || "${EE_TOOL_PREFIX:-mips64r5900el-ps2-elf-}size" opl.elf
echo "Package: $out.zip"
