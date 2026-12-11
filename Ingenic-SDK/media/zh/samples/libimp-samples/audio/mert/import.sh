#!/bin/bash
#
# 用一份 MERT 发布包更新本目录：头文件、静态库（libmert / liburanus_core / liburanus_tensor /
# libaie）和模型 model_16k_1280.mgk。
#
# Update this directory (MERT headers, static libraries and model) from a MERT release package.
#
# 用法 / usage: mert/import.sh <MERT 包目录 / MERT package dir>
#
# 包目录下需要有 / the package must contain:
#   include/{mert.h,mert_config.h,mert_aec_api.h,version.h}
#   lib/{uclibc,glibc}/{libmert,liburanus_core,liburanus_tensor,libaie}.a
#   model_zoo/PRJ009/{uclibc,glibc}/model_16k_1280.mgk
#
# SDK 里自带的一份 / the copy shipped with this SDK:
#   resource/application/carrier-server/ivs/T32Pro/mert

set -euo pipefail

SRC=${1:?usage: $0 <MERT package dir>}
DST=$(cd "$(dirname "$0")" && pwd)
HEADERS="mert.h mert_config.h mert_aec_api.h version.h"
LIBS="libmert liburanus_core liburanus_tensor libaie"

[ -d "$SRC/include" ] && [ -d "$SRC/lib" ] || { echo "not a MERT package: $SRC" >&2; exit 1; }

mkdir -p "$DST/include"
for h in $HEADERS; do
	cp "$SRC/include/$h" "$DST/include/"
done
for libc in uclibc glibc; do
	mkdir -p "$DST/lib/$libc" "$DST/model/$libc"
	for lib in $LIBS; do
		cp "$SRC/lib/$libc/$lib.a" "$DST/lib/$libc/"
	done
	cp "$SRC/model_zoo/PRJ009/$libc/model_16k_1280.mgk" "$DST/model/$libc/"
done

grep -E 'define MERT_SDK_(VERSION|BUILD_INFO) ' "$DST/include/version.h"
echo "updated $DST from $SRC"
