#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
VERSION=2.1.0
ARCHIVE="$ROOT/mp4v2-2.1.0.tar.gz"
SHA256="8523d478c5c50247859de264ea6b702982cae425b5c88f5746fce9d9cc469ad8"
SRC="$ROOT/src-$VERSION"
PREFIX="${PREFIX:-$ROOT/_install}"
JOBS="${JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 1)}"
HOST="${HOST:-mips-linux-gnu}"
CONFIG_HOST="${CONFIG_HOST:-$HOST}"
case "$CONFIG_HOST" in *-uclibc-gnu) CONFIG_HOST=${CONFIG_HOST%-gnu} ;; esac
CC="${CC:-${HOST}-gcc}"
CXX="${CXX:-${HOST}-g++}"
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
make distclean >/dev/null 2>&1 || true
rm -f config.cache config.status Makefile libtool
autoreconf -fi
if ! grep -q 'min(GetSize() - ix, (uint64_t)sizeof(freebuf))' src/atom_free.cpp; then
    patch -p1 < "$ROOT/libmp4v2.patch"
fi
./configure --host="$CONFIG_HOST" --prefix="$PREFIX" --disable-shared --enable-static CC="$CC" CXX="$CXX" AR="$AR" RANLIB="$RANLIB"
make -j"$JOBS" libmp4v2.la
# Install only the static library, headers and pkg-config metadata.  Building
# the optional command-line utilities pulls in host `help2man` and is not
# needed by the SDK library package.
make install-libLTLIBRARIES install-mp4v2incHEADERS install-pkgconfigDATA
