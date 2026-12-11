openssl_genkey.sh 	用于生成RSA私钥和公钥
eg: ./openssl_genkey.sh

signature_uboot.sh 用于对SPL生成签名
eg: ./signature_uboot.sh (E=65537)
eg: ./signature_uboot_e3.sh (E=3)

check_pss 	用于校验签名的正确性
eg: ./check_pss out/spl-pad.bin.signed

