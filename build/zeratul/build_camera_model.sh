#!/bin/bash

# Please SET ZRT_ENV_MODEL_PATH !
# AND put model files in ZRT_ENV_MODEL_PATH and update MODEL_SOURCE_FILES below.
# 请设置 ZRT_ENV_MODEL_PATH 环境变量，并将模型文件放在该目录下，同时更新下面的 MODEL_SOURCE_FILES 列表。
ZRT_ENV_MODEL_PATH=${ZRT_ENV_MODEL_PATH:-}

MODEL_SOURCE_FILES=(
    "sample_detection.mgk"
    "sample_alignment.mgk"
    "sample_live2i.mgk"
    "sample_hand_detector.mgk"
)


# 如果不知道含义以及影响， 以下内容请勿更改
# Model format version: 1.1.1 (version[3] is reserved and set to 0)
#
# C layout written by this script:
#
# #define MODEL_MAGIC "__MODEL_"
# #define MODEL_NAME_LEN 32
# #define MAX_MODEL_NUM 511
# #define MODEL_HEADER_LEN (32 * 1024)
# typedef struct __attribute__((packed)) {
#     char name[MODEL_NAME_LEN];
#     uint32_t offset;
#     uint32_t size;
#     uint32_t crc32;
#     uint32_t compress_type; /* 0: none, 1: jzlzma */
#     uint32_t reserved[4];
# } ModelEntry; /* 64 bytes */
# typedef struct __attribute__((packed)) {
#     char magic[8];
#     uint8_t version[4]; /* {1, 1, 1, 0} */
#     uint32_t model_count;
#     uint32_t crc32_for_lists;
#     uint32_t reserved[11];
#     ModelEntry models[]; /* starts at offset 64 */
# } ModelHeader;
#

if [ -f .env ]; then
    source .env
    source ${ZRT_ENV_BUILD_DIR}/logger_info.sh
else
    echo -e "\033[31m"[ERROR]Please run source at top of zeratul project"\033[0m"
    exit 1
fi

# set -ex
logger_info normal_info "build camera model"


if [ -z "${ZRT_ENV_OUT_CAMERA_DIR:-}" ]; then
    echo -e "\033[31m[ERROR]ZRT_ENV_OUT_CAMERA_DIR is not set\033[0m" >&2
    exit 1
fi

if [ ! -d "${ZRT_ENV_OUT_CAMERA_DIR}" ]; then
    mkdir -p "${ZRT_ENV_OUT_CAMERA_DIR}"
fi

if [ -z "${ZRT_ENV_MODEL_PATH:-}" ] || [ ! -d "${ZRT_ENV_MODEL_PATH}" ]; then
    echo -e "\033[31m[ERROR]ZRT_ENV_MODEL_PATH is missing or is not a directory: ${ZRT_ENV_MODEL_PATH:-<unset>}\033[0m" >&2
    exit 1
fi

HEADER_SIZE=32768 #32k
MODEL_NAME_LEN=32
MAX_MODEL_NUM=511
MODEL_ENTRY_SIZE=64
VERSION_MAJOR=1
VERSION_MINOR=1
VERSION_PATCH=1

offset=${HEADER_SIZE}
MODEL_SOURCE_ENTRIES=()

MODEL_OUTPUT_FILE=${ZRT_ENV_OUT_CAMERA_MODEL_FILE_PATH}
MODEL_OUTPUT_HEADER=${ZRT_ENV_OUT_CAMERA_DIR}/model_header.bin
MODEL_OUTPUT_ENTRIES=${ZRT_ENV_OUT_CAMERA_DIR}/model_entries.bin

if [ -z "${MODEL_OUTPUT_FILE:-}" ]; then
    echo -e "\033[31m[ERROR]ZRT_ENV_OUT_CAMERA_MODEL_FILE_PATH is not set\033[0m" >&2
    exit 1
fi


align_to_64() {
    local size=$1
    local padding=$((64 - (size % 64)))
    if [ "$padding" -eq 64 ]; then
        echo 0
    else
        echo $padding
    fi
}

align_to_32k() {
    local size=$1
    local alignment=32768
    local padding=$((alignment - (size % alignment)))
    if [ "$padding" -eq "$alignment" ]; then
        echo 0
    else
        echo $padding
    fi
}

function print_fixed_str() {
    local str="$1"
    local len="$2"
    str="${str:0:$len}"  # 截断超长字符串
    printf "%-${len}s" "$str" | tr ' ' '\0'
    # printf "%-${len}s" "$str" | dd bs=1 count="$len" conv=sync 2>/dev/null
}

function print_u32_le() {
    local val=$1
    printf '%b' "$(printf '\\x%02x\\x%02x\\x%02x\\x%02x' \
      $((val & 0xFF)) \
      $(((val >> 8) & 0xFF)) \
      $(((val >> 16) & 0xFF)) \
      $(((val >> 24) & 0xFF)) )"
}

