#!/bin/sh
# Builds the SDL2 that our downloads have inside, as a static library in .build/sdl2, or in the folder that is given. Beyond ships the same one.
# What MSYS2 calls SDL2 is another library, which imitates it on top of SDL3 and has other ideas about controllers.
# https://github.com/libsdl-org/SDL, zlib licence.
set -e
VERSION=2.32.10
SHA256=5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165
cd "$(dirname "$0")/.."
PREFIX=${1:-$PWD/.build/sdl2}
[ $# -eq 0 ] || shift
mkdir -p .build/sdl2-made && cd .build/sdl2-made
[ -f sdl2.tar.gz ] || curl -fsSL -o sdl2.tar.gz "https://github.com/libsdl-org/SDL/releases/download/release-$VERSION/SDL2-$VERSION.tar.gz"
echo "$SHA256  sdl2.tar.gz" | sha256sum -c -
tar xzf sdl2.tar.gz
shared=OFF
if [ "$(uname -s)" = Linux ]; then shared=ON; fi  # the sound test needs both its own function and SDL's
cmake -S SDL2-$VERSION -B built -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PREFIX" -DSDL_SHARED="$shared" -DSDL_STATIC=ON -DSDL_TEST=OFF "$@"
cmake --build built
cmake --install built
cd ../.. && rm -rf .build/sdl2-made
