
# ---------------------------------------------------------------------------
# 选型入口：make PRJ009_riscv / make PRJ008_riscv 编单支固件（工程内裸编用）。
# 新增 SOC：加入 SOC_LIST 并在 soc/<SOC>/ 放覆盖层。目标须显式列名 —— 模式规则
# ---------------------------------------------------------------------------
SOC ?= PRJ009

SENSOR_DEFAULT_NUM := 1
# SENSOR_DEFAULT_SENSOR := gc8613a
SENSOR_DEFAULT_SENSOR := sc235hai

# 手动配置：放开则不读环境变量

# SENSOR_NUM = 2
# SENSOR0 = cv5003
# SENSOR1 = cv5003
# SENSOR2 =
# SENSOR3 =

FW_GOAL := $(filter-out PRJ009_riscv PRJ008_riscv,$(filter PRJ009_% PRJ008_%,$(MAKECMDGOALS)))
ifneq ($(FW_GOAL),)
SOC := $(firstword $(subst _, ,$(FW_GOAL)))
SENSOR_NUM := $(words $(wordlist 2,99,$(subst _, ,$(FW_GOAL))))
SENSOR0 := $(word 2,$(subst _, ,$(FW_GOAL)))
SENSOR1 := $(word 3,$(subst _, ,$(FW_GOAL)))
SENSOR2 := $(word 4,$(subst _, ,$(FW_GOAL)))
SENSOR3 := $(word 5,$(subst _, ,$(FW_GOAL)))
endif

ifeq ($(SOC),PRJ009)
    SOC_PRJ009 = 1
    SOC_PRJ008 = 0
else ifeq ($(SOC),PRJ008)
    SOC_PRJ009 = 0
    SOC_PRJ008 = 1
else
    $(error SOC 只能是 PRJ009 或 PRJ008，收到的是 "$(SOC)")
endif
FW_PREFIX = $(SOC)
MOVE_TOOLS_DIR = tools_$(SOC)

SENSOR_NUM ?= $(ZRT_ENV_SENSOR_NUM)
SENSOR0 ?= $(ZRT_ENV_SENSOR)
SENSOR1 ?= $(patsubst %s1,%,$(ZRT_ENV_SENSOR1))
SENSOR2 ?= $(patsubst %s2,%,$(ZRT_ENV_SENSOR2))
SENSOR3 ?= $(patsubst %s3,%,$(ZRT_ENV_SENSOR3))

SENSOR_NUM := $(if $(SENSOR_NUM),$(SENSOR_NUM),$(SENSOR_DEFAULT_NUM))
SENSOR0    := $(if $(SENSOR0),$(SENSOR0),$(SENSOR_DEFAULT_SENSOR))

override SENSOR1 := $(patsubst %s1,%,$(SENSOR1))
override SENSOR2 := $(patsubst %s2,%,$(SENSOR2))
override SENSOR3 := $(patsubst %s3,%,$(SENSOR3))

# 单摄 / 多摄
ifeq ($(SENSOR_NUM),1)
    SINGLE_SENSOR_MODE = 1
else ifeq ($(SENSOR_NUM),2)
    SINGLE_SENSOR_MODE = 0
else ifeq ($(SENSOR_NUM),3)
    SINGLE_SENSOR_MODE = 0
else ifeq ($(SENSOR_NUM),4)
    SINGLE_SENSOR_MODE = 0
endif

# 固件输出名
ifeq ($(SENSOR_NUM),1)
    NAME = riscv_fw_$(FW_PREFIX)_${SENSOR0}.bin
else ifeq ($(SENSOR_NUM),2)
    NAME = riscv_fw_$(FW_PREFIX)_${SENSOR0}_${SENSOR1}s1.bin
else ifeq ($(SENSOR_NUM),3)
    NAME = riscv_fw_$(FW_PREFIX)_${SENSOR0}_${SENSOR1}s1_${SENSOR2}s2.bin
else ifeq ($(SENSOR_NUM),4)
    NAME = riscv_fw_$(FW_PREFIX)_${SENSOR0}_${SENSOR1}s1_${SENSOR2}s2_${SENSOR3}s3.bin
endif

FW_TAG = $(patsubst riscv_fw_%.bin,%,$(NAME))

