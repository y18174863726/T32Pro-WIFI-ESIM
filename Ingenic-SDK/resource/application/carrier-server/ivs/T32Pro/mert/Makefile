CROSS_COMPILE ?= /home/xtan/tools/mips-gcc540-glibc222-r3.3.7.mxu2.cve2/bin/mips-linux-gnu-
MERT_CC ?= $(CROSS_COMPILE)gcc

SAMPLE_SRC := sample/new/sample_aec.c
COMPAT_SAMPLE_SRC := sample/compat/sample_aec.c
PUBLIC_HEADERS := include/mert.h include/mert_config.h include/mert_aec_api.h include/version.h
CFLAGS_COMMON := -Os -Wall -EL -march=mips32r2 -std=gnu99 -Wno-array-bounds -fvisibility=hidden -ldl -mmxu2 -fPIC -DPRJ009 -DMERT_AEC_16K_FRAME_MS=40 -Iinclude -Isample
LDLIBS_COMMON := -lstdc++ -lm -pthread -ldl

GLIBC_SHARED := bin/glibc/shared_sample_aec_glibc
GLIBC_STATIC := bin/glibc/static_sample_aec_glibc
UCLIBC_SHARED := bin/uclibc/shared_sample_aec_uclibc
UCLIBC_STATIC := bin/uclibc/static_sample_aec_uclibc
GLIBC_COMPAT_SHARED := bin/glibc/shared_sample_aec_compat_glibc
GLIBC_COMPAT_STATIC := bin/glibc/static_sample_aec_compat_glibc
UCLIBC_COMPAT_SHARED := bin/uclibc/shared_sample_aec_compat_uclibc
UCLIBC_COMPAT_STATIC := bin/uclibc/static_sample_aec_compat_uclibc

.PHONY: all glibc uclibc shared static clean help run

all: $(GLIBC_SHARED) $(GLIBC_STATIC) $(UCLIBC_SHARED) $(UCLIBC_STATIC) \
     $(GLIBC_COMPAT_SHARED) $(GLIBC_COMPAT_STATIC) \
     $(UCLIBC_COMPAT_SHARED) $(UCLIBC_COMPAT_STATIC)

glibc: $(GLIBC_SHARED) $(GLIBC_STATIC) $(GLIBC_COMPAT_SHARED) $(GLIBC_COMPAT_STATIC)
uclibc: $(UCLIBC_SHARED) $(UCLIBC_STATIC) $(UCLIBC_COMPAT_SHARED) $(UCLIBC_COMPAT_STATIC)
shared: $(GLIBC_SHARED) $(UCLIBC_SHARED) $(GLIBC_COMPAT_SHARED) $(UCLIBC_COMPAT_SHARED)
static: $(GLIBC_STATIC) $(UCLIBC_STATIC) $(GLIBC_COMPAT_STATIC) $(UCLIBC_COMPAT_STATIC)

$(GLIBC_SHARED): $(SAMPLE_SRC) $(PUBLIC_HEADERS) lib/glibc/libmert.so lib/glibc/liburanus_core.so lib/glibc/liburanus_tensor.so lib/glibc/libaie.so
	@mkdir -p $(dir $@)
	$(MERT_CC) $(CFLAGS_COMMON) -o $@ $(SAMPLE_SRC) -Llib/glibc -Wl,-rpath,'$$ORIGIN/../../lib/glibc' -lmert -luranus_core -luranus_tensor -laie $(LDLIBS_COMMON)

$(GLIBC_STATIC): $(SAMPLE_SRC) $(PUBLIC_HEADERS) lib/glibc/libmert.a lib/glibc/liburanus_core.a lib/glibc/liburanus_tensor.a lib/glibc/libaie.a
	@mkdir -p $(dir $@)
	$(MERT_CC) $(CFLAGS_COMMON) -o $@ $(SAMPLE_SRC) -Wl,--whole-archive lib/glibc/libmert.a -Wl,--no-whole-archive -Wl,--start-group lib/glibc/liburanus_core.a lib/glibc/liburanus_tensor.a lib/glibc/libaie.a -Wl,--end-group $(LDLIBS_COMMON)

$(UCLIBC_SHARED): $(SAMPLE_SRC) $(PUBLIC_HEADERS) lib/uclibc/libmert.so lib/uclibc/liburanus_core.so lib/uclibc/liburanus_tensor.so lib/uclibc/libaie.so
	@mkdir -p $(dir $@)
	$(MERT_CC) $(CFLAGS_COMMON) -muclibc -o $@ $(SAMPLE_SRC) -Llib/uclibc -Wl,-rpath,'$$ORIGIN/../../lib/uclibc' -lmert -luranus_core -luranus_tensor -laie $(LDLIBS_COMMON)

