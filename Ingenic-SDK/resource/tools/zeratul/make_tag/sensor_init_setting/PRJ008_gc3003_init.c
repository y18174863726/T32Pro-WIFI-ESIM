#include <syslog.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>
#include <termios.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <signal.h>
#include <getopt.h>
#include <limits.h>
#include "sensor_setting_info.h"
/*
 * I2C Device Address:
 * I2C Controller Index, which is selected based on your hardware setup.
 * For example, if I2C0 is connected to the camera gc2063 and the camera gc2063 has an address of 0x37.
 * #define CONFIG_I2C_ADDR 0x37
 * #define CONFIG_I2C_INDEX 0
 * */
#define CONFIG_I2C_ADDR				0x37
#define CONFIG_I2C_INDEX			0
#define CONFIG_I2C_SPEED			400 /* KHz */
/*
 * Camera module's serial number identifier.
 * For instance, when there are multiple sensors on a single device,this number should be defined consecutively.
 * For example, the serial number for gc2063 would be 0, for gc2063s1 it would be 1, and so forth.
 * */
#define CONFIG_SENSOR_INDEX			0
/*
 * Select the sensor initialization configuration, please refer to the definition of struct sensor_win_size.
 * If you add or reduce the initialization settings, this definition should be modified accordingly.
 * */
#define CONFIG_SENSOR_SBOOT			0
#define CONFIG_PIN_MASK				0x00ff
/*Note: if mclk=27mhz, the clock source may not be allocated*/
#define CONFIG_MCLK_RATE			24000000
/*Note: 0 is mclk0, 1 is mclk1. default 0*/
#define CONFIG_MCLK_INDEX			0
/*
 * The register length is configured based on the initialization setting, for example, 0x2000 equals 2, 0x20 equals 1.
 * */
#define CONFIG_REG_ADDR_SIZE			2
#define CONFIG_REG_VALUE_SIZE			1

/*
 * WARN: Zeratul Boot driver relies on these EXACT values. 
 * DO NOT CHANGE(SENSOR_REG_END/SENSOR_REG_DELAY). Must be 0xffff/0xfffe regardless of register width (8/16-bit). 
 * */
#define SENSOR_REG_DELAY				0xfffe
#define SENSOR_REG_END					0xffff

static struct regval_list gc3003_init_regs_2304_1296_30fps_mipi[] = {
	//mclk 24Mhz
	//mipi_data rate=632Mbps/lane
	//vts = 1340
	//window_size=2304x1296
	//row time=24.889us
	{0x03fe,0xf0},
	{0x03fe,0xf0},
	{0x03fe,0xf0},
	{0x03fe,0x00},
	{0x03f3,0x00},
	{0x03f5,0xc0},
	{0x03f6,0x06},
	{0x03f7,0x01},
	{0x03f8,0x4f},
	{0x03f9,0x13},
	{0x03fa,0x00},
	{0x03e0,0x16},
	{0x03e1,0x0d},
	{0x03e2,0x36},
	{0x03e4,0x08},
	{0x03fc,0xce},
	{0x0d05,0x05},//hts = 0x540 = 1344
	{0x0d06,0x40},//
	{0x0d76,0x00},
	{0x0d41,0x05},//vts = 0x53c = 1340
	{0x0d42,0x3c},//
	{0x0d0a,0x02},
	{0x000c,0x02},
	{0x0d0d,0x05},
	{0x0d0e,0x18},
	{0x000f,0x09},
	{0x0010,0x08},
	{0x0017,0x0c},
	{0x0d53,0x12},
	{0x0051,0x03},
	{0x0082,0x01},
	{0x0086,0x20},
	{0x008a,0x01},
	{0x008b,0x1d},
	{0x008c,0x05},
	{0x008d,0xd0},
	{0x0db7,0x01},
	{0x0db0,0x05},
	{0x0db1,0x00},
	{0x0db2,0x04},
	{0x0db3,0x54},
	{0x0db4,0x00},
	{0x0db5,0x17},
	{0x0db6,0x08},
	{0x0d25,0xcb},
	{0x0d4a,0x04},
	{0x00d2,0x70},
	{0x00d7,0x19},
	{0x00d9,0x10},
	{0x00da,0xc1},
	{0x0d55,0x1b},
	{0x0d92,0x17},
	{0x0dc2,0x30},
	{0x0d2a,0x30},
	{0x0d19,0x51},
	{0x0d29,0x30},
	{0x0d20,0x30},
	{0x0d72,0x12},
	{0x0d4e,0x12},
	{0x0d43,0x20},
	{0x0050,0x0c},
	{0x006e,0x03},
	{0x0153,0x50},
	{0x0192,0x04},
	{0x0194,0x04},
	{0x0195,0x05},
	{0x0196,0x10},
	{0x0197,0x09},
	{0x0198,0x00},
	{0x0077,0x01},
	{0x0078,0x65},
	{0x0079,0x04},
	{0x0067,0xc0},
	{0x0054,0xff},
	{0x0055,0x02},
	{0x0056,0x00},
	{0x0057,0x04},
	{0x005a,0xff},
	{0x005b,0x07},
	{0x00d5,0x03},
	{0x0102,0x10},
	{0x0d4a,0x04},
	{0x04e0,0xff},
	{0x031e,0x3e},
	{0x0159,0x01},
	{0x014f,0x28},
	{0x0150,0x40},
	{0x0026,0x00},
	{0x0d26,0xa0},
	{0x0414,0x74},
	{0x0415,0x74},
	{0x0416,0x74},
	{0x0417,0x74},
	{0x0155,0x00},
	{0x0170,0x3e},
	{0x0171,0x3e},
	{0x0172,0x3e},
	{0x0173,0x3e},
	{0x0428,0x0b},
	{0x0429,0x0b},
	{0x042a,0x0b},
	{0x042b,0x0b},
	{0x042c,0x0b},
	{0x042d,0x0b},
	{0x042e,0x0b},
	{0x042f,0x0b}, //b_use
	{0x0430,0x05},
	{0x0431,0x05},
	{0x0432,0x05},
	{0x0433,0x05},
	{0x0434,0x04},
	{0x0435,0x04},
	{0x0436,0x04},
	{0x0437,0x04}, //a_use
	{0x0438,0x18},
	{0x0439,0x18},
	{0x043a,0x18},
	{0x043b,0x18},
	{0x043c,0x1d},
	{0x043d,0x20},
	{0x043e,0x22},
	{0x043f,0x24}, //d_use
	{0x0468,0x04},
	{0x0469,0x04},
	{0x046a,0x04},
	{0x046b,0x04},
	{0x046c,0x04},
	{0x046d,0x04},
	{0x046e,0x04},
	{0x046f,0x04}, //c_use
	{0x0108,0xf0},
	{0x0109,0x80},
	{0x0d03,0x05},
	{0x0d04,0x00},
	{0x007a,0x60},
	{0x00d0,0x00},
	{0x0080,0x09},
	{0x0291,0x0f},
	{0x0292,0xff},
	{0x0201,0x27},
	{0x0202,0x53},
	{0x0203,0x4e},
	{0x0206,0x03},
	{0x0212,0x0b},
	{0x0213,0x40},
	{0x0215,0x12},
	{0x023e,0x99},
	{0x03fe,0x10},
	{0x0183,0x09},
	{0x0187,0x51},
	{0x0d22,0x04},
	{0x0d21,0x3C},
	{0x0d03,0x01},
	{0x0d04,0x28},
	{0x0d23,0x0e},
	{0x03fe,0x00},
	{SENSOR_REG_END, 0x00},/* END MARKER */
};