SOC_LIST := PRJ009 PRJ008
BOARD_TARGETS := $(addsuffix _riscv,$(SOC_LIST))
.PHONY: $(BOARD_TARGETS)

.DEFAULT_GOAL := all

$(BOARD_TARGETS): %_riscv:
	@$(MAKE) --no-print-directory SOC=$* clean_dir
	@$(MAKE) --no-print-directory SOC=$* all

FW_ARGS = SOC=$(SOC) SENSOR_NUM=$(SENSOR_NUM) SENSOR0=$(SENSOR0) SENSOR1=$(SENSOR1) SENSOR2=$(SENSOR2) SENSOR3=$(SENSOR3)
PRJ009_% PRJ008_%:
	@if [ -z '$(filter clean distclean,$(MAKECMDGOALS))' ]; then \
		$(MAKE) --no-print-directory $(FW_ARGS) clean_dir; \
		$(MAKE) --no-print-directory $(FW_ARGS) all; \
	fi

NO_COLOR=\033[0m
OK_COLOR=\033[32;01m
ERROR_COLOR=\033[31;01m

SRC = ./src
APP_C_SRCC =  $(SRC)/main.c $(SRC)/riscv_timer.c $(SRC)/riscv_uart.c $(SRC)/riscv_common.c $(SRC)/riscv_gpio.c $(SRC)/riscv_hw_i2c.c
APP_C_SRCC += $(SRC)/riscv_soft_i2c.c
APP_C_SRCC += $(SRC)/riscv_sensor.c
APP_C_SRCC += $(SRC)/riscv_intp.c
# APP_C_SRCC += $(SRC)/riscv_isp.c
APP_C_SRCC += $(SRC)/riscv_tisp.c
APP_C_SRCC += $(SRC)/tag.c
APP_C_SRCC += $(SRC)/adc.c
# APP_C_SRCC += $(SRC)/crc32.c
APP_C_SRCC += $(SRC)/ctype.c
APP_C_SRCC += $(SRC)/isp_csi/isp_csi.c
APP_C_SRCC += $(SRC)/isp_firmware/system_sensor_drv.c
APP_C_SRCC += $(SRC)/isp_firmware/tx-isp-core.c
APP_C_SRCC += $(SRC)/sensor_common.c
ifeq ($(SOC_PRJ009),1)
APP_C_SRCC += $(SRC)/inno_mipi/inno_mipi_t22ulp.c
endif
APP_C_SRCC += $(SRC)/soft_ph.c
APP_C_SRCC += $(SRC)/riscv_pwm.c
APP_C_SRCC += $(SRC)/riscv_clk.c
APP_C_SRCC += $(SRC)/get_utc/riscv_get_utc.c
APP_C_SRCC += $(SRC)/standby.c
APP_C_SRCC += $(SRC)/debug.c
APP_C_SRCC += $(SRC)/riscv_fw_ver.c

RTTHREAD_DIR := ./rtthread
APP_C_SRCC += $(RTTHREAD_DIR)/bsp/board.c
APP_C_SRCC += $(RTTHREAD_DIR)/libcpu/ingenic_v0/cpuport.c
APP_C_SRCC += $(RTTHREAD_DIR)/libcpu/ingenic_v0/interrupt.c
APP_C_SRCC += $(RTTHREAD_DIR)/src/clock.c
APP_C_SRCC += $(RTTHREAD_DIR)/src/components.c
APP_C_SRCC += $(RTTHREAD_DIR)/src/cpu.c
APP_C_SRCC += $(RTTHREAD_DIR)/src/idle.c
APP_C_SRCC += $(RTTHREAD_DIR)/src/ipc.c
APP_C_SRCC += $(RTTHREAD_DIR)/src/irq.c
APP_C_SRCC += $(RTTHREAD_DIR)/src/kservice.c
APP_C_SRCC += $(RTTHREAD_DIR)/src/object.c
APP_C_SRCC += $(RTTHREAD_DIR)/src/scheduler.c
APP_C_SRCC += $(RTTHREAD_DIR)/src/thread.c
APP_C_SRCC += $(RTTHREAD_DIR)/src/timer.c

RISCV_SDIO ?= 0
ifeq ($(RISCV_SDIO),1)
APP_C_SRCC += $(SRC)/riscv_sdio.c
endif

RISCV_STANDBY_ENABLE := 0

RPMSG_ENABLE := $(strip $(if $(RPMSG_ENABLE),$(RPMSG_ENABLE),$(RISCV_STANDBY_ENABLE)))
RPMSG_LITE_DIR := ./rpmsg-lite
ifeq ($(RPMSG_ENABLE),1)

APP_C_SRCC += $(RPMSG_LITE_DIR)/lib/rpmsg_lite/rpmsg_lite.c
APP_C_SRCC += $(RPMSG_LITE_DIR)/lib/rpmsg_lite/rpmsg_queue.c
APP_C_SRCC += $(RPMSG_LITE_DIR)/lib/virtio/virtqueue.c
APP_C_SRCC += $(RPMSG_LITE_DIR)/lib/common/llist.c
APP_C_SRCC += $(SRC)/rpmsg/rpmsg_env_rtthread.c
APP_C_SRCC += $(SRC)/rpmsg/rpmsg_platform_zrt.c
APP_C_SRCC += $(SRC)/rpmsg/rpmsg_zrt.c
endif

ifeq ($(RISCV_STANDBY_ENABLE),1)
APP_C_SRCC += $(SRC)/riscv_hwspace.c
endif

APP_C_SRCC += $(SRC)/sensors/$(SENSOR0)/$(SOC)/$(SENSOR0).c

APP_C_SRCC += $(foreach i,$(shell seq 1 $$(($(SENSOR_NUM)-1))), \
	$(SRC)/sensors/$(SENSOR$(i))/$(SOC)/$(SENSOR$(i))s$(i).c \
)

# $(info APP_C_SRCC = $(APP_C_SRCC))

LD_SCRIPT ?= ./utils/link.riscv.ld
PREFIX = riscv32-ingenicv0-elf-
GXX = $(PREFIX)g++
GCC = $(PREFIX)gcc
LD  = $(PREFIX)gcc
DUMP= $(PREFIX)objdump
LIB = ./soc/$(SOC)/lib/lib_isp_$(SOC).a
OBJCOPY=$(PREFIX)objcopy

BUILD_DIR ?= ./out/$(FW_TAG)
BIN_DIR ?= ./out
SENSOR_HEADER ?= $(BUILD_DIR)/libz_sensor.h

OBJCOPY_VERLOG_OPT = --target verilog --strip-all
OBJCOPY_BIN_OPT = -O binary -R .note -R .comment -S

GCC_CFLAGS ?= $(EXC_FLAGS) -O2 -march=rv32imc -mabi=ilp32 -Wno-abi \
              -fno-builtin -fno-exceptions -ffunction-sections \
              -fomit-frame-pointer -fshort-wchar -Wall -static \
              -DSENSOR_NUM=$(SENSOR_NUM) -DSINGLE_SENSOR_MODE=$(SINGLE_SENSOR_MODE)

GCC_OPT = $(GCC_CFLAGS) -I$(BUILD_DIR) -I./include -I./src -I./src/isp_firmware/ \
          -I./soc/$(SOC)/lib/ -I./soc/$(SOC)/src/sensor -I./src/sensors \
          -I./src/get_utc \
          -I$(RTTHREAD_DIR)/include -I$(RTTHREAD_DIR)/bsp \
          -I$(RTTHREAD_DIR)/libcpu/ingenic_v0 \
          -DSOC_PRJ009=$(SOC_PRJ009) -DSOC_PRJ008=$(SOC_PRJ008) -MMD -MP

GCC_OPT += -DRISCV_STANDBY_ENABLE=$(RISCV_STANDBY_ENABLE)
ifeq ($(RISCV_SDIO),1)
GCC_OPT += -DCONFIG_RISCV_SDIO=1
endif
ifeq ($(RPMSG_ENABLE),1)
GCC_OPT += -DRPMSG_ENABLE=1 -DRT_USING_SEMAPHORE

GCC_OPT += -I./include/rpmsg -I$(RPMSG_LITE_DIR)/lib/include
endif

GC_SECTIONS ?= 1

LD_OPT  = -T $(LD_SCRIPT)
ifeq ($(GC_SECTIONS),1)
LD_OPT += -Wl,--gc-sections
endif
DUMP_OPT = $(EXTRA_DUMP_OPT)


ifneq (,$(filter release,$(MAKECMDGOALS)))
RELEASE_DIR := $(firstword $(filter-out release,$(MAKECMDGOALS)))
.PHONY: .release-dest
.release-dest:
ifneq (,$(strip $(RELEASE_DIR)))
$(RELEASE_DIR): .release-dest
	@:
endif
endif

vpath %.c  ./utils
vpath %.c  ./soc/$(SOC)/src/sensor
vpath %.c  ./soc/$(SOC)/src/isp_csi
vpath %.c  ./soc/$(SOC)/src/isp_firmware
vpath %.c  ./soc/$(SOC)/src
vpath %.c  $(sort $(dir $(APP_C_SRCC)))
vpath %.S  ./utils
vpath %.S  $(RTTHREAD_DIR)/libcpu/ingenic_v0

# KERNEL_SRCC = exception.c printf.c dbg.c
KERNEL_SRCC = exception.c printf.c
KERNEL_SRCS = crt0.boot.S
# context_gcc.S：rt_hw_interrupt_disable/enable 与 rt_hw_context_switch*；
# interrupt_gcc.S：IRQ_Handler（crt0.boot.S 的向量表指向它）。
KERNEL_SRCS += context_gcc.S interrupt_gcc.S

OBJS = $(addprefix $(BUILD_DIR)/,$(notdir $(APP_C_SRCC:.c=.o)))
# list of ASM program objects
OBJS += $(addprefix $(BUILD_DIR)/,$(notdir $(KERNEL_SRCS:.S=.o)))
OBJS += $(addprefix $(BUILD_DIR)/,$(notdir $(KERNEL_SRCC:.c=.o)))
#$(info $(OBJS))


FLAG_STAMP := $(BUILD_DIR)/.buildcfg-$(RISCV_STANDBY_ENABLE)-$(RPMSG_ENABLE)-$(RISCV_SDIO)
$(FLAG_STAMP):
	@mkdir -p $(BUILD_DIR)
	@rm -f $(BUILD_DIR)/.buildcfg-*
	@touch $@
$(OBJS): $(FLAG_STAMP)
#for debug
.PRECIOUS: $(BUILD_DIR)/%.out $(BUILD_DIR)/%.dump $(BUILD_DIR)/%.o


-include $(OBJS:.o=.d)

all:$(SENSOR_HEADER) $(BIN_DIR)/$(NAME)


$(SENSOR_HEADER): | $(BUILD_DIR)
	@echo "/* Auto-generated: 二次测光（软光敏二次查表）AE 表，来自 sensor_aetable_2nd/ */" > $@
	@i=0; while [ $$i -lt $(SENSOR_NUM) ]; do \
		case $$i in \
			0) file="libz_$(SENSOR0)_2nd.c";; \
			1) file="libz_$(SENSOR1)s1_2nd.c";; \
			2) file="libz_$(SENSOR2)s2_2nd.c";; \
			3) file="libz_$(SENSOR3)s3_2nd.c";; \
		esac; \
		echo "Processing $$file"; \
		if [ -f "./soc/$(SOC)/sensor_aetable_2nd/$$file" ]; then \
			cat "./soc/$(SOC)/sensor_aetable_2nd/$$file" >> $@; \
		elif [ -f "./sensor_aetable_2nd/$$file" ]; then \
			cat "./sensor_aetable_2nd/$$file" >> $@; \
		else \
			echo "Error: File ./sensor_aetable_2nd/$$file not found!" >&2; \
			exit 1; \
		fi; \
		i=$$((i+1)); \
	done

