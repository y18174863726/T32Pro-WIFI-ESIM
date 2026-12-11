CROSS_COMPILE ?= mips-linux-gnu-
CC := $(CROSS_COMPILE)gcc
CFLAGS ?= -Wall -Wextra -I..
TARGET = sample_lzma

.PHONY: all clean

all: $(TARGET)

$(TARGET): sample_lzma.c ../ingenic_lzma.h
	$(CC) $(CFLAGS) -o $@ sample_lzma.c

clean:
	rm -f $(TARGET)
