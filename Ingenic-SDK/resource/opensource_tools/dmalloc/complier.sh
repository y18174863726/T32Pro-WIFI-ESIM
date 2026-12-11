#########################################################################
# File Name: complier-uclibc.sh
# Author: Damon
# mail: damon.jszhang@ingenic.com
# Created Time: Sat 10 May 2025 03:12:36 PM CST
#########################################################################
#!/bin/bash


export CPP=~/workspace/isvp_t32/prebuilt/toolchain/runtime/gcc_540_r337_mxu2/mips-gcc540-glibc222-r3.3.7.mxu2.mem03/bin/mips-linux-gnu-cpp
export CXX=~/workspace/isvp_t32/prebuilt/toolchain/runtime/gcc_540_r337_mxu2/mips-gcc540-glibc222-r3.3.7.mxu2.mem03/bin/mips-linux-gnu-g++
export CC=~/workspace/isvp_t32/prebuilt/toolchain/runtime/gcc_540_r337_mxu2/mips-gcc540-glibc222-r3.3.7.mxu2.mem03/bin/mips-linux-gnu-gcc

export CFLAG="-O2"
export CFLAGS="-O2"
export CPPFLAGS="-O2"
export CXXFLAGS="-O2"
export LDFLAGS="-O2"
export LFLAGS="-O2"
export DSOFLAGS="-O2"

rm -rf output dmalloc-5.6.5 main_dmalloc 
tar -zxvf dmalloc-5.6.5.tgz

#complier dmalloc
cd dmalloc-5.6.5 
make distclean
./configure --prefix=${PWD}/../output --build=i386 --host=mipsel-linux-gnu --enable-cxx --enable-threads
make
make install

#sample
cd ../
mips-linux-gnu-gcc -O0 -g -DDMALLOC -o main_dmalloc test.c -Loutput/lib/ -ldmalloc -Ioutput/include
