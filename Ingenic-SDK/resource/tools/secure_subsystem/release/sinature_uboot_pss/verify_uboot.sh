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

if [ ! -f check_pss ];then
	make -j4
fi

cp $INPUT_FILE $FILE_NAME

./check_pss $FILE_NAME $RSA_LEN $TYPE

rm $FILE_NAME
