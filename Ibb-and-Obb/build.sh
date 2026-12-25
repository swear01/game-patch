#!/bin/bash
# Usage: build.sh GAME_DIR   Builds build/opengl32.dll from this source and the game's own fmodex.dll.
set -euo pipefail
game=$(cd "${1:?usage: build.sh GAME_DIR}" && pwd)
cd "$(dirname "$0")"
fmod="$game/fmodex.dll"
want=ecc66670c7e6798c0dd34909e3911fe29f897d56ac7f2ff48473792abd6061cf
have=$(shasum -a 256 "$fmod" | cut -d' ' -f1)
[ "$have" = "$want" ] || { echo "Unsupported fmodex.dll: $have" >&2; exit 1; }
cc=i686-w64-mingw32-gcc
objdump=i686-w64-mingw32-objdump
# Reverb (6a440, 69900) and MPEG audio decoding (1d950, 1e320, 22a50).
functions=(1006a440 1001d950 10022a50 1001e320 10069900)
mkdir -p build
rm -f build/opengl32.dll
"$objdump" -d -M intel -w "$fmod" > build/fmodex.s
FMOD_DISASM=build/fmodex.s python3 x87_to_sse2.py build/sse.S "${functions[@]}"
python3 gen_exports.py build
"$cc" -c -o build/sse.o build/sse.S
{
  echo 'const unsigned sitefix[]={'
  "$objdump" -r -j .sse build/sse.o | awk '/dir32/ && /_fmimg/ {print "0x" $1 ","}'
  echo '0xffffffffu};'
} > build/sites.c
"$cc" -O2 -Wall -Wno-misleading-indentation -msse2 -mfpmath=sse -mincoming-stack-boundary=2 -c -o build/math.o math.c
"$cc" -O2 -Wall -Wno-misleading-indentation -shared -static-libgcc -Ibuild -o build/opengl32.dll \
  proxy.c patch.c shader.c build/math.o build/sse.o build/tbl.c build/stubs.S build/proxy.def
shasum -a 256 build/opengl32.dll
