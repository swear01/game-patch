#!/bin/bash
# Usage: test/run.sh GAME_DIR [BOTTLE]   Run build.sh first. Compares the original and patched math and audio.
set -euo pipefail
game=$(cd "${1:?usage: test/run.sh GAME_DIR [BOTTLE]}" && pwd)
cd "$(dirname "$0")/../build"
bottle="${2:-Steam}"
wine=/Applications/CrossOver.app/Contents/SharedSupport/CrossOver/bin/wine
cp "$game/fmodex.dll" "$game/ibbobb.exe" .
i686-w64-mingw32-gcc -O2 -w -msse2 -mfpmath=sse -static-libgcc -o math_test.exe ../test/math_test.c math.o
"$wine" --bottle "$bottle" --workdir "$PWD" "$PWD/math_test.exe" ibbobb.exe
ffmpeg -v error -y -f lavfi -i "aevalsrc=0.25*sin(2*PI*220*t)+0.1*(random(0)-0.5)|0.3*sin(2*PI*331*t)+0.1*(random(1)-0.5):s=44100:d=20" \
  -c:a libmp3lame -b:a 160k stereo.mp3
ffmpeg -v error -y -i stereo.mp3 -ac 1 -c:a libmp3lame -b:a 96k mono.mp3
i686-w64-mingw32-gcc -O2 -w -std=gnu99 -static-libgcc -I. -o audio_test.exe ../test/audio_test.c ../patch.c sse.o
for file in stereo.mp3 mono.mp3; do
  for speakers in 2 3 6; do
    for patched in 0 1; do
      "$wine" --bottle "$bottle" --workdir "$PWD" "$PWD/audio_test.exe" "$patched" "o$patched.wav" 300 "$file" "$speakers" >/dev/null
    done
    echo "$file, speaker mode $speakers"
    python3 ../test/compare_wav.py o0.wav o1.wav
  done
done
