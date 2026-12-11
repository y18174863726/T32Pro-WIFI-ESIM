#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
SRC="$ROOT/hostapd-2.11"
JOBS="${JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 1)}"
[ -d "$SRC" ] || tar -xf "$ROOT/hostapd-2.11-ingenic.tar.gz" -C "$ROOT"
cd "$SRC/hostapd"
make clean >/dev/null 2>&1 || true
cp mips-uclibc-defconfig .config
export PKG_CONFIG_PATH="$ROOT/../libnl/libnl-mips-uclibc/lib/pkgconfig"
make CC="${CC:-mips-linux-uclibc-gnu-gcc}" -j"$JOBS"
make install DESTDIR="$ROOT/hostapd-mips-uclibc/bin"
