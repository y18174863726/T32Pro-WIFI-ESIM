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

static struct regval_list sc401ai_init_regs_2560_1440_30fps_mipi[] = {
    {0x0103, 0x01},
    {0x0100, 0x00},
    {0x36e9, 0x80},
    {0x36f9, 0x80},
    {0x3018, 0x3a},
    {0x3019, 0x0c},
    {0x301c, 0x78},
    {0x301f, 0x08},
    {0x3208, 0x0a},
    {0x3209, 0x00},
    {0x320a, 0x05},
    {0x320b, 0xa0},
    {0x320e, 0x05},// 1500:30fps
    {0x320f, 0xdc},//vts:1800:25fps
    {0x3214, 0x11},
    {0x3215, 0x11},
    {0x3223, 0x80},
    {0x3250, 0x00},
    {0x3253, 0x08},
    {0x3274, 0x01},
    {0x3301, 0x20},
    {0x3302, 0x18},
    {0x3303, 0x10},
    {0x3304, 0x50},
    {0x3306, 0x38},
    {0x3308, 0x18},
    {0x3309, 0x60},
    {0x330b, 0xc0},
    {0x330d, 0x10},
    {0x330e, 0x18},
    {0x330f, 0x04},
    {0x3310, 0x02},
    {0x331c, 0x04},
    {0x331e, 0x41},
    {0x331f, 0x51},
    {0x3320, 0x09},
    {0x3333, 0x10},
    {0x334c, 0x08},
    {0x3356, 0x09},
    {0x3364, 0x17},
    {0x338e, 0xfd},
    {0x3390, 0x08},
    {0x3391, 0x18},
    {0x3392, 0x38},
    {0x3393, 0x20},
    {0x3394, 0x20},
    {0x3395, 0x20},
    {0x3396, 0x08},
    {0x3397, 0x18},
    {0x3398, 0x38},
    {0x3399, 0x20},
    {0x339a, 0x20},
    {0x339b, 0x20},
    {0x339c, 0x20},
    {0x33ac, 0x10},
    {0x33ae, 0x18},
    {0x33af, 0x19},
    {0x360f, 0x01},
    {0x3620, 0x08},
    {0x3637, 0x25},
    {0x363a, 0x12},/*auto logic enable*/
    {0x3670, 0x0a},
    {0x3671, 0x07},
    {0x3672, 0x57},
    {0x3673, 0x5e},
    {0x3674, 0x84},
    {0x3675, 0x88},
    {0x3676, 0x8a},
    {0x367a, 0x58},
    {0x367b, 0x78},
    {0x367c, 0x58},
    {0x367d, 0x78},
    {0x3690, 0x33},
    {0x3691, 0x43},
    {0x3692, 0x34},
    {0x369c, 0x40},
    {0x369d, 0x78},
    {0x36ea, 0x39},
    {0x36eb, 0x0d},
    {0x36ec, 0x1c},
    {0x36ed, 0x24},
    {0x36fa, 0x39},
    {0x36fb, 0x33},
    {0x36fc, 0x10},
    {0x36fd, 0x14},
    {0x3908, 0x41},
    {0x396c, 0x0e},
    {0x3e00, 0x00},//
    {0x3e01, 0xb6},//
    {0x3e02, 0x00},//
    {0x3e03, 0x0b},
    {0x3e08, 0x03},
    {0x3e09, 0x40},
    {0x3e1b, 0x2a},
    {0x4509, 0x30},
    {0x4819, 0x08},
    {0x481b, 0x05},
    {0x481d, 0x11},
    {0x481f, 0x04},
    {0x4821, 0x09},
    {0x4823, 0x04},
    {0x4825, 0x04},
    {0x4827, 0x04},
    {0x4829, 0x07},
    {0x57a8, 0xd0},
    {0x36e9, 0x23},
    {0x36f9, 0x23},
    {0x0100, 0x01},
	{SENSOR_REG_END, 0x00},/* END MARKER */
};
struct sensor_win_size sc401ai_win_sizes[] = {
	{
		.regs= sc401ai_init_regs_2560_1440_30fps_mipi,
		.reg_size = sizeof(sc401ai_init_regs_2560_1440_30fps_mipi),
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
	struct sensor_win_size *wsize = &sc401ai_win_sizes[CONFIG_SENSOR_SBOOT];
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