$(UCLIBC_STATIC): $(SAMPLE_SRC) $(PUBLIC_HEADERS) lib/uclibc/libmert.a lib/uclibc/liburanus_core.a lib/uclibc/liburanus_tensor.a lib/uclibc/libaie.a
	@mkdir -p $(dir $@)
	$(MERT_CC) $(CFLAGS_COMMON) -muclibc -o $@ $(SAMPLE_SRC) -Wl,--whole-archive lib/uclibc/libmert.a -Wl,--no-whole-archive -Wl,--start-group lib/uclibc/liburanus_core.a lib/uclibc/liburanus_tensor.a lib/uclibc/libaie.a -Wl,--end-group $(LDLIBS_COMMON)

$(GLIBC_COMPAT_SHARED): $(COMPAT_SAMPLE_SRC) $(PUBLIC_HEADERS) lib/glibc/libmert.so lib/glibc/liburanus_core.so lib/glibc/liburanus_tensor.so lib/glibc/libaie.so
	@mkdir -p $(dir $@)
	$(MERT_CC) $(CFLAGS_COMMON) -o $@ $(COMPAT_SAMPLE_SRC) -Llib/glibc -Wl,-rpath,'$$ORIGIN/../../lib/glibc' -lmert -luranus_core -luranus_tensor -laie $(LDLIBS_COMMON)

$(GLIBC_COMPAT_STATIC): $(COMPAT_SAMPLE_SRC) $(PUBLIC_HEADERS) lib/glibc/libmert.a lib/glibc/liburanus_core.a lib/glibc/liburanus_tensor.a lib/glibc/libaie.a
	@mkdir -p $(dir $@)
	$(MERT_CC) $(CFLAGS_COMMON) -o $@ $(COMPAT_SAMPLE_SRC) -Wl,--whole-archive lib/glibc/libmert.a -Wl,--no-whole-archive -Wl,--start-group lib/glibc/liburanus_core.a lib/glibc/liburanus_tensor.a lib/glibc/libaie.a -Wl,--end-group $(LDLIBS_COMMON)

$(UCLIBC_COMPAT_SHARED): $(COMPAT_SAMPLE_SRC) $(PUBLIC_HEADERS) lib/uclibc/libmert.so lib/uclibc/liburanus_core.so lib/uclibc/liburanus_tensor.so lib/uclibc/libaie.so
	@mkdir -p $(dir $@)
	$(MERT_CC) $(CFLAGS_COMMON) -muclibc -o $@ $(COMPAT_SAMPLE_SRC) -Llib/uclibc -Wl,-rpath,'$$ORIGIN/../../lib/uclibc' -lmert -luranus_core -luranus_tensor -laie $(LDLIBS_COMMON)

$(UCLIBC_COMPAT_STATIC): $(COMPAT_SAMPLE_SRC) $(PUBLIC_HEADERS) lib/uclibc/libmert.a lib/uclibc/liburanus_core.a lib/uclibc/liburanus_tensor.a lib/uclibc/libaie.a
	@mkdir -p $(dir $@)
	$(MERT_CC) $(CFLAGS_COMMON) -muclibc -o $@ $(COMPAT_SAMPLE_SRC) -Wl,--whole-archive lib/uclibc/libmert.a -Wl,--no-whole-archive -Wl,--start-group lib/uclibc/liburanus_core.a lib/uclibc/liburanus_tensor.a lib/uclibc/libaie.a -Wl,--end-group $(LDLIBS_COMMON)

RUN_LIBC ?= uclibc
RUN_LINK ?= shared
SAMPLE_RATE ?= 16000
MODEL_FILE ?= model_16k.mgk
MODEL ?= model_zoo/PRJ009/$(RUN_LIBC)/$(MODEL_FILE)
MIC ?=
FAR ?=
RUN_TARGET := bin/$(RUN_LIBC)/$(RUN_LINK)_sample_aec_$(RUN_LIBC)
RUN_ARGS := $(MIC)
ifneq ($(strip $(FAR)),)
RUN_ARGS += $(FAR)
endif
RUN_ARGS += --sample-rate $(SAMPLE_RATE)

run: $(RUN_TARGET)
	@if [ -z "$(MIC)" ]; then \
		echo "Usage: make run MIC=/path/mic.pcm [FAR=/path/far.pcm] [RUN_LIBC=glibc|uclibc] [RUN_LINK=shared|static] [SAMPLE_RATE=16000]"; \
		exit 2; \
	fi
	@if [ ! -f "$(MODEL)" ]; then \
		echo "Missing model: $(MODEL)"; \
		exit 2; \
	fi
	cp -f "$(MODEL)" model.mgk
	LD_LIBRARY_PATH=lib/$(RUN_LIBC):$$LD_LIBRARY_PATH ./$(RUN_TARGET) $(RUN_ARGS)

clean:
	rm -rf bin model.mgk output_aec.pcm

help:
	@echo "Build sample: make [glibc|uclibc] [shared|static]"
	@echo "Run on board: make run MIC=mic.pcm [FAR=far.pcm] [RUN_LIBC=glibc|uclibc] [RUN_LINK=shared|static] [SAMPLE_RATE=16000]"
	@echo "Shared samples need libmert.so + liburanus_core.so + liburanus_tensor.so + libaie.so."
