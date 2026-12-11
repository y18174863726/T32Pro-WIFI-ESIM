#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
SRC="$ROOT/wpa_supplicant-2.9"
JOBS="${JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 1)}"
rm -rf "$SRC"
tar -xf "$ROOT/wpa_supplicant-2.9-ingenic.tar.gz" -C "$ROOT"
cd "$SRC/wpa_supplicant"
make clean >/dev/null 2>&1 || true
cp mips-uclibc-defconfig .config
export PKG_CONFIG_PATH="$ROOT/../libnl/libnl-mips-uclibc/lib/pkgconfig"
make CC="${CC:-mips-linux-uclibc-gnu-gcc}" -j"$JOBS"
make install DESTDIR="$ROOT/wpa_supplicant-mips-uclibc/bin"
