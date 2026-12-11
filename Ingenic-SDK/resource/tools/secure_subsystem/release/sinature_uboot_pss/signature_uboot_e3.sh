#
# Copyright (C) 2024, Ingenic Semiconductor Co.,Ltd.
# Author: Keven <keven.ywhan@ingenic.com>
#


#!/bin/bash
#

if [ $# -ne 3 ] ; then
	echo "Usage: $0 input_file rsa_len msc/sfc"
	exit 1
fi

INPUT_FILE=$1
RSA_LEN=$2
TYPE=$3

FILE_NAME=${INPUT_FILE##*/}


rm -rf out
mkdir -p out

if [ ! -f ./scboot_tool ];then
	make -j4
fi

cp $INPUT_FILE $FILE_NAME

if [ "$RSA_LEN" = "2048" ];then
	PRIVATE_KEY="input_e3/rsa2048_private_key.pem"  # 密钥存储文件
elif [ "$RSA_LEN" = "3072" ];then
	PRIVATE_KEY="input_e3/rsa3072_private_key.pem"  # 密钥存储文件
elif [ "$RSA_LEN" = "4096" ];then
	PRIVATE_KEY="input_e3/rsa4096_private_key.pem"  # 密钥存储文件
else
	echo " Invalid rsa len"
	exit 1
fi

./scboot_tool -in $FILE_NAME -key $PRIVATE_KEY -bits $RSA_LEN -cfg $TYPE
md5sum $FILE_NAME
rm $FILE_NAME
