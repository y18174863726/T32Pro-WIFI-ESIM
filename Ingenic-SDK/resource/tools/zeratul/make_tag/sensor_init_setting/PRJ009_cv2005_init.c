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
 * For example, if I2C0 is connected to the camera cv2005 and the camera cv2005 has an address of 0x37.
 * #define CONFIG_I2C_ADDR 0x37
 * #define CONFIG_I2C_INDEX 0
 * */
#define CONFIG_I2C_ADDR				0x35
#define CONFIG_I2C_INDEX			0
/*
 * Camera module's serial number identifier.
 * For instance, when there are multiple sensors on a single device,this number should be defined consecutively.
 * For example, the serial number for cv2005 would be 0, for cv2005s1 it would be 1, and so forth.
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

static struct regval_list cv2005_init_regs_1920_1080_15fps_mipi_master[] = {
	{0x3031, 0x00}, //OB OFF Def
	{0x3204, 0x40}, //BLK LEVEL Def

	{0x359d, 0x00}, //BLK LEVEL Def
			//    {0x3000, 0x00}, //Streaming
	{0x3109 /* CV2005_SPLIT_GAIN_EN */ ,0x01},
	//   {0x3000, 0x00}, //Streaming
	{0x389D, 0x0A},
	{0x389C, 0x6A},
	{0x38A0, 0x2B},
	{0x3878, 0x01},
	{0x3879, 0x15},
	{0x356F, 0x02},

	{0x366C, 0x0f},//灯管收光
		       //mipi global timing.
	{0x3420, 0x3f},//THSPREPARE: 61 ns ; min limit: 45 ; max limt: 92.6923076923077
	{0x3422, 0xC7},//THSZERO   : 174 ns ; min limit: 158 ; max limt: 1000
	{0x3424, 0x5f},//THSTRAIL  : 82 ns ; min limit: 69 ; max limt: 1000
	{0x3426, 0x87},//THSEXIT   : 112 ns ; min limit: 100 ; max limt: 1000
	{0x3428, 0x47},//TLPX      : 61 ns ; min limit: 50 ; max limt: 1000
		       // {0x312C, 0x01},//first_frame_fast_mode enable
		       // {0x3814, 0x06},
		       // {0x394A, 0x15},
		       //15fps 低功耗配置
		       //68mW @0dB 15fps LD0 OFF状态下
	{0x3538, 0x01},
	{0x3628, 0x66},//M HBLK
	{0x3629, 0x7e},
	{0x3510, 0x7d},
	{0x3512, 0x80},
	{0x3513, 0x01},
	{0x3021, 0x04},//HMAX=1242
	{0x3020, 0xda},
	{0x3808, 0x64},//PLL=1.2G
	{0x380a, 0x02},
	{0x301d, 0x0e},//VMAX 3624
	{0x301c, 0x28},
	{0x3834, 0x01},//LDO OFF
	{0x3400, 0x11},
	{0x3068, 0x22}, // VSYNC输出
	{0x3072, 0x14}, // master输出的VSYNC delay配置，max, 0xFF
	{0x3073, 0x07}, // master输出的VSYNC delay配置，max, 0x07
	{0x3000, 0x00},
	{SENSOR_REG_END, 0x00},/* END MARKER */
};

static struct regval_list cv2005_init_regs_1920_1080_60fps_mipi_master[] = {
	{0x301C, 0x9C}, // [19:0]  FRAME_LENGTH        = 0049C(dec:1180)
	{0x301D, 0x04},
	{0x301E, 0x00},
	{0x3020, 0x4E}, // [15:0]  LINE_LENGTH         = 044E(dec:1102)
	{0x3021, 0x04},
	{0x3808, 0x41}, // [7:0]   PLL_MUL_NUM_POST    = 41(dec:65)
	{0x3031, 0x00}, //OB OFF Def
	{0x3204, 0x40}, //BLK LEVEL Def
	{0x359d, 0x00}, //BLK LEVEL Def
	{0x3109 ,0x01}, 
	{0x389D, 0x0A},
	{0x389C, 0x6A},
	{0x38A0, 0x2B},
	{0x3878, 0x01},
	{0x3879, 0x15},
	{0x356F, 0x02},
	//mipi global timing.
	{0x3420, 0x2f},//THSPREPARE: 61 ns ; min limit: 45 ; max limt: 92.6923076923077
	{0x3422, 0x87},//THSZERO   : 174 ns ; min limit: 158 ; max limt: 1000
	{0x3424, 0x3f},//THSTRAIL  : 82 ns ; min limit: 69 ; max limt: 1000
	{0x3426, 0x57},//THSEXIT   : 112 ns ; min limit: 100 ; max limt: 1000
	{0x3428, 0x2f},//TLPX      : 61 ns ; min limit: 50 ; max limt: 1000

	{0x3068, 0x22}, // VSYNC输出
	{0x3072, 0x9c}, // master输出的VSYNC delay配置，max, 0xFF
	{0x3073, 0x04}, // master输出的VSYNC delay配置，max, 0x07 
	//0x301C, 0x60,
	//0x301D, 0x09,
	{0x3020, 0x14},
	{0x3021, 0x05},
	{0x3808, 0x4E},
	{0x380A, 0x02},
	{0x3538, 0x01},
	{0x3628, 0x66},//M HBLK
	{0x3629, 0x7e},
	{0x3510, 0x7d},
	{0x3512, 0x80},
	{0x3513, 0x01},

	{0x312C, 0x01},//first_frame_fast_mode enable
	{0x3814, 0x01},
	{0x394A, 0x01},
	//30fps 低功耗配置
	//92mW @0dB 30fps LD0 OFF状态下
	{0x3021, 0x04},//HMAX=1040
	{0x3020, 0x10},
	{0x3808, 0x75},//PLL=1.404G 
	{0x301d, 0x04},//VMAX=1125
	{0x301c, 0x65},
	//0x3834,0x00,//LDO off 
	{0x3000, 0x00},/* END MARKER */
	{SENSOR_REG_END, 0x00},/* END MARKER */
};


struct sensor_win_size cv2005_win_sizes[] = {
	{
		.regs= cv2005_init_regs_1920_1080_15fps_mipi_master,
		.reg_size = sizeof(cv2005_init_regs_1920_1080_15fps_mipi_master),
	},
	{
		.regs= cv2005_init_regs_1920_1080_60fps_mipi_master,
		.reg_size = sizeof(cv2005_init_regs_1920_1080_60fps_mipi_master),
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
	struct sensor_win_size *wsize = &cv2005_win_sizes[CONFIG_SENSOR_SBOOT];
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
