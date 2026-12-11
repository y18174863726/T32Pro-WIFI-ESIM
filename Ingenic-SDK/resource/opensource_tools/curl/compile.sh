#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
VERSION=8.10.1
ARCHIVE="$ROOT/curl-8.10.1.tar.gz"
SHA256="5aaf131294f734756325dd99d849518c9a5060fc702517ab3064c76257dc700c"
SRC="$ROOT/src-$VERSION"
PREFIX="${PREFIX:-$ROOT/_install}"
JOBS="${JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 1)}"
HOST="${HOST:-mips-linux-gnu}"
CONFIG_HOST="${CONFIG_HOST:-$HOST}"
case "$CONFIG_HOST" in *-uclibc-gnu) CONFIG_HOST=${CONFIG_HOST%-gnu} ;; esac
CC="${CC:-${HOST}-gcc}"
AR="${AR:-${HOST}-ar}"
RANLIB="${RANLIB:-${HOST}-ranlib}"
OPENSSL_PREFIX="${OPENSSL_PREFIX:-$ROOT/../openssl/_install}"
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
./buildconf 2>/dev/null || true
./configure --host="$CONFIG_HOST" --prefix="$PREFIX" --with-ssl="$OPENSSL_PREFIX" --without-libpsl --without-brotli --without-zstd --without-libssh2 --disable-shared --enable-static --disable-ldap --disable-rtsp --disable-dict --disable-telnet --disable-tftp --disable-pop3 --disable-imap --disable-smb --disable-gopher --disable-manual CC="$CC" AR="$AR" RANLIB="$RANLIB"
make -j"$JOBS"
make install
