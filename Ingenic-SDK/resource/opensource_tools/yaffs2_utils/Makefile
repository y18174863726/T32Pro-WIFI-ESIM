# Build the YAFFS image utilities.
#
# YAFFS_SRC points at the YAFFS source directory.  By default it points at
# the YAFFS copy in the SDK's 4.4.94 kernel tree.  It may also point at the
# unpacked source directory from yaffs2-2021-03-17.tar.gz.

ROOT_DIR := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= $(ROOT_DIR)/build
PREFIX ?= $(ROOT_DIR)/_install
KERNELDIR ?= $(ROOT_DIR)/../../../opensource/kernel-4.4.94
YAFFS_SRC ?= $(KERNELDIR)/fs/yaffs2

YAFFS_VERSION ?= 2021-03-17
YAFFS_SOURCE_ARCHIVE ?= $(ROOT_DIR)/yaffs2-$(YAFFS_VERSION).tar.gz
YAFFS_SOURCE_SHA256 ?= e8e678b726c37e4ba8de8ea04710f7eb330880eeb859c3fb2c934ef6dbe4f67f
YAFFS_SOURCE_PATCH ?= $(ROOT_DIR)/yaffs2_utils.patch
YAFFS_PACKAGE_DIR ?= $(BUILD_DIR)/yaffs2-$(YAFFS_VERSION)
# The source archive is the single copy of the YAFFS utility/direct sources.
# YAFFS_SRC may still point at the SDK kernel tree for the YAFFS core files.
YAFFS_TOOL_SRC ?= $(YAFFS_PACKAGE_DIR)/utils
YAFFS_DIRECT_SRC ?= $(YAFFS_PACKAGE_DIR)/direct
YAFFS_UTILS_ENV ?= $(YAFFS_PACKAGE_DIR)/utils/yutilsenv.h

CROSS_COMPILE ?=
# GNU make has a built-in default `CC=cc`; replace that default when a cross
# prefix is supplied, but keep an explicitly supplied CC untouched.
ifeq ($(origin CC),default)
CC := $(if $(CROSS_COMPILE),$(CROSS_COMPILE)gcc,gcc)
endif
INSTALL ?= install

CPPFLAGS += -DCONFIG_YAFFS_UTIL -I$(BUILD_DIR)/yaffs
CFLAGS ?= -O2 -Wall -Werror
CFLAGS += -Wshadow -Wpointer-arith -Wwrite-strings -Wstrict-prototypes \
	-Wmissing-declarations -Wmissing-prototypes -Wredundant-decls \
	-Wnested-externs -Winline

PROGRAMS := mkyaffsimage mkyaffs2image
YAFFS_COMMON_SRC := $(YAFFS_SRC)/yaffs_ecc.c
YAFFS2_SRC := $(YAFFS_SRC)/yaffs_packedtags2.c
LOCAL_COMMON_SRC := $(YAFFS_DIRECT_SRC)/yaffs_hweight.c
OVERLAY_DIR := $(BUILD_DIR)/yaffs
OVERLAY_FILES := yaffs_ecc.c yaffs_ecc.h yaffs_guts.h yaffs_packedtags2.c \
	yaffs_packedtags2.h yaffs_trace.h yaffs_endian.h
OVERLAY_LOCAL_FILES := yaffs_hweight.c yaffs_hweight.h yaffs_list.h yportenv.h yutilsenv.h

IMAGE1_OBJ := $(BUILD_DIR)/mkyaffsimage.o
IMAGE2_OBJ := $(BUILD_DIR)/mkyaffs2image.o
COMMON_OBJ := $(BUILD_DIR)/yaffs_ecc.o $(BUILD_DIR)/yaffs_hweight.o
YAFFS2_OBJ := $(BUILD_DIR)/yaffs_packedtags2.o

.PHONY: all all-package check-source prepare-source verify-package extract-package patch-package package-source install install-package clean

all: check-source package-source $(PROGRAMS)

all-package: package-source
	$(MAKE) YAFFS_SRC="$(YAFFS_PACKAGE_DIR)" \
		YAFFS_TOOL_SRC="$(YAFFS_PACKAGE_DIR)/utils" \
		YAFFS_DIRECT_SRC="$(YAFFS_PACKAGE_DIR)/direct" \
		YAFFS_UTILS_ENV="$(YAFFS_PACKAGE_DIR)/utils/yutilsenv.h" all

check-source:
	@test -f "$(YAFFS_SRC)/yaffs_ecc.c" || { echo "error: YAFFS_SRC is invalid: $(YAFFS_SRC) (missing yaffs_ecc.c)" >&2; exit 1; }
	@test -f "$(YAFFS_SRC)/yaffs_ecc.h" || { echo "error: YAFFS_SRC is invalid: $(YAFFS_SRC) (missing yaffs_ecc.h)" >&2; exit 1; }
	@test -f "$(YAFFS_SRC)/yaffs_guts.h" || { echo "error: YAFFS_SRC is invalid: $(YAFFS_SRC) (missing yaffs_guts.h)" >&2; exit 1; }
	@test -f "$(YAFFS_SRC)/yaffs_packedtags2.c" || { echo "error: YAFFS_SRC is invalid: $(YAFFS_SRC) (missing yaffs_packedtags2.c)" >&2; exit 1; }
	@test -f "$(YAFFS_SRC)/yaffs_packedtags2.h" || { echo "error: YAFFS_SRC is invalid: $(YAFFS_SRC) (missing yaffs_packedtags2.h)" >&2; exit 1; }
	@test -f "$(YAFFS_SRC)/yaffs_trace.h" || { echo "error: YAFFS_SRC is invalid: $(YAFFS_SRC) (missing yaffs_trace.h)" >&2; exit 1; }
	@test -f "$(YAFFS_SRC)/yaffs_endian.h" || { echo "error: YAFFS_SRC is invalid: $(YAFFS_SRC) (missing yaffs_endian.h)" >&2; exit 1; }

