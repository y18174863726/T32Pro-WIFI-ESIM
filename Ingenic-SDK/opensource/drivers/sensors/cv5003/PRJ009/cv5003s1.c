/*
 * cv5003s1.c
 *
 * Copyright (C) 2024 Ingenic Semiconductor Co., Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * @Settings:
 * sboot        resolution      fps       interface     mode    raw     max_fps
 *  0           2880*1620       30        mipi_2lane    linear  10        30
 *
 * @I2C addr:0x35, 0x36
 *
 * @FSync:none
 *
 */
#define DEBUG

#include <linux/init.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/i2c.h>
#include <linux/delay.h>
#include <linux/gpio.h>
#include <linux/clk.h>
#include <linux/proc_fs.h>
#include <soc/gpio.h>

#include <lib_base_sensor.h>

#define TX_SENSOR_RST_GPIO_HIGH 1
#define TX_SENSOR_RST_GPIO_LOW 0

#define TVERSION "V20241008a"
#define SENSOR_VERSION "H20241008a"



/* mode: 0表示不同步,不区分主从 1表示主机模式, 2表示从机模式, 3表示中继模式 */
static int sensor_mode = 0;
#ifndef CONFIG_ZERATUL
module_param_named(mode, sensor_mode, int, 0644);
MODULE_PARM_DESC(mode, "sensor global mode parameter");
#endif
// #define SENSOR_TEST
#ifdef CONFIG_ZERATUL
#define ZRT_SENSOR_WITHOUT_INIT
static uint8_t zrt_sensor = 0;
#endif
// #define SENSOR_I2C_REG_8BIT   /**< Select Sensor register address bit width (8bit/16bit) */
#define SENSOR_AGAIN_TABLE /**< Select the Sensor AGain matching mode (AGain table/non-AGAIN table) */
// #define SENSOR_WDR_2_FRAME    /**< WDR fusion of two frames */
#define SENSOR_EXPO
#define SENSOR_MIR_FLIP /**< Switch of the image flipping function */
// #define SENSOR_HCG
// #define SENSOR_HCG_SHORT

#define SENSOR_CHIP_ID_H (0x50)
#define SENSOR_CHIP_ID_L (0x02)
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MCLK 24000000

#ifdef SENSOR_WDR_2_FRAME
static int wdr_line = xxx;
#endif

#ifndef SENSOR_I2C_REG_8BIT
#define SENSOR_I2C_REG_16BIT
#endif /* SENSOR_I2C_REG_8BIT */
#ifdef SENSOR_I2C_REG_8BIT
#define SENSOR_REG_END 0xff
#define SENSOR_REG_DELAY 0xfe
#endif /* SENSOR_I2C_REG_8BIT */
#ifdef SENSOR_I2C_REG_16BIT
#define SENSOR_REG_END 0xffff
#define SENSOR_REG_DELAY 0xfffe
#endif /* SENSOR_I2C_REG_16BIT */

struct regval_list {
#ifdef SENSOR_I2C_REG_8BIT
	uint8_t reg_num;
#endif /* SENSOR_I2C_REG_8BIT */
#ifdef SENSOR_I2C_REG_16BIT
	uint16_t reg_num;
#endif /* SENSOR_I2C_REG_16BIT */
	uint8_t value;
};

struct tx_isp_sensor_attribute cv5003s1_attr;

/*
 * The part of driver maybe modify about different sensor and different board.
 */
#ifdef SENSOR_AGAIN_TABLE
struct again_lut {
	unsigned int value;
	unsigned int gain;
};

