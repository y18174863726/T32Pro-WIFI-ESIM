include ../Makefile.param

COMMON_SRC := $(wildcard ../common/*.c)
COMMON_OBJ := $(COMMON_SRC:%.c=%.o)

SAMPLES_SRC := $(wildcard *.c)
SAMPLES_OBJ := $(SAMPLES_SRC:%.c=%.o)

SAMPLES := $(SAMPLES_OBJ:%.o=%)
VOXA_SAMPLE := sample-Audio-Algo-voxa

all: 	$(SAMPLES)

$(SAMPLES):%:%.o $(SDK_LIB_DIR)/libimp.a $(SDK_LIB_DIR)/libalog.a $(COMMON_OBJ)
	$(CC) $(LDFLAG) -o $@ $^ $(LIBS) $(SDK_LIB_DIR)/libsysutils.a -lpthread -lm -lrt -ldl
	$(STRIP) $@

$(VOXA_SAMPLE): LIBS += $(SDK_LIB_DIR)/libaudio.so $(SDK_LIB_DIR)/libvoxa.so

%.o:%.c sample-common.h
	$(CC) -c $(CFLAGS) $< -o $@

clean:
	rm -f *.o *~; rm -f ../common/*.o

distclean: clean
	rm -f $(SAMPLES)
