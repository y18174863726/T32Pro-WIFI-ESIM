#!/bin/bash

if [ -f .env ]; then
    source .env
    source ${ZRT_ENV_BUILD_DIR}/logger_info.sh
else
    echo -e "\033[31m"[ERROR]Please run source at top of zeratul project"\033[0m"
    exit 1
fi

logger_info normal_info "build camera recovery"

#sudo echo

RESTORE_CONFIG=false
BUILD_JOBS="1"
#user configuration,You can add it according to your own configuration
USER_CONFIG_RECOVERY_KERNEL=""
#defconfig

select_kernel_defconfig()
{
    KERNEL_SOC_TYPE=""
    KERNEL_FLASH_TYPE=""

    if [[ $ZRT_ENV_SOC_TYPE == *"PRJ007"* ]];then
        KERNEL_SOC_TYPE="PRJ007"
    fi
    if [[ $ZRT_ENV_SOC_TYPE == *"PRJ008"* ]];then
        KERNEL_SOC_TYPE="PRJ008"
    fi
    if [[ $ZRT_ENV_SOC_TYPE == *"PRJ009"* ]];then
        KERNEL_SOC_TYPE="PRJ009"
    fi

    if [[ $ZRT_ENV_FLASH_TYPE == *"NOR"* ]];then
        KERNEL_FLASH_TYPE="nor"
    fi

    if [[ $ZRT_ENV_FLASH_TYPE == *"NAND"* ]];then
        KERNEL_FLASH_TYPE="nand"
    fi

	if [[ $ZRT_ENV_FLASH_TYPE == *"EMMC"* ]];then
        KERNEL_FLASH_TYPE="emmc"
    fi

    DEF_CONFIG_RECOVERY_KERNEL="${KERNEL_SOC_TYPE}_zeratul_${KERNEL_FLASH_TYPE}_camera_recovery_defconfig"
}

#defconfig
select_kernel_defconfig

if [ $USER_CONFIG_RECOVERY_KERNEL ]; then
    CONFIG_RECOVERY_KERNEL=$USER_CONFIG_RECOVERY_KERNEL
else
    CONFIG_RECOVERY_KERNEL=$DEF_CONFIG_RECOVERY_KERNEL
fi


while getopts "fj:" arg
do
    case $arg in
	f)
		RESTORE_CONFIG=true
		;;
	j)
		BUILD_JOBS=$OPTARG
		;;
    ?)
		echo "unkonw argument"
		exit 1
		;;
    esac
done

#Select the number of threads
if [ ${BUILD_JOBS} = "1" ]; then
	BUILD_JOBS=${ZRT_ENV_BUILD_JOBS}
fi

logger_info normal_info "Start compiling $CONFIG_RECOVERY_KERNEL"
cd ${ZRT_ENV_OUT_CAMERA_DIR}

# generate camera recovery rootfs
rm -rf ./_rootfs_camera_recovery
cp ${FILESYSTEM_PATH}/rootfs_camera_recovery ./_rootfs_camera_recovery -r
find ./_rootfs_camera_recovery -name .git\* | xargs rm -rf

cd _rootfs_camera_recovery

#sudo mknod -m 600 ./dev/console c 5 1
#sudo mknod -m 666 ./dev/null c 1 3
cd ${ZRT_ENV_KERNEL_DIR}


if [ ${RESTORE_CONFIG} = true ]; then
    if [ -f .config ]; then
	logger_info normal_info "copy the config bak"
	mv .config _config_bak
	make distclean
	fi
fi


make $CONFIG_RECOVERY_KERNEL

cat ${ZRT_ENV_TOP_DIR}/.env | xargs make uImage -j${BUILD_JOBS}

if [ $? -ne 0 ]; then
    logger_info error_info "build recovery uImage error"
    exit 1
fi
cp arch/mips/boot/uImage.lzma ${ZRT_ENV_OUT_CAMERA_RECOVERY_FILE_PATH}

logger_info normal_info "Compiled successfully,Generate Camera recovery: ${ZRT_ENV_OUT_CAMERA_RECOVERY_FILE_PATH}"
if [ ${RESTORE_CONFIG} = true ]; then
    if [ -f _config_bak ]; then
	logger_info normal_info "restore the config && make distclean"
	make distclean
	mv _config_bak .config
#	cat ${ZRT_ENV_TOP_DIR}/.env | xargs make uImage.zrt -j${BUILD_OBJS}
    fi

    if [ $? -ne 0 ]; then
	logger_info error_info "restore uImage error"
	exit 1
    fi
fi