struct again_lut cv5003s1_again_lut[] = {
	{0x0, 1024},
	{0x1, 1028},
	{0x2, 1032},
	{0x3, 1036},
	{0x4, 1040},
	{0x5, 1044},
	{0x6, 1049},
	{0x7, 1053},
	{0x8, 1057},
	{0x9, 1061},
	{0xA, 1066},
	{0xB, 1070},
	{0xC, 1074},
	{0xD, 1079},
	{0xE, 1083},
	{0xF, 1088},
	{0x10, 1092},
	{0x11, 1097},
	{0x12, 1101},
	{0x13, 1106},
	{0x14, 1111},
	{0x15, 1115},
	{0x16, 1120},
	{0x17, 1125},
	{0x18, 1130},
	{0x19, 1135},
	{0x1A, 1140},
	{0x1B, 1145},
	{0x1C, 1150},
	{0x1D, 1155},
	{0x1E, 1160},
	{0x1F, 1165},
	{0x20, 1170},
	{0x21, 1176},
	{0x22, 1181},
	{0x23, 1186},
	{0x24, 1192},
	{0x25, 1197},
	{0x26, 1202},
	{0x27, 1208},
	{0x28, 1214},
	{0x29, 1219},
	{0x2A, 1225},
	{0x2B, 1231},
	{0x2C, 1237},
	{0x2D, 1242},
	{0x2E, 1248},
	{0x2F, 1254},
	{0x30, 1260},
	{0x31, 1266},
	{0x32, 1273},
	{0x33, 1279},
	{0x34, 1285},
	{0x35, 1291},
	{0x36, 1298},
	{0x37, 1304},
	{0x38, 1311},
	{0x39, 1317},
	{0x3A, 1324},
	{0x3B, 1331},
	{0x3C, 1337},
	{0x3D, 1344},
	{0x3E, 1351},
	{0x3F, 1358},
	{0x40, 1365},
	{0x41, 1372},
	{0x42, 1380},
	{0x43, 1387},
	{0x44, 1394},
	{0x45, 1402},
	{0x46, 1409},
	{0x47, 1417},
	{0x48, 1425},
	{0x49, 1432},
	{0x4A, 1440},
	{0x4B, 1448},
	{0x4C, 1456},
	{0x4D, 1464},
	{0x4E, 1473},
	{0x4F, 1481},
	{0x50, 1489},
	{0x51, 1498},
	{0x52, 1507},
	{0x53, 1515},
	{0x54, 1524},
	{0x55, 1533},
	{0x56, 1542},
	{0x57, 1551},
	{0x58, 1560},
	{0x59, 1570},
	{0x5A, 1579},
	{0x5B, 1589},
	{0x5C, 1598},
	{0x5D, 1608},
	{0x5E, 1618},
	{0x5F, 1628},
	{0x60, 1638},
	{0x61, 1649},
	{0x62, 1659},
	{0x63, 1670},
	{0x64, 1680},
	{0x65, 1691},
	{0x66, 1702},
	{0x67, 1713},
	{0x68, 1725},
	{0x69, 1736},
	{0x6A, 1748},
	{0x6B, 1759},
	{0x6C, 1771},
	{0x6D, 1783},
	{0x6E, 1795},
	{0x6F, 1808},
	{0x70, 1820},
	{0x71, 1833},
	{0x72, 1846},
	{0x73, 1859},
	{0x74, 1872},
	{0x75, 1886},
	{0x76, 1900},
	{0x77, 1913},
	{0x78, 1928},
	{0x79, 1942},
	{0x7A, 1956},
	{0x7B, 1971},
	{0x7C, 1986},
	{0x7D, 2001},
	{0x7E, 2016},
	{0x7F, 2032},
	{0x80, 2048},
	{0x81, 2064},
	{0x82, 2080},
	{0x83, 2097},
	{0x84, 2114},
	{0x85, 2131},
	{0x86, 2149},
	{0x87, 2166},
	{0x88, 2185},
	{0x89, 2203},
	{0x8A, 2222},
	{0x8B, 2241},
	{0x8C, 2260},
	{0x8D, 2279},
	{0x8E, 2299},
	{0x8F, 2320},
	{0x90, 2341},
	{0x91, 2362},
	{0x92, 2383},
	{0x93, 2405},
	{0x94, 2427},
	{0x95, 2450},
	{0x96, 2473},
	{0x97, 2497},
	{0x98, 2521},
	{0x99, 2545},
	{0x9A, 2570},
	{0x9B, 2595},
	{0x9C, 2621},
	{0x9D, 2648},
	{0x9E, 2675},
	{0x9F, 2702},
	{0xA0, 2731},
	{0xA1, 2759},
	{0xA2, 2789},
	{0xA3, 2819},
	{0xA4, 2849},
	{0xA5, 2881},
	{0xA6, 2913},
	{0xA7, 2945},
	{0xA8, 2979},
	{0xA9, 3013},
	{0xAA, 3048},
	{0xAB, 3084},
	{0xAC, 3121},
	{0xAD, 3158},
	{0xAE, 3197},
	{0xAF, 3236},
	{0xB0, 3277},
	{0xB1, 3318},
	{0xB2, 3361},
	{0xB3, 3404},
	{0xB4, 3449},
	{0xB5, 3495},
	{0xB6, 3542},
	{0xB7, 3591},
	{0xB8, 3641},
	{0xB9, 3692},
	{0xBA, 3745},
	{0xBB, 3799},
	{0xBC, 3855},
	{0xBD, 3913},
	{0xBE, 3972},
	{0xBF, 4033},
	{0xC0, 4096},
	{0xC1, 4161},
	{0xC2, 4228},
	{0xC3, 4297},
	{0xC4, 4369},
	{0xC5, 4443},
	{0xC6, 4520},
	{0xC7, 4599},
	{0xC8, 4681},
	{0xC9, 4766},
	{0xCA, 4854},
	{0xCB, 4946},
	{0xCC, 5041},
	{0xCD, 5140},
	{0xCE, 5243},
	{0xCF, 5350},
	{0xD0, 5461},
	{0xD1, 5577},
	{0xD2, 5699},
	{0xD3, 5825},
	{0xD4, 5958},
	{0xD5, 6096},
	{0xD6, 6241},
	{0xD7, 6394},
	{0xD8, 6553},
	{0xD9, 6721},
	{0xDA, 6898},
	{0xDB, 7085},
	{0xDC, 7282},
	{0xDD, 7490},
	{0xDE, 7710},
	{0xDF, 7944},
	{0xE0, 8192},
	{0xE1, 8456},
	{0xE2, 8738},
	{0xE3, 9039},
	{0xE4, 9362},
	{0xE5, 9709},
	{0xE6, 10082},
	{0xE7, 10485},
	{0xE8, 10922},
	{0xE9, 11397},
	{0xEA, 11915},
	{0xEB, 12483},
	{0xEC, 13107},
	{0xED, 13796},
	{0xEE, 14563},
	{0xEF, 15420},
	{0xF0, 16383},
	{0xF1, 17476},
	{0xF2, 18724},
	{0xF3, 20164},
	{0xF4, 21844},
	{0xF5, 23830},
	{0xF6, 26213},
	{0xF7, 29126},
	{0xF8, 32766},
};
#endif /* SENSOR_AGAIN_TABLE */

unsigned int cv5003s1_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
	/* Analog gain table */
	struct again_lut *lut = cv5003s1_again_lut;
	while (lut->gain <= cv5003s1_attr.again.max) {
		if (isp_gain == 0) {
			*sensor_again = lut[0].value;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == cv5003s1_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->value;
				return lut->gain;
			}
		}

		lut++;
	}

#else
	/* Non analog gain table */
#endif /* SENSOR_AGAIN_TABLE */
#endif /* SENSOR_TEST */

	return isp_gain;
}

#ifdef SENSOR_WDR_2_FRAME
unsigned int cv5003s1_alloc_again_short(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
	/* Analog gain table */
	struct again_lut *lut = cv5003s1_again_lut;
	while (lut->gain <= cv5003s1_attr.max_again_short) {
		if (isp_gain == 0) {
			*sensor_again = 0;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == cv5003s1_attr.max_again_short) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->value;
				return lut->gain;
			}
		}

		lut++;
	}

#else
	/* Non analog gain table */

#endif /* SENSOR_AGAIN_TABLE */
#endif /* SENSOR_TEST */

	return isp_gain;
}
#endif /* SENSOR_WDR_2_FRAME */

unsigned int cv5003s1_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

#ifdef SENSOR_HCG
unsigned int cv5003s1_alloc_hcg(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg)
{

	return isp_gain;
}
#endif /* SENSOR_HCG */

#ifdef SENSOR_HCG_SHORT
unsigned int cv5003s1_alloc_hcg_short(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg)
{

	return isp_gain;
}
#endif /* SENSOR_HCG_SHORT */

