ifeq ($(CONFIG_SOC_PRJ009),y)
SOC_TYPE = PRJ009
endif

ifeq ($(CONFIG_PM), y)
SENSOR_HEX = $(ZRT_ENV_SENSOR)_pm.hex
SENSOR1_HEX = $(ZRT_ENV_SENSOR1)_pm.hex
SENSOR2_HEX = $(ZRT_ENV_SENSOR2)_pm.hex
SENSOR3_HEX = $(ZRT_ENV_SENSOR3)_pm.hex
else
SENSOR_HEX = $(ZRT_ENV_SENSOR).hex
SENSOR1_HEX = $(ZRT_ENV_SENSOR1).hex
SENSOR2_HEX = $(ZRT_ENV_SENSOR2).hex
SENSOR3_HEX = $(ZRT_ENV_SENSOR3).hex
endif

ccflags-y += -I$(srctree)/$(src)/imp/include
ccflags-y += -I$(srctree)/$(src)/imp/src
ccflags-y += -I$(srctree)/$(src)/firmware/include
ccflags-y += -I$(srctree)/$(src)/firmware/src
ccflags-y += -I$(srctree)/$(src)/sample/common
ccflags-y += -I$(srctree)/$(src)/sample/include

# tx_isp_device.c 打印构建时间，需要放开 -Werror=date-time。
# per-file flags 的变量名在 4.4 上按 basename 取（$(basetarget)），
# 5.4 之后改成按相对 $(obj) 的路径取（$(target-stem)），两个都给上以兼容。
CFLAGS_tx_isp_device.o += -Wno-date-time
CFLAGS_firmware/tx_isp_device.o += -Wno-date-time

ifneq ($(KBUILD_SRC),)
$(shell mkdir -p $(obj)/firmware/board)
$(shell mkdir -p $(obj)/firmware/src)
$(shell mkdir -p $(obj)/imp/src)
$(shell mkdir -p $(obj)/sample/common)
$(shell mkdir -p $(obj)/sensor_$(SOC_TYPE))
ifneq ($(wildcard $(srctree)/$(src)/sensor_$(SOC_TYPE)/$(SENSOR_HEX)),)
$(shell ln -sf $(srctree)/$(src)/sensor_$(SOC_TYPE)/$(SENSOR_HEX) $(obj)/sensor_$(SOC_TYPE)/$(SENSOR_HEX))
endif
ifneq ($(wildcard $(srctree)/$(src)/sensor_$(SOC_TYPE)/$(SENSOR1_HEX)),)
$(shell ln -sf $(srctree)/$(src)/sensor_$(SOC_TYPE)/$(SENSOR1_HEX) $(obj)/sensor_$(SOC_TYPE)/$(SENSOR1_HEX))
endif
ifneq ($(wildcard $(srctree)/$(src)/sensor_$(SOC_TYPE)/$(SENSOR2_HEX)),)
$(shell ln -sf $(srctree)/$(src)/sensor_$(SOC_TYPE)/$(SENSOR2_HEX) $(obj)/sensor_$(SOC_TYPE)/$(SENSOR2_HEX))
endif
ifneq ($(wildcard $(srctree)/$(src)/sensor_$(SOC_TYPE)/$(SENSOR3_HEX)),)
$(shell ln -sf $(srctree)/$(src)/sensor_$(SOC_TYPE)/$(SENSOR3_HEX) $(obj)/sensor_$(SOC_TYPE)/$(SENSOR3_HEX))
endif
endif

obj-$(CONFIG_VIDEO_TX_ISP) += firmware/board/platform.o

SRC_BASE := $(srctree)/$(src)
SRC_DIRS := firmware/src imp/src firmware sample/common
SRC_O := $(foreach dir,$(SRC_DIRS), \
          $(patsubst $(SRC_BASE)/$(dir)/%.c,$(dir)/%.o, \
          $(wildcard $(SRC_BASE)/$(dir)/*.c)))
obj-$(CONFIG_VIDEO_TX_ISP) += $(SRC_O)

# 默认快起文件 tx-isp-fast.c , 批量测试，构建支持环境变量注入
# ZRT_ENV_ISP_FAST_SAMPLE ?= 0
ifeq ($(ZRT_ENV_ISP_FAST_SAMPLE),kernel_enc)
obj-$(CONFIG_VIDEO_TX_ISP) += sample/fast_sample_kernel_enc.o
else ifeq ($(ZRT_ENV_ISP_FAST_SAMPLE),osd_kernel_enc)
obj-$(CONFIG_VIDEO_TX_ISP) += sample/fast_sample_osd_kernel_enc.o
else ifeq ($(ZRT_ENV_ISP_FAST_SAMPLE),ldc_kernel_enc)
obj-$(CONFIG_VIDEO_TX_ISP) += sample/fast_sample_ldc_kernel_enc.o
else ifeq ($(ZRT_ENV_ISP_FAST_SAMPLE),i2d_kernel_enc)
obj-$(CONFIG_VIDEO_TX_ISP) += sample/fast_sample_i2d_kernel_enc.o
else ifeq ($(ZRT_ENV_ISP_FAST_SAMPLE),joint_kernel_enc)
obj-$(CONFIG_VIDEO_TX_ISP) += sample/fast_sample_joint_kernel_enc.o
else ifeq ($(ZRT_ENV_ISP_FAST_SAMPLE),3a_debug_kernel_enc)
obj-$(CONFIG_VIDEO_TX_ISP) += sample/fast_sample_3a_debug_kernel_enc.o
else ifeq ($(ZRT_ENV_ISP_FAST_SAMPLE),framesource)
obj-$(CONFIG_VIDEO_TX_ISP) += sample/fast_sample_framesource.o
else ifeq ($(ZRT_ENV_ISP_FAST_SAMPLE),isp_api)
obj-$(CONFIG_VIDEO_TX_ISP) += sample/fast_sample_isp_api.o
else
obj-$(CONFIG_VIDEO_TX_ISP) += tx-isp-fast.o
endif

obj-$(CONFIG_VIDEO_TX_ISP) += sensor_$(SOC_TYPE)/$(SENSOR_HEX)
ifeq ($(ZRT_ENV_SENSOR_NUM), 2)
    obj-$(CONFIG_VIDEO_TX_ISP) += sensor_$(SOC_TYPE)/$(SENSOR1_HEX)
endif
ifeq ($(ZRT_ENV_SENSOR_NUM), 3)
    obj-$(CONFIG_VIDEO_TX_ISP) += sensor_$(SOC_TYPE)/$(SENSOR1_HEX)
    obj-$(CONFIG_VIDEO_TX_ISP) += sensor_$(SOC_TYPE)/$(SENSOR2_HEX)
endif
ifeq ($(ZRT_ENV_SENSOR_NUM), 4)
    obj-$(CONFIG_VIDEO_TX_ISP) += sensor_$(SOC_TYPE)/$(SENSOR1_HEX)
    obj-$(CONFIG_VIDEO_TX_ISP) += sensor_$(SOC_TYPE)/$(SENSOR2_HEX)
    obj-$(CONFIG_VIDEO_TX_ISP) += sensor_$(SOC_TYPE)/$(SENSOR3_HEX)
endif

$(obj)/sensor_$(SOC_TYPE)/$(SENSOR_HEX):$(obj)/lib.a

$(obj)/lib.a : FORCE
ifeq ($(CONFIG_SOC_PRJ009),y)
	@echo "现在正在链接 PRJ009 isp."
	@cp -v $(srctree)/$(src)/firmware/libPRJ009-firmware.hex $(obj)/lib.a
endif

.PHONY : FORCE
