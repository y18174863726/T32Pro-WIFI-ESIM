# O= 构建时这两份 hex 数据文件不在输出树里，从源码树软链过去
ifneq ($(KBUILD_SRC),)
$(shell mkdir -p $(obj))
$(shell ln -sf $(srctree)/$(src)/libpm_fastboot.hex $(obj)/libpm_fastboot.hex)
$(shell ln -sf $(srctree)/$(src)/zboost.hex $(obj)/zboost.hex)
endif

obj-y += regs_save_restore.o
obj-y += libpm_fastboot.hex
obj-y += pm.o
obj-$(CONFIG_INGENIC_ZBOOST) += zboost.hex zboost_private.o
