#!/bin/sh
# Builds ISCO for Teensy 3.2. Needs git and PlatformIO (https://platformio.org).
# Usage: ./build.sh          the seven apps, with Hemisphere
#        ./build.sh senza    without Hemisphere, with much more free space
set -e
cd "$(dirname "$0")"
here=$(pwd)
commit=a97ec60de844392abfae73f6bb37ee5ec4bca921
target=isco
[ "$1" = senza ] && target=isco_senza
if [ ! -d build ]; then
  git init -q build
  git -C build remote add origin https://github.com/djphazer/O_C-Phazerville.git
  git -C build fetch -q --depth 1 origin "$commit"
  git -C build checkout -q FETCH_HEAD
  git -C build apply "$here/isco.patch"
fi
cp */APP_*.h build/software/src/
cd build/software
pio run -e "$target"
echo "Done: $(find "$here/build/software/.pio/build/$target" -name '*.hex')"
