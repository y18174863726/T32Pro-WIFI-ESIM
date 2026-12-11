#!/bin/bash
if [ -f .env ]; then
    source .env
    source ${ZRT_ENV_BUILD_DIR}/logger_info.sh
    source ${ZRT_ENV_BUILD_DIR}/build_camera_info.sh
else
    echo -e "\033[31m"[ERROR]Please run source at top of zeratul project"\033[0m"
    exit 1
fi

DEF_CONFIG=false
BUILD_JOBS="1"
KERNEL_TYPE=""
KERNEL_COMPRESS="jzlzma"
#user configuration,You can add it according to your own configuration
USER_CONFIG_KERNEL=""

#defconfig
DEF_CONFIG_KERNEL=$(select_kernel_defconfig)
exit_code=$?
if [ $exit_code -ne 0 ]; then
    echo "unkonw argument"
    exit 1
fi
#use configuration
CONFIG_KERNEL=$DEF_CONFIG_KERNEL

while getopts "fj:" arg
do
	case $arg in
	f)
		DEF_CONFIG=true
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



#echo -e "*\n*Start compiling the kernel:$CONFIG_KERNEL\n*"
logger_info normal_info "Start compiling the kernel version :${ZRT_ENV_LINUX_VERSION}"
cd ${ZRT_ENV_KERNEL_DIR}
#if mandatory
if [ ${DEF_CONFIG} = true ]; then
    logger_info normal_info "make $CONFIG_KERNEL"
	make $CONFIG_KERNEL
    if [ $? -ne 0 ]; then
        logger_info error_info "make ${CONFIG_KERNEL} failed,please check 'select_kernel_defconfig'"
        exit 1
    fi
else
    logger_info normal_info "Use ${ZRT_ENV_OS_DIR}/kernel/.config configuration"
fi

#Determin kernel type
if [ -f .config ]; then
    KERNEL_TYPE=`cat .config | grep  "CONFIG_INITRAMFS_SOURCE" |  sed 's/CONFIG_INITRAMFS_SOURCE=//'`
    if [ $KERNEL_TYPE ]; then
        if [ $KERNEL_TYPE != "\"\"" ]; then
            logger_info warning_info ".config may be a 'recovery' configuration and needs to use the default configuration!!!"
            logger_info normal_info "make dsitclean & make $CONFIG_KERNEL"
            make distclean
            make $CONFIG_KERNEL
        fi
    fi
fi
#if not config
if [ ! -f .config ]; then
	#echo "Warning:Use default configuration:$CONFIG_KERNEL"
	logger_info normal_info "Use default configuration:$CONFIG_KERNEL"
	make $CONFIG_KERNEL
fi

logger_info normal_info "make uImage -j${BUILD_JOBS}"
cat ${ZRT_ENV_TOP_DIR}/.env | xargs make uImage -j${BUILD_JOBS}
if [ $? -ne 0 ]; then
    logger_info error_info "Camera build uImage error"
    exit 1
fi

cp arch/mips/boot/uImage.${KERNEL_COMPRESS} ${ZRT_ENV_OUT_CAMERA_DIR}

ln -s ${ZRT_ENV_OUT_CAMERA_DIR}/uImage.${KERNEL_COMPRESS} ${ZRT_ENV_OUT_CAMERA_KERNEL_FILE_PATH}
logger_info normal_info "Compile the kernel successfully:${ZRT_ENV_OUT_CAMERA_KERNEL_FILE_PATH}"
