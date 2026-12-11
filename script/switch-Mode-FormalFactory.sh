#!/usr/bin/env bash

set -e

# ========== 配置区 ==========
RCS_FILE="Ingenic-SDK/resource/rootfs/zeratul/5.4.0/uclibc/rootfs_camera/etc/init.d/rcS"
APP_INIT_FILE="Ingenic-SDK/resource/rootfs/zeratul/5.4.0/uclibc/rootfs_camera/etc/app_init.sh"
# ============================

# 检查文件是否存在
if [[ ! -f "$RCS_FILE" ]]; then
    echo "❌ 未找到 $RCS_FILE"
    exit 1
fi

if [[ ! -f "$APP_INIT_FILE" ]]; then
    echo "❌ 未找到 $APP_INIT_FILE"
    exit 1
fi

echo "请选择启动模式："
echo "  1) 不更改（默认）"
echo "  2) 正常模式（elif [ ! -d /config/adb ]）"
echo "  3) 厂测模式（elif [ -d /config/adb ]）"
echo
read -rp "👉 请输入选项 (1/2/3，默认1): " choice

# 默认值为 1（不更改）
choice="${choice:-1}"

case "$choice" in
    1)
        echo "✅ 选择不更改，脚本退出"
        exit 0
        ;;
    2)
        echo "📝 设置为【正常模式】..."
        RCS_PATTERN='elif \[ ! -d /config/adb \]'
        APP_INIT_PATTERN='elif \[ ! -d /config/adb \]'
        ;;
    3)
        echo "📝 设置为【厂测模式】..."
        RCS_PATTERN='elif \[ -d /config/adb \]'
        APP_INIT_PATTERN='elif \[ -d /config/adb \]'
        ;;
    *)
        echo "❌ 无效选项，请输入 1、2 或 3"
        exit 1
        ;;
esac

# ========== 修改 rcS ==========
echo "📝 修改 $RCS_FILE ..."
# 匹配 rcS 中的目标行并替换
sed -i "s/elif \[ ! -d \/config\/adb \]/elif [ -d \/config\/adb ]/g" "$RCS_FILE"
sed -i "s/elif \[ -d \/config\/adb \]/elif [ -d \/config\/adb ]/g" "$RCS_FILE"

# 根据选择决定最终写入的内容
if [[ "$choice" == "2" ]]; then
    # 正常模式：确保是 ! -d
    sed -i 's/elif \[ -d \/config\/adb \]/elif [ ! -d \/config\/adb ]/g' "$RCS_FILE"
fi

echo "✅ rcS 已更新"

# ========== 修改 app_init.sh ==========
echo "📝 修改 $APP_INIT_FILE ..."
if [[ "$choice" == "2" ]]; then
    # 正常模式：确保是 ! -d
    sed -i 's/elif \[ -d \/config\/adb \]/elif [ ! -d \/config\/adb ]/g' "$APP_INIT_FILE"
elif [[ "$choice" == "3" ]]; then
    # 厂测模式：确保是 -d（去掉 !）
    sed -i 's/elif \[ ! -d \/config\/adb \]/elif [ -d \/config\/adb ]/g' "$APP_INIT_FILE"
fi

echo "✅ app_init.sh 已更新"

echo
echo "🎉 全部完成！"
