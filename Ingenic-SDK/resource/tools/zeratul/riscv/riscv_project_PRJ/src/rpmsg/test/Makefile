# rpmsg 主机回环测试。跟小核固件**不相干**：固件那份 Makefile 是显式列源
# 文件的，不会扫到这个目录；这里只是借用同一套配置头，在 PC 上把链路跑一遍。
#
#   make -C src/rpmsg/test && ./src/rpmsg/test/loopback
#
# -I 的顺序是重点：hostenv 放最前，只为了顶掉 rpmsg_env_specific.h（主机上没有
# rt_semaphore）。rpmsg_config.h / rpmsg_platform.h 仍然取固件那两份 ——
# 几何、常量、buffer 条数都得是真正上板的那一套，否则测了个寂寞。

CC      ?= gcc
BUILD   := build
OUT     := loopback

LIB_DIR := ../../../rpmsg-lite/lib

CFLAGS  := -std=gnu11 -O0 -g -Wall -Wextra -Wno-unused-parameter \
           -Ihostenv \
           -I../../../include/rpmsg \
           -I$(LIB_DIR)/include
LDFLAGS :=

SRCS    := loopback_test.c \
           hostenv/host_env.c \
           hostenv/host_platform.c \
           $(LIB_DIR)/rpmsg_lite/rpmsg_lite.c \
           $(LIB_DIR)/rpmsg_lite/rpmsg_queue.c \
           $(LIB_DIR)/virtio/virtqueue.c \
           $(LIB_DIR)/common/llist.c

OBJS    := $(addprefix $(BUILD)/,$(notdir $(SRCS:.c=.o)))

.PHONY: all clean run

all: $(OUT)

$(OUT): $(OBJS)
	$(CC) $(OBJS) $(LDFLAGS) -o $@

$(BUILD)/%.o: %.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: hostenv/%.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: $(LIB_DIR)/rpmsg_lite/%.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: $(LIB_DIR)/virtio/%.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: $(LIB_DIR)/common/%.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

run: $(OUT)
	./$(OUT)

clean:
	rm -rf $(BUILD) $(OUT)
