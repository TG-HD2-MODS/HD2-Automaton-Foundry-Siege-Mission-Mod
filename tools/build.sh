#!/bin/sh
# Compiles the mod with HellForge's flags (ModKit.Flags in the HellForge source). Usage: tools/build.sh <HellForge source> [output.dll]
set -eu
hellforge=$1
root=$(cd "$(dirname "$0")/.." && pwd)
out=${2:-$root/planetary_siege.dll}
"${ZIG:-zig}" cc -std=c11 -target x86_64-windows-gnu -shared -O2 -Wall -Werror -Wno-unused-parameter -s \
    -I "$hellforge/native/mod-sdk" "$root"/src/*.c -o "$out"
echo "Built $out"
