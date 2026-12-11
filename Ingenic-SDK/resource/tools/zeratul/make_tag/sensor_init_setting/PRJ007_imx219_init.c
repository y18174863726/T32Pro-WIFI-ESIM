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
 * For example, if I2C0 is connected to the camera imx415 and the camera imx415 has an address of 0x37.
 * #define CONFIG_I2C_ADDR 0x37
 * #define CONFIG_I2C_INDEX 0
 * */
#define CONFIG_I2C_ADDR				0x10
#define CONFIG_I2C_INDEX			0
/*
 * Camera module's serial number identifier.
 * For instance, when there are multiple sensors on a single device,this number should be defined consecutively.
 * For example, the serial number for imx415 would be 0, for imx415s1 it would be 1, and so forth.
 * */
#define CONFIG_SENSOR_INDEX			2
/*
 * Select the sensor initialization configuration, please refer to the definition of struct sensor_win_size.
 * If you add or reduce the initialization settings, this definition should be modified accordingly.
 * */
#define CONFIG_SENSOR_SBOOT			0
#define CONFIG_PIN_MASK				0x00ff
/*Note: if mclk=27mhz, the clock source may not be allocated*/
#define CONFIG_MCLK_RATE			24000000//18000000
/*Note: 0 is mclk0, 1 is mclk1. default 0*/
#define CONFIG_MCLK_INDEX			0
/*
 * The register length is configured based on the initialization setting, for example, 0x2000 equals 2, 0x20 equals 1.
 * */
#define CONFIG_REG_ADDR_SIZE			2
#define CONFIG_REG_VALUE_SIZE			1

#define REG_DELAY				0xfffe
#define REG_END					0xffff


static struct regval_list imx219_init_regs_3280_2464_30fps_mipi[] = {
	{0x30eb,0x05},
	{0x30eb,0x0c},
	{0x300a,0xff},
	{0x300b,0xff},
	{0x30eb,0x05},
	{0x30eb,0x09},
	{0x0114,0x03},
	{0x0128,0x00},
	{0x012a,0x18},
	{0x012b,0x00},
	{0x0160,0x09},
	{0x0161,0xC1},
	{0x0162,0x0d},
	{0x0163,0x78},
	{0x0164,0x00},
	{0x0165,0x00},
	{0x0166,0x0c},
	{0x0167,0xcf},
	{0x0168,0x00},
	{0x0169,0x00},
	{0x016a,0x09},
	{0x016b,0x9f},
	{0x016c,0x0c},
	{0x016d,0xd0},
	{0x016e,0x09},
	{0x016f,0xa0},
	{0x0170,0x01},
	{0x0171,0x01},
	{0x0174,0x00},
	{0x0175,0x00},
	{0x018c,0x0a},
	{0x018d,0x0a},
	{0x0301,0x05},
	{0x0303,0x01},
	{0x0304,0x03},
	{0x0305,0x03},
	{0x0306,0x00},
	//{0x0307,0x57},
	{0x0307,0x43},
	{0x0309,0x0a},
	{0x030B,0x01},
	{0x030c,0x00},
	//{0x030d,0x5a},
	{0x030d,0x46},
	{0x455e,0x00},
	{0x471e,0x4b},
	{0x4767,0x0f},
	{0x4750,0x14},
	{0x4540,0x00},
	{0x47b4,0x14},
	{0x4713,0x30},
	{0x478b,0x10},
	{0x478f,0x10},
	{0x4793,0x10},
	{0x4797,0x0e},
	{0x479b,0x0e},
	{0x5040,0x00},
	{0x0100,0x01},
	{REG_DELAY, 0x01},
    	{REG_END, 0x00},/* END MARKER */
};


