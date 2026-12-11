#!/bin/sh

set -eu

TEST_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
PKG_DIR=$(CDPATH= cd -- "$TEST_DIR/.." && pwd)
TEST_BUILD="$TEST_DIR/.build"
IMAGE="$TEST_BUILD/test.yaffs2"
ROOT="$TEST_BUILD/root"

rm -rf "$TEST_BUILD"
mkdir -p "$ROOT/etc"
printf '%s\n' 'yaffs2 test' > "$ROOT/etc/test.txt"

make -C "$PKG_DIR" clean
make -C "$PKG_DIR" verify-package
make -C "$PKG_DIR" package-source
make -C "$PKG_DIR" YAFFS_SRC="$PKG_DIR/build/yaffs2-2021-03-17" all

"$PKG_DIR/mkyaffs2image" "$ROOT" "$IMAGE"
test -s "$IMAGE"
image_size=$(wc -c < "$IMAGE")
test $((image_size % 2048)) -eq 0
test $((image_size % (2048 * 64))) -eq 0

printf '%s\n' "host YAFFS2 image test passed: $IMAGE (${image_size} bytes; 2048-byte pages; 64-page blocks)"
printf '%s\n' 'Workbench target: T32Pro vela板 单摄 / COM5'
printf '%s\n' 'serialEndpointId: serial:serial-service-local-termlink:COM5'
printf '%s\n' 'COM5 实际板端结果（已结束 carrier-server）记录在 ../tests/com5-verification。'
