#!/bin/bash
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
#xxd -l 64 $1
"$SCRIPT_DIR/ingenic_mkimage" -i $1
#xxd -l 64 $1

