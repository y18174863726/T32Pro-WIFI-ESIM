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
#define CONFIG_I2C_ADDR				0x30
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

static struct regval_list sc431hai_init_regs_2560_1440_30fps_mipi[] = {
    {0x0100,0x00},
    {0x36e9,0x80},
    {0x37f9,0x80},
    {0x3018,0x3a},
    {0x3019,0x0c},
    {0x301f,0x07},
    {0x3058,0x21},
    {0x3059,0x53},
    {0x305a,0x40},
    {0x320c,0x05},//hts = 0x578 = 1400
    {0x320d,0x78},//
    {0x320e,0x07},//vts = 0x5dc = 1500 	0x0bb8@15fps
    {0x320f,0x08},//
    {0x3250,0x00},
    {0x3301,0x0c},
    {0x3304,0x50},
    {0x3305,0x00},
    {0x3306,0x50},
    {0x3307,0x04},
    {0x3308,0x0a},
    {0x3309,0x60},
    {0x330b,0xc8},
    {0x330d,0x08},
    {0x330e,0x38},
    {0x331e,0x41},
    {0x331f,0x51},
    {0x3333,0x10},
    {0x3334,0x40},
    {0x3364,0x5e},
    {0x338e,0xe2},
    {0x338f,0x80},
    {0x3390,0x08},
    {0x3391,0x18},
    {0x3392,0xb8},
    {0x3393,0x12},
    {0x3394,0x14},
    {0x3395,0x10},
    {0x3396,0x88},
    {0x3397,0x98},
    {0x3398,0xb8},
    {0x3399,0x10},
    {0x339a,0x16},
    {0x339b,0x1c},
    {0x339c,0x40},
    {0x33ac,0x0a},
    {0x33ad,0x10},
    {0x33ae,0x4f},
    {0x33af,0x5e},
    {0x33b2,0x50},
    {0x33b3,0x10},
    {0x33f8,0x00},
    {0x33f9,0x50},
    {0x33fa,0x00},
    {0x33fb,0x50},
    {0x33fc,0x48},
    {0x33fd,0x78},
    {0x349f,0x03},
    {0x34a6,0x40},
    {0x34a7,0x58},
    {0x34a8,0x10},
    {0x34a9,0x10},
    {0x34f8,0x78},
    {0x34f9,0x10},
    {0x3633,0x44},
    {0x363b,0x8f},
    {0x363c,0x02},
    {0x3641,0x08},
    {0x3654,0x20},
    {0x3674,0xc2},
    {0x3675,0xb4},
    {0x3676,0x88},
    {0x367c,0x88},
    {0x367d,0xb8},
    {0x3690,0x34},
    {0x3691,0x44},
    {0x3692,0x54},
    {0x3693,0x88},
    {0x3694,0x98},
    {0x3696,0x80},
    {0x3697,0x83},
    {0x3698,0x81},
    {0x3699,0x81},
    {0x369a,0x84},
    {0x369b,0x82},
    {0x36a2,0x80},
    {0x36a3,0x88},
    {0x36a4,0xf8},
    {0x36a5,0xb8},
    {0x36a6,0x98},
    {0x36d0,0x15},
    {0x36ea,0x23},
    {0x36eb,0x0d},
    {0x36ec,0x55},
    {0x36ed,0x18},
    {0x370f,0x01},
    {0x3722,0x03},
    {0x3724,0x92},
    {0x3727,0x14},
    {0x37b0,0x17},
    {0x37b1,0x9b},
    {0x37b2,0x9b},
    {0x37b3,0x88},
    {0x37b4,0xb8},
    {0x37fa,0x23},
    {0x37fb,0x54},
    {0x37fc,0x21},
    {0x37fd,0x1c},
    {0x391f,0x41},
    {0x3926,0xe0},
    {0x3933,0x80},
    {0x3934,0xf8},
    {0x3935,0x00},
    {0x3936,0x45},
    {0x3937,0x66},
    {0x3938,0x66},
    {0x3939,0x00},
    {0x393a,0x03},
    {0x393b,0x00},
    {0x393c,0x00},
    {0x393d,0x02},
    {0x393e,0x80},
    {0x3e00,0x00},
    {0x3e01,0xba},
    {0x3e02,0xd0},
    {0x3e16,0x00},
    {0x3e17,0xc5},
    {0x3e18,0x00},
    {0x3e19,0xc5},
    {0x4509,0x20},
    {0x450d,0x0b},
    {0x4819,0x08},
    {0x481b,0x05},
    {0x481d,0x11},
    {0x481f,0x04},
    {0x4821,0x09},
    {0x4823,0x05},
    {0x4825,0x04},
    {0x4827,0x04},
    {0x4829,0x07},
    {0x5780,0x76},
    {0x5784,0x0a},
    {0x5785,0x04},
    {0x5787,0x0a},
    {0x5788,0x0a},
    {0x5789,0x08},
    {0x578a,0x0a},
    {0x578b,0x0a},
    {0x578c,0x08},
    {0x578d,0x40},
    {0x5790,0x08},
    {0x5791,0x04},
    {0x5792,0x04},
    {0x5793,0x08},
    {0x5794,0x04},
    {0x5795,0x04},
    {0x57ac,0x00},
    {0x57ad,0x00},
    {0x36e9,0x53},
    {0x37f9,0x53},
    {0x0100,0x01},
	{SENSOR_REG_END, 0x00},/* END MARKER */
};
struct sensor_win_size sc431hai_win_sizes[] = {
	{
		.regs= sc431hai_init_regs_2560_1440_30fps_mipi,
		.reg_size = sizeof(sc431hai_init_regs_2560_1440_30fps_mipi),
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
	struct sensor_win_size *wsize = &sc431hai_win_sizes[CONFIG_SENSOR_SBOOT];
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
