#!/bin/bash

set -e

# 1. 自动切换到脚本所在的上一级目录（工程根目录）
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

echo "🚀 正在进入工程根目录: $PROJECT_ROOT"
cd "$PROJECT_ROOT"

# 0. 先设置 Tassadar 环境
echo "========================================"
echo "⚙️  正在设置 Tassadar 编译环境..."
echo "========================================"
source ./script/set-e02proenv.sh

# 2. 开始生成固件
echo "========================================"
echo "📦 [1/4] 正在编译 rootfs..."
echo "========================================"
./build/zeratul/build_camera_rootfs.sh

echo "⏳ sleep(1)..."
sleep 1

echo "========================================"
echo "📦 [2/4] 正在编译 system..."
echo "========================================"
./build/zeratul/build_camera_system.sh

echo "⏳ sleep(1)..."
sleep 1

echo "========================================"
echo "📦 [3/4] 正在编译 all..."
echo "========================================"
./build/zeratul/build_camera_all.sh

echo "✅ 固件生成完成！"

echo "⏳ sleep(1)..."
sleep 1

# 3. 生成 OTA 升级包
echo "========================================"
echo "🧹 [4/4] 正在清理旧的 OTA 升级包..."
echo "========================================"
rm -rf out/camera/update.zip

echo "⏳ sleep(1)..."
sleep 1


echo "========================================"
echo "📦 正在生成 OTA 升级包..."
echo "========================================"
./build/zeratul/make_update.sh

echo "✅ OTA 升级包生成完成！"
echo "========================================"
echo "🎉 全部编译任务已成功完成！"
echo "========================================"
