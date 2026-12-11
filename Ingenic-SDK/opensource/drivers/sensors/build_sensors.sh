#!/bin/sh

set -u

usage()
{
	echo "Usage: $0 [build|clean]"
	echo "  build  Run make clean && make in each subdirectory with a Makefile (default)"
	echo "  clean  Run make clean only in each subdirectory with a Makefile"
}

mode="${1:-build}"

case "$mode" in
	build|all)
		mode="build"
		;;
	clean)
		;;
	-h|--help)
		usage
		exit 0
		;;
	*)
		usage
		exit 2
		;;
esac

failed=0

for dir in */; do
	[ -d "$dir" ] || continue
	[ -f "${dir}Makefile" ] || continue

	printf '\n== %s ==\n' "${dir%/}"

	if [ "$mode" = "clean" ]; then
		(cd "$dir" && make clean) || failed=1
	else
		(cd "$dir" && make clean && make -j32 && make release) || failed=1
	fi
done

exit "$failed"
