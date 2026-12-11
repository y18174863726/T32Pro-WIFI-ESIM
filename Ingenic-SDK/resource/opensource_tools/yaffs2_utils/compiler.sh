#!/bin/sh

set -eu

usage() {
	echo "Usage: $0 {uclibc|glibc} [path/to/linux/fs/yaffs2|package]" >&2
	echo "       CROSS_COMPILE=... YAFFS_SRC=... CFLAGS=... $0 {uclibc|glibc}" >&2
	exit 1
}

[ "$#" -ge 1 ] && [ "$#" -le 2 ] || usage

libc=$1
case "$libc" in
	uclibc) default_cross_compile=mips-linux-uclibc-gnu- ;;
	glibc)  default_cross_compile=mips-linux-gnu- ;;
	*) usage ;;
esac

script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
package_mode=0
if [ "${2:-}" = package ]; then
	package_mode=1
	yaffs_src=
else
	yaffs_src=${2:-${YAFFS_SRC:-$script_dir/../../../opensource/kernel-4.4.94/fs/yaffs2}}
fi
cross_compile=${CROSS_COMPILE:-$default_cross_compile}
prefix=${PREFIX:-$script_dir/_install/$libc}

if [ "$package_mode" -eq 0 ] && [ ! -d "$yaffs_src" ]; then
	echo "error: YAFFS_SRC does not exist: $yaffs_src" >&2
	exit 1
fi

if ! command -v "${cross_compile}gcc" >/dev/null 2>&1; then
	echo "error: compiler not found: ${cross_compile}gcc" >&2
	echo "       set CROSS_COMPILE to the toolchain prefix" >&2
	exit 1
fi

make -C "$script_dir" clean
# Export optional tool and flag overrides so spaces in CFLAGS/CPPFLAGS are
# preserved exactly as supplied by the caller.
[ -z "${CC+x}" ] || export CC
[ -z "${CPPFLAGS+x}" ] || export CPPFLAGS
[ -z "${CFLAGS+x}" ] || export CFLAGS
[ -z "${LDFLAGS+x}" ] || export LDFLAGS
[ -z "${LDLIBS+x}" ] || export LDLIBS

if [ "$package_mode" -eq 1 ]; then
	make -C "$script_dir" \
		CROSS_COMPILE="$cross_compile" \
		PREFIX="$prefix" \
		install-package
else
	make -C "$script_dir" \
		YAFFS_SRC="$yaffs_src" \
		CROSS_COMPILE="$cross_compile" \
		PREFIX="$prefix" \
		all install
fi

echo "installed YAFFS utilities in $prefix/bin"
