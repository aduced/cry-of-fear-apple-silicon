#!/bin/sh
set -eu
export PATH=/usr/bin:/bin:/usr/sbin:/sbin
[ "$(uname -m)" = arm64 ] || { echo "Use the native arm64 shell." >&2; exit 1; }
archive=ffmpeg-9.1.tar.xz
digest=1a4d394ae63d190a526cd052eb4415c156b5c5e2df37efab41a7de0b8fde2433
if [ ! -e "$archive" ]; then
    curl -fsSL --proto '=https' --proto-redir '=https' "https://ffmpeg.org/releases/$archive" -o "$archive"
fi
printf '%s  %s\n' "$digest" "$archive" | shasum -a 256 -c -
if [ ! -e ffmpeg-src ]; then
    mkdir ffmpeg-src
    tar -xf "$archive" -C ffmpeg-src --strip-components 1
fi
mkdir -p ffmpeg-install
cd ffmpeg-src
./configure --prefix=../ffmpeg-install --cc=clang --arch=aarch64 --target-os=darwin \
  --disable-autodetect --disable-network --disable-programs --disable-debug --disable-doc \
  --disable-shared --enable-static --enable-pic --disable-everything \
  --disable-avdevice --disable-avfilter --enable-avcodec --enable-avformat \
  --enable-swscale --enable-swresample --enable-protocol=file --enable-demuxer=avi \
  --enable-decoder=msvideo1,pcm_s16le
make -j6
make install-libs install-headers
