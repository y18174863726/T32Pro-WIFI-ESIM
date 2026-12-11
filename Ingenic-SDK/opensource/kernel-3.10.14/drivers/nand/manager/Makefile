
KBUILD_CFLAGS	+= -Idrivers/nand/inc/ \
		-Idrivers/nand/manager/inc/ \
		-Idrivers/nand/manager/inc/os/

# kbuild 不会为 obj-y 里带路径的 .o 建输出目录，O= 构建时手工补建
ifneq ($(KBUILD_SRC),)
$(shell mkdir -p $(obj)/os)
endif

obj-y		+= os/NandAlloc.o os/NandSemaphore.o \
		os/NandThread.o os/clib.o os/nanddebug.o

obj-y		+= nm_interface.o