struct sensor_win_size gc2063_win_sizes[] = {
	{
		.regs= gc3003_init_regs_2304_1296_30fps_mipi,
		.reg_size = sizeof(gc3003_init_regs_2304_1296_30fps_mipi),
	},

};

int main(int argc, char *argv[])
{

	if (SENSOR_REG_END != 0xffff || SENSOR_REG_DELAY != 0xfffe) {
		printf("[%s: %d] Error: SENSOR_REG_END/DELAY must be 0xffff/0xfffe.\n", __FILE__, __LINE__);
		printf("Do not change these macros in tag, even if the register width is 8-bit or 16-bit!\n");
		return -1;
	}

	if (argc == 1) {
		printf("usage: xxx_init <output file name>");
	}
	char *file_path = argv[1];
	int fd = open(file_path, O_CREAT | O_RDWR | O_TRUNC, 0644);
	if (fd < 0) {
		printf("create %s failed: %s\n", file_path, strerror(errno));
		return -1;
	}
	struct sensor_win_size *wsize = &gc2063_win_sizes[CONFIG_SENSOR_SBOOT];
	struct sensor_init_setting_info setting = {
		.head = 0,
		.version = SENSOR_INIT_VERSION,
		.len = 0,
		.crc = 0,
		.index = CONFIG_SENSOR_INDEX,
		.index_max_len = (uint32_t)(SENSOR_INIT_SETTING_SIZE + SENSOR_TIMMING_SIZE + wsize->reg_size),
		.mclk_freq = CONFIG_MCLK_RATE,
		.mclk_index = CONFIG_MCLK_INDEX,
		.pin_mask  = CONFIG_PIN_MASK,
		.i2c_addr  = CONFIG_I2C_ADDR,
		.i2c_index = CONFIG_I2C_INDEX,
		.i2c_speed = CONFIG_I2C_SPEED, /* KHz */
		.reg_addr_size = CONFIG_REG_ADDR_SIZE,
		.reg_value_size = CONFIG_REG_VALUE_SIZE,
	};
	struct sensor_timming_control timming = {
		.version = SENSOR_TIME_VERSION,
		.pr_order = PWDN_RESET_ORDER,
		.pr_interval = 0,

		.pwdn_pre_enable_time = 1,
		.pwdn_gpio_num = -1,
		.pwdn_gpio_status = LOW_ENABLED,
		.pwdn_delay= 1,

		.reset_pre_enable_time = 1,
		.reset_gpio_num = -1,
		.reset_gpio_status = LOW_ENABLED,
		.reset_delay= 1,
		/*Time after end*/
		.end_delay=5,
	};
	int len;
	len = write(fd, &setting, SENSOR_INIT_SETTING_SIZE);
	if (len < 0) {
		printf("write error:%s\n", strerror(errno));
		goto out;
	}

	len += write(fd, &timming, SENSOR_TIMMING_SIZE);
	if (len < 0) {
		printf("write error:%s\n", strerror(errno));
		goto out;
	}

	len += write(fd, wsize->regs, wsize->reg_size);
	if (len < 0) {
		printf("write error:%s\n", strerror(errno));
		goto out;
	}
out:
	close(fd);
	printf("generate sensor init setting file [%s] len=%d\n", file_path, len);

	return 0;
}
