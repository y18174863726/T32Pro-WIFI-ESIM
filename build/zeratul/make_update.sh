
#!/bin/bash


if [ ! -d ${ZRT_ENV_TOP_DIR} ]; then
    echo "Please source env_setup.sh at first"
    exit 1
fi


OUT_BIN_DIR=${ZRT_ENV_TOP_DIR}/out/camera
SIGNATURE_KEY_DIR=${ZRT_ENV_TOP_DIR}/build/zeratul/signature_key
SYSTEM_INI_FILE=${ZRT_ENV_TOP_DIR}/Ingenic-SDK/resource/rootfs/zeratul/5.4.0/uclibc/rootfs_camera/etc/system.ini
cp -rf ${SIGNATURE_KEY_DIR}/public_key.pem ${OUT_BIN_DIR}
cd ${OUT_BIN_DIR}

zip upgrade.zip tag.bin uImage.jzlzma rootfs_camera.cpio.jzlzma recovery.bin system.bin

if [ $? -ne 0 ]; then
    echo "zip update pack failed"
    cd -
    exit 1
fi

#openssl genpkey -algorithm RSA -out private_key.pem -aes256  hec123456
#openssl rsa -pubout -in private_key.pem -out public_key.pem  hec123456
#openssl dgst -sha256 data.txt

openssl dgst -sha256 -sign ${SIGNATURE_KEY_DIR}/private_key.pem -passin pass:hec123456 -out signature_upgrade.bin upgrade.zip

md5sum upgrade.zip >> md5.txt

# 从 rootfs 的 system.ini 提取机型名写入包内配置 device.ini，升级时与设备 /etc/system.ini 比对
grep '^Name=' ${SYSTEM_INI_FILE} > device.ini
if [ $? -ne 0 ]; then
    echo "no Name= found in ${SYSTEM_INI_FILE}"
    cd -
    exit 1
fi

zip update.zip md5.txt signature_upgrade.bin upgrade.zip device.ini

rm -rf upgrade.zip
rm -rf public_key.pem
rm -rf signature_upgrade.bin
rm -rd md5.txt
rm -rf device.ini
cd -

echo " make update.zip done."

