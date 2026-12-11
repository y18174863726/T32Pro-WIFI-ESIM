
#!/bin/bash

# 交互式自动化 Tassadar 环境设置脚本
# 允许用户覆盖默认值

# 默认选项 (根据实际交互顺序修正)
DEFAULT_SDK_TYPE="1"          # ZERATUL
DEFAULT_SOC_TYPE="2"          # PRJ009ZN
DEFAULT_FLASH_TYPE="1"        # NOR
DEFAULT_BUILD_THREADS="4"     # 4线程
DEFAULT_BUILD_TYPE="1"        # release
DEFAULT_FW_SUB_VERSION=""     # 留空
DEFAULT_SENSOR_NUM="1"        # 单传感器
DEFAULT_SENSOR_INDEX="32"     # imx219
DEFAULT_LINUX_VERSION="1"     # 4.4.94

# 询问用户是否使用默认值
echo "=== Tassadar 自动化环境设置 ==="
read -p "是否使用默认配置？(y/n, 默认 y): " USE_DEFAULT
USE_DEFAULT=${USE_DEFAULT:-y}

if [[ $USE_DEFAULT =~ ^[Yy]$ ]]; then
    # 使用默认值
    SDK_TYPE=$DEFAULT_SDK_TYPE
    SOC_TYPE=$DEFAULT_SOC_TYPE
    FLASH_TYPE=$DEFAULT_FLASH_TYPE
    BUILD_THREADS=$DEFAULT_BUILD_THREADS
    BUILD_TYPE=$DEFAULT_BUILD_TYPE
    FW_SUB_VERSION=$DEFAULT_FW_SUB_VERSION
    SENSOR_NUM=$DEFAULT_SENSOR_NUM
    SENSOR_INDEX=$DEFAULT_SENSOR_INDEX
    LINUX_VERSION=$DEFAULT_LINUX_VERSION

    echo "使用默认配置:"
    echo "  SDK: ZERATUL, SOC: PRJ009ZN, Flash: NOR, 传感器: imx219, Linux: 4.4.94"
else
    # 让用户选择各个选项
    echo "请选择配置选项:"

    read -p "SDK类型 [1]ZERATUL [2]ISVP (默认 1): " SDK_TYPE
    SDK_TYPE=${SDK_TYPE:-$DEFAULT_SDK_TYPE}

    read -p "SOC类型 [2]PRJ009ZN (默认 2): " SOC_TYPE
    SOC_TYPE=${SOC_TYPE:-$DEFAULT_SOC_TYPE}

    read -p "Flash类型 [1]NOR [2]NAND [3]EMMC (默认 1): " FLASH_TYPE
    FLASH_TYPE=${FLASH_TYPE:-$DEFAULT_FLASH_TYPE}

    read -p "构建线程数 (默认 4): " BUILD_THREADS
    BUILD_THREADS=${BUILD_THREADS:-$DEFAULT_BUILD_THREADS}

    read -p "构建类型 [1]release [2]debug (默认 1): " BUILD_TYPE
    BUILD_TYPE=${BUILD_TYPE:-$DEFAULT_BUILD_TYPE}

    read -p "固件子版本 (直接回车留空): " FW_SUB_VERSION
    FW_SUB_VERSION=${FW_SUB_VERSION:-$DEFAULT_FW_SUB_VERSION}

    read -p "传感器数量 [1]单传感器 (默认 1): " SENSOR_NUM
    SENSOR_NUM=${SENSOR_NUM:-$DEFAULT_SENSOR_NUM}

    read -p "传感器类型 [33]imx219 (默认 33): " SENSOR_INDEX
    SENSOR_INDEX=${SENSOR_INDEX:-$DEFAULT_SENSOR_INDEX}

    read -p "Linux版本 [1]4.4.94 [2]3.10.14 [3]5.15 (默认 1): " LINUX_VERSION
    LINUX_VERSION=${LINUX_VERSION:-$DEFAULT_LINUX_VERSION}
fi

# 执行环境设置
# 注意：必须使用管道符 | 配合 source，否则 source 读取文件时环境变量无法在当前 shell 生效
echo "正在设置 Tassadar 环境..."
if [ -f "build/Tassadar_env_setup.sh" ]; then
    source build/Tassadar_env_setup.sh < <(printf '%s\n' \
        "$SDK_TYPE" "$SOC_TYPE" "$FLASH_TYPE" "$BUILD_THREADS" "$BUILD_TYPE" \
        "$FW_SUB_VERSION" "$SENSOR_NUM" "$SENSOR_INDEX" "$LINUX_VERSION")
    echo "环境设置完成！"
else
    echo "错误: 找不到 build/Tassadar_env_setup.sh"
    exit 1
fi
