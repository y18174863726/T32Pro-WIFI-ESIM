#
# Copyright (C) 2024, Ingenic Semiconductor Co.,Ltd.
# Author: Keven <keven.ywhan@ingenic.com>
#

#!/bin/bash

# if [ -d input ];then
	# rm -rf input
# fi
# mkdir -p input

################# RSA2048 #####################
# e=65537
openssl genpkey -algorithm RSA -out input/rsa2048_private_key.pem -pkeyopt rsa_keygen_bits:2048 -pkeyopt rsa_keygen_pubexp:65537
# e=3
# openssl genpkey -algorithm RSA -out input_e3/rsa2048_private_key.pem -pkeyopt rsa_keygen_bits:2048 -pkeyopt rsa_keygen_pubexp:3

# openssl rsa -in input/rsa2048_private_key.pem -out input/rsa2048_public_key.pem -pubout
# openssl rsa -in input/rsa2048_private_key.pem  -noout -text

################# RSA3072 #####################
# e=65537
openssl genpkey -algorithm RSA -out input/rsa3072_private_key.pem -pkeyopt rsa_keygen_bits:3072 -pkeyopt rsa_keygen_pubexp:65537
# e=3
# openssl genpkey -algorithm RSA -out input_e3/rsa3072_private_key.pem -pkeyopt rsa_keygen_bits:3072 -pkeyopt rsa_keygen_pubexp:3

# openssl rsa -in input/rsa3072_private_key.pem -out input/rsa3072_public_key.pem -pubout
# openssl rsa -in input/rsa3072_private_key.pem  -noout -text

################# RSA4096 #####################
# e=65537
openssl genpkey -algorithm RSA -out input/rsa4096_private_key.pem -pkeyopt rsa_keygen_bits:4096 -pkeyopt rsa_keygen_pubexp:65537
# e=3
# openssl genpkey -algorithm RSA -out input_e3/rsa4096_private_key.pem -pkeyopt rsa_keygen_bits:4096 -pkeyopt rsa_keygen_pubexp:3

# openssl rsa -in input/rsa4096_private_key.pem -out input/rsa4096_public_key.pem -pubout
# openssl rsa -in input/rsa4096_private_key.pem  -noout -text
