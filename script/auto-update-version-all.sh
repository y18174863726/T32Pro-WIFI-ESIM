
#!/usr/bin/env bash
#
# auto-update-version.sh
# 功能：支持 WiFi/eSIM 双版本选择，自动化更新固件版本、配置 system.ini 及 rcS 脚本。
#
# 用法：
#   ./auto-update-version.sh                 # 全交互式：选网络 -> 选机型 -> 输版本号
#   ./auto-update-version.sh 2.4.2           # 仅给版本号，交互式选择网络和机型
#   ./auto-update-version.sh <网络> <机型序号> <版本号> # 免交互模式
#       网络: 1 (WiFi) 或 2 (eSIM)
#
set -e

# ========== 公共路径区 ==========
TARGET_DIR="Ingenic-SDK/resource/rootfs/zeratul/5.4.0/uclibc/system/bin"
SYSTEM_INI="Ingenic-SDK/resource/rootfs/zeratul/5.4.0/uclibc/rootfs_camera/etc/system.ini"
WEBRTC_INI="Ingenic-SDK/resource/rootfs/zeratul/5.4.0/uclibc/rootfs_camera/etc/webrtc_serno_file.ini"
UPDATE_SERNO_SH="Ingenic-SDK/resource/rootfs/zeratul/5.4.0/uclibc/rootfs_camera/usr/bin/update-serno-file.sh"
SYSTEM_BIN_DIR="Ingenic-SDK/resource/rootfs/zeratul/5.4.0/uclibc/system/bin"
ETC_DIR="Ingenic-SDK/resource/rootfs/zeratul/5.4.0/uclibc/rootfs_camera/etc"
RC_S_FILE="Ingenic-SDK/resource/rootfs/zeratul/5.4.0/uclibc/rootfs_camera/etc/init.d/rcS"
# ================================

# ========== 配置表 ==========
# 格式："配置名|网络类型|HLER_BASE_DIR|SUB_RECORD|PREFIX_AP"
PROFILES=(
    "lingyun-wifi|wifi|/mnt/hwork/E02-T32/hler/lingyun/T32Pro|false|Lingyun"
    "meiya-wifi|wifi|/mnt/hwork/E02-T32/hler/meiya-wifi/T32Pro|true|Qutewear"
    "oulin-wifi|wifi|/mnt/hwork/E02-T32/hler/oulin/T32Pro|true|OuLin"
    "Recordcam-wifi|wifi|/mnt/hwork/E02-T32/hler/meiya-wifi/T32Pro|true|Recordcam"
    "lingyun-esim|esim|/mnt/hwork/E02-T32/hler/lingyun-esim/T32Pro|false|Lingyun"
    "meiya-esim|esim|/mnt/hwork/E02-T32/hler/meiya-esim/T32Pro|true|Qutewear"
    "Recordcam-esim|esim|/mnt/hwork/E02-T32/hler/meiya-esim/T32Pro|true|Recordcam"
    "chongdong-esim|esim|/mnt/hwork/E02-T32/hler/chongdong/T32Pro|false|chongdong"
    "meisu-esim|esim|/mnt/hwork/E02-T32/hler/meisu-esim/T32Pro|false|meisu"
)
# ============================

# 打印网络类型选择
print_network_types() {
    echo
    echo "🌐 请选择网络类型："
    echo "  [1] WiFi 版本"
    echo "  [2] eSIM 版本"
}

# 根据网络类型打印机型列表
print_profiles_by_network() {
    local net_type="$1"
    echo
    echo "🧩 可选 [$net_type] 配置："
    local count=0
    for i in "${!PROFILES[@]}"; do
        IFS='|' read -r name net dir rec ap <<< "${PROFILES[$i]}"
        if [[ "$net" == "$net_type" ]]; then
            printf "  [%d] %-16s 目录=%s\n" "$((i+1))" "$name" "$dir"
            count=$((count+1))
        fi
    done
    if [[ $count -eq 0 ]]; then
        echo "  (该网络类型下暂无配置)"
    fi
}

