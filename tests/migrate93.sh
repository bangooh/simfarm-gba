#!/bin/sh
set -eu
: "${MGBA_INCLUDE:=/tmp/mgba25}" "${MGBA_LIB:=/tmp/mgba-build}"
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
"${NM:-nm}" test.elf | awk '$2=="b"&&$3~/^[a-zA-Z][a-zA-Z0-9_]*$/{print "#define LOC_"$3" 0x"$1}' >"$d/sym93.h"
clang -I"$d" -I"$MGBA_INCLUDE" migrate93.c -L"$MGBA_LIB" -lmgba -Wl,-rpath,"$MGBA_LIB" -o "$d/test"
cp field.gba "$d/check.gba"
python3 -c 'import sys,pathlib;pathlib.Path(sys.argv[1]).write_bytes(bytes([255])*131072)' "$d/check.sav"
(cd "$d"; ./test > /dev/null)
