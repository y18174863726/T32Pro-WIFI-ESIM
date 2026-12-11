# sample-Ai-MERT-AEC 的主机侧自测
#
# 用本机 gcc 把 ../sample-Ai-MERT-AEC.c 和假的 IMP/MERT 桩（stub_imp_mert.c）编在一起，
# 在 PC 上跑一遍录音/放音线程、拼帧、参考帧对齐和退出路径（run.sh）。它只验证 sample
# 自己的逻辑，不能代替板端测试；本目录不参与板端编译，../Makefile 不会用到它。
#
#   make                        编译并运行
#   make SAN=address,undefined  同上，带 ASan/UBSan，任何报告都会让检查失败
#   make SAN=thread             同上，带 TSan，发现数据竞争即失败（桩的时钟自动放慢，约 3 分钟）
#   make clean
#
#   HOSTCC       本机编译器，默认 gcc
#   SDK_INC_DIR  SDK 头文件目录（<imp/imp_audio.h>），默认 media/zh/include
#   MERT_INC_DIR MERT 头文件目录，默认 ../mert/include

HOSTCC ?= gcc
SDK_INC_DIR ?= ../../../../include
MERT_INC_DIR ?= ../mert/include
SAN ?=

SAMPLE := ../sample-Ai-MERT-AEC.c
STUB := stub_imp_mert.c
HEADERS := $(wildcard $(MERT_INC_DIR)/*.h) $(SDK_INC_DIR)/imp/imp_audio.h
BIN := out/sample-host

# TSan 下桩的处理时间超过 5 倍速时钟的一帧，要把桩的时钟放慢
FRAME_US := $(if $(filter thread,$(SAN)),200000,8000)

CFLAGS = -std=gnu99 -Wall -Wextra -Wno-unused-parameter -O2 -g \
	-I$(MERT_INC_DIR) -I$(SDK_INC_DIR) -DTNPU_DEV_NODE='"/dev/null"' -DAI_TEARDOWN_SETTLE_S=0 \
	$(if $(SAN),-fno-sanitize-recover=all $(addprefix -fsanitize=,$(SAN)))
LDLIBS = -pthread -lm -lrt

# 带 TSan 时下面先出现包装脚本的规则，这里明确默认目标
.DEFAULT_GOAL := all

ifeq ($(filter thread,$(SAN)),)
RUN_BIN := $(BIN)
else
# TSan 在地址随机化位数较多的内核上启动失败（unexpected memory mapping），经这个包装脚本
# 关闭 ASLR 后再运行
RUN_BIN := out/sample-host-wrap

$(RUN_BIN): $(BIN)
	printf '#!/bin/bash\nexec setarch %s -R %s "$$@"\n' "$(shell uname -m)" "$(abspath $(BIN))" > $@
	chmod +x $@
endif

.PHONY: all run clean

all: run

$(BIN): $(SAMPLE) $(STUB) run.sh $(HEADERS)
	mkdir -p out
	$(HOSTCC) $(CFLAGS) -o $@ $(SAMPLE) $(STUB) $(LDLIBS)

# 通过后删除临时目录；失败时保留下来，便于查看里面的 run.log 和 report.txt
run: $(RUN_BIN)
	rm -rf out/run && mkdir -p out/run
	TSAN_OPTIONS=halt_on_error=1 STUB_FRAME_US=$(FRAME_US) \
		bash run.sh $(RUN_BIN) out/run && rm -rf out/run

clean:
	rm -rf out
