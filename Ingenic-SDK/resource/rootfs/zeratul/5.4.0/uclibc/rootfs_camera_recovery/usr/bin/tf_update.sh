
if [ ! $1 ]; then
    UPDATE_PACK_DIR_PATH=/tmp/mnt/sdcard
else
    UPDATE_PACK_DIR_PATH=$1
fi
UPDATE_PACK_FILE_PATH=${UPDATE_PACK_DIR_PATH}/upgrade.zip
UPDATE_DIR_PATH=/tmp/upgrade
#UPDATE_PACK_BIN_FILE_PATH=${UPDATE_DIR_PATH}/UPDATE.zip
#UPDATE_DIR_BIN_PATH=/tmp/update/UPDATE
UPDATE_RECOVERY_FILE_PATH=${UPDATE_DIR_PATH}/recovery.bin
#UPDATE_FW_NAME=ZRT_CAMERA_FW.bin
#UPDATE_FW_MD5_NAME=FW.md5

# 退出码约定（供 app_init.sh 判断是否清 recovery / 进正式环境）：
#   0          = 升级成功完成，app_init 清 recovery 0 并 reboot 进正式环境
#   11         = sd卡未挂载且无升级包，保持 recovery，app_init 不清 0
#   1/2/5..12  = 升级各步失败，保持 recovery，app_init 不清 0
# 注：sd卡已挂载且确认无包时，本脚本内部已自行 set recovery 0 + reboot 回正式环境。

## Step.1 find and unzip the pack
if [ ! -f "${UPDATE_PACK_FILE_PATH}" ] ; then
    # 只有确认 sd 卡已挂载（存在 mmcblk0p1 设备节点）时，
    # 才认定确实没有待升级包，此时才允许清 recovery 回正式环境并 reboot。
    if [ -b /dev/mmcblk0p1 ]; then
        echo "sdcard present but no update package, back to normal system." > /dev/console
        tag_env_info --set HW recovery 0
        sync
        sleep 1
        reboot
        # 兜底：若 reboot 未及时生效，以成功码退出，交由 app_init 再清一次
        exit 0
    else
        # sd 卡未挂载（未插好/挂载失败），不能误判无包去清 recovery，
        # 否则会带着未验证的新固件进正式环境且失去重刷入口。保持 recovery 等下次重试。
        echo "sdcard NOT mounted and no update file, keep recovery mode." > /dev/console
        exit 11
    fi
fi

echo "Update file found, try to unpack..." > /dev/console

if [ ! -d "${UPDATE_DIR_PATH}" ]; then
	mkdir -p $UPDATE_DIR_PATH
	echo "update folder is created" > /dev/console
fi

unzip ${UPDATE_PACK_FILE_PATH} -d ${UPDATE_DIR_PATH}

if [ $? -ne 0 ]; then
    echo "unzip update pack failed" > /dev/console
    exit 2
fi

## Step.4 run the run.sh to update

if [ -f "${UPDATE_DIR_PATH}/boot.bin" ]; then
    echo "update boot start" > /dev/console
    flashcp ${UPDATE_DIR_PATH}/boot.bin /dev/mtd0
    if [ $? -ne 0 ]; then
        echo "update boot failed." > /dev/console
        exit 5
    fi
    sync
    echo "update boot done" > /dev/console
fi

if [ -f "${UPDATE_DIR_PATH}/tag.bin" ]; then


    echo "update tag start" > /dev/console
    flashcp ${UPDATE_DIR_PATH}/tag.bin /dev/mtd1
    if [ $? -ne 0 ]; then
        echo "update tag failed." > /dev/console
        exit 6
    fi
    sync
    echo "update tag done" > /dev/console
    tag_env_info --get HW recovery > /dev/console
    sleep 1
    tag_env_info --set HW recovery 1
fi

if [ -f "${UPDATE_DIR_PATH}/uImage.jzlzma" ]; then
    echo "update kernel start" > /dev/console
    flashcp ${UPDATE_DIR_PATH}/uImage.jzlzma /dev/mtd2
    if [ $? -ne 0 ]; then
        echo "update kernel failed." > /dev/console
        exit 7
    fi
    sync
    echo "update kernel done" > /dev/console
fi

if [ -f "${UPDATE_DIR_PATH}/rootfs_camera.cpio.jzlzma" ]; then
    echo "update rootfs start" > /dev/console
    flashcp ${UPDATE_DIR_PATH}/rootfs_camera.cpio.jzlzma /dev/mtd3
    if [ $? -ne 0 ]; then
        echo "update rootfs failed." > /dev/console
        exit 8
    fi
    sync
    echo "update rootfs done" > /dev/console
fi

if [ -f "${UPDATE_DIR_PATH}/system.bin" ]; then
    echo "update system start" > /dev/console
    flashcp ${UPDATE_DIR_PATH}/system.bin /dev/mtd5
    if [ $? -ne 0 ]; then
        echo "update system failed." > /dev/console
        exit 9
    fi
    sync
    echo "update system done" > /dev/console
fi



echo "Update to new version: "${FWINFO_NEW} > /dev/console

if [ -f "${UPDATE_DIR_PATH}/recovery.bin" ]; then
     echo "copy recovery.bin to ${UPDATE_PACK_DIR_PATH}" > /dev/console
     cp -rf ${UPDATE_RECOVERY_FILE_PATH} ${UPDATE_PACK_DIR_PATH}
     if [ $? -ne 0 ]; then
         echo "copy recovery.bin failed, keep package and recovery." > /dev/console
         exit 12
     fi
     sync
     sleep 1
     # 注意：此处 rm 会销毁唯一可重刷入口。若要做两阶段确认（新固件首启自检成功后再删），
     # 应把这一行 rm 推迟到新系统首启通过的流程中执行，此处仅保留注释说明。
     #rm -rf ${UPDATE_PACK_FILE_PATH}
     sync
fi

#sleep 2

exit 0