struct tx_isp_mipi_bus cv5003s1_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 850,
	.lans = 2,
	.image_twidth = 2880,
	.image_theight = 1620,
	.mipi_sc.sensor_csi_fmt = TX_SENSOR_RAW10,
	.mipi_sc.hcrop_diff_en = 0,
	.mipi_sc.mipi_vcomp_en = 0,
	.mipi_sc.mipi_hcomp_en = 0,
	.mipi_sc.mipi_crop_start0x = 0,
	.mipi_sc.mipi_crop_start0y = 0,
	.mipi_sc.mipi_crop_start1x = 0,
	.mipi_sc.mipi_crop_start1y = 0,
	.mipi_sc.mipi_crop_start2x = 0,
	.mipi_sc.mipi_crop_start2y = 0,
	.mipi_sc.mipi_crop_start3x = 0,
	.mipi_sc.mipi_crop_start3y = 0,
	.mipi_sc.line_sync_mode = 0,
	.mipi_sc.work_start_flag = 0,
	.mipi_sc.data_type_en = 0,
	.mipi_sc.data_type_value = RAW10,
	.mipi_sc.del_start = 0,
	.mipi_sc.sensor_frame_mode = TX_SENSOR_DEFAULT_FRAME_MODE,
	.mipi_sc.sensor_fid_mode = 0,
	.mipi_sc.sensor_mode = TX_SENSOR_DEFAULT_MODE,
};

struct tx_isp_dvp_bus cv5003s1_dvp = {
	.gpio = DVP_PA_LOW_10BIT,
	.mode = SENSOR_DVP_HREF_MODE,
	.blanking = {
		.hblanking = 0,
		.vblanking = 0,
	},
	.polar = {
		.hsync_polar = 0,
		.vsync_polar = 0,
		.pclk_polar = 0,
	},
	.dvp_hcomp_en = 0,
};

