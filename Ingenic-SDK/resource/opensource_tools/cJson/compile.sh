#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
VERSION=1.7.18
ARCHIVE="$ROOT/cJSON-1.7.18.tar.gz"
SHA256="5af802bb697d42d8a383241c2000a74bc358562212595b53a3189b629bf77a9a"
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
# CMake 3.8 has no reliable -S/-B handling; configure from a separate build dir.
rm -rf build
mkdir build
cd build
cmake "$SRC" -DCMAKE_TOOLCHAIN_FILE="${TOOLCHAIN_FILE:?set TOOLCHAIN_FILE}" -DCMAKE_INSTALL_PREFIX="$PREFIX" -DENABLE_CJSON_UTILS=Off -DBUILD_SHARED_LIBS=OFF
cmake --build . -- -j"$JOBS"
cmake --build . --target install -- -j"$JOBS"