$(BUILD_DIR)/%.o	: %.S | $(BUILD_DIR)
	@echo "Information: compile $@"
	@$(GCC) $(GCC_OPT) -c -o $@ 	$<

$(BUILD_DIR)/%.o	: %.c | $(BUILD_DIR) $(SENSOR_HEADER)
	@echo "Information: compile $@"
	@$(GCC) $(GCC_OPT) -c -o $@ 	$<

$(BUILD_DIR)/%.o	: %.cc
	@echo "Information: compile $@"
	@$(GXX) $(GCC_OPT) -c -o	$@ 	$<


ISP_OPT ?= -g -O0

ISP_FW_DIR := $(shell d='$(CURDIR)'; for i in 1 2 3 4 5 6; do \
	if [ -d "$$d/isp_firmware/$(SOC)" ]; then echo "$$d/isp_firmware"; break; fi; \
	d=$$(dirname "$$d"); done)

ifeq ($(SKIP_ISP_FW),1)
ISP_FW_DEP :=
else ifeq ($(ISP_FW_DIR),)
ISP_FW_DEP :=
else
ISP_FW_DEP := isp_firmware
endif

.PHONY: isp_firmware
isp_firmware:
ifeq ($(ISP_FW_DIR),)
	@:
else
	@echo "Information: rebuild ISP library with $(ISP_FW_DIR)/$(SOC) → $(LIB)"
	@$(MAKE) --no-print-directory -C "$(ISP_FW_DIR)/$(SOC)" clean
	@$(MAKE) --no-print-directory -C "$(ISP_FW_DIR)/$(SOC)" ISP_OPT="$(ISP_OPT)"
	@cp "$(ISP_FW_DIR)/$(SOC)/lib_isp_$(SOC).a" "$(LIB)"
	@cp "$(ISP_FW_DIR)/$(SOC)"/include/lib_tisp*.h "./soc/$(SOC)/lib/"