struct tx_isp_sensor_attribute cv5003s1_attr = {
	.name = "cv5003s1",
	.chip_id = 0x5A02,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x35,
	.sensor_ctrl.alloc_again = cv5003s1_alloc_again,
	.sensor_ctrl.alloc_dgain = cv5003s1_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = cv5003s1_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct regval_list cv5003s1_init_regs_2880_1620_15fps_mipi[] = {
	{0x300D, 0x01},
	{0x300E, 0x00},
	{0x30A8, 0x04},
	{0x3204, 0x40},
	{0x385a, 0x0f},
	{0x359f, 0x15},
	{0x3478, 0x00},
	{0x310c, 0x5e},
	{0x3134, 0x01},
	{0x326c, 0xdc},
	{0x326e, 0x24},
	{0x3631, 0x01},
	{0x3632, 0x55},
	{0x3633, 0xF5},
	{0x3639, 0x01},
	{0x363A, 0x55},
	{0x363B, 0xF5},
	{0x3635, 0x00},
	{0x3634, 0x00},
	{0x301C, 0xc8},
	{0x301D, 0x19},
	{0x301E, 0x00},
	// {0x301C,0x88},
	// {0x301D,0x0d},
	// {0x301E,0x00},
	{0x3109, 0x01}, // split gain
	{0x395F, 0x13},
	{0x34A1, 0x00},
	{0x3808, 0x42},
	{0x3809, 0x00},
	{0x380a, 0x02},
	// divider
	// 0x305c,0x00,
	// FRAME_LENGTH:3300
	{0x301c, 0xc8},
	{0x301d, 0x19},
	{0x301e, 0x00},
	// LINE_LENGTH:450
	{0x3020, 0x90},
	{0x3021, 0x01},
	{0x3014, 0x04},
	{0x303C, 0x00},
	{0x303D, 0x00},
	{0x303E, 0x5C},
	{0x303F, 0x06},
	{0x3030, 0x01},
	{0x3038, 0x04},
	{0x3039, 0x00},
	{0x303A, 0x40},
	{0x303B, 0x0B},
	{0x3034, 0x04},
	{0x3035, 0x00},
	{0x3036, 0x54},
	{0x3037, 0x06},
	{0x3418, 0x77},
	{0x341A, 0x37},
	{0x341C, 0x37},
	{0x341E, 0xE7},
	{0x3420, 0x37},
	{0x3422, 0x67},
	{0x3424, 0x37},
	{0x3426, 0x57},
	{0x3428, 0x2F},
	/* {0x3000, 0x00}, // Streaming */
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

/*
 * the order of the cv5003s1_win_sizes is [full_resolution, preview_resolution].
 */
static struct tx_isp_sensor_win_setting cv5003s1_win_sizes[] = {
	{
		.width = 2880,
		.height = 1620,
		.fps = 15 << 16 | 1,
		.mbus_code = TISP_VI_FMT_SRGGB10_1X10,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs = cv5003s1_init_regs_2880_1620_15fps_mipi,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &cv5003s1_win_sizes[0];

/*
 * the part of driver was fixed.
 */

static struct regval_list cv5003s1_stream_on_mipi[] = {
	{0x3000, 0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

static struct regval_list cv5003s1_stream_off_mipi[] = {
	{0x3000, 0x01},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

#ifdef SENSOR_I2C_REG_8BIT
int cv5003s1_read(struct tx_isp_subdev *sd, unsigned char reg,
				  unsigned char *value)
{
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	struct i2c_msg msg[2] = {
		[0] = {
			.addr = client->addr,
			.flags = 0,
			.len = 1,
			.buf = &reg,
		},
		[1] = {
			.addr = client->addr,
			.flags = I2C_M_RD,
			.len = 1,
			.buf = value,
		}};
	int ret;
	ret = private_i2c_transfer(client->adapter, msg, 2);
	if (ret > 0)
		ret = 0;

	return ret;
}

int cv5003s1_write(struct tx_isp_subdev *sd, unsigned char reg,
				   unsigned char value)
{
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	unsigned char buf[2] = {reg, value};
	struct i2c_msg msg = {
		.addr = client->addr,
		.flags = 0,
		.len = 2,
		.buf = buf,
	};
	int ret;
	ret = private_i2c_transfer(client->adapter, &msg, 1);
	if (ret > 0)
		ret = 0;

	return ret;
}

#if 0
static int cv5003s1_read_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
    int ret;
    unsigned char val;
    while (vals->reg_num != SENSOR_REG_END) {
        if (vals->reg_num == SENSOR_REG_DELAY) {
            private_msleep(vals->value);
        } else {
            ret = cv5003s1_read(sd, vals->reg_num, &val);
            /* printk("{0x%x, 0x%x}\n", vals->reg_num, val); */
            if (ret < 0)
                return ret;
        }
        vals++;
    }

    return 0;
}
#endif

static int cv5003s1_write_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = cv5003s1_write(sd, vals->reg_num, vals->value);
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif /* SENSOR_I2C_REG_8BIT */

#ifdef SENSOR_I2C_REG_16BIT

int cv5003s1_read(struct tx_isp_subdev *sd, uint16_t reg,
				  unsigned char *value)
{
	int ret;
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	uint8_t buf[2] = {(reg >> 8) & 0xff, reg & 0xff};
	struct i2c_msg msg[2] = {
		[0] = {
			.addr = client->addr,
			.flags = 0,
			.len = 2,
			.buf = buf,
		},
		[1] = {
			.addr = client->addr,
			.flags = I2C_M_RD,
			.len = 1,
			.buf = value,
		}};

	ret = private_i2c_transfer(client->adapter, msg, 2);
	if (ret > 0)
		ret = 0;

	return ret;
}

int cv5003s1_write(struct tx_isp_subdev *sd, uint16_t reg,
				   unsigned char value)
{
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	uint8_t buf[3] = {(reg >> 8) & 0xff, reg & 0xff, value};
	struct i2c_msg msg = {
		.addr = client->addr,
		.flags = 0,
		.len = 3,
		.buf = buf,
	};
	int ret;
	ret = private_i2c_transfer(client->adapter, &msg, 1);
	if (ret > 0)
		ret = 0;

	return ret;
}

#if 0
static int cv5003s1_read_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
    int ret;
    unsigned char val;
    while (vals->reg_num != SENSOR_REG_END) {
        if (vals->reg_num == SENSOR_REG_DELAY) {
            private_msleep(vals->value);
        } else {
            ret = cv5003s1_read(sd, vals->reg_num, &val);
            if (ret < 0)
                return ret;
        }
        vals++;
    }
    return 0;
}
#endif

static int cv5003s1_write_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = cv5003s1_write(sd, vals->reg_num, vals->value);
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif /* SENSOR_I2C_REG_16BIT */

static const char *cv5003s1_get_divisible_clk_name(struct device *dev, int mclk)
{
	const char *clk_names[] = {"sclka", "mpll", "vpll"};
	struct clk *clk;
	unsigned long rate;
	int i;

	for (i = 0; i < sizeof(clk_names) / sizeof(clk_names[0]); i++) {
		clk = devm_clk_get(dev, clk_names[i]);
		if (IS_ERR(clk))
			continue;

		rate = clk_get_rate(clk);
		if (((rate / 1000) % (mclk / 1000)) == 0)
			return clk_names[i];
	}

	return NULL;
}

static int cv5003s1_clk_set(struct tx_isp_subdev *sd, struct clk *sclka, int mclk)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	const char *parent_name = NULL;
	struct clk *parent = NULL;
	unsigned long rate;
	int ret = ISP_SUCCESS;

	rate = clk_get_rate(sensor->mclk);
	if (((rate / 1000) % (mclk / 1000)) != 0) {
		parent_name = cv5003s1_get_divisible_clk_name(&client->dev, mclk);
		if (parent_name) {
			parent = devm_clk_get(&client->dev, parent_name);
			if (IS_ERR(parent)) {
				ret = -1;
				goto error;
			}

			ret = clk_set_parent(sclka, parent);
			if (ret)
				goto error;
		} else {
			parent = devm_clk_get(&client->dev, SEN_TCLK);
			if (IS_ERR(parent)) {
				pr_err("get sclka failed\n");
				ret = -1;
				goto error;
			}

			ret = clk_set_parent(sclka, parent);
			if (ret)
				goto error;

			switch (mclk) {
			case 24000000:
			case 27000000:
				clk_set_rate(parent, 1080000000);
				break;
			case 37125000:
				clk_set_rate(parent, 891000000);
				break;
			default:
				ret = -1;
				goto error;
			}
		}
	} else {
		if ((mclk != 24000000) && (mclk != 27000000) && (mclk != 37125000)) {
			ret = -1;
			goto error;
		}
	}

#ifndef ZRT_SENSOR_WITHOUT_INIT
	clk_set_rate(sensor->mclk, mclk);
	clk_prepare_enable(sensor->mclk);
#endif /* ZRT_SENSOR_WITHOUT_INIT */


error:
	return ret;
}

static int cv5003s1_attr_set(struct tx_isp_subdev *sd, struct tx_isp_sensor_win_setting *wise)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);

	sensor->video.vi_max_width = wsize->width;
	sensor->video.vi_max_height = wsize->height;

	sensor->video.mbus.width = wsize->width;
	sensor->video.mbus.height = wsize->height;
	sensor->video.mbus.code = wsize->mbus_code;
	sensor->video.mbus.field = TISP_FIELD_NONE;
	sensor->video.mbus.colorspace = wsize->colorspace;

	sensor->video.fps.value = wsize->fps;
	sensor->video.fps.max = wsize->fps;
	sensor->video.fps.min = SENSOR_OUTPUT_MIN_FPS << 16 | 1;
	sensor->video.fps.apply_delay = 1;

#ifdef SENSOR_WDR_2_FRAME
	sensor->video.wdr = 1;
#else
	sensor->video.wdr = 0;
#endif

	return ISP_SUCCESS;
}

static int cv5003s1_setting_select(struct tx_isp_subdev *sd, int deboot)
{
	int ret = ISP_SUCCESS;

	switch (deboot) {
		case 0:
			wsize = &cv5003s1_win_sizes[0];
			cv5003s1_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

			cv5003s1_attr.again.value = 1024;
			cv5003s1_attr.again.max = 32766;
			cv5003s1_attr.again.min = 1024;
			cv5003s1_attr.again.apply_delay = 2;
			cv5003s1_attr.dgain.value = 1024;
			cv5003s1_attr.dgain.max = 1024;
			cv5003s1_attr.dgain.min = 1024;

			cv5003s1_attr.integration_time.value = 0xb60;
			cv5003s1_attr.integration_time.max = 0x19C8 - 8;
			cv5003s1_attr.integration_time.min = 4;
			cv5003s1_attr.integration_time.apply_delay = 2;

			cv5003s1_attr.total_width = 0x190;
			cv5003s1_attr.total_height = 0x19C8;

			cv5003s1_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
			cv5003s1_attr.hcg.base_gain = ;
			cv5003s1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
			cv5003s1_attr.again_short.value = ;
			cv5003s1_attr.again_short.max = ;
			cv5003s1_attr.again_short.min = ;
			cv5003s1_attr.again_short.apply_delay = ;

			cv5003s1_attr.integration_time_short.value = ;
			cv5003s1_attr.integration_time_short.max = ;
			cv5003s1_attr.integration_time_short.min = ;
			cv5003s1_attr.integration_time_short.apply_delay = ;

			cv5003s1_attr.wdr_cache = wdr_line * cv5003s1_attr.total_width;

#ifdef SENSOR_HCG
			cv5003s1_attr.hcg_short.base_gain = ;
			cv5003s1_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

			memcpy((void *)(&(cv5003s1_attr.mipi)), (void *)(&cv5003s1_mipi_linear), sizeof(cv5003s1_attr.mipi));
			break;
		default:
			ISP_ERROR("Have no this Setting Source!!!\n");
			break;
	}

	return ret;
}

static int cv5003s1_attr_check(struct tx_isp_subdev *sd)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	struct clk *sclka;
	int ret = ISP_SUCCESS;

	cv5003s1_setting_select(sd, info->default_boot);

	switch (info->video_interface) {
		case TISP_SENSOR_VI_MIPI_CSI0:
			cv5003s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
			cv5003s1_attr.mipi.index = 0;
			break;
		case TISP_SENSOR_VI_MIPI_CSI1:
			cv5003s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
			cv5003s1_attr.mipi.index = 1;
			break;
		case TISP_SENSOR_VI_DVP:
			cv5003s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
			break;
		default:
			ISP_ERROR("Have no this interface!!!\n");
	}

	if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
		switch (info->mclk) {
			case TISP_SENSOR_MCLK0:
				sclka = devm_clk_get(&client->dev, SEN_BCLK);
				sensor->mclk = devm_clk_get(&client->dev, SEN_BCLK);
				set_sensor_mclk_function(0);
			case TISP_SENSOR_MCLK1:
				sclka = devm_clk_get(&client->dev, SEN_BCLK);
				sensor->mclk = devm_clk_get(&client->dev, SEN_BCLK);
				set_sensor_mclk_function(1);
				break;
			default:
				ISP_ERROR("Have no this MCLK Source!!!\n");
		}

		if (IS_ERR(sensor->mclk)) {
			ISP_ERROR("Cannot get sensor input clock cgu_cim\n");
			goto err_get_mclk;
		}

		clk_set_rate(sensor->mclk, SENSOR_MCLK);
		clk_prepare_enable(sensor->mclk);
		ret = cv5003s1_clk_set(sd, sclka, SENSOR_MCLK);
		if (ret) {
			ISP_ERROR("MCLK configuration failed!!!\n");
		}
	}

