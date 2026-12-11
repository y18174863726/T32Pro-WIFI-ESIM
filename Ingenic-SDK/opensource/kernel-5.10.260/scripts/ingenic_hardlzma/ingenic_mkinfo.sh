#!/bin/sh
set -eu

tool_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
"$tool_dir/ingenic_mkimage" -i "$1"