endif

.PHONY: isp_firmware_all
isp_firmware_all:
ifeq ($(ISP_FW_DIR),)
	@:
else
	@set -e; for soc in $(SOC_LIST); do \
		echo "Information: rebuild ISP library with $(ISP_FW_DIR)/$$soc → ./soc/$$soc/lib/lib_isp_$$soc.a"; \
		$(MAKE) --no-print-directory -C "$(ISP_FW_DIR)/$$soc" clean; \
		$(MAKE) --no-print-directory -C "$(ISP_FW_DIR)/$$soc" ISP_OPT="$(ISP_OPT)"; \
		cp "$(ISP_FW_DIR)/$$soc/lib_isp_$$soc.a" "./soc/$$soc/lib/lib_isp_$$soc.a"; \
		cp "$(ISP_FW_DIR)/$$soc"/include/lib_tisp*.h "./soc/$$soc/lib/"; \
	done
endif

ifneq ($(ISP_FW_DEP),)
$(OBJS): | $(ISP_FW_DEP)
endif

$(BUILD_DIR)/%.out : $(OBJS) $(LIB) $(ISP_FW_DEP)
	@echo "Information: link $@"
	@$(LD) $(LD_OPT)  $(OBJS) $(LIB) -o $@ -nostdlib

$(BUILD_DIR)/%.dump : $(BUILD_DIR)/%.out
	@echo "Information: dump $@"
	@$(DUMP) $(DUMP_OPT) -D $< >| $@

