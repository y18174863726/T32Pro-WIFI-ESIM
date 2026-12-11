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
#define CONFIG_I2C_ADDR				0x36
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

static struct regval_list os02k10_init_regs_1920_1080_30fps_mipi[] = {
    {0x0100, 0x00},
    {0x302a, 0x00},
    {0x0103, 0x01},
    {0x0109, 0x01},
    {0x0104, 0x02},
    {0x0102, 0x00},
    {0x0305, 0x80},
    {0x0307, 0x01},
    {0x030a, 0x01},
    {0x0323, 0x07},
    {0x0324, 0x01},
    {0x0325, 0xb0},
    {0x0327, 0x07},
    {0x032c, 0x02},
    {0x3012, 0x21},
    {0x3026, 0x10},
    {0x3027, 0x08},
    {0x302d, 0x24},
    {0x3103, 0x29},
    {0x3106, 0x11},
    {0x3408, 0x05},
    {0x340c, 0x05},
    {0x3425, 0x51},
    {0x3426, 0x10},
    {0x3427, 0x14},
    {0x3428, 0x10},
    {0x3429, 0x10},
    {0x342a, 0x10},
    {0x342b, 0x04},
    {0x3601, 0x70},
    {0x3604, 0xe3},
    {0x3605, 0x7f},
    {0x3606, 0x00},
    {0x3608, 0xa8},
    {0x360a, 0xd0},
    {0x360b, 0x08},
    {0x360e, 0xc8},
    {0x360f, 0x66},
    {0x3610, 0x81},
    {0x3611, 0x89},
    {0x3612, 0x4e},
    {0x3613, 0xbd},
    {0x362e, 0x0c},
    {0x362f, 0x1a},
    {0x3630, 0x32},
    {0x3631, 0x64},
    {0x3638, 0x00},
    {0x3643, 0x00},
    {0x3644, 0x00},
    {0x3645, 0x00},
    {0x3646, 0x00},
    {0x3647, 0x00},
    {0x3648, 0x00},
    {0x3649, 0x00},
    {0x364a, 0x04},
    {0x364c, 0x0e},
    {0x364d, 0x0e},
    {0x364e, 0x0e},
    {0x364f, 0x0e},
    {0x3650, 0xff},
    {0x3651, 0xff},
    {0x3662, 0x02},
    {0x366f, 0x00},
    {0x3670, 0xc7},
    {0x3671, 0x08},
    {0x3673, 0x2a},
    {0x3681, 0x80},
    {0x3706, 0x3e},
    {0x3709, 0x55},
    {0x3714, 0x01},
    {0x3756, 0x9b},
    {0x3757, 0x9b},
    {0x3762, 0x1d},
    {0x3777, 0x22},
    {0x3779, 0x60},
    {0x3784, 0x06},
    {0x3785, 0x0a},
    {0x3793, 0x04},
    {0x3794, 0x07},
    {0x3797, 0x02},
    {0x379c, 0x4d},
    {0x37bf, 0x00},
    {0x37c7, 0x56},
    {0x37cc, 0x13},
    {0x37cd, 0x90},
    {0x37d1, 0x3e},
    {0x37d5, 0x3e},
    /* {0x3820, 0x02}, */
    {0x3822, 0x14},
    {0x384c, 0x04},
    {0x384d, 0x38},
    {0x3858, 0x0d},
    {0x3c0f, 0x1c},
    {0x3c12, 0x0d},
    {0x3c14, 0x21},
    {0x3c19, 0x01},
    {0x3c21, 0x40},
    {0x3c3b, 0x18},
    {0x3c3d, 0xc9},
    {0x3c5d, 0xcf},
    {0x3c5e, 0xcf},
    {0x3d8c, 0x70},
    {0x3d8d, 0x10},
    {0x4001, 0x2f},
    {0x4033, 0x80},
    {0x4008, 0x02},
    {0x4009, 0x11},
    {0x400a, 0x01},
    {0x400b, 0x3c},
    {0x400e, 0x40},
    {0x4011, 0xbb},
    {0x410f, 0x01},
    {0x4032, 0x0f},
    {0x4051, 0x07},
    {0x4289, 0x03},
    {0x430b, 0x0f},
    {0x430c, 0xfc},
    {0x4314, 0x04},
    {0x4500, 0x18},
    {0x4504, 0x00},
    {0x4d00, 0x4e},
    {0x4d01, 0x0c},
    {0x4d09, 0x4f},
    {0x5201, 0x70},
    {0x5203, 0x7f},
    {0x5780, 0x53},
    {0x5786, 0x01},
    {0x4837, 0x14},
    {0x380c, 0x05},//hts = 0x5a0 = 1440
    {0x380d, 0xa0},//
    {0x380e, 0x09},//vts = 0x9c4 = 2500
    {0x380f, 0xc4},//
    {0x3501, 0x04},
    {0x3502, 0xda},
    {0x0100, 0x01},
	{SENSOR_REG_END, 0x00},/* END MARKER */
};
struct sensor_win_size gc2063_win_sizes[] = {
	{
		.regs= os02k10_init_regs_1920_1080_30fps_mipi,
		.reg_size = sizeof(os02k10_init_regs_1920_1080_30fps_mipi),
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
