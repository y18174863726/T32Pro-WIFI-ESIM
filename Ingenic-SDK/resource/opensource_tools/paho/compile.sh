#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
VERSION=1.3.13
ARCHIVE="$ROOT/paho.mqtt.c-1.3.13.tar.gz"
SHA256="dbf9909329c2374fd0f45a0ffc1566cd5efb16e37dd9854da607667d051353ce"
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
rm -rf build
mkdir build
cd build
cmake "$SRC" -DCMAKE_TOOLCHAIN_FILE="${TOOLCHAIN_FILE:?set TOOLCHAIN_FILE}" -DCMAKE_INSTALL_PREFIX="$PREFIX" -DPAHO_BUILD_SHARED=OFF -DPAHO_BUILD_STATIC=ON -DPAHO_BUILD_SAMPLES=OFF -DPAHO_ENABLE_TESTING=OFF
cmake --build . -- -j"$JOBS"
cmake --build . --target install -- -j"$JOBS"
