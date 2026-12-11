#!/bin/bash

# 检查aes_tool是否存在（只有uImage和uboot加密需要）
check_aes_tool() {
    if [ ! -f "./aes_tool" ]; then
        echo "请先编译: ./build.sh"
        echo "需要aes_tool进行uImage/uboot加密"
        exit 1
    fi
}

echo "请选择加密类型:"
echo "1) uImage/文件加密"
echo "2) uboot加密"
echo "3) rootfs(squashfs)加密"
read -p "选择 (1/2/3): " file_type

if [ "$file_type" = "1" ]; then
    mode="0"
    default_input="uImage"
    enc_mode_selectable=true
    check_aes_tool
elif [ "$file_type" = "2" ]; then
    mode="1"
    default_input="u-boot-with-spl.bin"
    default_spl_kb="26"
    enc_mode_selectable=true
    check_aes_tool
elif [ "$file_type" = "3" ]; then
    mode="2"                    # rootfs模式
    enc_mode_selectable=true    # rootfs支持ECB和CBC
    default_input="root-uclibc-toolchain540-r337-mxu2-cve2.squashfs"
else
    exit 1
fi

# ========== 输入文件设置 ==========
if [ "$mode" = "0" ]; then
    default_input="uImage"
elif [ "$mode" = "1" ]; then
    default_input="u-boot-with-spl.bin"
elif [ "$mode" = "2" ]; then
    default_input="root-uclibc-toolchain540-r337-mxu2-cve2.squashfs"
fi

read -p "输入文件 [默认: $default_input]: " input_file
input_file=${input_file:-$default_input}

if [ ! -f "$input_file" ]; then
    echo "文件不存在: $input_file"
    exit 1
fi

file_size=$(stat -c%s "$input_file")
echo "文件大小: $file_size 字节"

# 获取文件名（用于生成默认输出文件名）
input_basename=$(basename "$input_file")

# 选择加密模式
if [ "$enc_mode_selectable" = true ]; then
    echo "1) ECB"
    echo "2) CBC"
    read -p "选择 (1/2) [默认CBC]: " enc_choice

    if [ "$enc_choice" = "1" ]; then
        enc_mode="ecb"
    else
        enc_mode="cbc"
    fi
fi

# rootfs默认输出文件名
if [ "$mode" = "2" ]; then
    if [ "$enc_mode" = "ecb" ]; then
        default_output="${input_basename%.*}_ecb_enc.img"
    else
        default_output="${input_basename%.*}_cbc_enc.img"
    fi
fi

# ========== 输出文件设置 ==========
if [ "$mode" = "0" ] || [ "$mode" = "1" ]; then
    default_output="${input_basename%.*}_${enc_mode}_enc.bin"
fi

read -p "输出文件 [默认: $default_output]: " output_file
output_file=${output_file:-$default_output}

if [ "$output_file" = "$input_file" ]; then
    echo "错误: 输出文件名不能与输入文件相同"
    exit 1
fi

# ========== 密钥设置（所有模式都需要） ==========
echo "请选择密钥位数:"
echo "1) 128bit 密钥 "
echo "2) 256bit 密钥 "
read -p "选择 (1/2) [默认256bit]: " key_len_choice

if [ "$key_len_choice" = "1" ]; then
    key_length=128
    default_key="00000000000000000000000000000000"
    key_hex_length=32
    if [ "$enc_mode" = "ecb" ]; then
        openssl_cipher="aes-128-ecb"
    else
        openssl_cipher="aes-128-cbc"
    fi
else
    key_length=256
    default_key="0000000000000000000000000000000000000000000000000000000000000000"
    key_hex_length=64
    if [ "$enc_mode" = "ecb" ]; then
        openssl_cipher="aes-256-ecb"
    else
        openssl_cipher="aes-256-cbc"
    fi
fi

read -p "密钥 (十六进制) [默认全0]: " key
key=${key:-$default_key}

