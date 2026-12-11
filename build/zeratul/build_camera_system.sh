#!/bin/bash

if [ -f .env ]; then
    source .env
    source ${ZRT_ENV_BUILD_DIR}/logger_info.sh
else
    echo -e "\033[31m"[ERROR]Please run source at top of zeratul project"\033[0m"
    exit 1
fi


if [ ! -d ${ZRT_ENV_OUT_CAMERA_DIR} ]; then
	mkdir -p ${ZRT_ENV_OUT_CAMERA_DIR}
fi


logger_info normal_info "Start compiling system"

BUILD_DRIVERS=false
#Add the required drivers to the system partition,Please and `REMOVE_ROOTFS_KO` keep the same
PUT_SYSTEM_KO=(nfs.ko nfsv2.ko nfsv3.ko sunrpc.ko lockd.ko grace.ko)
while getopts "f" arg
do
    case $arg in
	f)
		BUILD_DRIVERS=true
		;;
	?)
		echo "unkonw argument"
		exit 1
		;;
    esac
done

if [ ${BUILD_DRIVERS} = true ]; then
    logger_info normal_info "rebuild camera drivers again"
    ${ZRT_ENV_BUILD_DIR}/build_camera_drivers.sh -f
    if [ $? -ne 0 ]; then
	    logger_info normal_info "Camera build drivers error"
	    exit 1
    fi
else
    logger_info normal_info "use the drivers that already been built"
fi

cd ${ZRT_ENV_OUT_CAMERA_DIR}

# generate camera system
rm -rf ./system
cp ${FILESYSTEM_PATH}/system . -r
find ./system -name .git\* | xargs rm -rf

# copy the file you want here
(cd ./system/lib/modules && rm -f ${PUT_SYSTEM_KO[*]})
mkdir -p system/lib/modules
for i in ${PUT_SYSTEM_KO[*]}; do
    find ${ZRT_ENV_KERNEL_DIR}/_modules/$i > /dev/null 2>&1
    file_list+=$i" "
done
if [ "$file_list" = "" ]; then
    logger_info warning_info "No file found, try try entering './build/build_camera_system -f'"
else
    for i in ${PUT_SYSTEM_KO[*]}; do
        find ${ZRT_ENV_KERNEL_DIR}/_modules -name $i -exec cp {} ./system/lib/modules/ \;
        if [ -f ./system/lib/modules/$i ]; then
            logger_info normal_info "Copy $i drive to system partition"
        else
            logger_info normal_info "Copy $i drive to system partition failed,Please check if the file exists"
        fi
    done
fi

#cp ${ZRT_ENV_TOP_DIR}/os/drivers/eeprom/eeprom_at24.ko system/lib/modules/${KERNELRELEASE}/

rm -f ${ZRT_ENV_OUT_CAMERA_SYSTEM_FILE_PATH}
if [ ${ZRT_ENV_FLASH_TYPE} = NOR ] || [ ${ZRT_ENV_FLASH_TYPE} = NOR_NAND ]; then
	mksquashfs system ${ZRT_ENV_OUT_CAMERA_SYSTEM_FILE_PATH} -comp xz
    if [ $? -ne 0 ]; then
        logger_info error_info "mksquashfs error, please check install the tools first."
        exit 1
    fi
elif [ ${ZRT_ENV_FLASH_TYPE} = NAND ];then
	if [ -f system.ubifs ]; then
		rm -f system.ubifs
	fi
	mkfs.ubifs -e 0x1f000 -c 160 -m 2048 -d system -o system.ubifs -F -v
	ls -l system.ubifs

	if [ -f system_ubinize.cfg ]; then
		rm -f system_ubinize.cfg
	fi
	touch system_ubinize.cfg
	echo [ubifs] >> system_ubinize.cfg
	echo mode=ubi >> system_ubinize.cfg
	echo image=system.ubifs >> system_ubinize.cfg
	echo vol_id=0 >> system_ubinize.cfg
	echo vol_type=static >> system_ubinize.cfg
	echo vol_name=system >> system_ubinize.cfg
	echo vol_flags=autoresize >> system_ubinize.cfg
	echo vol_alignment=1 >> system_ubinize.cfg

	if [ -f system.bin ]; then
		rm -f system.bin
	fi
	ubinize -o ${ZRT_ENV_OUT_CAMERA_SYSTEM_FILE_PATH} -m 2048 -p 128KiB -s 2048 system_ubinize.cfg -v
	ls -l system.bin
	rm -f system.ubifs
	rm -f system_ubinize.cfg
fi

logger_info normal_info "Generate Camera system: ${ZRT_ENV_OUT_CAMERA_SYSTEM_FILE_PATH}"
