#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
(cd engine && python3 waf configure --64bits --sdl2="$PWD/../SDL2.framework" --enable-stbtt --disable-menu-changegame --disable-werror --enable-ffmpeg --ffmpeg-dir="$PWD/../ffmpeg-install" > ../engine-config.log 2>&1 && python3 waf build -j8 > ../engine-link.log 2>&1)
(cd client && python3 waf configure --disable-werror --64bits > ../client-config.log 2>&1 && python3 waf build -j8 > ../client-link.log 2>&1)
bash native/package.sh > pack.log 2>&1