	cv5003s1_attr_set(sd, wsize);
	sensor->video.fps.apply_delay = 1;
	sensor->priv = wsize;

	return 0;

err_get_mclk:
	return -1;
}

static int cv5003s1_detect(struct tx_isp_subdev *sd, unsigned int *ident)
{
	unsigned char v;
	int ret;

	ret = cv5003s1_read(sd, 0x3003, &v);
	pr_debug("-----%s: %d ret = %d, v = 0x%02x\n", __func__, __LINE__, ret, v);
	if (ret < 0)
		return ret;
	if (v != SENSOR_CHIP_ID_H)
		return -ENODEV;
	*ident = v;

	ret = cv5003s1_read(sd, 0x3002, &v);
	pr_debug("-----%s: %d ret = %d, v = 0x%02x\n", __func__, __LINE__, ret, v);
	if (ret < 0)
		return ret;
	if (v != SENSOR_CHIP_ID_L)
		return -ENODEV;
	*ident = (*ident << 8) | v;

	return 0;
}

static int cv5003s1_g_chip_ident(struct tx_isp_subdev *sd,
								 struct tx_isp_chip_ident *chip)
{
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	unsigned int ident = 0;
	int ret = ISP_SUCCESS;

	cv5003s1_attr_check(sd);
	if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
		// if (info->rst_gpio != -1) {
		// 	ret = private_gpio_request(info->rst_gpio, "cv5003s1_reset");
		// 	if (!ret) {
		// 		private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_LOW);
		// 		private_msleep(5);
		// 		private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_HIGH);
		// 		private_msleep(5);
		// 		private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_LOW);
		// 		private_msleep(5);
		// 	} else {
		// 		ISP_ERROR("gpio requrest fail %d\n", info->rst_gpio);
		// 	}
		// }
		// if (info->pwdn_gpio != -1) {
		// 	ret = private_gpio_request(info->pwdn_gpio, "cv5003s1_pwdn");
		// 	if (!ret) {
		// 		private_gpio_direction_output(info->pwdn_gpio, 0);
		// 		private_msleep(5);
		// 		private_gpio_direction_output(info->pwdn_gpio, 1);
		// 		private_msleep(5);
		// 	} else {
		// 		ISP_ERROR("gpio requrest fail %d\n", info->pwdn_gpio);
		// 	}
		// }
		ret = cv5003s1_detect(sd, &ident);
		if (ret) {
			ISP_ERROR("chip found @ 0x%x (%s) is not an cv5003s1 chip.\n",
					  client->addr, client->adapter->name);
			return ret;
		}
	}

	ISP_WARNING("===================================================\n");
	ISP_WARNING("Template version is %s\n", TVERSION);
	ISP_WARNING("Sensor driver version is %s\n", SENSOR_VERSION);
	ISP_WARNING("Sensor name is %s\n", cv5003s1_attr.name);
	ISP_WARNING("Sensor chip found @ 0x%02x (%s)\n", client->addr, client->adapter->name);
	ISP_WARNING("Sensor video interface is %d\n", info->video_interface);
	ISP_WARNING("Sensor default boot is [%d-->%dx%d@(%d/%d)fps]\n",
				info->default_boot, wsize->width, wsize->height, wsize->fps >> 16, wsize->fps & 0xffff);
	ISP_WARNING("===================================================\n");

	if (chip) {
		memcpy(chip->name, "cv5003s1", sizeof("cv5003s1"));
		chip->ident = ident;
		chip->revision = SENSOR_VERSION;
	}

	if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
		ret = cv5003s1_write_array(sd, wsize->regs);
		if (ret)
			return ret;
		sensor->video.state = TX_ISP_MODULE_INFO_INIT;
	}

	return 0;
}