# 解析配置
load_profile() {
    local idx="$1"
    local net_type="$2"
    if ! [[ "$idx" =~ ^[0-9]+$ ]] || (( idx < 1 || idx > ${#PROFILES[@]} )); then
        echo "❌ 无效配置序号: $idx"
        exit 1
    fi
    IFS='|' read -r CONFIG_NAME CONFIG_NET HLER_BASE_DIR SUB_RECORD PREFIX_AP <<< "${PROFILES[$((idx-1))]}"

    if [[ "$CONFIG_NET" != "$net_type" ]]; then
        echo "❌ 配置 [$CONFIG_NAME] 不属于 $net_type 类型！"
        exit 1
    fi
}

# ---------- 参数解析 ----------
NET_CHOICE=""
CHOICE=""
VERSION=""

if [[ $# -eq 3 ]]; then
    NET_CHOICE="$1"
    CHOICE="$2"
    VERSION="$3"
elif [[ $# -eq 1 ]]; then
    VERSION="$1"
elif [[ $# -ne 0 ]]; then
    echo "用法: $0 [网络类型(1/2)] [配置序号] <版本号>"
    exit 1
fi

# ---------- 第一步：选择网络类型 ----------
if [[ -z "$NET_CHOICE" ]]; then
    print_network_types
    read -rp "👉 请输入网络类型序号 (1/2): " NET_CHOICE
fi

NET_TYPE=""
if [[ "$NET_CHOICE" == "1" ]]; then
    NET_TYPE="wifi"
elif [[ "$NET_CHOICE" == "2" ]]; then
    NET_TYPE="esim"
else
    echo "❌ 无效的网络类型序号"
    exit 1
fi

# ---------- 第二步：选择机型配置 ----------
if [[ -z "$CHOICE" ]]; then
    print_profiles_by_network "$NET_TYPE"
    read -rp "👉 请选择配置序号: " CHOICE
fi

load_profile "$CHOICE" "$NET_TYPE"

echo
echo "🚀 当前配置: [$NET_TYPE] $CONFIG_NAME"
echo "   HLER_BASE_DIR           = $HLER_BASE_DIR"
echo "   enable_sub_record       = $SUB_RECORD"
echo "   Prefix_AP               = $PREFIX_AP"

# ---------- 第三步：输入版本号 ----------
if [[ -z "$VERSION" ]]; then
    read -rp "👉 请输入版本号（例如 2.4.2）: " VERSION
fi
if [[ -z "$VERSION" ]]; then
    echo "❌ 版本号不能为空"
    exit 1
fi

# ========== 执行文件拷贝与软链接 ==========
echo
echo "🔍 在 $HLER_BASE_DIR 中查找 hler_daemon_v${VERSION}* ..."
mapfile -t files < <(ls -1 "${HLER_BASE_DIR}/hler_daemon_v${VERSION}"* 2>/dev/null)

if [[ ${#files[@]} -eq 0 ]]; then
    echo "❌ 未找到匹配的 hler_daemon_v${VERSION}* 文件"
    exit 1
fi

echo "📄 找到以下文件："
for i in "${!files[@]}"; do
    echo "  [$((i+1))] ${files[$i]}"
done

read -rp "👉 请选择文件编号: " file_choice
if ! [[ "$file_choice" =~ ^[0-9]+$ ]] || (( file_choice < 1 || file_choice > ${#files[@]} )); then
    echo "❌ 无效选择"
    exit 1
fi

SELECTED_FILE="${files[$((file_choice-1))]}"
SELECTED_NAME="$(basename "$SELECTED_FILE")"

echo "✅ 已选择: $SELECTED_NAME"
echo "🧹 清理 $TARGET_DIR 中的 hler_daemon* ..."
rm -f "${TARGET_DIR}/hler_daemon"*
mkdir -p "$TARGET_DIR"

echo "📦 复制 $SELECTED_NAME -> $TARGET_DIR/"
cp "$SELECTED_FILE" "$TARGET_DIR/$SELECTED_NAME"
ln -sfn "$SELECTED_NAME" "${TARGET_DIR}/hler_daemon"
chmod 777 "$TARGET_DIR/$SELECTED_NAME"
chmod 777 "$TARGET_DIR/hler_daemon"

# ========== 拷贝 .version 文件 ==========
echo "🧹 清理 $ETC_DIR 中的旧 *.version 文件 ..."
rm -f "${ETC_DIR}"/*.version

VERSION_FILE="${HLER_BASE_DIR}/${SELECTED_NAME}.version"
if [[ -f "$VERSION_FILE" ]]; then
    echo "📦 复制 ${SELECTED_NAME}.version -> $ETC_DIR/"
    cp "$VERSION_FILE" "${ETC_DIR}/${SELECTED_NAME}.version"
else
    echo "⚠  未找到 ${SELECTED_NAME}.version 文件，跳过"
fi

# ========== 修改 webrtc_serno_file.ini ==========
if [[ -f "$WEBRTC_INI" ]]; then
    echo "📝 修改 $WEBRTC_INI 中的 enable_sub_record 为 ${SUB_RECORD} ..."
    sed -i "s/^enable_sub_record=.*/enable_sub_record=${SUB_RECORD}/" "$WEBRTC_INI"
    chmod 777 "$WEBRTC_INI"
else
    echo "⚠  未找到 $WEBRTC_INI，跳过"
fi

# ========== 修改 update-serno-file.sh ==========
if [[ -f "$UPDATE_SERNO_SH" ]]; then
    echo "📝 修改 $UPDATE_SERNO_SH 中的 FORCE_ENABLE_SUB_RECORD 为 ${SUB_RECORD} ..."
    sed -i "s/^FORCE_ENABLE_SUB_RECORD=.*/FORCE_ENABLE_SUB_RECORD=${SUB_RECORD}/" "$UPDATE_SERNO_SH"
else
    echo "⚠  未找到 $UPDATE_SERNO_SH，跳过"
fi

# ========== 拷贝 file_catalog_agent ==========
echo "🔍 在 $HLER_BASE_DIR 中查找 file_catalog_agent-* ..."
mapfile -t agent_files < <(ls -1 "${HLER_BASE_DIR}/file_catalog_agent-"* 2>/dev/null)

if [[ ${#agent_files[@]} -gt 0 ]]; then
    max_seq=-1
    max_file=""
    for f in "${agent_files[@]}"; do
        base="$(basename "$f")"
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
    fi
fi

# ========== 修改 system.ini ==========
if [[ ! -f "$SYSTEM_INI" ]]; then
    echo "❌ 未找到 $SYSTEM_INI"
    exit 1
fi

echo "📝 修改 $SYSTEM_INI (网络类型: $NET_TYPE)..."
sed -i "s/^Version=.*/Version=v${VERSION}/" "$SYSTEM_INI"
sed -i "s/^Hardware=.*/Hardware=v${VERSION}/" "$SYSTEM_INI"
sed -i "s/^Prefix_AP=.*/Prefix_AP=${PREFIX_AP}/" "$SYSTEM_INI"

if [[ "$NET_TYPE" == "wifi" ]]; then
    sed -i "s/^Name=.*/Name=E02-ZNPRO-IMX219/" "$SYSTEM_INI"
    sed -i "s/^Support_WiFi=.*/Support_WiFi=true/" "$SYSTEM_INI"
    sed -i "s/^Support_eSIM=.*/Support_eSIM=false/" "$SYSTEM_INI"
else
    sed -i "s/^Name=.*/Name=ESIM-ZNPRO-IMX219/" "$SYSTEM_INI"
    sed -i "s/^Support_WiFi=.*/Support_WiFi=false/" "$SYSTEM_INI"
    sed -i "s/^Support_eSIM=.*/Support_eSIM=true/" "$SYSTEM_INI"
fi
echo "✅ system.ini 更新完成"

# ========== 修改 rcS 脚本 (4G/OTG 逻辑) ==========
if [[ -f "$RC_S_FILE" ]]; then
    echo "📝 修改 $RC_S_FILE 中的 4G/OTG 逻辑 (网络类型: $NET_TYPE)..."

    # 1. 先清理可能存在的旧注释，恢复成纯净代码块 (防止多次执行导致 ####)
    # 匹配包含关键字的行，去掉行首的 # 和空格
    sed -i '/if \[ ! -d \/config\/otg \]; then/,/fi/s/^#[[:space:]]*//' "$RC_S_FILE"

    # 2. 根据网络类型执行注释或保持启用
    if [[ "$NET_TYPE" == "wifi" ]]; then
        echo "   -> WiFi 模式：注释掉 4G/OTG 逻辑块..."
        # 在 if 到 fi 的范围内，给每一行加上 # 注释
        sed -i '/if \[ ! -d \/config\/otg \]; then/,/fi/s/^/#/' "$RC_S_FILE"
    else
        echo "   -> eSIM 模式：确保 4G/OTG 逻辑块已启用（无注释）..."
        # 上面第一步已经去掉了注释，这里无需额外操作，保持原样即可
    fi
    echo "✅ rcS 脚本更新完成"
else
    echo "⚠  未找到 $RC_S_FILE，跳过 rcS 修改"
fi

echo
echo "🎉 全部完成！"
