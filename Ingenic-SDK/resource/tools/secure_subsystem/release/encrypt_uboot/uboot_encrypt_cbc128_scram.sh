#
# Copyright (C) 2024, Ingenic Semiconductor Co.,Ltd.
# Author: Keven <keven.ywhan@ingenic.com>
#
#!/bin/bash


if [ $# -ne 2 ] ; then
	echo "Usage: $0 input_file msc/sfc"
	exit 1
fi

INPUT_FILE=$1
TYPE=$2

FILE_NAME=${INPUT_FILE##*/}

rm -rf out
mkdir -p out

if [ ! -f ./encrypt_tool ];then
	make -j4
fi

cp $INPUT_FILE $FILE_NAME

./encrypt_tool -mode cbc -bits 128 -scram 1 -cfg $TYPE	\
	-key input_scram/aes_key256.hex -iv input_scram/aes_iv.hex 		\
	-in $FILE_NAME -out out/$FILE_NAME.encrypt

rm $FILE_NAME
