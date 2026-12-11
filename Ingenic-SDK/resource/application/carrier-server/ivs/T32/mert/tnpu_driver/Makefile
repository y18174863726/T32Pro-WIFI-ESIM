
# ISVP_ENV_KERNEL_DIR?= ../../linux
ISVP_ENV_KERNEL_DIR= ../../kernel

obj-m := tnpu.o
tnpu-objs := tnpu_core.o tnpu_mem_bo.o tnpu_drv.o

.PHONY: all modules modules_install clean help

all: modules

modules:
	$(MAKE) -C $(ISVP_ENV_KERNEL_DIR) M="$(PWD)" EXTRA_CFLAGS="$(EXTRA_CFLAGS)" modules

clean:
	$(MAKE) -C $(ISVP_ENV_KERNEL_DIR) M="$(PWD)" clean

install: modules_install

modules_install help:
	$(MAKE) -C $(ISVP_ENV_KERNEL_DIR) M="$(PWD)" $@
