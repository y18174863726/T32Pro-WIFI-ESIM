# Makefile for tx-isp video driver

obj-$(CONFIG_VIDEO_TX_ISP) += tx-isp-device.o
ifeq ($(CONFIG_SOC_PRJ009),y)
ccflags-y += -I$(srctree)/arch/mips/xburst/lib/isp/PRJ009/sample/common
endif
