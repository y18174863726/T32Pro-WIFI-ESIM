#########################################################################
# File Name: complier.sh
# Author: Damon
# mail: damon.jszhang@ingenic.com
# Created Time: Sat 10 May 2025 10:19:48 AM CST
#########################################################################
#!/bin/bash

rm -rf ntpclient-2024 __install_*
tar -zxvf ntpclient_2024_132.tar.gz
patch -p0 < ntpclient_2024_132-for-mips-uclibc.patch
mkdir __install_uclibc
cd ntpclient-2024
make clean
make
cp ntpclient ../__install_uclibc
