#!/bin/bash

if [ $# -ne 1 ]; then
	echo "Usage: $0 [uclibc|glibc]"
	exit 1
fi

LIB_TYPE=$1
case $LIB_TYPE in
	uclibc)
		HOST="mips-linux-uclibc"
		CC="mips-linux-uclibc-gnu-gcc"
		PREFIX="${PWD}/sysstat-mips-uclibc"
		;;
	glibc)
		HOST="mips-linux-gnu"
		CC="mips-linux-gnu-gcc"
		PREFIX="${PWD}/sysstat-mips-glibc"
		;;
	*)
		echo "Error: Invalid libc type. Use 'uclibc' or 'glibc'."
		exit 1
		;;
esac

if [ -d "${PREFIX}" ]; then
	echo "Removing existing build directory: ${PREFIX}"
	rm -rf "${PREFIX}" || exit 1
fi


tar -xf sysstat-12.6.1.tar.gz || exit 1
cd sysstat-12.6.1 || exit 1

make distclean
# patch -p1 < ../iperf-3.1.3.patch || exit 1

./configure \
	--prefix=${PREFIX} \
	--host=${HOST} \
	CC=${CC} \
	CFLAGS="-static" \
	LDFLAGS="-static" \
	--disable-file-attr \
	--disable-sensors \

make -j16 || exit 1
make install DESTDIR=${PREFIX} PREFIX="/usr" > /dev/null || exit 1

cd ..
echo "Build completed! Output directory: ${PREFIX}"