#!/bin/bash

set -u

ROOT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
cd "$ROOT_DIR" || exit 1

usage() {
    cat <<'EOF'
用法：./build_all_sensor.sh [-j 每目标并行数] [-p 同时编的目标数] [-o 输出目录] [-s 代次] [-m 最大摄数] [-1]

  -j N     单个目标 make 的并行任务数，缺省 nproc/-p
  -p N     同时编几个 sensor 目标，缺省 4；各目标用独立的 out/ 目录，互不覆盖
  -o DIR   产物落盘目录，缺省 tag recipe 的 local/riscv_fw/ 或 make_tag/riscv_fw/；
           指定后各代次都落这里（产物名带代次，不重名）
  -s 代次  目标代次，逗号分隔，PRJ009 / PRJ008，缺省两代次都跑
  -m N     最多编到几摄，缺省 2（1~4）。单摄总编，多摄链按 `<名字>s1/s2/s3.c`
           依次配到 N 摄为止，如 gc2063+gc2063s1+gc2063s2 这类。
  -1       只编单摄，等同 -m 1。

单摄只取不带 s 后缀的 sensor；`<名字>s1/s2/s3.c` 是槽位变体，只做多摄的第 1/2/3 摄。
缺二次测光表、或表按 sensor1_/sensor2_ 槽位命名的也跳过。

产物落在 ./out/ 顶层，中间文件在 ./out/<代次>_<组合>/。

需要 riscv32-ingenicv0-elf-gcc 在 PATH 里。
EOF
}

if [ "${1:-}" = "--help" ]; then
    usage
    exit 0
fi

JOBS=""
PAR=4
OUT_DIR=""
SOCS="PRJ009 PRJ008"
MAX_SENSOR=2

while getopts ":j:p:o:s:m:1h" opt; do
    case "$opt" in
        j) JOBS="$OPTARG" ;;
        p) PAR="$OPTARG" ;;
        o) OUT_DIR="$OPTARG" ;;
        s) SOCS=$(echo "$OPTARG" | tr ',' ' ') ;;
        m) MAX_SENSOR="$OPTARG" ;;
        1) MAX_SENSOR=1 ;;
        h) usage; exit 0 ;;
        \?) echo "未知选项: -$OPTARG" >&2; usage >&2; exit 2 ;;
        :)  echo "选项 -$OPTARG 缺参数" >&2; exit 2 ;;
    esac
done

case "$PAR" in
    ''|*[!0-9]*) echo "-p 要是正整数" >&2; exit 2 ;;
esac
[ "$PAR" -ge 1 ] || PAR=1

if [ -z "$JOBS" ]; then
    JOBS=$(( $(nproc 2>/dev/null || echo 4) / PAR ))
    [ "$JOBS" -ge 1 ] || JOBS=1
fi
case "$JOBS" in
    ''|*[!0-9]*) echo "-j 要是正整数" >&2; exit 2 ;;
esac
[ "$JOBS" -ge 1 ] || JOBS=1

case "$MAX_SENSOR" in
    ''|*[!0-9]*) echo "-m 要是 1~4" >&2; exit 2 ;;
esac
if [ "$MAX_SENSOR" -lt 1 ] || [ "$MAX_SENSOR" -gt 4 ]; then
    echo "-m 要是 1~4" >&2
    exit 2
fi

for soc in $SOCS; do
    case "$soc" in
        PRJ009|PRJ008) ;;
        *) echo "未知代次: $soc（只支持 PRJ009 / PRJ008）" >&2; exit 2 ;;
    esac
done

if ! command -v riscv32-ingenicv0-elf-gcc >/dev/null 2>&1; then
    echo "PATH 里没有 riscv32-ingenicv0-elf-gcc。手跑本脚本要自己加，例如：" >&2
    echo "  export PATH=<repo>/build/toolchain/riscv/*/bin:\$PATH" >&2
    exit 1
fi

if command -v flock >/dev/null 2>&1; then
    LOCK_FILE="${TMPDIR:-/tmp}/build_all_sensor.$(printf '%s' "$ROOT_DIR" | md5sum | cut -c1-8).lock"
    exec 9>"$LOCK_FILE"
    if ! flock -n 9; then
        echo "同一目录已有 build_all_sensor.sh 在跑，不能并发（out/ 会被互相删）：$LOCK_FILE" >&2
        exit 1
    fi
fi

LOG_DIR="${TMPDIR:-/tmp}/build_all_sensor.$(printf '%s' "$ROOT_DIR" | md5sum | cut -c1-8)"
rm -rf "$LOG_DIR"
mkdir -p "$LOG_DIR"

out_dir_for() {
    local soc=$1 d lower
    lower=$(echo "$soc" | tr 'A-Z' 'a-z')
    d="$ROOT_DIR"
    for _ in 1 2 3 4 5 6; do
        if [ -d "$d/platform/$lower/tag/local/riscv_fw" ]; then
            echo "$d/platform/$lower/tag/local/riscv_fw"
            return
        fi
        d=$(dirname "$d")
    done
    d="$ROOT_DIR"
    for _ in 1 2 3 4 5 6; do
        if [ -d "$d/make_tag/riscv_fw" ]; then
            echo "$d/make_tag/riscv_fw"
            return
        fi
        d=$(dirname "$d")
    done
    echo "$ROOT_DIR/prebuilt/riscv_fw/$soc"
}

FAILED=()
RUNNING=0
ALL_SOC=()
ALL_LABEL=()
ALL_LOG=()
ALL_RC=()

