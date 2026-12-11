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
 * For example, if I2C0 is connected to the camera os04d10 and the camera os04d10 has an address of 0x37.
 * #define CONFIG_I2C_ADDR 0x37
 * #define CONFIG_I2C_INDEX 0
 * */
#define CONFIG_I2C_ADDR				0x3c
#define CONFIG_I2C_INDEX			0
#define CONFIG_I2C_SPEED			400 /* KHz */
/*
 * Camera module's serial number identifier.
 * For instance, when there are multiple sensors on a single device,this number should be defined consecutively.
 * For example, the serial number for os04d10 would be 0, for os04d10s1 it would be 1, and so forth.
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
#define CONFIG_REG_ADDR_SIZE			1
#define CONFIG_REG_VALUE_SIZE			1

/*
 * WARN: Zeratul Boot driver relies on these EXACT values. 
 * DO NOT CHANGE(SENSOR_REG_END/SENSOR_REG_DELAY). Must be 0xffff/0xfffe regardless of register width (8/16-bit). 
 * */
#define SENSOR_REG_DELAY				0xfffe
#define SENSOR_REG_END					0xffff


static struct regval_list os04d10_init_regs_2560_1440_30fps_mipi[] = {
	{0xfd,0x00},
	{0x20,0x00},
	{0x20,0x01},
	{0x20,0x01},
	{0x20,0x01},
	{0x20,0x01},
	{0x31,0x20},
	{0x38,0x15},
	{0xfd,0x01},
	{0x03,0x00},
	{0x04,0x04},
	{0x06,0x01},
	{0x24,0xff},
	{0x42,0x59},
	{0x45,0x02},
	{0x48,0x0c},
	{0x4b,0x88},
	{0xd4,0x05},
	{0xd5,0xd2},
	{0xd7,0x05},
	{0xd8,0xd2},
	{0x50,0x01},
	{0x51,0x11},
	{0x52,0x18},
	{0x53,0x01},
	{0x54,0x01},
	{0x55,0x01},
	{0x57,0x08},
	{0x5c,0x40},
	{0x7c,0x1b},
	{0x90,0x60},
	{0x91,0x0f},
	{0x92,0x30},
	{0x93,0x3a},
	{0x94,0x0f},
	{0x95,0x84},
	{0x98,0x5d},
	{0xa8,0x50},
	{0xaa,0x14},
	{0xab,0x05},
	{0xac,0x14},
	{0xad,0x05},
	{0xae,0x47},
	{0xaf,0x10},
	{0xc9,0x28},
	{0xca,0x5e},
	{0xcb,0x5e},
	{0xcc,0x5e},
	{0xcd,0x5e},
	{0xce,0x5c},
	{0xcf,0x5c},
	{0xd0,0x5c},
	{0xd1,0x5c},
	{0xd2,0x7c},
	{0xd3,0x7c},
	{0xdb,0x2f},
	{0xfd,0x01},
	{0x46,0x77},
	{0xdd,0x00},
	{0xde,0x3f},
	{0xfd,0x03},
	{0x2b,0x0a},
	{0x01,0x22},
	{0x02,0x03},
	{0x00,0x06},
	{0x2a,0x22},
	{0x29,0x0b},
	{0x1e,0x10},
	{0x1f,0x02},
	{0x1a,0x24},
	{0x1b,0x62},
	{0x1c,0xce},
	{0x1d,0xd3},
	{0x04,0x0f},
	{0x36,0x00},
	{0x37,0x05},
	{0x38,0x09},
	{0x39,0x19},
	{0x3a,0x38},
	{0x3b,0x22},
	{0x3c,0x22},
	{0x3d,0x22},
	{0x3e,0x03},
	{0xfd,0x02},
	{0xce,0x65},
	{0xfd,0x03},
	{0x03,0x30},
	{0x05,0x00},
	{0x12,0x20},
	{0x13,0x40},
	{0x21,0xca},
	{0x27,0x85},
	{0x2c,0x55},
	{0x2d,0x08},
	{0x2e,0xca},
	{0x3f,0xe7},
	{0xfd,0x00},
	{0x8b,0x01},
	{0x8d,0x00},
	{0xfd,0x01},
	{0x01,0x02},
	{0xfd,0x05},
	{0xc4,0x62},
	{0xc5,0x62},
	{0xc6,0x62},
	{0xc7,0x62},
	{0xf0,0x40},
	{0xf1,0x40},
	{0xf2,0x40},
	{0xf3,0x40},
	{0xf4,0x00},
	{0xf9,0x03},
	{0xfa,0x5d},
	{0xfb,0x6b},
	{0xfd,0x02},
	{0x5e,0x32},
	{0xfd,0x02},
	{0xa0,0x00},
	{0xa1,0x04},
	{0xa2,0x05},
	{0xa3,0xa0},
	{0xa4,0x00},
	{0xa5,0x04},
	{0xa6,0x0a},
	{0xa7,0x00},
	{0x8e,0x0a},
	{0x8f,0x00},
	{0x90,0x05},
	{0x91,0xb0},
	{0xfd,0x05},
	{0xb1,0x01},
	{0xfd,0x00},
	{0x20,0x03},
	{0xfd,0x02},
	{0x92,0x33},//non-continue clock

	/* {0xfd, 0x05}, */
	/* {0xb1, 0x01}, */
	/* {0x01, 0x01}, */

	{SENSOR_REG_END, 0x00},/* END MARKER */
};
struct sensor_win_size os04d10_win_sizes[] = {
	{
		.regs= os04d10_init_regs_2560_1440_30fps_mipi,
		.reg_size = sizeof(os04d10_init_regs_2560_1440_30fps_mipi),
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
	struct sensor_win_size *wsize = &os04d10_win_sizes[CONFIG_SENSOR_SBOOT];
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
