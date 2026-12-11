#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
VERSION=4.4.5
ARCHIVE="$ROOT/ffmpeg-4.4.5.tar.gz"
SHA256="ac372a9ae5f5c81e5dd47e5f6f5cc21fc94d6af7ac4297d4e78dbd6406bc62a9"
SRC="$ROOT/src-$VERSION"
PREFIX="${PREFIX:-$ROOT/_install}"
JOBS="${JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 1)}"
HOST="${HOST:-mips-linux-gnu}"
CC="${CC:-${HOST}-gcc}"
AR="${AR:-${HOST}-ar}"
RANLIB="${RANLIB:-${HOST}-ranlib}"
mkdir -p "$ROOT/tests" "$PREFIX"
if [ ! -f "$ARCHIVE" ]; then
  echo "缺少源码包：$ARCHIVE" >&2
  exit 1
fi
echo "$SHA256  $ARCHIVE" | sha256sum -c - >/dev/null
if [ ! -d "$SRC" ]; then
  mkdir -p "$SRC"
  tar -xf "$ARCHIVE" -C "$SRC" --strip-components=1
fi
cd "$SRC"
if ! grep -q 'HAVE_GETAUXVAL' libavutil/mips/cpu.c; then
    patch -p1 < "$ROOT/ffmpeg-4.4.5.patch"
fi
./configure --prefix="$PREFIX" --target-os=linux --arch=mips --cross-prefix="${HOST}-" --cc="$CC" --ar="$AR" --ranlib="$RANLIB" --disable-programs --disable-doc --disable-network --disable-everything --enable-avcodec --enable-avformat --enable-avutil --enable-swresample --enable-protocol=file --enable-demuxer=mov --enable-muxer=mp4 --enable-parser=h264 --enable-decoder=h264 --enable-encoder=mpeg4 --enable-static --disable-shared
make -j"$JOBS"
make install
