#!/bin/sh

### =========================================
### 配置区
### =========================================

if [ ! $1 ]; then
    UPDATE_PACK_DIR_PATH=/tmp/mnt/sdcard
else
    UPDATE_PACK_DIR_PATH=$1
fi

# 外层分发包（用户放进SD卡的）
UPDATE_PACK_FILE_PATH=${UPDATE_PACK_DIR_PATH}/update.zip

# 工作目录（全部在SD卡上，不占RAM）
UPDATE_WORK_DIR=${UPDATE_PACK_DIR_PATH}/update_work

# 从外层包里解出来的内层升级包
UPGRADE_PACK_FILE_PATH=${UPDATE_WORK_DIR}/upgrade.zip

UPGRADE_PACK_MD5_NAME=md5.txt
UPGRADE_UNZIP_TEST_DIR=${UPDATE_WORK_DIR}/upgrade_test

# 公钥（固定放在系统 /etc 目录，不随升级包下发）
PUBLIC_KEY_FILE_PATH=/etc/public_key.pem

# 包内机型配置（打包时从 rootfs 的 system.ini 提取的 Name= 行）
PACKAGE_DEVICE_INI_PATH=${UPDATE_WORK_DIR}/device.ini

# 设备当前的机型配置
DEVICE_SYSTEM_INI_PATH=/etc/system.ini

### =========================================
### 前置检查
### =========================================

# SD卡挂载检查
if ! mountpoint -q ${UPDATE_PACK_DIR_PATH}; then
    echo "ERROR: ${UPDATE_PACK_DIR_PATH} not mounted!" > /dev/console
    exit 100
fi

# 公钥文件检查
if [ ! -f ${PUBLIC_KEY_FILE_PATH} ]; then
    echo "ERROR: ${PUBLIC_KEY_FILE_PATH} not found!" > /dev/console
    exit 101
fi

### =========================================
### Step.1 查找并解压外层 update.zip
### =========================================

if [ ! -f "${UPDATE_PACK_FILE_PATH}" ]; then
    echo "No update.zip found in ${UPDATE_PACK_DIR_PATH}" > /dev/console
    exit 1
fi

echo "Update file found, try to unpack..." > /dev/console

# 准备工作目录
rm -rf ${UPDATE_WORK_DIR}
mkdir -p ${UPDATE_WORK_DIR}

unzip ${UPDATE_PACK_FILE_PATH} -d ${UPDATE_WORK_DIR}
if [ $? -ne 0 ]; then
    echo "unzip update.zip failed" > /dev/console
    rm -rf ${UPDATE_WORK_DIR}
    exit 2
fi

### =========================================
### Step.2 机型匹配（包内配置 vs 设备 /etc/system.ini）
### =========================================
echo "Check device model..." > /dev/console

# 取 ini 文件里 Name= 的值（只用 shell 内建，设备上的 busybox 没有 sed）
get_device_name() {
    while read -r line || [ -n "${line}" ]; do
        case "${line}" in
        Name=* | Name" "*=*)
            value=${line#*=}
            # 去掉值首尾的空格和不可打印字符（如回车、制表符）
            while :; do
                case "${value}" in
                " "* | [!" "-~]*) value=${value#?} ;;
                *" " | *[!" "-~]) value=${value%?} ;;
                *) break ;;
                esac
            done
            echo "${value}"
            ;;
        esac
    done < "$1"
}

PKG_DEVICE_NAME=$(get_device_name ${PACKAGE_DEVICE_INI_PATH})
DEV_DEVICE_NAME=$(get_device_name ${DEVICE_SYSTEM_INI_PATH})

if [ -z "${PKG_DEVICE_NAME}" ] || [ "${PKG_DEVICE_NAME}" != "${DEV_DEVICE_NAME}" ]; then
    echo "Device model mismatch! package=${PKG_DEVICE_NAME} device=${DEV_DEVICE_NAME}" > /dev/console
    rm -rf ${UPDATE_WORK_DIR}
    exit 7
fi

echo "Device model matched: ${DEV_DEVICE_NAME}" > /dev/console

### =========================================
### Step.3 签名 & MD5 校验
### =========================================

echo "Try to verify..." > /dev/console

openssl dgst -sha256 \
    -verify ${PUBLIC_KEY_FILE_PATH} \
    -signature ${UPDATE_WORK_DIR}/signature_upgrade.bin \
    ${UPGRADE_PACK_FILE_PATH}

if [ $? -ne 0 ]; then
    echo "Verification Failure" > /dev/console
    rm -rf ${UPDATE_WORK_DIR}
    exit 3
else
    echo "upgrade.zip Verified OK" > /dev/console

    cd ${UPDATE_WORK_DIR}
    md5sum -c ${UPGRADE_PACK_MD5_NAME}
    if [ $? -ne 0 ]; then
        echo "upgrade.zip damaged." > /dev/console
        cd -
        rm -rf ${UPDATE_WORK_DIR}
        exit 4
    fi
    cd -

    ### =========================================
    ### Step.4 验证 upgrade.zip 可解压
    ### =========================================
    echo "Verify upgrade.zip can be unzipped..." > /dev/console

    rm -rf ${UPGRADE_UNZIP_TEST_DIR}

    for i in 1 2; do
        mkdir -p ${UPGRADE_UNZIP_TEST_DIR}

        unzip -o ${UPGRADE_PACK_FILE_PATH} -d ${UPGRADE_UNZIP_TEST_DIR} >/dev/null 2>&1
        if [ $? -eq 0 ]; then
            echo "upgrade.zip unzip test passed" > /dev/console
            break
        else
            echo "upgrade.zip unzip failed, retry $i" > /dev/console
            rm -rf ${UPGRADE_UNZIP_TEST_DIR}

            if [ $i -eq 1 ]; then
                echo "Re-extract update.zip..." > /dev/console
                rm -f ${UPDATE_PACK_FILE_PATH}
                unzip -o ${UPDATE_PACK_FILE_PATH} -d ${UPDATE_WORK_DIR} >/dev/null 2>&1
                if [ $? -ne 0 ]; then
                    echo "Re-unzip update.zip failed" > /dev/console
                    rm -rf ${UPDATE_WORK_DIR}
                    exit 5
                fi
            else
                echo "upgrade.zip still cannot be unzipped" > /dev/console
                rm -rf ${UPDATE_WORK_DIR}
                exit 6
            fi
        fi
    done

    # 清理测试目录
    rm -rf ${UPGRADE_UNZIP_TEST_DIR}
    echo "upgrade.zip unzip verify finished and cleaned" > /dev/console

    ### =========================================
    ### 系统初始化（机型、公钥验证 & 解压校验全部通过后才执行）
    ### =========================================
    rm -rf /config/app_init.sh
    rm -rf /config/adb
    mkdir /config/fatok
    update-serno-file.sh

    ### =========================================
    ### Step.5 拷贝 upgrade.zip 到SD卡根目录
    ### =========================================
    echo "Copy upgrade.zip to ${UPDATE_PACK_DIR_PATH}/" > /dev/console
    cp -f ${UPGRADE_PACK_FILE_PATH} ${UPDATE_PACK_DIR_PATH}/upgrade.zip
    sync

    # 清理工作目录（全部删掉）
    rm -rf ${UPDATE_WORK_DIR}

    ### =========================================
    ### Step.6 重启进入 recovery 升级
    ### =========================================
    tag_env_info --set HW recovery 1
    sleep 1
    tag_env_info --get HW recovery
    sleep 2
    reboot
fi

exit 0


