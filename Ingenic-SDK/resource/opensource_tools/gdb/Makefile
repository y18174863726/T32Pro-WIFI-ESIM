TOOLS_TOP_DIR := $(shell pwd)
TOOL_TAR_BALL := gdb-7.9.1.tar.gz
TOOL_TAR_BALL2 := ncurses-6.0.tar.gz
TOOL_NAME := gdb-7.9.1
TOOL_NAME2 := ncurses-6.0
TOOL_BIN := inst
TOOL_BIN2 := bin
OSDRV_CROSS ?= mips-linux-gnu
#OSDRV_CROSS_CFLAGS ?= -march=mips32r2 -muclibc -std=gnu89 -flax-vector-conversions -U_MIPS_ISA -D_MIPS_ISA=_MIPS_ISA_MIPS32     #ingenic-toolchain720 uclibc
#OSDRV_CROSS_CFLAGS ?= -march=mips32  -Wno-array-bounds -std=gnu89 #ingenic-toolchain540
OSDRV_CROSS_CFLAGS ?= -march=mips32  -Wno-array-bounds -muclibc -std=gnu89 #ingenic-toolchain540
#OSDRV_CROSS_CFLAGS ?= -march=mips32 -muclibc -mabi=32 -mgp32 -mfp32 -msoft-float -Wno-array-bounds #ingenic-toolchain472 uclibc
all:
	-rm $(TOOLS_TOP_DIR)/$(TOOL_NAME) -rf;
	-rm $(TOOLS_TOP_DIR)/$(TOOL_NAME2) -rf;
	tar -xf $(TOOL_TAR_BALL2);
	mkdir -p $(TOOLS_TOP_DIR)/$(TOOL_BIN)/;
	cd $(TOOLS_TOP_DIR)/$(TOOL_NAME2)/; \
		./configure --host=$(OSDRV_CROSS) CFLAGS="$(OSDRV_CROSS_CFLAGS)" CPPFLAGS="-P" \
		LDFLAGS="$(OSDRV_CROSS_CFLAGS)" --prefix=$(TOOLS_TOP_DIR)/$(TOOL_BIN)/; \
		make -j > /dev/null; \
		make install;\
	cd -;
	tar -xf $(TOOL_TAR_BALL);
	mkdir -p $(TOOLS_TOP_DIR)/$(TOOL_BIN)/;
	cd $(TOOLS_TOP_DIR)/$(TOOL_NAME)/; \
		./configure --host=$(OSDRV_CROSS) CFLAGS="$(OSDRV_CROSS_CFLAGS) -lm"\
		LDFLAGS="$(OSDRV_CROSS_CFLAGS)" --disable-tui\
		LDFLAGS=-L$(TOOLS_TOP_DIR)/$(TOOL_BIN)/lib --prefix=$(TOOLS_TOP_DIR)/$(TOOL_BIN2); gdb_cv_prfpregset_t_broken=no \
		make -j > /dev/null; \
		make install;\
	cd -;
	mv $(TOOLS_TOP_DIR)/$(TOOL_NAME)/gdb/gdb $(TOOLS_TOP_DIR)/gdb-$(OSDRV_CROSS) -f; \
	rm -rf bin inst

.PHONY: clean
clean:
	-cd $(TOOLS_TOP_DIR)/$(TOOL_NAME)/ &&\
	make -C $(TOOLS_TOP_DIR)/$(TOOL_NAME)/ clean && \
	cd -
	-cd $(TOOLS_TOP_DIR)/$(TOOL_NAME2)/ &&\
	make -C $(TOOLS_TOP_DIR)/$(TOOL_NAME2)/ clean && \
	cd -

.PHONY: distclean
distclean:
	-rm $(TOOLS_TOP_DIR)/$(TOOL_NAME) -rf;
	-rm $(TOOLS_TOP_DIR)/$(TOOL_NAME2) -rf;
	-rm $(TOOLS_TOP_DIR)/$(TOOL_BIN) -rf;
	-rm $(TOOLS_TOP_DIR)/$(TOOL_BIN2) -rf;
	-rm gdb-mips-linux-gnu -rf;

