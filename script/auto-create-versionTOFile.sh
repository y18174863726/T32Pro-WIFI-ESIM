
#!/bin/bash

set -e

BASE_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

SRC_BIN="${BASE_DIR}/out/ZRT_PRJ009ZN_IMX219.bin"
SRC_UPDATE_ZIP="${BASE_DIR}/out/camera/update.zip"

# ==========================================
# 第一步：选择模式（默认：1-正式模式）
# ==========================================
echo "========================================"
echo " 请选择编译模式 (回车默认: 正式模式)"
echo "========================================"
echo "[1] 正式模式"
echo "[2] 厂测模式"
read -p "请输入选项 [1/2]: " mode_choice
mode_choice=${mode_choice:-1}

if [[ "$mode_choice" == "2" ]]; then
    MODE_TYPE="factory"
    MODE_NAME="厂测"
else
    MODE_TYPE="formal"
    MODE_NAME="正式"
fi

# ==========================================
# 第二步：选择网络类型（默认：1-WIFI）
# ==========================================
echo
echo "========================================"
echo " 请选择网络类型 (回车默认: WIFI)"
echo "========================================"
echo "[1] WIFI"
echo "[2] ESIM"
read -p "请输入选项 [1/2]: " net_choice
net_choice=${net_choice:-1}

if [[ "$net_choice" == "2" ]]; then
    NET_TYPE="ESIM"
else
    NET_TYPE="WIFI"
fi

# ==========================================
# 根据选择动态设置 DST_BASE
# ==========================================
if [[ "$MODE_TYPE" == "factory" ]]; then
    if [[ "$NET_TYPE" == "WIFI" ]]; then
        DST_BASE="/mnt/hwork/E02-T32/T32Pro/厂测版本/WIFI/ZN"
    else
        DST_BASE="/mnt/hwork/E02-T32/T32Pro/厂测版本/ESIM/ZN"
    fi
else
    if [[ "$NET_TYPE" == "WIFI" ]]; then
        DST_BASE="/mnt/hwork/E02-T32/T32Pro/RC-T32Pro/WIFI/ZN"
    else
        DST_BASE="/mnt/hwork/E02-T32/T32Pro/RC-T32Pro/ESIM/ZN"
    fi
fi

# ==========================================
# 前置检查
# ==========================================
if [ ! -f "$SRC_BIN" ]; then
    echo "Error: source bin file not found: $SRC_BIN"
    exit 1
fi

if [ ! -d "$DST_BASE" ]; then
    echo "Error: destination base directory not found: $DST_BASE"
    exit 1
fi

# 自动检索 DST_BASE 下的子目录（只取一级目录，按名称排序）
mapfile -t SUBDIRS < <(find "$DST_BASE" -mindepth 1 -maxdepth 1 -type d -printf "%f\n" | sort)

if [ ${#SUBDIRS[@]} -eq 0 ]; then
    echo "Error: no subdirectories found in $DST_BASE"
    exit 1
fi

echo
echo "========================================"
echo " Firmware Copy & Rename Tool"
echo " 当前模式: ${MODE_NAME} | 网络: ${NET_TYPE}"
echo "========================================"
echo "Select destination directory:"
echo
for i in "${!SUBDIRS[@]}"; do
    echo "[$((i+1))] ${SUBDIRS[$i]}"
done
echo "========================================"

read -p "Please select [1-${#SUBDIRS[@]}]: " dir_choice

if ! [[ "$dir_choice" =~ ^[0-9]+$ ]] || (( dir_choice < 1 || dir_choice > ${#SUBDIRS[@]} )); then
    echo "Invalid selection, exit."
    exit 1
fi

DST_SUBDIR="${SUBDIRS[$((dir_choice-1))]}"
DST_DIR="${DST_BASE}/${DST_SUBDIR}"
mkdir -p "$DST_DIR"

read -p "Enter version string (e.g. 2.4.1-rc.6-W-ZMMY): " version

if [ -z "$version" ]; then
    echo "Error: version cannot be empty."
    exit 1
fi

# 统一修改为 ZRT_PRJ009ZN_IMX219 格式
DST_BIN_NAME="ZRT_PRJ009ZN_IMX219-v${version}.bin"
DST_BIN_PATH="${DST_DIR}/${DST_BIN_NAME}"

DST_UPDATE_NAME="update-v${version}.zip"
DST_UPDATE_PATH="${DST_DIR}/${DST_UPDATE_NAME}"

echo
echo "Copying firmware bin..."
cp "$SRC_BIN" "$DST_BIN_PATH"
chmod 777 "$DST_BIN_PATH"

# ==========================================
# 差异化拷贝逻辑：厂测模式不拷贝 update.zip
# ==========================================
if [[ "$MODE_TYPE" == "formal" ]]; then
    if [ -f "$SRC_UPDATE_ZIP" ]; then
        echo "Copying update.zip..."
        cp "$SRC_UPDATE_ZIP" "$DST_UPDATE_PATH"
        chmod 777 "$DST_UPDATE_PATH"
    else
        echo "Warning: update.zip not found, skip."
    fi
else
    echo "Factory mode: skip copying update.zip."
fi

cd "$DST_DIR"

# ==========================================
# 打印提交信息
# ==========================================

# 去掉 /mnt/hwork，并转换为 Windows 路径分隔符
SHARE_BASE="${DST_BASE#/mnt/hwork}"
SHARE_BASE="${SHARE_BASE//\//\\}"

# 避免「版版」
if [[ "$DST_SUBDIR" =~ 版$ ]]; then
    DISPLAY_NAME="$DST_SUBDIR"
else
    DISPLAY_NAME="${DST_SUBDIR}版"
fi

# 构造前缀和标题
PREFIX=""
if [[ "$MODE_TYPE" == "factory" ]]; then
    PREFIX="厂测优先-"
fi

echo
echo "========================================"
echo "T32Pro ZN-${NET_TYPE}-IMX219 ${PREFIX}${DISPLAY_NAME} v${version} 已提交服务器 ，位置\\\\192.168.1.137\\hecsion${SHARE_BASE}\\${DST_SUBDIR}\\${DST_BIN_NAME}"
echo

if [[ "$MODE_TYPE" == "formal" ]]; then
    echo "更新内容："
    echo
    echo "对应的update包在\\\\192.168.1.137\\hecsion${SHARE_BASE}\\${DST_SUBDIR}\\${DST_UPDATE_NAME}"
else
    echo "更新内容："
    echo "(厂测模式无 update 包)"
fi

echo "========================================"

exec $SHELL
