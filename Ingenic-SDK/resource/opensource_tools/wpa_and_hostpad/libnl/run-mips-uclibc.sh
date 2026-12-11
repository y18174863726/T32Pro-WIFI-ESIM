#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
VERSION=3.2.25
SRC="$ROOT/libnl-$VERSION"
PREFIX="${PREFIX:-$ROOT/libnl-mips-uclibc}"
JOBS="${JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 1)}"
rm -rf "$SRC"
tar -xf "$ROOT/libnl-$VERSION.tar.gz" -C "$ROOT"
cd "$SRC"
./configure --prefix="$PREFIX" --host="${HOST:-mips-linux-uclibc}" CC="${CC:-mips-linux-uclibc-gnu-gcc}" --disable-shared --enable-static
make -j"$JOBS"
make install
