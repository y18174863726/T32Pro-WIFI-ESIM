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

static struct regval_list sc4336_init_regs_2560_1440_30fps_mipi[] = {
	{0x0103, 0x01},
	{0x36e9, 0x80},
	{0x37f9, 0x80},
	{0x301f, 0x03},
	{0x30b8, 0x44},
    /* {0x320c, 0x0a}, */
    /* {0x320d, 0xf0}, */
    /* {0x320e, 0x05}, */
    /* {0x320f, 0xdc}, */
	{0x3253, 0x10},
	{0x3301, 0x0a},
	{0x3302, 0xff},
	{0x3305, 0x00},
	{0x3306, 0x90},
	{0x3308, 0x08},
	{0x330a, 0x01},
	{0x330b, 0xb0},
	{0x330d, 0xf0},
	{0x3333, 0x10},
	{0x335e, 0x06},
	{0x335f, 0x0a},
	{0x3364, 0x5e},
	{0x337d, 0x0e},
	{0x338f, 0x20},
	{0x3390, 0x08},
	{0x3391, 0x09},
	{0x3392, 0x0f},
	{0x3393, 0x18},
	{0x3394, 0x60},
	{0x3395, 0xff},
	{0x3396, 0x08},
	{0x3397, 0x09},
	{0x3398, 0x0f},
	{0x3399, 0x0a},
	{0x339a, 0x18},
	{0x339b, 0x60},
	{0x339c, 0xff},
	{0x33a2, 0x04},
	{0x33ad, 0x0c},
	{0x33b2, 0x40},
	{0x33b3, 0x30},
	{0x33f8, 0x00},
	{0x33f9, 0xa0},
	{0x33fa, 0x00},
	{0x33fb, 0xe0},
	{0x33fc, 0x09},
	{0x33fd, 0x1f},
	{0x349f, 0x03},
	{0x34a6, 0x09},
	{0x34a7, 0x1f},
	{0x34a8, 0x28},
	{0x34a9, 0x28},
	{0x34aa, 0x01},
	{0x34ab, 0xd0},
	{0x34ac, 0x02},
	{0x34ad, 0x10},
	{0x34f8, 0x1f},
	{0x34f9, 0x20},
	{0x3630, 0xc0},
	{0x3631, 0x84},
	{0x3633, 0x44},
	{0x3637, 0x4c},
	{0x3641, 0x38},
	{0x3670, 0x56},
	{0x3674, 0xc0},
	{0x3675, 0xa0},
	{0x3676, 0xa0},
	{0x3677, 0x84},
	{0x3678, 0x88},
	{0x3679, 0x8d},
	{0x367c, 0x09},
	{0x367d, 0x0b},
	{0x367e, 0x08},
	{0x367f, 0x0f},
	{0x3696, 0x45},
	{0x3697, 0x55},
	{0x3698, 0x56},
	{0x36a0, 0x0f},
	{0x36a1, 0x1f},
	{0x36b0, 0x81},
	{0x36b1, 0x83},
	{0x36b2, 0x85},
	{0x36b3, 0x8b},
	{0x36b4, 0x09},
	{0x36b5, 0x0b},
	{0x36b6, 0x0f},
	{0x36ea, 0x07},
	{0x36eb, 0x04},
	{0x36ec, 0x0c},
	{0x36ed, 0xaa},
	{0x370f, 0x01},
	{0x3722, 0x09},
	{0x3724, 0x21},
	{0x3771, 0x09},
	{0x3772, 0x05},
	{0x3773, 0x05},
	{0x377a, 0x0f},
	{0x377b, 0x1f},
	{0x37fa, 0x07},
	{0x37fb, 0x31},
	{0x37fc, 0x11},
	{0x37fd, 0x16},
	{0x3905, 0x8c},
	{0x391d, 0x04},
	{0x391e, 0x01},
	{0x391f, 0x49},
	{0x3926, 0x21},
	{0x3933, 0x80},
	{0x3934, 0x0a},
	{0x3937, 0x78},
	{0x39dc, 0x02},
	{0x3e00, 0x00},
	{0x3e01, 0x5d},
	{0x3e02, 0x40},
	{0x440d, 0x10},
	{0x440e, 0x01},
	{0x4509, 0x28},
	{0x450d, 0x32},
	{0x5000, 0x06},
	{0x578d, 0x40},
	{0x5799, 0x46},
	{0x579a, 0x77},
	{0x57d9, 0x46},
	{0x57da, 0x77},
	{0x5ae0, 0xfe},
	{0x5ae1, 0x40},
	{0x5ae2, 0x38},
	{0x5ae3, 0x30},
	{0x5ae4, 0x28},
	{0x5ae5, 0x38},
	{0x5ae6, 0x30},
	{0x5ae7, 0x28},
	{0x5ae8, 0x3f},
	{0x5ae9, 0x34},
	{0x5aea, 0x2c},
	{0x5aeb, 0x3f},
	{0x5aec, 0x34},
	{0x5aed, 0x2c},
	{0x36e9, 0x53},
	{0x37f9, 0x23},
	{0x0100, 0x01},
	{SENSOR_REG_END, 0x00},/* END MARKER */
};
struct sensor_win_size sc4336_win_sizes[] = {
	{
		.regs= sc4336_init_regs_2560_1440_30fps_mipi,
		.reg_size = sizeof(sc4336_init_regs_2560_1440_30fps_mipi),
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
	struct sensor_win_size *wsize = &sc4336_win_sizes[CONFIG_SENSOR_SBOOT];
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
