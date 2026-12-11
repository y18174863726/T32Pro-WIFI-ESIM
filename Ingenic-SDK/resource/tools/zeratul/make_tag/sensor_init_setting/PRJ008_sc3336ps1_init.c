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
 * For example, if I2C0 is connected to the camera sc3336s1 and the camera sc3336s1 has an address of 0x37.
 * #define CONFIG_I2C_ADDR 0x37
 * #define CONFIG_I2C_INDEX 0
 * */
#define CONFIG_I2C_ADDR				0x30
#define CONFIG_I2C_INDEX			1
#define CONFIG_I2C_SPEED			400 /* KHz */
/*
 * Camera module's serial number identifier.
 * For instance, when there are multiple sensors on a single device,this number should be defined consecutively.
 * For example, the serial number for sc3336s1 would be 0, for sc3336s1s1 it would be 1, and so forth.
 * */
#define CONFIG_SENSOR_INDEX			1
/*
 * Select the sensor initialization configuration, please refer to the definition of struct sensor_win_size.
 * If you add or reduce the initialization settings, this definition should be modified accordingly.
 * */
#define CONFIG_SENSOR_SBOOT			0
#define CONFIG_PIN_MASK				0x00ff
/*Note: if mclk=27mhz, the clock source may not be allocated*/
#define CONFIG_MCLK_RATE			24000000
/*Note: 0 is mclk0, 1 is mclk1. default 0*/
#define CONFIG_MCLK_INDEX			1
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

