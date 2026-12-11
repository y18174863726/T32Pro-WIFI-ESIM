#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
cd "$ROOT/libnl"
./run-mips-glibc.sh
./run-mips-uclibc.sh
cd "$ROOT/openssl"
./run-mips-glibc.sh
./run-mips-uclibc.sh
cd "$ROOT/hostapd"
./run-mips-glibc.sh
./run-mips-uclibc.sh
cd "$ROOT/wpa_supplicant"
./run-mips-glibc.sh
./run-mips-uclibc.sh