$(BUILD_DIR)/%.ver : $(BUILD_DIR)/%.out $(BUILD_DIR)/%.dump
	@echo "Information: generate $@"
	@$(OBJCOPY) $(OBJCOPY_VERLOG_OPT) $< $@

$(BIN_DIR)/%.bin : $(BUILD_DIR)/%.out $(BUILD_DIR)/%.dump | $(BIN_DIR)
	@echo "Information: generate $@"
	@$(OBJCOPY) $(OBJCOPY_BIN_OPT) $< $@
	@echo "$(OK_COLOR)$(NAME) Compiler OK!$(NO_COLOR)"

%.vmem : %.ver
	@echo "Information: generate $@ memfile"
	@v2m $< $@

$(BUILD_DIR):
	@mkdir -p $@

ifneq ($(BIN_DIR),$(BUILD_DIR))
$(BIN_DIR):
	@mkdir -p $@
endif

help:
	@echo "Board targets (build one firmware per sensor inside the project): $(BOARD_TARGETS)"
	@echo ""
	@echo "Default is $(SENSOR_DEFAULT_NUM) sensor(s) $(SENSOR_DEFAULT_SENSOR); override with, e.g.:"
	@echo "  make PRJ008_riscv SENSOR_NUM=2 SENSOR0=gc2063 SENSOR1=gc2063s1"
	@echo "  same sensor twice: make PRJ009_riscv SENSOR_NUM=2 SENSOR0=cv5003 SENSOR1=cv5003"
	@echo ""
	@echo "cooker passes the same variables on the command line (board [[sensor]] wins); independent of the targets above:"
	@echo "  make SOC=PRJ008 SENSOR_NUM=1 SENSOR0=cv5003"
	@echo ""
	@echo "Use EXC_FLAGS(-DMAILBOX_EXC) specify exception handler, for example:"
	@echo "make EXC_FLAGS=-DMAILBOX_EXC"
	@echo ""
	@echo "Use LD_SCRIPT specify link file (default: $(LD_SCRIPT)):"
	@echo "make LD_SCRIPT=./utils/link.riscv.ld"

