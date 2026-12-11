#!/usr/bin/env bash

set -e

# ========== 配置区 ==========
HLER_BASE_DIR="/mnt/hwork/E02-T32/hler/meiya-wifi/T32Pro"
TARGET_DIR="Ingenic-SDK/resource/rootfs/zeratul/5.4.0/uclibc/system/bin"
SYSTEM_INI="Ingenic-SDK/resource/rootfs/zeratul/5.4.0/uclibc/rootfs_camera/etc/system.ini"
WEBRTC_INI="Ingenic-SDK/resource/rootfs/zeratul/5.4.0/uclibc/rootfs_camera/etc/webrtc_serno_file.ini"
UPDATE_SERNO_SH="Ingenic-SDK/resource/rootfs/zeratul/5.4.0/uclibc/rootfs_camera/usr/bin/update-serno-file.sh"
SYSTEM_BIN_DIR="Ingenic-SDK/resource/rootfs/zeratul/5.4.0/uclibc/system/bin"
ETC_DIR="Ingenic-SDK/resource/rootfs/zeratul/5.4.0/uclibc/rootfs_camera/etc"
# ============================

if [[ $# -ne 1 ]]; then
    echo "用法: $0 <版本号，例如 2.4.2>"
    exit 1
fi

VERSION="$1"

echo "🔍 在 $HLER_BASE_DIR 中查找 hler_daemon_v${VERSION}* ..."

# 查找匹配文件
mapfile -t files < <(ls -1 "${HLER_BASE_DIR}/hler_daemon_v${VERSION}"* 2>/dev/null)

if [[ ${#files[@]} -eq 0 ]]; then
    echo "❌ 未找到匹配的 hler_daemon_v${VERSION}* 文件"
    exit 1
fi

# 显示文件列表
echo
echo "📄 找到以下文件："
for i in "${!files[@]}"; do
    echo "  [$((i+1))] ${files[$i]}"
done

# 用户选择
echo
read -rp "👉 请选择文件编号: " choice

if ! [[ "$choice" =~ ^[0-9]+$ ]] || (( choice < 1 || choice > ${#files[@]} )); then
    echo "❌ 无效选择"
    exit 1
fi

SELECTED_FILE="${files[$((choice-1))]}"
SELECTED_NAME="$(basename "$SELECTED_FILE")"

echo
echo "✅ 已选择: $SELECTED_NAME"

# 删除旧文件
echo "🧹 清理 $TARGET_DIR 中的 hler_daemon* ..."
rm -f "${TARGET_DIR}/hler_daemon"*
mkdir -p "$TARGET_DIR"

# 复制文件
echo "📦 复制 $SELECTED_NAME -> $TARGET_DIR/"
cp "$SELECTED_FILE" "$TARGET_DIR/$SELECTED_NAME"

# 创建软链接
ln -sfn "$SELECTED_NAME" "${TARGET_DIR}/hler_daemon"

# 赋权
chmod 777 "$TARGET_DIR/$SELECTED_NAME"
chmod 777 "$TARGET_DIR/hler_daemon"

echo "✅ 文件与软链接权限已设置为 777"

# ========== 新增：拷贝 .version 文件 ==========
echo "🧹 清理 $ETC_DIR 中的旧 *.version 文件 ..."
rm -f "${ETC_DIR}"/*.version

VERSION_FILE="${HLER_BASE_DIR}/${SELECTED_NAME}.version"
if [[ -f "$VERSION_FILE" ]]; then
    echo "📦 复制 ${SELECTED_NAME}.version -> $ETC_DIR/"
    cp "$VERSION_FILE" "${ETC_DIR}/${SELECTED_NAME}.version"
    echo "✅ .version 文件已拷贝"
else
    echo "⚠️  未找到 ${SELECTED_NAME}.version 文件，跳过"
fi

# ========== 新增：修改 webrtc_serno_file.ini ==========
if [[ -f "$WEBRTC_INI" ]]; then
    echo "📝 修改 $WEBRTC_INI 中的 enable_sub_record 为 true ..."
    sed -i 's/^enable_sub_record=.*/enable_sub_record=true/' "$WEBRTC_INI"
    chmod 777 "$WEBRTC_INI"
    echo "✅ enable_sub_record 已更新为 true，权限已设置为 777"
    echo
    echo "📄 webrtc_serno_file.ini 内容："
    cat "$WEBRTC_INI"
else
    echo "⚠️  未找到 $WEBRTC_INI，跳过"
fi

# ========== 新增：修改 update-serno-file.sh ==========
if [[ -f "$UPDATE_SERNO_SH" ]]; then
    echo "📝 修改 $UPDATE_SERNO_SH 中的 FORCE_ENABLE_SUB_RECORD 为 true ..."
    sed -i 's/^FORCE_ENABLE_SUB_RECORD=.*/FORCE_ENABLE_SUB_RECORD=true/' "$UPDATE_SERNO_SH"
    echo "✅ FORCE_ENABLE_SUB_RECORD 已更新为 true"
else
    echo "⚠️  未找到 $UPDATE_SERNO_SH，跳过"
fi

# ========== 新增：拷贝 file_catalog_agent 最大序号版本 ==========
echo "🔍 在 $HLER_BASE_DIR 中查找 file_catalog_agent-* ..."
mapfile -t agent_files < <(ls -1 "${HLER_BASE_DIR}/file_catalog_agent-"* 2>/dev/null)

if [[ ${#agent_files[@]} -gt 0 ]]; then
    # 提取每个文件名的序号部分，找到最大值
    max_seq=-1
    max_file=""
    for f in "${agent_files[@]}"; do
        base="$(basename "$f")"
        # 假设文件名为 file_catalog_agent-<数字>，提取数字部分
        seq="${base#file_catalog_agent-}"
        if [[ "$seq" =~ ^[0-9]+$ ]] && (( seq > max_seq )); then
            max_seq=$seq
            max_file="$f"
        fi
    done

    if [[ -n "$max_file" ]]; then
        echo "📦 找到最大序号文件: $(basename "$max_file") (序号: $max_seq)"
        mkdir -p "$SYSTEM_BIN_DIR"
        cp "$max_file" "${SYSTEM_BIN_DIR}/file_catalog_agent"
        chmod 777 "${SYSTEM_BIN_DIR}/file_catalog_agent"
        echo "✅ file_catalog_agent 已拷贝到 $SYSTEM_BIN_DIR/，权限已设置为 777"
    else
        echo "⚠️  未找到有效序号的 file_catalog_agent 文件，跳过"
    fi
else
    echo "⚠️  未找到 file_catalog_agent-* 文件，跳过"
fi

# 修改 system.ini
if [[ ! -f "$SYSTEM_INI" ]]; then
    echo "❌ 未找到 $SYSTEM_INI"
    exit 1
fi

echo "📝 修改 $SYSTEM_INI 中的 Firmware 版本信息..."

sed -i "s/^Version=.*/Version=v${VERSION}/" "$SYSTEM_INI"
sed -i "s/^Hardware=.*/Hardware=v${VERSION}/" "$SYSTEM_INI"

echo "✅ Version 和 Hardware 已更新为 v${VERSION}"

echo
echo "🎉 全部完成！"