static int __maybe_unused cv5003s1_reset(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	return 0;
}

static int __maybe_unused cv5003s1_init(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	int ret = ISP_SUCCESS;

	if (!init->enable) {
		sensor->video.state = TX_ISP_MODULE_INFO_DEINIT;
		return ISP_SUCCESS;
	} else {
		ret = cv5003s1_attr_set(sd, wsize);
		sensor->video.state = TX_ISP_MODULE_INFO_UNDEFINE;
	}

	return ret;
}

static int cv5003s1_g_register(struct tx_isp_subdev *sd, struct tx_isp_dbg_register *reg)
{
	unsigned char val = 0;
	int len = 0;
	int ret = ISP_SUCCESS;

	len = strlen(sd->chip.name);
	if (len && strncmp(sd->chip.name, reg->name, len)) {
		return -EINVAL;
	}
	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;
	ret = cv5003s1_read(sd, reg->reg & 0xffff, &val);
	reg->val = val;
	reg->size = 2;

	return ret;
}

static int cv5003s1_s_register(struct tx_isp_subdev *sd, const struct tx_isp_dbg_register *reg)
{
	int len = 0;

	len = strlen(sd->chip.name);
	if (len && strncmp(sd->chip.name, reg->name, len)) {
		return -EINVAL;
	}
	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;
	cv5003s1_write(sd, reg->reg & 0xffff, reg->val & 0xff);

	return 0;
}

static int cv5003s1_s_stream(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	int ret = ISP_SUCCESS;

	if (init->enable) {
		if (sensor->video.state == TX_ISP_MODULE_INFO_INIT) {
			ret = cv5003s1_write_array(sd, cv5003s1_stream_on_mipi);
			sensor->video.state = TX_ISP_MODULE_INFO_BUSY;
			pr_debug("cv5003s1 stream on\n");
		}

	} else {
		if (sensor->video.state > TX_ISP_MODULE_INFO_SLAKE) {
			ret = cv5003s1_write_array(sd, cv5003s1_stream_off_mipi);
			sensor->video.state = TX_ISP_MODULE_INFO_INIT;
			pr_debug("cv5003s1 stream off\n");
		}
	}

	return ret;
}
#ifndef SENSOR_TEST
#ifdef SENSOR_EXPO
static int cv5003s1_set_expo(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;
	int it = value & 0xffff;
	int again = (value & 0xffff0000) >> 16;
	int shr0 = 0;

	cv5003s1_attr.integration_time.value = it;
	/* shr0 = cv5003s1_attr.integration_time.max - it; */
	shr0 = cv5003s1_attr.total_height - it;
	shr0 = ((shr0 >> 1) << 1);
	ret += cv5003s1_write(sd, 0x3049, (unsigned char)((shr0 >> 8) & 0xff));
	ret += cv5003s1_write(sd, 0x3048, (unsigned char)(shr0 & 0xff));

	ret += cv5003s1_write(sd, 0x3118, (unsigned char)(again & 0xff));

	return ret;
}
#else
static int cv5003s1_set_integration_time(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	return ret;
}

static int cv5003s1_set_analog_gain(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	return ret;
}
#endif /* SENSOR_EXPO */

static int cv5003s1_set_digital_gain(struct tx_isp_subdev *sd, int value)
{
	return 0;
}

static int cv5003s1_get_black_pedestal(struct tx_isp_subdev *sd, int value)
{
	return 0;
}

static int cv5003s1_set_mode(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	if (wsize) {
		ret = cv5003s1_attr_set(sd, wsize);
	}

	return ret;
}

static int cv5003s1_set_fps(struct tx_isp_subdev *sd, int fps)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	unsigned int sclk = 0;
	unsigned int hts = 0;
	unsigned int vts = 0;
	unsigned int shr0;
	unsigned int it;
	unsigned int max_it;
	unsigned char val = 0;
	unsigned int newformat = 0; // the format is 24.8
	unsigned int max_fps = 0;
	int ret = ISP_SUCCESS;

	switch (info->default_boot) {
		case 0:
			sclk = 0x190 * 0xCE4 * 30; /**< HTS * VTS * FPS */
			max_fps = 30;
			break;
		default:
			ret = -1;
			ISP_ERROR("Now we do not support this framerate!!!\n");
	}

	/* max_fps = wsize->fps; */
	newformat = (((fps >> 16) / (fps & 0xffff)) << 8) + ((((fps >> 16) % (fps & 0xffff)) << 8) / (fps & 0xffff));
	if (newformat > (max_fps << 8) || newformat < (SENSOR_OUTPUT_MIN_FPS << 8)) {
		ISP_ERROR("warn: fps(%d/%d) no in range\n", fps >> 16, fps & 0xffff);
		return -1;
	}

	val = 0;
	ret += cv5003s1_read(sd, 0x3021, &val);
	hts = val;
	val = 0;
	ret += cv5003s1_read(sd, 0x3020, &val);
	hts = (hts << 8) | val;
	if (0 != ret) {
		ISP_ERROR("err: cv5003s1 read err\n");
		return ret;
	}

	vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);
	if (vts <= 8) {
		ISP_ERROR("invalid vts %u for fps(%d/%d)\n", vts,
			  fps >> 16, fps & 0xffff);
		return -EINVAL;
	}

	printk("hts=%d,vts=%d,fps=%d\n", hts, vts, (((fps >> 16) & 0xffff) / (fps & 0xffff)));
	ret = cv5003s1_write(sd, 0x301C, (unsigned char)(vts & 0xff));
	ret += cv5003s1_write(sd, 0x301D, (unsigned char)(vts >> 8));
	ret += cv5003s1_write(sd, 0x301E, (unsigned char)(vts >> 16));

	if (0 != ret) {
		ISP_ERROR("err: cv5003s1_write err\n");
		return ret;
	}

	/* sensor->video.fps = fps; */
	sensor->video.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
	/* Linear mode */
	sensor->video.attr->total_height = vts;
	sensor->video.attr->integration_time.max = vts - 8;