# 检查密钥格式和长度
if [ ${#key} -ne $key_hex_length ]; then
    echo "错误: ${key_length}bit 密钥需要${key_hex_length}个十六进制字符"
    echo "当前输入: ${#key} 个字符"
    exit 1
fi

if ! [[ "$key" =~ ^[0-9a-fA-F]+$ ]]; then
    echo "错误: 密钥包含非十六进制字符"
    exit 1
fi

# ========== IV设置（CBC模式需要） ==========
if [ "$enc_mode" = "cbc" ]; then
    default_iv="99fc312e1c2be2292e008f259d0162eb"
    read -p "IV (十六进制) [默认: $default_iv]: " iv
    iv=${iv:-$default_iv}

    if [ ${#iv} -ne 32 ]; then
        echo "错误: IV必须是32个十六进制字符"
        exit 1
    fi

    if ! [[ "$iv" =~ ^[0-9a-fA-F]+$ ]]; then
        echo "错误: IV包含非十六进制字符"
        exit 1
    fi
fi

# ========== SPL大小设置（只有uboot模式需要） ==========
if [ "$mode" = "1" ]; then
    read -p "SPL大小(KB) [默认: $default_spl_kb]: " spl_kb
    spl_kb=${spl_kb:-$default_spl_kb}
    spl_bytes=$((spl_kb * 1024))

    if [ $spl_bytes -gt $file_size ]; then
        echo "错误: SPL大小 ($spl_bytes 字节) 大于文件大小 ($file_size 字节)"
        exit 1
    fi
fi

# ========== 显示配置信息 ==========
echo ""
echo "========== 加密配置 =========="
if [ "$mode" = "0" ]; then
    echo "文件类型: uImage/文件加密"
elif [ "$mode" = "1" ]; then
    echo "文件类型: uboot加密"
elif [ "$mode" = "2" ]; then
    echo "文件类型: rootfs(squashfs)加密"
fi
echo "输入文件: $input_file"
echo "文件大小: $file_size 字节"
echo "输出文件: $output_file"
echo "加密模式: ${enc_mode^^}"
echo "密钥长度: ${key_length}位"
echo "密钥: $key"

if [ "$mode" = "1" ]; then
    echo "SPL大小: $spl_bytes 字节 (${spl_kb}KB)"
fi

if [ "$enc_mode" = "cbc" ]; then
    echo "IV: $iv"
fi

if [ "$mode" = "2" ]; then
    echo "加密工具: OpenSSL ($openssl_cipher)"
    echo "填充模式: 无填充 (-nopad)"
    # 检查文件大小是否为16字节的倍数
    remainder=$((file_size % 16))
    if [ $remainder -ne 0 ]; then
        echo "⚠ 警告: 文件大小不是16字节的倍数"
        echo "       当前大小: $file_size 字节"
        echo "       需要对齐到: $((file_size + (16 - remainder))) 字节"
    fi
fi
echo "=============================="

read -p "确认开始加密？ (y/n): " confirm
if [ "$confirm" != "y" ] && [ "$confirm" != "Y" ]; then
    echo "取消加密"
    exit 0
fi

# ========== 执行加密 ==========
echo ""
echo "开始加密..."

if [ "$mode" = "0" ]; then
    # uImage/文件加密
    if [ "$enc_mode" = "ecb" ]; then
        ./aes_tool 0 ecb "$key" "$input_file" "$output_file"
    else
        ./aes_tool 0 cbc "$key" "$iv" "$input_file" "$output_file"
    fi

elif [ "$mode" = "1" ]; then
    # uboot加密
    if [ "$enc_mode" = "ecb" ]; then
        ./aes_tool 1 ecb "$key" "$input_file" "$output_file" "$spl_kb"
    else
        ./aes_tool 1 cbc "$key" "$iv" "$input_file" "$output_file" "$spl_kb"
    fi

elif [ "$mode" = "2" ]; then
    # rootfs加密

    # 检查文件大小是否为16字节的倍数
    remainder=$((file_size % 16))
    if [ $remainder -ne 0 ]; then
        echo "⚠ 警告: 文件大小($file_size字节)不是16字节的倍数"
        echo "建议先处理文件对齐，否则可能加密失败"
        read -p "继续加密？(y/n): " continue_enc
        if [ "$continue_enc" != "y" ] && [ "$continue_enc" != "Y" ]; then
            echo "取消加密"
            exit 0
        fi
    fi

    # 清理旧文件
    rm -f "$output_file"

    if [ "$enc_mode" = "cbc" ]; then
        temp_dir=$(mktemp -d -p /dev/shm)
        temp_endian=$(mktemp -p /dev/shm)

        chunk_size=4096
        total_chunks=$(( (file_size + chunk_size - 1) / chunk_size ))
        nproc=$(nproc 2>/dev/null || echo 4)
        [ $nproc -gt 8 ] && nproc=8

        dd if="$input_file" bs=4096 conv=sync 2>/dev/null | \
            split -b 4096 - "$temp_dir/chunk_"

        encrypt_chunk() {
            local chunk_file="$1"
            local enc_file="${chunk_file}.enc"
            openssl enc -${openssl_cipher} \
                -in "$chunk_file" \
                -out "$enc_file" \
                -K "$key" \
                -iv "$iv" \
                -nopad \
                -nosalt 2>/dev/null || echo "ERROR:$chunk_file" >&2
        }
        export -f encrypt_chunk
        export openssl_cipher key iv

        ls -1 "$temp_dir"/chunk_* 2>/dev/null | xargs -P "$nproc" -I{} bash -c 'encrypt_chunk "$@"' _ {}

        if ls "$temp_dir"/*.enc 2>/dev/null | grep -q ERROR; then
            echo "错误: 部分块加密失败"
            rm -rf "$temp_dir" "$temp_endian"
            exit 1
        fi

        for f in "$temp_dir"/chunk_*.enc; do
            [ -f "$f" ] && cat "$f" >> "$temp_endian"
        done

        temp_final=$(mktemp -p /dev/shm)
        if command -v perl >/dev/null 2>&1; then
            perl -e 'binmode(STDIN); binmode(STDOUT); while(read(STDIN,$b,4)){print scalar(reverse($b))}' < "$temp_endian" > "$temp_final"
        else
            echo "错误: 需要perl进行大端转换"
            rm -rf "$temp_dir" "$temp_endian" "$temp_final"
            exit 1
        fi

        # 写入头部: 4字节size + 16字节IV
        printf "$(printf '\\x%02x\\x%02x\\x%02x\\x%02x' \
            $((file_size >> 24 & 0xff)) \
            $((file_size >> 16 & 0xff)) \
            $((file_size >> 8 & 0xff)) \
            $((file_size & 0xff)))" > "$output_file"
        echo "$iv" | xxd -r -p >> "$output_file"
        cat "$temp_final" >> "$output_file"
        rm -rf "$temp_dir" "$temp_endian" "$temp_final"

        ENC_SIZE=$(stat -c%s "$output_file")
        echo ""
        echo "Input size: $file_size bytes"
        echo "Output size: $ENC_SIZE bytes"
        echo "pass"
    else
        temp_ecb=$(mktemp)
        openssl enc -${openssl_cipher} \
            -in "$input_file" \
            -out "$temp_ecb" \
            -K "$key" \
            -nopad \
            -nosalt

        if [ $? -ne 0 ]; then
            echo "错误: OpenSSL ECB加密失败"
            echo "请检查:"
            echo "1. openssl version"
            echo "2. 文件大小是否为16字节的倍数"
            echo "3. 密钥格式是否正确"
            rm -f "$temp_ecb"
            exit 1
        fi

        printf "$(printf '\\x%02x\\x%02x\\x%02x\\x%02x' \
            $((file_size >> 24 & 0xff)) \
            $((file_size >> 16 & 0xff)) \
            $((file_size >> 8 & 0xff)) \
            $((file_size & 0xff)))" > "$output_file"
        cat "$temp_ecb" >> "$output_file"
        rm -f "$temp_ecb"

        ENC_SIZE=$(stat -c%s "$output_file")
        echo ""
        echo "Input size: $file_size bytes"
        echo "Output size: $ENC_SIZE bytes"
        echo "pass"
    fi
fi


echo ""
echo "加密完成"
