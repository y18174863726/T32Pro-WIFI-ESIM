#!/bin/sh

if [ $# -ne 1 ]; then
    echo "Usage: $0 {uclibc|glibc}"
    exit 1
fi

libc=$1

if [ "$libc" = "uclibc" ]; then
    echo "You chose uClibc."
elif [ "$libc" = "glibc" ]; then
    echo "You chose glibc."
else
    echo "Invalid parameter. Please choose either 'uclibc' or 'glibc'."
    exit 1
fi

tar -xvf mtd_utils.tar.bz2
cd mtd_utils

tar -xvf zlib-1.2.11.tar.gz
cd zlib-1.2.11/
./configure --prefix=`pwd`/../__install/
if [ "$libc" = "uclibc" ]; then
	patch -p1 < ../zlib-1.2.11-uclibc.patch
else
	patch -p1 < ../zlib-1.2.11-glibc.patch
fi
make -j4
make install
cd ..

tar -xvf lzo-2.10.tar.gz
cd lzo-2.10/
./configure --host=mips-linux-gnu --prefix=`pwd`/../__install/
patch -p1 < ../lzo-2.10-uclibc.patch
make -j4
make install
cd ../


tar -xvf e2fsprogs-1.45.2.tar.gz
cd e2fsprogs-1.45.2/
./configure --host=mips-linux-gnu --prefix=`pwd`/../__install
if [ "$libc" = "uclibc" ]; then
	patch -p1 < ../e2fsprogs-1.45.2-uclibc.patch
else
	patch -p1 < ../e2fsprogs-1.45.2-glibc.patch
fi
make -j4
make install-libs
cd ../

tar -xvf mtd-utils-2.1.0.tar.bz2
cd mtd-utils-2.1.0
export PKG_CONFIG_PATH=`pwd`/../__install/lib/pkgconfig/;
export PREFIX=`pwd`/../__install/;
patch -p1 < ../mtd-utils-2.1.0.patch
if [ "$libc" = "uclibc" ]; then
	./configure --host=mips-linux-uclibc-gnu CC=mips-linux-uclibc-gnu-gcc --prefix=${PREFIX} WITHOUT_XATTR=1 LDFLAGS=-L${PREFIX}/lib CFLAGS='-I${PREFIX}/include -I${PREFIX}/include/lzo -I${PREFIX}/include/uuid/ -g -O2' UUID_CFLAGS='-I${PREFIX}/include/uuid/' LZO_CFLAGS='-I${PREFIX}/include/' ZLIB_CFLAGS='-I${PREFIX}/include' --without-crypto
else
	./configure --host=mips-linux-gnu CC=mips-linux-gnu-gcc --prefix=${PREFIX} WITHOUT_XATTR=1 LDFLAGS=-L${PREFIX}/lib CFLAGS='-I${PREFIX}/include -I${PREFIX}/include/lzo -I${PREFIX}/include/uuid/ -g -O2' UUID_CFLAGS='-I${PREFIX}/include/uuid/' LZO_CFLAGS='-I${PREFIX}/include/' ZLIB_CFLAGS='-I${PREFIX}/include' --without-crypto
fi
make -j4
make install
cd ../

ls __install/sbin/