function crc32_file() {
    crc32 "$1"
}

if [ "${#MODEL_SOURCE_FILES[@]}" -gt "$MAX_MODEL_NUM" ]; then
    logger_info error_info "Model count exceeds MAX_MODEL_NUM ($MAX_MODEL_NUM)."
    exit 1
fi

if ! command -v crc32 >/dev/null 2>&1; then
    echo -e "\033[31m[ERROR]crc32 command is required to build the model header\033[0m" >&2
    exit 1
fi

# Validate every configured model before replacing an existing output image.
for model in "${MODEL_SOURCE_FILES[@]}"; do
    if [ ! -f "${ZRT_ENV_MODEL_PATH}/${model}" ]; then
        echo -e "\033[31m[ERROR]Model file not found: ${ZRT_ENV_MODEL_PATH}/${model}\033[0m" >&2
        exit 1
    fi
done

cd -- "${ZRT_ENV_MODEL_PATH}" || {
    echo -e "\033[31m[ERROR]Cannot enter model directory: ${ZRT_ENV_MODEL_PATH}\033[0m" >&2
    exit 1
}

> "$MODEL_OUTPUT_FILE"
> "$MODEL_OUTPUT_HEADER"
> "$MODEL_OUTPUT_ENTRIES"

log_lines=()
log_lines+=("Model                            Offset(hex)  Size          CRC32")
log_lines+=("-------------------------------- ------------ ------------ --------")

{
    for i in "${!MODEL_SOURCE_FILES[@]}"; do
        model="${MODEL_SOURCE_FILES[$i]}"

        if [[ ! -f "${ZRT_ENV_MODEL_PATH}/$model" ]]; then
            logger_info error_info  "${ZRT_ENV_MODEL_PATH}/$model is not found!" >&2
            exit 1
        fi

        model_size=$(stat -c %s "$model")
        aligned_offset=$offset  # 数据区偏移（不含 header）
        MODEL_SOURCE_ENTRIES+=("$model $aligned_offset $model_size")
        model_crc32=$(crc32_file "$model")

        # 写名字（最多 32 字节，'\0' 填充）
        name=$(basename "$model")
        if [ "${#name}" -gt "$MODEL_NAME_LEN" ]; then
            logger_info error_info "Warning: Model name '$name' too long, truncating to $MODEL_NAME_LEN bytes." >&2
            exit 1
        fi
        print_fixed_str "$name" "$MODEL_NAME_LEN"

        # 写 offset（小端）
        print_u32_le "$aligned_offset"
        # 写 size（小端）
        print_u32_le "$model_size"
        print_u32_le "$((16#$model_crc32))"
        print_u32_le 0
        print_u32_le 0
        print_u32_le 0
        print_u32_le 0
        print_u32_le 0

        log_lines+=("$(printf "%-32s 0x%08X   %-12d  %s" "$(basename "$model")" "$offset" "$model_size" "$model_crc32")")

        offset=$((offset + model_size))
        padding=$(align_to_32k "$offset")
        offset=$((offset + padding))
    done
 } >> "$MODEL_OUTPUT_ENTRIES"

