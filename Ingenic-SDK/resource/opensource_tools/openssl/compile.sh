#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
VERSION=1.1.1w
ARCHIVE="$ROOT/openssl-1.1.1w.tar.gz"
SHA256="2130e8c2fb3b79d1086186f78e59e8bc8d1a6aedf17ab3907f4cb9ae20918c41"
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
# OpenSSL appends the cross prefix internally; normalize callers that already
# supplied a trailing dash and disable async APIs unavailable in SDK uClibc.
HOST_PREFIX=${HOST%-}
CROSS_PREFIX="${CROSS_COMPILE:-${HOST_PREFIX}-}"
CC="$CC" AR="$AR" RANLIB="$RANLIB" ./Configure linux-mips32 --cross-compile-prefix="" --prefix="$PREFIX" no-shared no-tests no-async -fPIC
make -j"$JOBS" build_libs
make install_sw
