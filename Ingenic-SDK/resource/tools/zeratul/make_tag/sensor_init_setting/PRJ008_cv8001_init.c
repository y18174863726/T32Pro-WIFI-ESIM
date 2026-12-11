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
 * For example, if I2C0 is connected to the camera cv8001 and the camera cv8001 has an address of 0x37.
 * #define CONFIG_I2C_ADDR 0x37
 * #define CONFIG_I2C_INDEX 0
 * */
#define CONFIG_I2C_ADDR				0x35
#define CONFIG_I2C_INDEX			0
#define CONFIG_I2C_SPEED			400 /* KHz */
/*
 * Camera module's serial number identifier.
 * For instance, when there are multiple sensors on a single device,this number should be defined consecutively.
 * For example, the serial number for cv8001 would be 0, for cv8001s1 it would be 1, and so forth.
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


static struct regval_list cv8001_init_regs_3840_2160_15fps_mipi[] = {
	{0x3401, 0x01},
	{0x3915, 0x00},
	{0x3220, 0x08},
	{0x3185, 0x03},
	{0x318A, 0x03},
	{0x3020, 0x04},
	{0x3040, 0x01},
	{0x3048, 0x08},
	{0x3049, 0x00},
	{0x304A, 0x00},
	{0x304B, 0x0F},
	{0x3044, 0x04},
	{0x3045, 0x00},
	{0x3046, 0x70},
	{0x3047, 0x08},
	{0x3041, 0x00},
	{0x3b68, 0x00},
	{0x3b69, 0x00},
	{0x3b6a, 0xff},
	{0x3b6b, 0x01},
	{0x387D, 0x3F},
	{0x397a, 0x08},
	{0x3804, 0x14},
	{0x3587, 0x2a},
	{0x3348, 0x00},
	{0x31AC, 0xC8},
	{0x35EC, 0x08},
	{0x3220, 0x08},
	{0x3b75, 0x00},
	{0x3b5E, 0x01},
	{0x3a10, 0x0A},
	{0x3a11, 0x0A},
	{0x3a92, 0x56},
	{0x3914, 0x2E},
	{0x3908, 0x4A},
	{0x302C, 0x8a},
	{0x302D, 0x01},
	{0x3028, 0x40},
	{0x3029, 0x12},
	{0x316C, 0x02},
	{0x3686, 0x03},
	{0x36b8, 0x00},
	{0x36b6, 0x00},
	{0x36C0, 0x00},
	{0x36C5, 0x02},
	{0x36B6, 0x02},
	{0x35DF, 0x00},
	{0x35C4, 0x09},
	{0x3685, 0x01},
	{0x3A86, 0x01},
	{0x3A88, 0x07},
	{0x3A8C, 0x3C},
	{0x3B19, 0x0A},
	{0x3B1C, 0x2B},
	{0x3518, 0x6A},
	{0x3519, 0x00},
	{0x351A, 0x08},
	{0x3852, 0x00},
	{0x36AA, 0x00},
	{0x3000, 0x00},
	{SENSOR_REG_END, 0x00},/* END MARKER */
};

static struct regval_list cv8001_init_regs_3840_2160_20fps_mipi_4lane[] = {
	//CV8001_3840_2160_Full_linear_NoBin_NoBin_10bit_4Lane528M_20fps_24Mhz_release
	{0x3028, 0x98},
	{0x3029, 0x12},
	{0x3915, 0x00},
	{0x3220, 0x08},
	{0x3185, 0x03},
	{0x318A, 0x03},
	{0x3020, 0x04},
	{0x3040, 0x01},
	{0x3048, 0x08},
	{0x3049, 0x00},
	{0x304A, 0x00},
	{0x304B, 0x0F},
	{0x3044, 0x04},
	{0x3045, 0x00},
	{0x3046, 0x70},
	{0x3047, 0x08},
	{0x3041, 0x00},
	{0x3b68, 0x00},
	{0x3b69, 0x00},
	{0x3b6a, 0xff},
	{0x3b6b, 0x01},
	{0x387D, 0x3F},
	{0x397a, 0x08},
	{0x3804, 0x14},
	{0x3587, 0x2a},
	{0x3348, 0x00},
	{0x31AC, 0xC8},
	{0x35EC, 0x08},
	{0x3220, 0x08},
	{0x3b75, 0x00},
	{0x3b5E, 0x01},
	{0x3a10, 0x0A},
	{0x3a11, 0x0A},
	{0x3a92, 0x56},
	{0x3914, 0x32},
	{0x3908, 0x2C},
	{0x302C, 0x3B},
	{0x302D, 0x01},
	{0x316C, 0x02},
	{0x3686, 0x03},
	{0x36b8, 0x00},
	{0x36b6, 0x00},
	{0x36C0, 0x00},
	{0x36C5, 0x02},
	{0x36B6, 0x02},
	{0x35DF, 0x00},
	{0x35C4, 0x09},
	{0x3685, 0x01},
	{0x3A86, 0x01},
	{0x3A88, 0x07},
	{0x3A8C, 0x3C},
	{0x3B19, 0x0A},
	{0x3B1C, 0x2B},
	{0x3518, 0x6A},
	{0x3519, 0x00},
	{0x351A, 0x08},
	{0x3852, 0x00},
	{0x36AA, 0x00},
	{0x3418, 0x5F},
	{0x341A, 0x27},
	{0x341C, 0x1F},
	{0x341E, 0x87},
	{0x3420, 0x27},
	{0x3422, 0x3F},
	{0x3424, 0x27},
	{0x3426, 0x37},
	{0x3428, 0x1F},
	{0x3162, 0x01},
	{0x3000, 0x00},
	{SENSOR_REG_END, 0x00},/* END MARKER */
};
struct sensor_win_size cv8001_win_sizes[] = {
	{
		.regs= cv8001_init_regs_3840_2160_15fps_mipi,
		.reg_size = sizeof(cv8001_init_regs_3840_2160_15fps_mipi),
	},
	{
		.regs= cv8001_init_regs_3840_2160_20fps_mipi_4lane,
		.reg_size = sizeof(cv8001_init_regs_3840_2160_20fps_mipi_4lane),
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
	struct sensor_win_size *wsize = &cv8001_win_sizes[CONFIG_SENSOR_SBOOT];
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