static struct regval_list sc3336p_init_regs_2304_1296_30fps_mipi[] = {
    //cleaned_0x02_sc3336p_MIPI_24Minput_2Lane_10bit_495Mbps_2304x1296_30fps
    {0x0103,0x01},
    {0x36e9,0x80},
    {0x37f9,0x80},
    {0x301f,0x02},
    {0x30b8,0x33},
    {0x320c,0x04},//hts = 0x4e2 = 1250
    {0x320d,0xe2},//
    {0x320e,0x0a},//vts = 0x528 = 1320 0xa50 = 2640
    {0x320f,0x50},//
    {0x3253,0x10},
    {0x325f,0x20},
    {0x3301,0x04},
    {0x3306,0x50},
    {0x3309,0xf8},
    {0x330a,0x00},
    {0x330b,0xd8},
    {0x3314,0x13},
    {0x331f,0xe9},
    {0x3333,0x10},
    {0x3334,0x40},
    {0x335e,0x06},
    {0x335f,0x0a},
    {0x3364,0x5e},
    {0x337c,0x02},
    {0x337d,0x0e},
    {0x3390,0x01},
    {0x3391,0x03},
    {0x3392,0x07},
    {0x3393,0x04},
    {0x3394,0x04},
    {0x3395,0x04},
    {0x3396,0x08},
    {0x3397,0x0b},
    {0x3398,0x1f},
    {0x3399,0x04},
    {0x339a,0x0a},
    {0x339b,0x3a},
    {0x339c,0x60},
    {0x33a2,0x04},
    {0x33ac,0x08},
    {0x33ad,0x1c},
    {0x33ae,0x10},
    {0x33af,0x30},
    {0x33b1,0x80},
    {0x33b3,0x48},
    {0x33f9,0x60},
    {0x33fb,0x74},
    {0x33fc,0x4b},
    {0x33fd,0x5f},
    {0x349f,0x03},
    {0x34a6,0x4b},
    {0x34a7,0x5f},
    {0x34a8,0x20},
    {0x34a9,0x18},
    {0x34aa,0x00},
    {0x34ab,0xe8},
    {0x34ac,0x01},
    {0x34ad,0x00},
    {0x34f8,0x5f},
    {0x34f9,0x18},
    {0x3630,0xc0},
    {0x3631,0x84},
    {0x3632,0x64},
    {0x3633,0x32},
    {0x363b,0x03},
    {0x363c,0x08},
    {0x3641,0x38},
    {0x3670,0x4e},
    {0x3674,0xf0},
    {0x3675,0xc0},
    {0x3676,0xc0},
    {0x3677,0x86},
    {0x3678,0x86},
    {0x3679,0x86},
    {0x367c,0x48},
    {0x367d,0x49},
    {0x367e,0x4b},
    {0x367f,0x5f},
    {0x3690,0x22},
    {0x3691,0x22},
    {0x3692,0x33},
    {0x369c,0x4b},
    {0x369d,0x4f},
    {0x36b0,0x87},
    {0x36b1,0x90},
    {0x36b2,0xa1},
    {0x36b3,0xc8},
    {0x36b4,0x49},
    {0x36b5,0x4b},
    {0x36b6,0x4f},
    {0x36ea,0x0b},
    {0x36eb,0x0d},
    {0x36ec,0x1c},
    {0x36ed,0x26},
    {0x370f,0x01},
    {0x3722,0x09},
    {0x3724,0x41},
    {0x3725,0xc1},
    {0x3771,0x09},
    {0x3772,0x09},
    {0x3773,0x05},
    {0x377a,0x48},
    {0x377b,0x5f},
    {0x37fa,0x0b},
    {0x37fb,0x33},
    {0x37fc,0x11},
    {0x37fd,0x08},
    {0x3904,0x04},
    {0x3905,0x8c},
    {0x391d,0x04},
    {0x391f,0x49},
    {0x3921,0x20},
    {0x3926,0x21},
    {0x3933,0x80},
    {0x3934,0x08},
    {0x3935,0x00},
    {0x3936,0x90},
    {0x3937,0x79},
    {0x3938,0x77},
    {0x3939,0x00},
    {0x393a,0x00},
    {0x393b,0x00},
    {0x393c,0x28},
    {0x39dc,0x02},
    {0x3e01,0x52},
    {0x3e02,0x00},
    {0x3e09,0x00},
    {0x440d,0x10},
    {0x440e,0x01},
    {0x4509,0x20},
    {0x5780,0x76},
    {0x5784,0x10},
    {0x5785,0x04},
    {0x5787,0x0a},
    {0x5788,0x0a},
    {0x5789,0x04},
    {0x578a,0x0a},
    {0x578b,0x0a},
    {0x578c,0x04},
    {0x578d,0x40},
    {0x5790,0x08},
    {0x5791,0x04},
    {0x5792,0x04},
    {0x5793,0x08},
    {0x5794,0x04},
    {0x5795,0x04},
    {0x5799,0x46},
    {0x579a,0x77},
    {0x57a1,0x04},
    {0x57a8,0xd2},
    {0x57aa,0x2a},
    {0x57ab,0x7f},
    {0x57ac,0x00},
    {0x57ad,0x00},
    {0x59e2,0x08},
    {0x59e3,0x03},
    {0x59e4,0x00},
    {0x59e5,0x10},
    {0x59e6,0x06},
    {0x59e7,0x00},
    {0x59e8,0x08},
    {0x59e9,0x02},
    {0x59ea,0x00},
    {0x59eb,0x10},
    {0x59ec,0x04},
    {0x59ed,0x00},
    {0x5ae0,0xfe},
    {0x5ae1,0x40},
    {0x5ae2,0x38},
    {0x5ae3,0x30},
    {0x5ae4,0x28},
    {0x5ae5,0x38},
    {0x5ae6,0x30},
    {0x5ae7,0x28},
    {0x5ae8,0x3f},
    {0x5ae9,0x34},
    {0x5aea,0x2c},
    {0x5aeb,0x3f},
    {0x5aec,0x34},
    {0x5aed,0x2c},
    {0x36e9,0x53},
    {0x37f9,0x27},
    {0x0100,0x01},
	{SENSOR_REG_END, 0x00},/* END MARKER */
};

struct sensor_win_size sc3336p_win_sizes[] = {
	{
		.regs= sc3336p_init_regs_2304_1296_30fps_mipi,
		.reg_size = sizeof(sc3336p_init_regs_2304_1296_30fps_mipi),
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
	struct sensor_win_size *wsize = &sc3336p_win_sizes[CONFIG_SENSOR_SBOOT];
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
