#!/bin/sh
set -eu

rm -rf mbedtls-2.25.0
tar -xf mbedtls-2.25.0.tar.gz
cd mbedtls-2.25.0/
patch -p1 < ../mbedtls_hw.patch

SELF_TEST_CFLAGS=""
if [ "${MBEDTLS_SELF_TEST:-0}" = "1" ]; then
    SELF_TEST_CFLAGS=" -DMBEDTLS_SELF_TEST"
fi
make clean
make --trace CC="${CC:-mips-linux-uclibc-gnu-gcc}" CFLAGS="${CFLAGS:--O2 -mmxu2}${SELF_TEST_CFLAGS} -I$PWD/configs -DMBEDTLS_CONFIG_FILE='<config_2.25.h>'" -j"${JOBS:-32}"

make install DESTDIR=${PWD}/../install
cd ..