verify-package:
	@test -f "$(YAFFS_SOURCE_ARCHIVE)" || { echo "error: missing YAFFS source archive: $(YAFFS_SOURCE_ARCHIVE)" >&2; exit 1; }
	@echo "$(YAFFS_SOURCE_SHA256)  $(YAFFS_SOURCE_ARCHIVE)" | sha256sum -c - >/dev/null || { echo "error: YAFFS source archive checksum mismatch" >&2; exit 1; }
	@test -f "$(YAFFS_SOURCE_PATCH)" || { echo "error: missing YAFFS adaptation patch: $(YAFFS_SOURCE_PATCH)" >&2; exit 1; }

extract-package: verify-package | $(BUILD_DIR)
	@set -e; if [ ! -f "$(YAFFS_PACKAGE_DIR)/yaffs_ecc.c" ]; then \
		rm -rf "$(YAFFS_PACKAGE_DIR)"; \
		mkdir -p "$(YAFFS_PACKAGE_DIR)"; \
		tar -xf "$(YAFFS_SOURCE_ARCHIVE)" -C "$(YAFFS_PACKAGE_DIR)" --strip-components=1; \
	fi

patch-package: extract-package
	@set -e; if [ ! -f "$(YAFFS_PACKAGE_DIR)/.yaffs2_utils_patch_applied" ]; then \
		patch -d "$(YAFFS_PACKAGE_DIR)" -p2 < "$(YAFFS_SOURCE_PATCH)"; \
		touch "$(YAFFS_PACKAGE_DIR)/.yaffs2_utils_patch_applied"; \
	fi

package-source: patch-package
	@echo "prepared YAFFS $(YAFFS_VERSION) source at $(YAFFS_PACKAGE_DIR)"

# These prerequisites do not exist until the source archive is unpacked.
# Declare them explicitly so a clean parallel build waits for package-source.
$(YAFFS_TOOL_SRC)/mkyaffsimage.c $(YAFFS_TOOL_SRC)/mkyaffs2image.c $(LOCAL_COMMON_SRC): | package-source
	@test -f "$@" || { echo "error: missing source file: $@" >&2; exit 1; }

$(BUILD_DIR):
	mkdir -p $@

prepare-source: check-source package-source | $(BUILD_DIR)
	mkdir -p "$(OVERLAY_DIR)"
	@for f in $(OVERLAY_FILES); do ln -sf "$(YAFFS_SRC)/$$f" "$(OVERLAY_DIR)/$$f"; done
	@for f in $(OVERLAY_LOCAL_FILES); do \
		case "$$f" in \
		yportenv.h|yaffs_hweight.h|yaffs_list.h) src="$(YAFFS_DIRECT_SRC)/$$f" ;; \
		yutilsenv.h) src="$(YAFFS_UTILS_ENV)" ;; \
		yaffs_hweight.c) src="$(YAFFS_DIRECT_SRC)/$$f" ;; \
		esac; \
		ln -sf "$$src" "$(OVERLAY_DIR)/$$f"; \
	done

$(BUILD_DIR)/mkyaffsimage.o: $(YAFFS_TOOL_SRC)/mkyaffsimage.c prepare-source
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/mkyaffs2image.o: $(YAFFS_TOOL_SRC)/mkyaffs2image.c prepare-source
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/yaffs_ecc.o: $(YAFFS_COMMON_SRC) prepare-source
	$(CC) $(CPPFLAGS) $(CFLAGS) -c "$(OVERLAY_DIR)/yaffs_ecc.c" -o $@

$(BUILD_DIR)/yaffs_packedtags2.o: $(YAFFS2_SRC) prepare-source
	$(CC) $(CPPFLAGS) $(CFLAGS) -c "$(OVERLAY_DIR)/yaffs_packedtags2.c" -o $@

$(BUILD_DIR)/yaffs_hweight.o: $(LOCAL_COMMON_SRC) prepare-source
	$(CC) $(CPPFLAGS) $(CFLAGS) -c "$(OVERLAY_DIR)/yaffs_hweight.c" -o $@

mkyaffsimage: $(IMAGE1_OBJ) $(BUILD_DIR)/yaffs_ecc.o $(BUILD_DIR)/yaffs_hweight.o
	$(CC) $(CFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

mkyaffs2image: $(IMAGE2_OBJ) $(COMMON_OBJ) $(YAFFS2_OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

install: all
	mkdir -p "$(PREFIX)/bin"
	$(INSTALL) -m 0755 $(PROGRAMS) "$(PREFIX)/bin/"

install-package: package-source
	$(MAKE) YAFFS_SRC="$(YAFFS_PACKAGE_DIR)" \
		YAFFS_TOOL_SRC="$(YAFFS_PACKAGE_DIR)/utils" \
		YAFFS_DIRECT_SRC="$(YAFFS_PACKAGE_DIR)/direct" \
		YAFFS_UTILS_ENV="$(YAFFS_PACKAGE_DIR)/utils/yutilsenv.h" \
		PREFIX="$(PREFIX)" all install

clean:
	rm -rf "$(BUILD_DIR)" $(PROGRAMS)
