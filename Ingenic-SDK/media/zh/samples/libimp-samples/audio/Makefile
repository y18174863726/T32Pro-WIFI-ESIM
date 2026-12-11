include ../Makefile.param

COMMON_SRC := $(wildcard ../common/*.c)
COMMON_OBJ := $(COMMON_SRC:%.c=%.o)

SAMPLES_SRC := $(wildcard *.c)
SAMPLES_OBJ := $(SAMPLES_SRC:%.c=%.o)

SAMPLES := $(SAMPLES_OBJ:%.o=%)
VOXA_SAMPLE := sample-Audio-Algo-voxa
MERT_SAMPLE := sample-Ai-MERT-AEC

all: 	$(SAMPLES)

$(filter-out $(MERT_SAMPLE),$(SAMPLES)):%:%.o $(SDK_LIB_DIR)/libimp.a $(SDK_LIB_DIR)/libalog.a $(COMMON_OBJ)
	$(CC) $(LDFLAG) -o $@ $^ $(LIBS) $(SDK_LIB_DIR)/libsysutils.a -lpthread -lm -lrt -ldl
	$(STRIP) $@

$(VOXA_SAMPLE): LIBS += $(SDK_LIB_DIR)/libaudio.so $(SDK_LIB_DIR)/libvoxa.so

# sample-Ai-MERT-AEC：MERT 0.2.x（AI 降噪 + 回声消除，模型跑在 TNPU 上）。
# 头文件、静态库和模型在 mert/ 下，用法见 README-MERT.md。MERT 发布包换版本时可以
# 用 MERT_DIR=<发布包目录> 指向目录结构相同的另一份（include/、lib/<libc>/）。
MERT_DIR ?= mert
ifeq ($(CONFIG_UCLIBC_BUILD), y)
MERT_LIB_DIR := $(MERT_DIR)/lib/uclibc
else
MERT_LIB_DIR := $(MERT_DIR)/lib/glibc
endif
MERT_LIBS := libmert.a liburanus_core.a liburanus_tensor.a libaie.a
# 与其它 sample 不同，这个目标不用 --gc-sections（与 MERT 发布包自带 sample 的链接方式一致）
MERT_COMMA := ,
MERT_LDFLAG := $(filter-out -Wl$(MERT_COMMA)-gc-sections,$(LDFLAG))

$(MERT_SAMPLE).o: CFLAGS += -I$(MERT_DIR)/include -mmxu2 -DPRJ009 -DMERT_AEC_16K_FRAME_MS=40

# 单独写链接命令：libmert.a 要整个链入，Uranus 库成组解析。MERT 静态链入后，板端
# 不会再去加载 /system/lib 下旧版的 libmert.so。
$(MERT_SAMPLE): $(MERT_SAMPLE).o $(SDK_LIB_DIR)/libimp.a $(SDK_LIB_DIR)/libalog.a $(COMMON_OBJ) \
		$(addprefix $(MERT_LIB_DIR)/,$(MERT_LIBS))
	$(CC) $(MERT_LDFLAG) -o $@ $(MERT_SAMPLE).o $(COMMON_OBJ) \
		$(SDK_LIB_DIR)/libimp.a $(SDK_LIB_DIR)/libalog.a $(SDK_LIB_DIR)/libsysutils.a \
		-Wl,--whole-archive $(MERT_LIB_DIR)/libmert.a -Wl,--no-whole-archive \
		-Wl,--start-group $(MERT_LIB_DIR)/liburanus_core.a $(MERT_LIB_DIR)/liburanus_tensor.a \
		$(MERT_LIB_DIR)/libaie.a -Wl,--end-group -lstdc++ -lpthread -lm -lrt -ldl
	$(STRIP) $@

%.o:%.c sample-common.h
	$(CC) -c $(CFLAGS) $< -o $@

clean:
	rm -f *.o *~; rm -f ../common/*.o

distclean: clean
	rm -f $(SAMPLES)
