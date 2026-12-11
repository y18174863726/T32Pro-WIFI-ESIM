CROSS_COMPILE ?= mips-linux-uclibc-gnu-gcc

KDIR := $(TASSADAR_ENV_KERNEL_DIR)

MODULE_NAME := rsa_dev

ifneq ($(KERNELRELEASE),)

ifneq ($(CONFIG_SOC_PRJ007),)
$(info [sample_rsa] build for PRJ007, using PRJ007_rsa)
$(MODULE_NAME)-objs := PRJ007_rsa/ingenic-rsa.o
SRC_DIR := PRJ007_rsa
else ifneq ($(filter y m,$(CONFIG_SOC_PRJ008) $(CONFIG_SOC_PRJ009) $(CONFIG_SOC_PRJ010)),)
ifneq ($(CONFIG_SOC_PRJ010),)
$(info [sample_rsa] build for PRJ010, using PRJ008_009_rsa)
else ifneq ($(CONFIG_SOC_PRJ009),)
$(info [sample_rsa] build for PRJ009, using PRJ008_009_rsa)
else
$(info [sample_rsa] build for PRJ008, using PRJ008_009_rsa)
endif
$(MODULE_NAME)-objs := PRJ008_009_rsa/ingenic-rsa.o
SRC_DIR := PRJ008_009_rsa
else
$(error unsupported SOC config for sample_rsa)
endif

obj-m := $(MODULE_NAME).o

else

all: modules

.PHONY: modules clean

modules:
	@$(MAKE) -C $(KDIR) M=$(shell pwd) $@

clean:
	@rm -rf *.o *~ .depend .*.cmd  *.mod.c .tmp_versions *.ko *.symvers modules.order
	@rm -f PRJ007_rsa/*.o PRJ007_rsa/.*.cmd
	@rm -f PRJ008_009_rsa/*.o PRJ008_009_rsa/.*.cmd

endif
