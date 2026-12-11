

CROSS_COMPILE ?= mips-linux-uclibc-gnu-gcc

# TASSADAR_ENV_KERNEL_DIR ?= $(abspath $(PWD)/../../../kernel-4.4.94)
TASSADAR_ENV_KERNEL_DIR ?= $(abspath $(PWD)/../kernel)

KDIR ?= $(TASSADAR_ENV_KERNEL_DIR)

MODULE_NAME := tnpu
obj-m := $(MODULE_NAME).o
$(MODULE_NAME)-objs := tnpu_core.o tnpu_mem_bo.o tnpu_drv.o

.PHONY: all modules modules_install clean help

all: modules
modules:
	$(MAKE) -C $(KDIR) M=$(PWD) modules
clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
