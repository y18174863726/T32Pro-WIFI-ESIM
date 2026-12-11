#!/bin/sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
# The board validation uses the uClibc MIPS toolchain. Keep Makefile options
# overridable for a glibc build or another SDK toolchain.
: "${OSDRV_CROSS:=mips-linux-uclibc-gnu}"
: "${OSDRV_CROSS_CFLAGS:=-march=mips32 -Wno-array-bounds -muclibc -std=gnu89}"
export OSDRV_CROSS OSDRV_CROSS_CFLAGS
exec make -C "$ROOT" "$@"