#else
	/* WDR mode */
	sensor->video.attr->total_height = vts;
	sensor->video.attr->integration_time.max = vts - xx;
	sensor->video.attr->integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */
	max_it = sensor->video.attr->integration_time.max;
	it = sensor->video.attr->integration_time.value;
	if (it < sensor->video.attr->integration_time.min)
		it = sensor->video.attr->integration_time.min;
	if (it > max_it)
		it = max_it;
	sensor->video.attr->integration_time.value = it;
	shr0 = vts - it;
	shr0 = ((shr0 >> 1) << 1);
	ret += cv5003s1_write(sd, 0x3049, (unsigned char)((shr0 >> 8) & 0xff));
	ret += cv5003s1_write(sd, 0x3048, (unsigned char)(shr0 & 0xff));


	return ret;
}

// 2024--翻转后还要改对应的拜耳阵列 .zhouxin
static int cv5003s1_set_hvflip(struct tx_isp_subdev *sd, void *arg)
{
#ifdef SENSOR_MIR_FLIP
	struct tx_isp_hvflip_par *par = (struct tx_isp_hvflip_par *)arg;
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
	int ret = ISP_SUCCESS;
	unsigned char val = 0;
	unsigned int mbus_code = wsize->mbus_code;

	par->drop_frame = 0;
	par->reset = 0;

	/* 0x3028[0]: mirror, 0x3028[1]: flip */
	ret = cv5003s1_read(sd, 0x3028, &val);
	switch (par->hvflip) {
		case TX_ISP_SENSOR_HVFLIP_NOMAL:
			val &= 0xfc;
			mbus_code = TISP_VI_FMT_SRGGB10_1X10;
			break;
		case TX_ISP_SENSOR_HVFLIP_HFLIP:
			val = ((val & 0xfc) | 0x01);
			mbus_code = TISP_VI_FMT_SGRBG10_1X10;
			break;
		case TX_ISP_SENSOR_HVFLIP_VFLIP:
			val = ((val & 0xfc) | 0x02);
			mbus_code = TISP_VI_FMT_SGBRG10_1X10;
			break;
		case TX_ISP_SENSOR_HVFLIP_HVFLIP:
			val = ((val & 0xfc) | 0x03);
			mbus_code = TISP_VI_FMT_SBGGR10_1X10;
			break;
		default:
			return -1;
	}
	ret += cv5003s1_write(sd, 0x3028, val);

	/* Sensor翻转时要确认Bayer阵列是否跟着变化；本Sensor翻转会切Bayer格式，所以需要同步更新mbus格式。 */
	sensor->video.hvflip_mode = par->hvflip;
	if (ret == ISP_SUCCESS) {
		sensor->video.mbus.code = mbus_code;
		sensor->video.mbus_change = 1;
	}

	return ret;
#else
	return -1;
#endif /* SENSOR_MIR_FLIP */
}

#ifdef SENSOR_WDR_2_FRAME
#ifdef SENSOR_EXPO
static int cv5003s1_set_expo_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}
#else
static int cv5003s1_set_analog_gain_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}

static int cv5003s1_set_integration_time_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}
#endif /* SENSOR_EXPO */

static int cv5003s1_set_wdr_stop(struct tx_isp_subdev *sd, void *arg)
{
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
	struct tx_isp_wdr_par *par = (struct tx_isp_wdr_par *)arg;
	int ret = ISP_SUCCESS;

	ret = cv5003s1_write_array(sd, cv5003s1_stream_off_mipi);
	if (wdr_en == 1) {
		cv5003s1_setting_select(sd, 1);
		cv5003s1_attr_set(sd, wsize);
	} else if (wdr_en == 0) {
		cv5003s1_setting_select(sd, 0);
		cv5003s1_attr_set(sd, wsize);
	} else {
		ISP_ERROR("Can not support this data type!!!");
		return -1;
	}

	return 0;
}

static int cv5003s1_set_wdr(struct tx_isp_subdev *sd, void *arg)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_wdr_par *par = (struct tx_isp_wdr_par *)arg;
	struct tx_isp_sensor_register_info *info = &sensor->info;
	int ret = ISP_SUCCESS;

	#if defined(CONFIG_PLATFORM_PRJ009_ATLAS) || defined(CONFIG_DT_ATLAS_PRJ009) || defined(CONFIG_DT_PRJ009_ATLAS)
	private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_HIGH);
	private_msleep(1);
	private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_LOW);
	private_msleep(1);
	#else
	private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_LOW);
	private_msleep(1);
	private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_HIGH);
	private_msleep(1);
	#endif

	ret = cv5003s1_write_array(sd, wsize->regs);
	ret = cv5003s1_write_array(sd, cv5003s1_stream_on_mipi);

	return 0;
}
#endif /* SENSOR_WDR_2_FRAME */

