#!/bin/sh
# LZMA 硬件解压测试脚本
# 用法: 在项目根目录执行 ./test/run_test.sh [CHANNEL] [OUTDIR]

set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CHANNEL="${1:-0}"
OUTDIR="${ROOT}/${2:-outdata}"
BIN_DIR="${ROOT}/testdata/lzma_bin_file"
SRC_MD5="${ROOT}/testdata/source_md5.txt"
SAMPLE="${ROOT}/test/sample_lzma"

mkdir -p "$OUTDIR"

pass=0
fail=0

echo "=== LZMA CH${CHANNEL} test ==="

for i in $(seq 1 54); do
    bin_file="${BIN_DIR}/lzma${i}.bin"
    out_file="${OUTDIR}/ch${CHANNEL}_case${i}.out"
    expected_md5=$(grep "source${i}$" "$SRC_MD5" | awk '{print $1}')

    $SAMPLE "$CHANNEL" "$bin_file" "$out_file" 2>/dev/null

    actual_md5=$(md5sum "$out_file" | awk '{print $1}')

    if [ "$actual_md5" = "$expected_md5" ]; then
        echo "case${i}: PASS"
        pass=$((pass + 1))
    else
        echo "case${i}: FAIL (expected ${expected_md5}, got ${actual_md5})"
        fail=$((fail + 1))
    fi
done

echo "=== CH${CHANNEL}: pass=${pass} fail=${fail} ==="

# 写结果到 OUTDIR
echo "ch${CHANNEL} pass=${pass} fail=${fail}" > "${OUTDIR}/result_ch${CHANNEL}.txt"
