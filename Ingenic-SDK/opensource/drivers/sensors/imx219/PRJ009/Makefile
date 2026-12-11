CROSS_COMPILE ?= mips-linux-gnu-

ISP_SOC_TYPE := PRJ009

ifeq (${TASSADAR_ENV_KERNEL_DIR}, )
	TASSADAR_ENV_KERNEL_DIR = $(PWD)/../../../kernel-4.4.94
endif

KDIR := ${TASSADAR_ENV_KERNEL_DIR}
SRC_BASE := $(if $(src),$(src),$(PWD))
DIR_NAME := $(notdir $(SRC_BASE))

ISP_DRIVER_DIR := $(SRC_BASE)/../../../isp/tx-isp-${ISP_SOC_TYPE}

############ name define #############
MODULE_NAME := sensor_$(DIR_NAME)_${ISP_SOC_TYPE}
############ name end #############

KBUILD_EXTRA_SYMBOLS := $(ISP_DRIVER_DIR)/Module.symvers
EXTRA_CFLAGS += -I$(ISP_DRIVER_DIR)/include

all: modules

.PHONY: modules clean

$(MODULE_NAME)-objs := imx415.o
obj-m := $(MODULE_NAME).o

modules:
	@$(MAKE) -C $(KDIR) M=$(shell pwd) $@

clean:
	@rm -rf *.o *~ .depend .*.cmd *.mod.c .tmp_versions *.ko *.symvers modules.order
