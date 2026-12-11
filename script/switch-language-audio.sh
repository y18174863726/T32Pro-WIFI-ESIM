
#!/bin/bash

# 基础目录（脚本所在目录）
BASE_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

# 目标音频目录
TARGET_DIR="${BASE_DIR}/Ingenic-SDK/resource/rootfs/zeratul/5.4.0/uclibc/system/bin/audio"

# 语言目录
CHINESE_DIR="${BASE_DIR}/script/chinese"
ENGLISH_DIR="${BASE_DIR}/script/english"

# 音频格式
AUDIO_EXT="wav mp3 aac flac"

echo "===================================="
echo " Audio Language Switcher"
echo "===================================="
echo "[1] chinese"
echo "[2] english"
echo "===================================="
read -rp "Please select [1/2, Enter to skip]: " choice

case "$choice" in
    1)
        BASE_LANG_DIR="$CHINESE_DIR"
        LANG_NAME="Chinese"
        ;;
    2)
        BASE_LANG_DIR="$ENGLISH_DIR"
        LANG_NAME="English"
        ;;
    "")
        echo "No selection, skip."
        exit 0
        ;;
    *)
        echo "Invalid selection, exit."
        exit 1
        ;;
esac

# 新增：二级菜单选择模块 (wifi / esim)
echo "===================================="
echo " Select Module"
echo "===================================="
echo "[1] wifi"
echo "[2] esim"
echo "===================================="
read -rp "Please select [1/2, Enter to skip]: " sub_choice

case "$sub_choice" in
    1)
        MODULE_NAME="wifi"
        ;;
    2)
        MODULE_NAME="esim"
        ;;
    "")
        echo "No module selected, skip."
        exit 0
        ;;
    *)
        echo "Invalid module selection, exit."
        exit 1
        ;;
esac

# 拼接最终的源目录
SRC_DIR="${BASE_LANG_DIR}/${MODULE_NAME}"

# 检查源目录
if [ ! -d "$SRC_DIR" ]; then
    echo "Error: source directory does not exist: $SRC_DIR"
    exit 1
fi

# 检查目标目录
if [ ! -d "$TARGET_DIR" ]; then
    echo "Error: target directory does not exist: $TARGET_DIR"
    exit 1
fi

echo "Selected language: $LANG_NAME"
echo "Selected module  : $MODULE_NAME"
echo "Source dir : $SRC_DIR"
echo "Target dir : $TARGET_DIR"

# 删除目标目录中的音频文件
echo "Removing existing audio files..."
for ext in $AUDIO_EXT; do
    rm -f "${TARGET_DIR}"/*."${ext}" 2>/dev/null
done

# 复制新音频文件
echo "Copying $LANG_NAME $MODULE_NAME audio files..."
COPIED=0
for ext in $AUDIO_EXT; do
    if ls "${SRC_DIR}"/*."${ext}" >/dev/null 2>&1; then
        cp "${SRC_DIR}"/*."${ext}" "${TARGET_DIR}/"
        COPIED=1
    fi
done

if [ "$COPIED" -eq 0 ]; then
    echo "Warning: no audio files found in $SRC_DIR"
fi

# 修改权限为 777
echo "Setting permission to 777 for audio files..."
for ext in $AUDIO_EXT; do
    if ls "${TARGET_DIR}"/*."${ext}" >/dev/null 2>&1; then
        chmod 777 "${TARGET_DIR}"/*."${ext}"
    fi
done

echo "Done. Audio files switched to $LANG_NAME ($MODULE_NAME) and chmod 777 applied."
