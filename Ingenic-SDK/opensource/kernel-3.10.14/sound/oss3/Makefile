ifeq ($(CONFIG_SOC_PRJ007),y)
EXTRA_CFLAGS += -I$(src)/include

# kbuild 不会为 obj-y 里带路径的 .o 建输出目录，O= 构建时手工补建
ifneq ($(KBUILD_SRC),)
$(shell mkdir -p $(obj)/host/PRJ007/dmic/as-fmtcov)
$(shell mkdir -p $(obj)/host/PRJ007/dmic/as-dbus)
$(shell mkdir -p $(obj)/host/PRJ007/dmic/as-dma)
$(shell mkdir -p $(obj)/host/PRJ007/dmic/as-dmic)
$(shell mkdir -p $(obj)/inner_codecs/PRJ007)
$(shell mkdir -p $(obj)/boards)
endif

ifeq ($(CONFIG_COMPILE_JZSOUND_OSS3_INTO_KO),m)
obj-m     += audio.o

audio-objs := audio_dsp.o audio_debug.o
audio-objs += host/PRJ007/audio_aic.o
audio-objs += inner_codecs/PRJ007/codec.o
audio-objs += host/PRJ007/dmic/as-fmtcov/as-fmtcov.o
audio-objs += host/PRJ007/dmic/as-dbus/as-dbus.o
audio-objs += host/PRJ007/dmic/as-dma/as-dma.o
audio-objs += host/PRJ007/dmic/as-dmic/as-dmic.o
audio-objs += boards/PRJ007_platform.o
else ifeq ($(CONFIG_COMPILE_JZSOUND_OSS3_INTO_KO),y)
obj-y += audio_dsp.o audio_debug.o
obj-y += host/PRJ007/audio_aic.o
obj-y += inner_codecs/PRJ007/codec.o
obj-y += host/PRJ007/dmic/as-fmtcov/as-fmtcov.o
obj-y += host/PRJ007/dmic/as-dbus/as-dbus.o
obj-y += host/PRJ007/dmic/as-dma/as-dma.o
obj-y += host/PRJ007/dmic/as-dmic/as-dmic.o
obj-y += boards/PRJ007_platform.o
endif
else ifeq ($(CONFIG_SOC_PRJ009),y)
EXTRA_CFLAGS += -I$(src)/include

# kbuild 不会为 obj-y 里带路径的 .o 建输出目录，O= 构建时手工补建
ifneq ($(KBUILD_SRC),)
$(shell mkdir -p $(obj)/host/PRJ009/dmic/as-fmtcov)
$(shell mkdir -p $(obj)/host/PRJ009/dmic/as-dbus)
$(shell mkdir -p $(obj)/host/PRJ009/dmic/as-dma)
$(shell mkdir -p $(obj)/host/PRJ009/dmic/as-dmic)
$(shell mkdir -p $(obj)/inner_codecs/PRJ009)
$(shell mkdir -p $(obj)/boards)
endif

ifeq ($(CONFIG_COMPILE_JZSOUND_OSS3_INTO_KO),m)
obj-m     += audio.o

audio-objs := audio_dsp.o audio_debug.o
audio-objs += host/PRJ009/audio_aic.o
audio-objs += inner_codecs/PRJ009/codec.o
audio-objs += boards/PRJ009_platform.o
audio-objs += host/PRJ009/dmic/as-fmtcov/as-fmtcov.o
audio-objs += host/PRJ009/dmic/as-dbus/as-dbus.o
audio-objs += host/PRJ009/dmic/as-dma/as-dma.o
audio-objs += host/PRJ009/dmic/as-dmic/as-dmic.o
else ifeq ($(CONFIG_COMPILE_JZSOUND_OSS3_INTO_KO),y)
obj-y += audio_dsp.o audio_debug.o
obj-y += host/PRJ009/audio_aic.o
obj-y += inner_codecs/PRJ009/codec.o
obj-y += boards/PRJ009_platform.o
obj-y += host/PRJ009/dmic/as-fmtcov/as-fmtcov.o
obj-y += host/PRJ009/dmic/as-dbus/as-dbus.o
obj-y += host/PRJ009/dmic/as-dma/as-dma.o
obj-y += host/PRJ009/dmic/as-dmic/as-dmic.o
endif
else
EXTRA_CFLAGS += -I$(src)/include

# kbuild 不会为 obj-y 里带路径的 .o 建输出目录，O= 构建时手工补建
ifneq ($(KBUILD_SRC),)
$(shell mkdir -p $(obj)/host/PRJ008)
$(shell mkdir -p $(obj)/inner_codecs/PRJ008)
$(shell mkdir -p $(obj)/boards)
endif

ifeq ($(CONFIG_COMPILE_JZSOUND_OSS3_INTO_KO),m)
obj-m     += audio.o

audio-objs := audio_dsp.o audio_debug.o
audio-objs += host/PRJ008/audio_aic.o
audio-objs += inner_codecs/PRJ008/codec.o
audio-objs += boards/PRJ008_platform.o
else ifeq ($(CONFIG_COMPILE_JZSOUND_OSS3_INTO_KO),y)
obj-y += audio_dsp.o audio_debug.o
obj-y += host/PRJ008/audio_aic.o
obj-y += inner_codecs/PRJ008/codec.o
obj-y += boards/PRJ008_platform.o
endif
endif
