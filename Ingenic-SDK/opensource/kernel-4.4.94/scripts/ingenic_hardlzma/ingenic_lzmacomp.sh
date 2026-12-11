#!/bin/bash
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
TEMP_DIR=$(dirname "$2")
OUTPUT_FILE="$(cd "$(dirname "$2")" && pwd)/$(basename "$2")"
cp $1 "$TEMP_DIR/vmlinux.bin.bk"
cd "$TEMP_DIR"
"$SCRIPT_DIR/lzma" -z -k -f -9 vmlinux.bin.bk
cp jz_lzma_out.bin "$OUTPUT_FILE"
rm jz_lzma_out.bin vmlinux.bin.bk
sync

