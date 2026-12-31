#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
name=ffmpeg-9.0.3
sum=ca9648b3add91f598ae8fecdddc18d8e58adc210efff22fd14a3ed39664aa7da
out=$PWD/build/ffmpeg
case "${1:-$(uname -s)}" in
    windows) system="--target-os=mingw32 --arch=x86_64 --cross-prefix=x86_64-w64-mingw32- --enable-shared --disable-static --disable-pthreads --enable-w32threads --extra-ldflags=-static" ;;
    Darwin) system="--extra-cflags=-mmacosx-version-min=15.0" ;;
    *) system="--cc=clang --enable-pic" ;;
esac
mkdir -p build
cd build
[ -f $name.tar.xz ] || curl -fsSL -O https://ffmpeg.org/releases/$name.tar.xz
echo "$sum  $name.tar.xz" | shasum -a 256 -c
rm -rf $name "$out"
tar xf $name.tar.xz
cd $name
./configure --prefix="$out" $system --disable-everything --disable-autodetect --disable-programs --disable-doc --disable-debug --disable-network \
    --disable-avdevice --disable-avfilter --disable-swresample --enable-protocol=file \
    --enable-demuxer=mov,avi,flv,matroska,asf,mpegps,mpegvideo \
    --enable-parser=h264,mpeg4video,mpegvideo,vc1,vp8,vp9 \
    --enable-decoder=h264,mpeg4,msmpeg4v1,msmpeg4v2,msmpeg4v3,flv,vp6,vp6f,vp8,vp9,wmv1,wmv2,wmv3,vc1,mpeg1video,mpeg2video
make -j"$(getconf _NPROCESSORS_ONLN)" > /dev/null
make install > /dev/null
du -sh "$out"
