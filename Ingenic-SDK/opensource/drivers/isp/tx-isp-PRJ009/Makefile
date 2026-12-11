CROSS_COMPILE ?= mips-linux-gnu-gcc

ifeq (${TASSADAR_ENV_KERNEL_DIR}, )
	TASSADAR_ENV_KERNEL_DIR = $(PWD)/../../../kernel-4.4.94
endif

KDIR := ${TASSADAR_ENV_KERNEL_DIR}


################### name define #########
MODULE_NAME := tx-isp-PRJ009
################### name end #########

all: modules

.PHONY: modules clean release release_legacy

SRC_BASE := $(if $(src),$(src),.)

# Use Kbuild-provided $(src) when building as an external module.
EXTRA_CFLAGS += -I$(SRC_BASE)/include
EXTRA_CFLAGS += -I$(SRC_BASE)/src
# lib_fw.h is kept in the backup include tree on this branch.

CC_VERSION_LINE := $(shell $(CC) --version 2>/dev/null | head -n1)
ifeq ($(CC_VERSION_LINE),mips-linux-gnu-gcc (Ingenic r3.3.7.mxu2.cve2-gcc540 2025.07-04) 5.4.0)
EXTRA_CFLAGS += -Wno-error=date-time
EXTRA_CFLAGS +=-Wno-date-time
endif

SRC_DIR := $(wildcard $(SRC_BASE)/src/)
ifneq ($(SRC_DIR),)
SRC_C := $(shell find $(SRC_BASE)/src -type f -name '*.c')
SRC_O := $(patsubst $(SRC_BASE)/%.c,%.o,$(SRC_C))
endif

PRJ009_FIRMWARE_LIB ?= libPRJ009_firmware.a

# Keep firmware archive at the end so ld can resolve symbols from prior objects.
$(MODULE_NAME)-objs := tx_isp_funcs.o tx-isp-module.o board/platform.o tx_isp_device.o $(SRC_O) $(PRJ009_FIRMWARE_LIB)

obj-m := $(MODULE_NAME).o

modules:
	@if grep -q "^CONFIG_KERNEL_4_4_94=y" "${KDIR}/.config"; then\
		echo "现在正在编译toolchain:540 kernel:4.4.94 的ko."; \
	elif grep -q "^CONFIG_KERNEL_3_10=y" "${KDIR}/.config"; then \
		echo "现在正在编译toolchain:540 kernel:3.10 的ko."; \
	elif grep -q "^CONFIG_KERNEL_5_15=y" "${KDIR}/.config"; then \
		echo "现在正在编译toolchain:540 kernel:5.15 的ko."; \
	elif grep -q "^CONFIG_KERNEL_5_10=y" "${KDIR}/.config"; then \
		echo "现在正在编译toolchain:540 kernel:5.10 的ko."; \
	else \
		echo "Kernel config not found.";\
	fi;\

	@$(MAKE) -C $(KDIR) M=$(shell pwd) $@

release:
	@if test "${ENV_SDK_TYPE}" = "ZERATUL";then \
		cp -r include/* $(KDIR)/arch/mips/xburst/lib/isp/PRJ009/firmware/include/; \
		cp -r src/*.c $(KDIR)/arch/mips/xburst/lib/isp/PRJ009/firmware/src/; \
		cp -r src/*.h $(KDIR)/arch/mips/xburst/lib/isp/PRJ009/firmware/src/; \
		cp -r board $(KDIR)/arch/mips/xburst/lib/isp/PRJ009/firmware/; \
		cp tx_isp_funcs.c $(KDIR)/arch/mips/xburst/lib/isp/PRJ009/firmware/; \
		cp tx_isp_device.c $(KDIR)/arch/mips/xburst/lib/isp/PRJ009/firmware/; \
		cp libPRJ009_firmware.a $(KDIR)/arch/mips/xburst/lib/isp/PRJ009/firmware/libPRJ009-firmware.hex; \
	fi;

release_legacy:
	@if test "${ENV_SDK_TYPE}" = "ZERATUL";then \
		cp -r include/* $(KDIR)/arch/mips/xburst/lib/isp/PRJ009_legacy/include/; \
		cp -r src/*.c $(KDIR)/arch/mips/xburst/lib/isp/PRJ009_legacy/src/; \
		cp -r src/*.h $(KDIR)/arch/mips/xburst/lib/isp/PRJ009_legacy/src/; \
		cp -r board/*.c $(KDIR)/arch/mips/xburst/lib/isp/PRJ009_legacy/board/; \
		cp tx_isp_funcs.c $(KDIR)/arch/mips/xburst/lib/isp/PRJ009_legacy/; \
		cp tx_isp_device.c $(KDIR)/arch/mips/xburst/lib/isp/PRJ009_legacy/; \
		if grep -q "^CONFIG_PM=y" "${KDIR}/.config"; then\
			cp libPRJ009_firmware.a $(KDIR)/arch/mips/xburst/lib/isp/PRJ009_legacy/libPRJ009-firmware-pm.hex; \
		else\
			cp libPRJ009_firmware.a $(KDIR)/arch/mips/xburst/lib/isp/PRJ009_legacy/libPRJ009-firmware.hex; \
		fi; \
	fi;

clean:
	@find . -name '*.o' -o -name '*~' -o -name '.depend' -o -name '.*.cmd' \
		-o -name '*.mod.c' -o -name '.tmp_versions' -o -name '*.ko' \
		-o -name '*.symvers' -o -name 'modules.order' | xargs rm -rf
