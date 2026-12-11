obj-m += ingenic_lzma.o

KDIR :=$(TASSADAR_ENV_KERNEL_DIR)

.PHONY: all clean

all:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) clean
