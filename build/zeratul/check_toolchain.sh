#!/bin/bash

if [ -f .env ]; then
    source .env
    source ${ZRT_ENV_BUILD_DIR}/logger_info.sh
else
    echo "Please run source at top of zeratul project"
    exit 1
fi

CMP_TOOLCHAIN=`mips-linux-gnu-gcc --version | grep  "${ZRT_ENV_TOOL_CHAIN}"`

if [ ! -n "${CMP_TOOLCHAIN}" ]; then
	logger_info error_info "Toolchain version is not ${ZRT_ENV_TOOL_CHAIN}"
	exit 1
else
	logger_info normal_info "ZRT_ENV_TOOL_CHAIN is ${ZRT_ENV_TOOL_CHAIN}"
	exit 0
fi
