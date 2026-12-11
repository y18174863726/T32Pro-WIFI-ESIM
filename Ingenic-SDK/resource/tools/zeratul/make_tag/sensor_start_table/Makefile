CC:=gcc
CFLAGS := -Wall $(INC_PATH)
SENSOR_CONFIGS := $(shell awk '/^\#define CONFIG_SENSOR[0-9]*/ {print $$3}' ../config.h | sort)

all: $(SENSOR_CONFIGS)

$(SENSOR_CONFIGS):
	echo "#include \"libz_$@.c\"" > libz_config.h
	gcc $(CFLAGS) main.c -o main
	./main $@_ae_table.bin

print-val:
	@echo "$(SENSOR_CONFIGS)"
	@echo "$(CURDIR)"
clean:
	rm -rf ./main ./*.bin
.PHONY: all clean
