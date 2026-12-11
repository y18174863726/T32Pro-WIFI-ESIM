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
 * For example, if I2C0 is connected to the camera sc235hai and the camera sc235hai has an address of 0x37.
 * #define CONFIG_I2C_ADDR 0x37
 * #define CONFIG_I2C_INDEX 0
 * */
#define CONFIG_I2C_ADDR				0x32
#define CONFIG_I2C_INDEX			0
#define CONFIG_I2C_SPEED			400 /* KHz */
/*
 * Camera module's serial number identifier.
 * For instance, when there are multiple sensors on a single device,this number should be defined consecutively.
 * For example, the serial number for sc235hai would be 0, for sc235hais1 it would be 1, and so forth.
 * */
#define CONFIG_SENSOR_INDEX			2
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

static struct regval_list sc235hais2_init_regs_1920_1080_15fps_mipi[] = {
	{0x0103, 0x01},
	{0x36e9, 0x80},
	{0x37f9, 0x80},
	{0x301f, 0x0c},
	{0x3021, 0x07},
	{0x3058, 0x21},
	{0x3059, 0x53},
	{0x305a, 0x40},
	{0x3200, 0x00},
	{0x3201, 0x00},
	{0x3202, 0x00},
	{0x3203, 0x00},
	{0x3204, 0x07},
	{0x3205, 0x87},
	{0x3206, 0x04},
	{0x3207, 0x3f},
	{0x3208, 0x07},
	{0x3209, 0x88},
	{0x320a, 0x20},
	{0x320b, 0x1c},
	{0x320e, 0x12},
	{0x320f, 0xc0},
	{0x3210, 0x00},
	{0x3211, 0x00},
	{0x3212, 0x00},
	{0x3213, 0x02},
	{0x3250, 0x00},
	{0x3301, 0x0a},
	{0x3302, 0x20},
	{0x3304, 0x90},
	{0x3305, 0x00},
	{0x3306, 0x78},
	{0x3309, 0xd0},
	{0x330b, 0xe8},
	{0x330d, 0x08},
	{0x331c, 0x04},
	{0x331e, 0x81},
	{0x331f, 0xc1},
	{0x3323, 0x06},
	{0x3333, 0x10},
	{0x3334, 0x40},
	{0x3364, 0x5e},
	{0x336c, 0x8c},
	{0x337f, 0x13},
	{0x338f, 0x80},
	{0x3390, 0x08},
	{0x3391, 0x18},
	{0x3392, 0xb8},
	{0x3393, 0x10},
	{0x3394, 0x14},
	{0x3395, 0x10},
	{0x3396, 0x88},
	{0x3397, 0x98},
	{0x3398, 0xf8},
	{0x3399, 0x0a},
	{0x339a, 0x0e},
	{0x339b, 0x10},
	{0x339c, 0x14},
	{0x33ae, 0x80},
	{0x33af, 0xc0},
	{0x33b2, 0x50},
	{0x33b3, 0x08},
	{0x33f8, 0x00},
	{0x33f9, 0x78},
	{0x33fa, 0x00},
	{0x33fb, 0x78},
	{0x33fc, 0x48},
	{0x33fd, 0x78},
	{0x349f, 0x03},
	{0x34a6, 0x40},
	{0x34a7, 0x58},
	{0x34a8, 0x08},
	{0x34a9, 0x0c},
	{0x34f8, 0x78},
	{0x34f9, 0x18},
	{0x3619, 0x20},
	{0x361a, 0x90},
	{0x3633, 0x44},
	{0x3637, 0x5c},
	{0x363c, 0xc0},
	{0x363d, 0x02},
	{0x3660, 0x80},
	{0x3661, 0x81},
	{0x3662, 0x8f},
	{0x3663, 0x81},
	{0x3664, 0x81},
	{0x3665, 0x82},
	{0x3666, 0x8f},
	{0x3667, 0x08},
	{0x3668, 0x80},
	{0x3669, 0x88},
	{0x366a, 0x98},
	{0x366b, 0xb8},
	{0x366c, 0xf8},
	{0x3670, 0xc2},
	{0x3671, 0xc2},
	{0x3672, 0x98},
	{0x3680, 0x43},
	{0x3681, 0x54},
	{0x3682, 0x54},
	{0x36c0, 0x80},
	{0x36c1, 0x88},
	{0x36c8, 0x88},
	{0x36c9, 0xb8},
	{0x36ea, 0x0b},
	{0x36eb, 0x04},
	{0x36ec, 0x4c},
	{0x36ed, 0x04},
	{0x3718, 0x04},
	{0x3722, 0x8b},
	{0x3724, 0xd1},
	{0x3741, 0x08},
	{0x3770, 0x17},
	{0x3771, 0x9b},
	{0x3772, 0x9b},
	{0x37c0, 0x88},
	{0x37c1, 0xb8},
	{0x37fa, 0x0b},
	{0x37fc, 0x00},
	{0x37fd, 0x04},
	{0x3902, 0xc0},
	{0x3903, 0x40},
	{0x3909, 0x00},
	{0x391f, 0x41},
	{0x3926, 0xe0},
	{0x3933, 0x80},
	{0x3934, 0x02},
	{0x3937, 0x6f},
	{0x3e00, 0x00},
	{0x3e01, 0x95},
	{0x3e02, 0x50},
	{0x3e08, 0x00},
	{0x4509, 0x20},
	{0x450d, 0x07},
	{0x4837, 0x19},
	{0x5780, 0x76},
	{0x5784, 0x10},
	{0x5787, 0x0a},
	{0x5788, 0x0a},
	{0x5789, 0x08},
	{0x578a, 0x0a},
	{0x578b, 0x0a},
	{0x578c, 0x08},
	{0x578d, 0x40},
	{0x5792, 0x04},
	{0x5795, 0x04},
	{0x57ac, 0x00},
	{0x57ad, 0x00},
	{0x3200, 0x00},
	{0x3201, 0x00},
	{0x3202, 0x00},
	{0x3203, 0x00},
	{0x3204, 0x07},
	{0x3205, 0x87},
	{0x3206, 0x04},
	{0x3207, 0x3f},
	{0x3208, 0x07},
	{0x3209, 0x80},
	{0x320a, 0x04},
	{0x320b, 0x38},
	{0x3210, 0x00},
	{0x3211, 0x04},
	{0x3212, 0x00},
	{0x3213, 0x04},
	{0x33b1, 0x80},
	{0x36e9, 0x27},
	{0x37f9, 0x27},
	{0x3222, 0x01}, /* EFSYNC */
	{0x322e, 0x00}, /* EFSYNC */
	{0x322f, 0x00}, /* EFSYNC */
	{0x3230, 0x09}, /* EFSYNC */
	{0x3231, 0x5f}, /* EFSYNC */
	{0x3224, 0x83}, /* EFSYNC */
	{0x0100, 0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};
struct sensor_win_size sc235hai_win_sizes[] = {
	{
		.regs= sc235hais2_init_regs_1920_1080_15fps_mipi,
		.reg_size = sizeof(sc235hais2_init_regs_1920_1080_15fps_mipi),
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
	struct sensor_win_size *wsize = &sc235hai_win_sizes[CONFIG_SENSOR_SBOOT];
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
