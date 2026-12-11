#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
SRC="$ROOT/openssl-3.0.12"
PREFIX="${PREFIX:-$ROOT/openssl-mips-glibc}"
JOBS="${JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 1)}"
rm -rf "$SRC"
tar -xf "$ROOT/openssl-3.0.12-ingenic.tar.gz" -C "$ROOT"
cd "$SRC"
make distclean >/dev/null 2>&1 || true
./config shared no-asm --prefix="$PREFIX" CROSS_COMPILE="${CROSS_COMPILE:-mips-linux-gnu-}" CFLAGS="${CFLAGS:--latomic}"
sed -i 's/-m64//g; s/-m32//g' Makefile
make -j"$JOBS"
make install