static int cv5003s1_subdev_sensor_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
{
	long ret = 0;
	struct tx_isp_cmd_argdata *sensor_val = arg;

	switch (cmd) {
#ifdef SENSOR_EXPO
		case TX_ISP_IOCTL_SENSOR_EXPO:
			if (arg)
				ret = cv5003s1_set_expo(sd, sensor_val->value);
			break;
#else
		case TX_ISP_IOCTL_SENSOR_INT_TIME:
			if (arg)
				ret = cv5003s1_set_integration_time(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_AGAIN:
			if (arg)
				ret = cv5003s1_set_analog_gain(sd, sensor_val->value);
			break;
#endif /* SENSOR_EXPO */
		case TX_ISP_IOCTL_SENSOR_DGAIN:
			if (arg)
				ret = cv5003s1_set_digital_gain(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_BLACK_LEVEL:
			if (arg)
				ret = cv5003s1_get_black_pedestal(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_RESIZE:
			if (arg)
				ret = cv5003s1_set_mode(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_PREPARE_CHANGE:
			if (arg)
				ret = cv5003s1_write_array(sd, cv5003s1_stream_off_mipi);
			break;
		case TX_ISP_IOCTL_SENSOR_FINISH_CHANGE:
			if (arg)
				ret = cv5003s1_write_array(sd, cv5003s1_stream_on_mipi);
			break;
		case TX_ISP_IOCTL_SENSOR_FPS:
			if (arg)
				ret = cv5003s1_set_fps(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_HVFLIP:
			if (arg)
				ret = cv5003s1_set_hvflip(sd, (void *)sensor_val->value);
			break;
#ifdef SENSOR_WDR_2_FRAME
#ifdef SENSOR_EXPO
		case TX_ISP_IOCTL_SENSOR_EXPO_SHORT:
			if (arg)
				ret = cv5003s1_set_expo_short(sd, sensor_val->value);
			break;
#else
		case TX_ISP_IOCTL_SENSOR_INT_TIME_SHORT:
			if (arg)
				ret = cv5003s1_set_integration_time_short(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_AGAIN_SHORT:
			if (arg)
				ret = cv5003s1_set_analog_gain_short(sd, sensor_val->value);
			break;
#endif /* SENSOR_EXPO */
		case TX_ISP_IOCTL_SENSOR_WDR:
			if (arg)
				ret = cv5003s1_set_wdr(sd, init->enable);
			break;
		case TX_ISP_IOCTL_SENSOR_WDR_STOP:
			if (arg)
				ret = cv5003s1_set_wdr_stop(sd, init->enable);
			break;
#endif /* SENSOR_WDR_2_FRAME */
		default:
			break;
	}

	return ret;
}

static int cv5003s1_subdev_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
{
	long ret = 0;

	if (IS_ERR_OR_NULL(sd)) {
		ISP_ERROR("[%d]The pointer is invalid!\n", __LINE__);
		return -EINVAL;
	}
	switch (cmd) {
		case TX_ISP_IOCTL_SENSOR_REGISTER:
			if (arg)
				ret = cv5003s1_g_chip_ident(sd, arg);
			break;
		case TX_ISP_IOCTL_SENSOR_G_REGISTER:
			if (arg)
				ret = cv5003s1_g_register(sd, arg);
			break;
		case TX_ISP_IOCTL_SENSOR_S_REGISTER:
			if (arg)
				ret = cv5003s1_s_register(sd, arg);
			break;
		case TX_ISP_IOCTL_SENSOR_STREAM:
			if (arg)
				ret = cv5003s1_s_stream(sd, (struct tx_isp_cmd_argdata *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_RELEASE:
			sd_to_sensor_device(sd)->video.state = TX_ISP_MODULE_INFO_DEINIT;
			break;
		default:
			ret = cv5003s1_subdev_sensor_ioctl(sd, cmd, arg);
			break;
	}

	return ret;
}
#endif /* SENSOR_TEST */

static int cv5003s1_probe(struct i2c_client *client,
						  const struct i2c_device_id *id)
{
	struct tx_isp_subdev *sd;
	struct tx_isp_sensor *sensor;

	sensor = (struct tx_isp_sensor *)kzalloc(sizeof(*sensor), GFP_KERNEL);
	if (!sensor) {
		ISP_ERROR("Failed to allocate sensor subdev.\n");
		return -ENOMEM;
	}
	memset(sensor, 0, sizeof(*sensor));
	sd = &sensor->sd;

#ifdef SENSOR_MIR_FLIP
	sensor->video.hvflip_mode = TX_ISP_SENSOR_HVFLIP_NOMAL;
#endif /* SENSOR_MIR_FLIP */
	sensor->video.attr = &cv5003s1_attr;
	sensor->video.state = TX_ISP_MODULE_INFO_SLAKE;
	sensor->dev = &client->dev;
	sd->ioctl = cv5003s1_subdev_ioctl;
	tx_isp_set_subdevdata(sd, client);
	tx_isp_set_subdev_hostdata(sd, sensor);
	private_i2c_set_clientdata(client, sd);
#ifdef ZRT_SENSOR_WITHOUT_INIT
	if (zrt_sensor == 1) {
		zrt_sensor = 0;
		sensor->video.state = TX_ISP_MODULE_INFO_INIT;
	}
#endif /* ZRT_SENSOR_WITHOUT_INIT */

	pr_debug("probe ok ------->cv5003s1\n");

	return 0;
}

static int cv5003s1_remove(struct i2c_client *client)
{
	struct tx_isp_subdev *sd = private_i2c_get_clientdata(client);
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;

	if (info->rst_gpio != -1)
		private_gpio_free(info->rst_gpio);
	if (info->pwdn_gpio != -1)
		private_gpio_free(info->pwdn_gpio);

	clk_disable_unprepare(sensor->mclk);
	sd->ioctl = NULL;

	kfree(sensor);

	return 0;
}

static const struct i2c_device_id cv5003s1_id[] = {
	{"cv5003s1", 0},
	{}};
#ifndef CONFIG_ZERATUL
MODULE_DEVICE_TABLE(i2c, cv5003s1_id);
#endif

static struct i2c_driver cv5003s1_driver = {
	.driver = {
#ifdef CONFIG_ZERATUL
		.owner = NULL,
#else
		.owner = THIS_MODULE,
#endif /* CONFIG_ZERATUL */
		.name = "cv5003s1",
	},
	.probe = cv5003s1_probe,
	.remove = cv5003s1_remove,
	.id_table = cv5003s1_id,
};

#ifndef CONFIG_ZERATUL
static __init int init_cv5003s1(void)
{
	return private_i2c_add_driver(&cv5003s1_driver);
}

static __exit void exit_cv5003s1(void)
{
	private_i2c_del_driver(&cv5003s1_driver);
}
#endif

#ifdef CONFIG_ZERATUL
static int init_first_cv5003s1(void)
{
	zrt_sensor = 1;
	return private_i2c_add_driver(&cv5003s1_driver);
}

static void exit_first_cv5003s1(void)
{
	private_i2c_del_driver(&cv5003s1_driver);
}

struct tx_isp_sensor_fast_attr sensor1 = {
	.name = "cv5003s1",
	.i2c_addr = 0x35,
	.width = 2880,
	.height = 1620,
	.wdr = 0,
	.init_sensor = init_first_cv5003s1,
	.exit_sensor = exit_first_cv5003s1};
#endif /* CONFIG_ZERATUL */

#ifndef CONFIG_ZERATUL
module_init(init_cv5003s1);
module_exit(exit_cv5003s1);
#endif /* CONFIG_ZERATUL */

MODULE_DESCRIPTION("A low-level driver for Sony cv5003s1 sensor");
MODULE_LICENSE("GPL");