static struct regval_list imx219_init_regs_1920_1080_30fps_mipi[] = {
        {0x30eb,0x05},
        {0x30eb,0x0c},
        {0x300a,0xff},
        {0x300b,0xff},
        {0x30eb,0x05},
        {0x30eb,0x09},
        {0x0114,0x03},
        {0x0128,0x00},
        {0x012a,0x18},
        {0x012b,0x00},
        {0x0160,0x09},
        {0x0161,0x2f},
        {0x0162,0x0d},
        {0x0163,0x78},
        {0x0164,0x02},
        {0x0165,0xa8},
        {0x0166,0x0a},
        {0x0167,0x27},
        {0x0168,0x02},
        {0x0169,0xb4},
        {0x016a,0x06},
        {0x016b,0xeb},
        {0x016c,0x07},
        {0x016d,0x80},
        {0x016e,0x04},
        {0x016f,0x38},
        {0x0170,0x01},
        {0x0171,0x01},
        {0x0174,0x00},
        {0x0175,0x00},
        {0x018c,0x0a},
        {0x018d,0x0a},
        {0x0301,0x05},
        {0x0303,0x01},
        {0x0304,0x03},
        {0x0305,0x03},
        {0x0306,0x00},
        {0x0307,0x4c},
        {0x0309,0x0a},
        {0x030B,0x01},
        {0x030c,0x00},
        {0x030d,0x4c},
        {0x455e,0x00},
        {0x471e,0x4b},
        {0x4767,0x0f},
        {0x4750,0x14},
        {0x4540,0x00},
        {0x47b4,0x14},
        {0x4713,0x30},
        {0x478b,0x10},
        {0x478f,0x10},
        {0x4793,0x10},
        {0x4797,0x0e},
        {0x479b,0x0e},
        //{0x5040,0x00},
        {0x0100,0x01},
        {REG_DELAY, 0x01},
        {REG_END, 0x00},/* END MARKER */
};

static struct regval_list imx219_init_regs_1280_720_30fps_mipi[] = {
        {0x30eb,0x05},
        {0x30eb,0x0c},
        {0x300a,0xff},
        {0x300b,0xff},
        {0x30eb,0x05},
        {0x30eb,0x09},
        {0x0114,0x03},
        {0x0128,0x00},
        {0x012a,0x18},
        {0x012b,0x00},
        {0x0160,0x05},
        {0x0161,0x32},
        {0x0162,0x0d},
        {0x0163,0x78},
        {0x0164,0x01},
        {0x0165,0x68},
        {0x0166,0x0b},
        {0x0167,0x67},
        {0x0168,0x02},
        {0x0169,0x00},
        {0x016a,0x07},
        {0x016b,0x9f},
        {0x016c,0x05},
        {0x016d,0x00},
        {0x016e,0x02},
        {0x016f,0xd0},
        {0x0170,0x01},
        {0x0171,0x01},
        {0x0174,0x01},
        {0x0175,0x01},
        {0x018c,0x0a},
        {0x018d,0x0a},
        {0x0301,0x05},
        {0x0303,0x01},
        {0x0304,0x03},
        {0x0305,0x03},
        {0x0306,0x00},
        {0x0307,0x2b},
	//{0x0307,0x57},
        {0x0309,0x0a},
        {0x030B,0x01},
        {0x030c,0x00},
        {0x030d,0x2b},
	//{0x030d,0x5a},
        {0x455e,0x00},
        {0x471e,0x4b},
        {0x4767,0x0f},
        {0x4750,0x14},
        {0x4540,0x00},
        {0x47b4,0x14},
        {0x4713,0x30},
        {0x478b,0x10},
        {0x478f,0x10},
        {0x4793,0x10},
        {0x4797,0x0e},
        {0x479b,0x0e},
        {0x5040,0x00},
        {0x0100,0x01},
        {REG_DELAY, 0x01},
        {REG_END, 0x00},/* END MARKER */
};

struct sensor_win_size imx219_win_sizes[] = {
	{
		.regs= imx219_init_regs_3280_2464_30fps_mipi,
		.reg_size = sizeof(imx219_init_regs_3280_2464_30fps_mipi),
	},
	{
		.regs = imx219_init_regs_1920_1080_30fps_mipi,
		.reg_size = sizeof(imx219_init_regs_1920_1080_30fps_mipi),
	},
	#if 1
	{
                .regs= imx219_init_regs_1280_720_30fps_mipi,
                .reg_size = sizeof(imx219_init_regs_1280_720_30fps_mipi),
        },
	#endif

	
};

int main(int argc, char *argv[])
{
	if (argc == 1) {
		printf("usage: xxx_init <output file name>");
	}
	char *file_path = argv[1];
	int fd = open(file_path, O_CREAT | O_RDWR | O_TRUNC, 0644);
	if (fd < 0) {
		printf("create %s failed: %s\n", file_path, strerror(errno));
		return -1;
	}
	struct sensor_win_size *wsize = &imx219_win_sizes[CONFIG_SENSOR_SBOOT];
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
		.reset_gpio_num = GPIO_PA(15),
		.reset_gpio_status = LOW_ENABLED,
		.reset_delay= 10,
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