.PHONY: clean distclean clean_dir build_clean
clean:
	@if [ -d $(BIN_DIR) ]; then find $(BIN_DIR) -mindepth 1 -maxdepth 1 -type d -exec rm -rf {} +; fi
	@if [ "$(BUILD_DIR)" != "$(BIN_DIR)" ] && [ -d $(BUILD_DIR) ]; then rm -rf $(BUILD_DIR); fi
clean_dir:
	@rm -rf $(BUILD_DIR)
distclean:
	@if [ -d $(BIN_DIR) ]; then find $(BIN_DIR) -mindepth 1 -maxdepth 1 -exec rm -rf {} +; fi
	@if [ "$(BUILD_DIR)" != "$(BIN_DIR)" ] && [ -d $(BUILD_DIR) ]; then rm -rf $(BUILD_DIR); fi
	@rm -f *.bin
build_clean:
	@rm -rf $(BUILD_DIR)
	@rm -rf *.a
	@rm -f $(SENSOR_HEADER)
move:
	@echo "Deploying ${NAME}..."
	@if [ -d "${ZRT_ENV_TOP_DIR}/prebuilt/$(MOVE_TOOLS_DIR)/zeratul/make_tag/riscv_fw/" ]; then \
		cp -v $(BIN_DIR)/${NAME} "${ZRT_ENV_TOP_DIR}/prebuilt/$(MOVE_TOOLS_DIR)/zeratul/make_tag/riscv_fw/"; \
	elif [ -d "${TASSADAR_ENV_RESOURCE_DIR}/$(MOVE_TOOLS_DIR)/zeratul/make_tag/riscv_fw/" ]; then \
		cp -v $(BIN_DIR)/${NAME} "${TASSADAR_ENV_RESOURCE_DIR}/$(MOVE_TOOLS_DIR)/zeratul/make_tag/riscv_fw/"; \
	elif [ -d "${TASSADAR_ENV_OPENSOURCE_DIR}/tag/make_tag/riscv_fw/" ]; then \
		cp -v $(BIN_DIR)/${NAME} "${TASSADAR_ENV_OPENSOURCE_DIR}/tag/make_tag/riscv_fw/"; \
	else \
		echo "Warning: No valid destination directory found!"; \
	fi


RELEASE_NAME = riscv_project_PRJ
.PHONY: release
release: isp_firmware_all
	@if [ -z "$(strip $(RELEASE_DIR))" ]; then \
		echo "release needs a destination: make release <parent-dir>" >&2; exit 1; \
	fi
	@set -e; \
	dest="$(abspath $(RELEASE_DIR))/$(RELEASE_NAME)"; \
	cur="$(abspath $(CURDIR))"; \
	case "$$cur/" in "$$dest/"*) \
		echo "refusing to delete, destination contains current directory: $$dest" >&2; exit 1;; \
	esac; \
	if [ -e "$$dest" ]; then \
		echo "Removing existing destination: $$dest"; \
		rm -rf "$$dest"; \
	fi; \
	mkdir -p "$$dest"; \
	self=""; \
	case "$$dest/" in "$(CURDIR)/"*) self="--exclude=/$${dest#$(CURDIR)/}";; esac; \
	rsync -a $$self \
		--exclude '/out/' \
		--exclude '/doc/' \
		--exclude '/include/libz_sensor.h' \
		--exclude '/isp_firmware/' \
		--exclude '.omc/' \
		--exclude '*.bin' \
		./ "$$dest/"; \
	mkdir -p "$$dest/doc"; \
	echo "release → $$dest"; \
	if command -v cooker >/dev/null 2>&1 && cooker doc riscv --check >/dev/null 2>&1; then \
		cooker doc riscv --to "$$dest/doc" || true; \
		rsync -am --include='*/' --include='*.pdf' --exclude='*' "$$dest/doc/" ./doc/; \
	else \
		rsync -am --include='*/' --include='*.pdf' --exclude='*' ./doc/ "$$dest/doc/"; \
	fi
