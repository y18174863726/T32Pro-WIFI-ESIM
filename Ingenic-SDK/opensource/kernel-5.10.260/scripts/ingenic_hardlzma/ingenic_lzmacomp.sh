#!/bin/sh
set -eu

tool_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
out_dir=$(CDPATH= cd -- "$(dirname -- "$2")" && pwd)
output="$out_dir/$(basename -- "$2")"
work_dir=$(mktemp -d "$out_dir/.ingenic-lzma.XXXXXX")

trap 'rm -rf "$work_dir"' EXIT HUP INT TERM
cp "$1" "$work_dir/vmlinux.bin"
(
	cd "$work_dir"
	"$tool_dir/lzma" -z -k -f -9 vmlinux.bin
	mv jz_lzma_out.bin "$output"
)
