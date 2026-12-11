HOST_CC = gcc
HOST_CFLAGS = -O2 -Wall

CROSS_CC = mips-linux-gnu-gcc
CROSS_STRIP = mips-linux-gnu-strip
CROSS_CFLAGS = -O2 -Wall -muclibc
CROSS_LDFLAG = -muclibc
PROGS = tag_generator tag_generator_host get_fwinfo get_fwinfo_host

all: $(PROGS)

tag_generator: tag_generator.cross.o
	$(CROSS_CC) $(CROSS_LDFLAG) -o $@ $^
	$(CROSS_STRIP) $@

tag_generator_host: tag_generator.host.o
	$(HOST_CC) $(HOST_LDFLAG) -o $@ $^

get_fwinfo: get_fwinfo.cross.o
	$(CROSS_CC) $(CROSS_LDFLAG) -o $@ $^
	$(CROSS_STRIP) $@

get_fwinfo_host: get_fwinfo.host.o
	$(HOST_CC) $(HOST_LDFLAG) -o $@ $^

CONFIG_CAMERA_NUMS := $(shell grep "define CONFIG_CAMERA_NUMS" ../config.h | awk '{print $$3}')

%.host.o:%.c
	$(HOST_CC) -c $(HOST_CFLAGS) $< -o $@ -DCONFIG_SENSOR_NUM=$(CONFIG_CAMERA_NUMS)

%.cross.o:%.c
	$(CROSS_CC) -c $(CROSS_CFLAGS) $< -o $@

clean:
	rm -f *.o *~

distclean: clean
	rm -f $(PROGS)
