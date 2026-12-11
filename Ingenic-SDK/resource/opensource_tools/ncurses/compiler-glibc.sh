#########################################################################
# File Name: compiler-uclibc.sh
# Author: Damon
# mail: damon.jszhang@ingenic.com
# Created Time: Sat 10 May 2025 11:09:34 AM CST
#########################################################################
#!/bin/bash

rm -rf ncurses-6.1 _out*
tar -zxvf ncurses-6.1.tar.gz
mkdir _out-ncurses-glibc

cd ncurses-6.1

./configure --prefix=${PWD}/../_out-ncurses-glibc --host=mips-linux-gnu --without-ada --enable-static --disable-stripping
echo ${PWD}
make -j32
make install
