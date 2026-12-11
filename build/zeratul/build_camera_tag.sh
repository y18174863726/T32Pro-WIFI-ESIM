#!/bin/bash
if [ -f .env ]; then
    source .env
    source ${ZRT_ENV_BUILD_DIR}/logger_info.sh
else
    echo "Please run source at top of zeratul project"
    exit 1
fi

export ZRT_ENV_DDR_WIDTH ZRT_ENV_DDR_SPEC ZRT_ENV_DDR_CAPACITY ZRT_ENV_DDR_FREQ

logger_info normal_info "build camera tag"

SOC_TYPE=${ZRT_ENV_SOC_TYPE:0:6}
CFG_PATH=${ZRT_ENV_TOOLS_DIR}/make_tag/
TAG_PATH=${ZRT_ENV_TOOLS_DIR}/make_tag/tag_generator/
SRC_FILE=${TAG_PATH}/tag.bin
BUILD_FILE=${TAG_PATH}/build_tag_${SOC_TYPE}.sh
BUILD_CHECK=${TAG_PATH}/check_tag_params.sh


if [ -f ${BUILD_FILE} ]; then
    mkdir -p ${ZRT_ENV_OUT_CAMERA_DIR}
    cd ${CFG_PATH}
    ./configure --soc=${ZRT_ENV_SOC_TYPE} --flash=${ZRT_ENV_FLASH_TYPE} \
	    --sensor0=${ZRT_ENV_SENSOR} \
	    --sensor1=${ZRT_ENV_SENSOR1} \
	    --sensor2=${ZRT_ENV_SENSOR2}  \
	    --sensor3=${ZRT_ENV_SENSOR3} \
	    --sensor_num=${ZRT_ENV_SENSOR_NUM} \
	    --i2c_num=${ZRT_ENV_I2C_NUM} \
	    --quiet=${ZRT_ENV_BUILD_TYPE}

    if [ $? != 0 ]; then
        logger_info error_info "build tag failed"
        exit 1
    fi
    if [ -s ${SRC_FILE} ];then
        cp ${SRC_FILE} ${ZRT_ENV_OUT_CAMERA_TAG_FILE_PATH}
    else
        logger_info error_info "${SRC_FILE} is empty"
    fi

    logger_info normal_info "Generate Camera tag: "${ZRT_ENV_OUT_CAMERA_TAG_FILE_PATH}
    exit 0
else
    echo "error: "${TAG_FILE}" is not found"
    exit 1
fi