expected_entries_size=$((${#MODEL_SOURCE_FILES[@]} * MODEL_ENTRY_SIZE))
actual_entries_size=$(stat -c %s "$MODEL_OUTPUT_ENTRIES")
if [ "$actual_entries_size" -ne "$expected_entries_size" ]; then
    echo -e "\033[31m[ERROR]Model entry table size is $actual_entries_size, expected $expected_entries_size\033[0m" >&2
    exit 1
fi

model_lists_crc32=$(crc32_file "$MODEL_OUTPUT_ENTRIES")
# 1. 写入magic（8字节）+ 版本号（3字节）+ 保留字节（1字节）+ 模型数量（4字节）
# printf '\x4C\x44\x4F\x4D' > "$MODEL_OUTPUT_HEADER"  # 'MODL' 小端
# Header v1.1.1 writes version[4], model list CRC32, and reserved fields after model_count.
{
    printf '%s' "__MODEL_"
    printf '%b' "$(printf '\\x%02x\\x%02x\\x%02x\\x00' "$VERSION_MAJOR" "$VERSION_MINOR" "$VERSION_PATCH")"
    print_u32_le "${#MODEL_SOURCE_FILES[@]}"
    print_u32_le "$((16#$model_lists_crc32))"
    for _ in {1..11}; do
        print_u32_le 0
    done
    cat "$MODEL_OUTPUT_ENTRIES"
} >> "$MODEL_OUTPUT_HEADER"

if [ "$(stat -c %s "$MODEL_OUTPUT_HEADER")" -gt "$HEADER_SIZE" ]; then
    logger_info error_info "Model header exceeds $HEADER_SIZE bytes."
    exit 1
fi

truncate -s "$HEADER_SIZE" "$MODEL_OUTPUT_HEADER"

echo -e "\nModel Table Summary:"
for line in "${log_lines[@]}"; do
    echo "$line"
done

# 数据写入
cp "$MODEL_OUTPUT_HEADER" "$MODEL_OUTPUT_FILE"
pos=$(stat -c %s "$MODEL_OUTPUT_FILE")
for entry in "${MODEL_SOURCE_ENTRIES[@]}"; do
    read -r model aligned_offset model_size <<< "$entry"

    padding=$(align_to_32k "$pos")
    pos=$((pos + padding))

    echo "Write $(basename "$model") at 0x$(printf "%X" "$pos") (pad=$padding bytes)"

    dd if="$model" of="$MODEL_OUTPUT_FILE" \
        bs=4M iflag=fullblock oflag=seek_bytes conv=notrunc \
        seek="$aligned_offset" status=none

    if [ "$pos" -ne "$aligned_offset" ]; then
        echo "[WARN] computed pos($pos) != table offset($aligned_offset)"
    fi
    pos=$((pos + model_size))
done

logger_info normal_info "dumping model"

# debug
hexdump_model() {
  local file="$1" entry_base=64 entry_size=64
  local magic v0 v1 v2 v3 c0 c1 c2 c3 list0 list1 list2 list3 model_count list_crc
  local i base name_hex name off0 off1 off2 off3 sz0 sz1 sz2 sz3 crc0 crc1 crc2 crc3
  local off_val sz_val crc_val


    # 小端 4 字节转 32 位无符号整数
    le32_u() {
    # b0..b3 是十进制字节（0..255）
    local b0=$1 b1=$2 b2=$3 b3=$4
    printf '%u\n' $(( (b0 & 255) \
                    | ((b1 & 255) << 8) \
                    | ((b2 & 255) << 16) \
                    | ((b3 & 255) << 24) ))
    }

    # 32B 名字的 64 个十六进制字符转 ASCII，遇 00 截断
    name_from_hex32() {
    local hex="$1" out="" i pair
    for ((i=0;i<64;i+=2)); do
        pair="${hex:i:2}"
        [ "$pair" = "00" ] && break
        out+=$(printf "\\x$pair")
    done
    printf "%s" "$out"
    }

  # magic（8字节 ASCII）
  magic=$(hexdump -n 8 -e '8/1 "%c"' "$file")
  printf "Magic: %s\n" "$magic"

  # Version (offset 8, four bytes; the last byte is reserved)
  read -r v0 v1 v2 v3 <<<"$(hexdump -s 8 -n 4 -e '4/1 "%d "' "$file")"
  printf "Version: %d.%d.%d.%d\n" "$v0" "$v1" "$v2" "$v3"

  # Model count (offset 12, four bytes LE)
  read -r c0 c1 c2 c3 <<<"$(hexdump -s 12 -n 4 -e '4/1 "%d "' "$file")"
  model_count=$(le32_u "$c0" "$c1" "$c2" "$c3")
  printf "Model count: %d\n" "$model_count"

  # Model entry table CRC32 (offset 16, four bytes LE)
  read -r list0 list1 list2 list3 <<<"$(hexdump -s 16 -n 4 -e '4/1 "%d "' "$file")"
  list_crc=$(le32_u "$list0" "$list1" "$list2" "$list3")
  printf "Model list CRC32: 0x%08X\n" "$list_crc"

  # ModelEntry: 32B name + 4B offset + 4B size + 4B CRC + 4B compression type + 16B reserved
  for ((i=0;i<model_count;i++)); do
    base=$((entry_base + i*entry_size))

    name_hex=$(hexdump -s "$base" -n 32 -e '32/1 "%02x"' "$file")
    name=$(name_from_hex32 "$name_hex")

    read -r off0 off1 off2 off3 <<<"$(hexdump -s $((base+32)) -n 4 -e '4/1 "%d "' "$file")"
    off_val=$(le32_u "$off0" "$off1" "$off2" "$off3")

    read -r sz0 sz1 sz2 sz3 <<<"$(hexdump -s $((base+36)) -n 4 -e '4/1 "%d "' "$file")"
    sz_val=$(le32_u "$sz0" "$sz1" "$sz2" "$sz3")

    read -r crc0 crc1 crc2 crc3 <<<"$(hexdump -s $((base+40)) -n 4 -e '4/1 "%d "' "$file")"
    crc_val=$(le32_u "$crc0" "$crc1" "$crc2" "$crc3")

    printf "Name: %-32s Offset: 0x%08X Size: %-10d CRC32: 0x%08X\n" \
      "$name" "$off_val" "$sz_val" "$crc_val"
  done
}

hexdump_model "$MODEL_OUTPUT_HEADER"

set +e
cd - >/dev/null
rm $MODEL_OUTPUT_ENTRIES

logger_info normal_info "model Merge completed. MODEL file: $MODEL_OUTPUT_FILE"
