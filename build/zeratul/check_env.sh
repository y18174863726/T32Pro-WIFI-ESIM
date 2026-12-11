#!/bin/bash
if [ -f .env ]; then
    source .env
    source ${ZRT_ENV_BUILD_DIR}/logger_info.sh
else
    echo "Please run source at top of zeratul project"
    exit 1
fi

VERSION=`awk 'BEGIN{print ENVIRON["ZRT_ENV_FW_VERSION"]}'`
if [ ! -n "${VERSION}" ]; then
	logger_info error_info "please cd to zeratul top and run \"source build/Tassadar_env_setup.sh\" first"
	exit 1
fi


LZMA_VERSION_PC=`lzma --version|grep SDK`
LZMA_VERSION=${LZMA_VERSION_PC#*SDK }
ERROR=`awk -v num1=$LZMA_VERSION -v num2=9.21 'BEGIN{print(num1>num2)?"0":"1"}'`
if [ "$ERROR" -eq "1" ];then
    logger_info error_info "lzma version check failed, please check the command"
    logger_info error_info "Perhaps you can use the command 'sudo apt-get install lzma' to upgrade the version"
	exit 1
fi

LZOP_VERSION_PC=`lzop --version|grep lzop `
LZOP_VERSION=${LZOP_VERSION_PC#*lzop }
ERROR=`awk -v num1=$LZOP_VERSION -v num2=1.02 'BEGIN{print(num1>num2)?"0":"1"}'`
if [ "$ERROR" -eq "1" ];then
    logger_info error_info "lzop version check failed, please check the command"
    logger_info error_info "Perhaps you can use the command 'sudo apt-get install lzop' to upgrade the version"
	exit 1
fi
