#########################################################################
# File Name: compiler-uclibc.sh
# Author: Damon
# mail: damon.jszhang@ingenic.com
# Created Time: Sat 10 May 2025 11:09:34 AM CST
#########################################################################
#!/bin/bash

rm -rf ncurses-6.1 _out*
tar -zxvf ncurses-6.1.tar.gz
mkdir _out-ncurses-uclibc

cd ncurses-6.1

CFLAGS="-O2 -muclibc" CPPFLAGS="-O2 -muclibc" LDFLAGS=-muclibc ./configure --host=mips-linux-gnu --without-ada --enable-static --prefix=${PWD}/../_out-ncurses-uclibc --disable-stripping

#./configure --with-shared --without-normal --without-debug --host=mips-linux-gnu --without-ada --enable-static --prefix=${PWD}/_install
#./configure --host=mips-linux-gnu --prefix=${PWD}/out-ncurses-6.2/  --with-shared --without-normal --without-debug --without-cxx-binding

echo ${PWD}
make -j32
make install