build_one_bg() {
    local soc=$1 label=$2 bdir=$3 log=$4 rc=$5
    shift 5
    if make -j"$JOBS" SOC="$soc" BUILD_DIR="$bdir" SKIP_ISP_FW=1 "$@" >"$log" 2>&1; then
        echo 0 >"$rc"
    else
        echo 1 >"$rc"
    fi
    if command -v flock >/dev/null 2>&1; then
        { flock 8; cat "$log"; echo "结束 ${label}"; } 8>>"$LOG_DIR/.console.lock"
    else
        cat "$log"
        echo "结束 ${label}"
    fi
}

queue() {
    local soc=$1 label=$2
    shift 2
    local tag log rc bdir
    tag=$(printf '%s_%s' "$soc" "$label" | tr -c 'A-Za-z0-9._-' '_')
    bdir="./out/$tag"
    log="$LOG_DIR/$tag.log"
    rc="$LOG_DIR/$tag.rc"
    ALL_SOC+=("$soc")
    ALL_LABEL+=("$label")
    ALL_LOG+=("$log")
    ALL_RC+=("$rc")
    echo "开始 ${label} (SOC=${soc})"
    build_one_bg "$soc" "$label" "$bdir" "$log" "$rc" "$@" &
    RUNNING=$((RUNNING + 1))
    if [ "$RUNNING" -ge "$PAR" ]; then
        wait -n
        RUNNING=$((RUNNING - 1))
    fi
}

make distclean >/dev/null || exit 1

for SOC in $SOCS; do
    DEST="$OUT_DIR"
    [ -n "$DEST" ] || DEST=$(out_dir_for "$SOC")

    SENSORS=()
    for path in src/sensors/*/"${SOC}"/*.c; do
        [ -e "$path" ] || continue
        dir=${path%/*/*}
        name=${dir##*/}
        file=${path##*/}
        [ "$file" = "${name}.c" ] || continue
        case "$name" in
            *s1|*s2|*s3) continue ;;
        esac
        aet=""
        if [ -f "soc/${SOC}/sensor_aetable_2nd/libz_${name}_2nd.c" ]; then
            aet="soc/${SOC}/sensor_aetable_2nd/libz_${name}_2nd.c"
        elif [ -f "sensor_aetable_2nd/libz_${name}_2nd.c" ]; then
            aet="sensor_aetable_2nd/libz_${name}_2nd.c"
        fi
        if [ -z "$aet" ]; then
            echo "跳过 ${name}：缺 sensor_aetable_2nd/libz_${name}_2nd.c（二次测光表）" >&2
            continue
        fi
        if ! grep -qE '^struct vol_start_value_table[[:space:]]+sensor0_table_' "$aet"; then
            echo "跳过 ${name}：${aet} 的表按槽位命名，不能做 SENSOR0" >&2
            continue
        fi
        SENSORS+=("$name")
    done

    echo "共 ${#SENSORS[@]} 颗 sensor（SOC=${SOC}），最多 ${MAX_SENSOR} 摄，每目标 -j${JOBS}，同时 ${PAR} 个目标"
    echo "产物目录 ${DEST}"
    echo

    if [ ${#SENSORS[@]} -eq 0 ]; then
        echo "src/sensors/${SOC}/ 下一颗可编的 sensor 都没有" >&2
        FAILED+=("${SOC}:无 sensor")
        continue
    fi

    if ! make SOC="$SOC" isp_firmware >"$LOG_DIR/${SOC}_isp_firmware.log" 2>&1; then
        echo "ISP 库编译失败: $LOG_DIR/${SOC}_isp_firmware.log" >&2
        cat "$LOG_DIR/${SOC}_isp_firmware.log" >&2
        FAILED+=("${SOC}:isp_firmware")
        continue
    fi

    ALL_SOC=()
    ALL_LABEL=()
    ALL_LOG=()
    ALL_RC=()

    for name in "${SENSORS[@]}"; do
        queue "$SOC" "$name" SENSOR_NUM=1 "SENSOR0=${name}"

        n=1
        while [ "$((n + 1))" -le "$MAX_SENSOR" ] &&
              [ -f "src/sensors/${name}/${SOC}/${name}s${n}.c" ]; do
            label="${name}"
            args=("SENSOR_NUM=$((n + 1))")
            i=0
            while [ "$i" -le "$n" ]; do
                args+=("SENSOR${i}=${name}")
                [ "$i" -gt 0 ] && label="${label}+${name}s${i}"
                i=$((i + 1))
            done
            queue "$SOC" "$label" "${args[@]}"
            n=$((n + 1))
        done
    done

    wait
    RUNNING=0

    for idx in "${!ALL_LABEL[@]}"; do
        if [ "$(cat "${ALL_RC[$idx]}" 2>/dev/null)" != "0" ]; then
            echo "编译失败: ${ALL_LABEL[$idx]} (SOC=${ALL_SOC[$idx]})" >&2
            echo "完整日志: ${ALL_LOG[$idx]}" >&2
            FAILED+=("${ALL_SOC[$idx]}:${ALL_LABEL[$idx]}")
        fi
    done

    mapfile -t BUILT < <(find ./out -maxdepth 1 -type f -name "riscv_fw_${SOC}_*.bin" | sort)

    echo
    if [ ${#BUILT[@]} -eq 0 ]; then
        echo "${SOC} 一份固件都没编出来" >&2
        FAILED+=("${SOC}:无产物")
        continue
    fi

    mkdir -p "$DEST" || exit 1
    cp -v "${BUILT[@]}" "$DEST/"

    echo
    echo "${SOC} 编出 ${#BUILT[@]} 份，已拷贝到 $DEST"
done

echo
if [ ${#FAILED[@]} -gt 0 ]; then
    echo "有 ${#FAILED[@]} 项没编过：${FAILED[*]}" >&2
    exit 1
fi
