/*
 * sc438hai.c
 *
 * Copyright (C) 2024 Ingenic Semiconductor Co., Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * @Settings:
 * sboot        resolution      fps       interface     mode    raw     max_fps		dvdd   fd_stream_off
 *  0           2688*1520       30        mipi_2lane    linear  10        30                 support
 *  1           1280*720        20        mipi_2lane    linear  10        20                 none
 *
 * @I2C addr:0x30, 0x32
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

#define TVERSION "V20241105a"
#define SENSOR_VERSION "H20250610a"





/* mode: 0表示不同步,不区分主从 1表示主机模式, 2表示从机模式, 3表示中继模式 */
static int sensor_mode = 0;
#ifndef CONFIG_ZERATUL
module_param_named(mode, sensor_mode, int, 0644);
MODULE_PARM_DESC(mode, "sensor global mode parameter");
#endif
// #define SENSOR_I2C_REG_8BIT   /**< 选择Sensor寄存器地址位宽(8bit/16bit) */
#define SENSOR_AGAIN_TABLE /**< 选择Sensor AGain匹配方式(AGain表/非AGain表) */
// #define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_EXPO
#define SENSOR_MIR_FLIP /**< Switch of the image flipping function */
// #define SENSOR_HCG
// #define SENSOR_HCG_SHORT

#define SENSOR_CHIP_ID_H (0xce)
#define SENSOR_CHIP_ID_L (0x78)
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MCLK 24000000

#ifdef CONFIG_ZERATUL
#define ZRT_SENSOR_WITHOUT_INIT
static uint8_t zrt_sensor = 0;
#endif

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

struct tx_isp_sensor_attribute sc438hai_attr;

/*
 * The part of driver maybe modify about different sensor and different board.
 */
#ifdef SENSOR_AGAIN_TABLE
struct again_lut {
	unsigned int value;
	unsigned int gain;
};

struct again_lut sc438hai_again_lut[] = {
	{0x0020, 1024},
	{0x0021, 1056},
	{0x0022, 1089},
	{0x0023, 1120},
	{0x0024, 1152},
	{0x0025, 1184},
	{0x0026, 1217},
	{0x0027, 1248},
	{0x0028, 1280},
	{0x0029, 1312},
	{0x002a, 1345},
	{0x002b, 1376},
	{0x002c, 1408},
	{0x002d, 1440},
	{0x002e, 1473},
	{0x002f, 1504},
	{0x0030, 1536},
	{0x0031, 1568},
	{0x8020, 1577},
	{0x8021, 1626},
	{0x8022, 1675},
	{0x8023, 1724},
	{0x8024, 1775},
	{0x8025, 1824},
	{0x8026, 1873},
	{0x8027, 1922},
	{0x8028, 1971},
	{0x8029, 2020},
	{0x802a, 2070},
	{0x802b, 2119},
	{0x802c, 2169},
	{0x802d, 2218},
	{0x802e, 2267},
	{0x802f, 2316},
	{0x8030, 2365},
	{0x8031, 2415},
	{0x8032, 2464},
	{0x8033, 2513},
	{0x8034, 2563},
	{0x8035, 2612},
	{0x8036, 2661},
	{0x8037, 2711},
	{0x8038, 2760},
	{0x8039, 2809},
	{0x803a, 2858},
	{0x803b, 2907},
	{0x803c, 2957},
	{0x803d, 3006},
	{0x803e, 3056},
	{0x803f, 3105},
	{0x8120, 3154},
	{0x8121, 3252},
	{0x8122, 3352},
	{0x8123, 3450},
	{0x8124, 3548},
	{0x8125, 3646},
	{0x8126, 3746},
	{0x8127, 3844},
	{0x8128, 3942},
	{0x8129, 4041},
	{0x812a, 4140},
	{0x812b, 4238},
	{0x812c, 4337},
	{0x812d, 4435},
	{0x812e, 4534},
	{0x812f, 4633},
	{0x8130, 4731},
	{0x8131, 4829},
	{0x8132, 4929},
	{0x8133, 5027},
	{0x8134, 5125},
	{0x8135, 5223},
	{0x8136, 5323},
	{0x8137, 5421},
	{0x8138, 5519},
	{0x8139, 5618},
	{0x813a, 5717},
	{0x813b, 5815},
	{0x813c, 5914},
	{0x813d, 6012},
	{0x813e, 6111},
	{0x813f, 6210},
	{0x8320, 6308},
	{0x8321, 6505},
	{0x8322, 6702},
	{0x8323, 6900},
	{0x8324, 7096},
	{0x8325, 7294},
	{0x8326, 7491},
	{0x8327, 7688},
	{0x8328, 7885},
	{0x8329, 8082},
	{0x832a, 8279},
	{0x832b, 8477},
	{0x832c, 8673},
	{0x832d, 8871},
	{0x832e, 9068},
	{0x832f, 9265},
	{0x8330, 9462},
	{0x8331, 9659},
	{0x8332, 9856},
	{0x8333, 10054},
	{0x8334, 10250},
	{0x8335, 10448},
	{0x8336, 10645},
	{0x8337, 10842},
	{0x8338, 11039},
	{0x8339, 11236},
	{0x833a, 11433},
	{0x833b, 11631},
	{0x833c, 11827},
	{0x833d, 12025},
	{0x833e, 12221},
	{0x833f, 12419},
	{0x8720, 12616},
	{0x8721, 13010},
	{0x8722, 13404},
	{0x8723, 13798},
	{0x8724, 14193},
	{0x8725, 14587},
	{0x8726, 14981},
	{0x8727, 15375},
	{0x8728, 15770},
	{0x8729, 16164},
	{0x872a, 16558},
	{0x872b, 16952},
	{0x872c, 17347},
	{0x872d, 17741},
	{0x872e, 18135},
	{0x872f, 18529},
	{0x8730, 18923},
	{0x8731, 19318},
	{0x8732, 19712},
	{0x8733, 20106},
	{0x8734, 20500},
	{0x8735, 20895},
	{0x8736, 21289},
	{0x8737, 21683},
	{0x8738, 22077},
	{0x8739, 22472},
	{0x873a, 22866},
	{0x873b, 23260},
	{0x873c, 23654},
	{0x873d, 24049},
	{0x873e, 24443},
	{0x873f, 24837},
	{0x8f20, 25231},
	{0x8f21, 26020},
	{0x8f22, 26808},
	{0x8f23, 27597},
	{0x8f24, 28385},
	{0x8f25, 29174},
	{0x8f26, 29962},
	{0x8f27, 30751},
	{0x8f28, 31539},
	{0x8f29, 32328},
	{0x8f2a, 33116},
	{0x8f2b, 33905},
	{0x8f2c, 34693},
	{0x8f2d, 35481},
	{0x8f2e, 36270},
	{0x8f2f, 37059},
	{0x8f30, 37847},
	{0x8f31, 38636},
	{0x8f32, 39424},
	{0x8f33, 40212},
	{0x8f34, 41001},
	{0x8f35, 41789},
	{0x8f36, 42578},
	{0x8f37, 43367},
	{0x8f38, 44155},
	{0x8f39, 44944},
	{0x8f3a, 45732},
	{0x8f3b, 46520},
	{0x8f3c, 47309},
	{0x8f3d, 48097},
	{0x8f3e, 48886},
	{0x8f3f, 49674},
};
#endif /* SENSOR_AGAIN_TABLE */

unsigned int sc438hai_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
	/* Analog gain table */
	struct again_lut *lut = sc438hai_again_lut;
	while (lut->gain <= sc438hai_attr.again.max) {
		if (isp_gain == 0) {
			*sensor_again = lut[0].value;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == sc438hai_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->value;
				return lut->gain;
			}
		}

		lut++;
	}

#else
	/* Non analog gain table */
	...;
#endif /* SENSOR_AGAIN_TABLE */
#endif /* SENSOR_TEST */

	return isp_gain;
}

#ifdef SENSOR_WDR_2_FRAME
unsigned int sc438hai_alloc_again_short(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
	/* Analog gain table */
	struct again_lut *lut = sc438hai_again_lut;
	while (lut->gain <= sc438hai_attr.again_short.max) {
		if (isp_gain == 0) {
			*sensor_again = 0;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == sc438hai_attr.again_short.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->value;
				return lut->gain;
			}
		}

		lut++;
	}
#else
	/* Non analog gain table */

	...;
#endif /* SENSOR_AGAIN_TABLE */
#endif /* SENSOR_TEST */

	return isp_gain;
}
#endif /* SENSOR_WDR_2_FRAME */

unsigned int sc438hai_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

#ifdef SENSOR_HCG
unsigned int sc438hai_alloc_hcg(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg)
{

	return isp_gain;
}
#endif /* SENSOR_HCG */

#ifdef SENSOR_HCG_SHORT
unsigned int sc438hai_alloc_hcg_short(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg)
{

	return isp_gain;
}
#endif /* SENSOR_HCG_SHORT */

struct tx_isp_mipi_bus sc438hai_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 630,
	.lans = 2,
	.image_twidth = 2688,
	.image_theight = 1520,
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

struct tx_isp_dvp_bus sc438hai_dvp = {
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

struct tx_isp_sensor_attribute sc438hai_attr = {
	.name = "sc438hai",
	.chip_id = 0xce78,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x30,
	.sensor_ctrl.alloc_again = sc438hai_alloc_again,
	.sensor_ctrl.alloc_dgain = sc438hai_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = sc438hai_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct regval_list sc438hai_init_regs_2688_1520_30fps_mipi[] = {
	{0x0103, 0x01},
	{0x0100, 0x00},
	{0x36e9, 0x80},
	{0x37f9, 0x80},
	{0x2386, 0x8a},
	{0x23b0, 0x00},
	{0x23b1, 0x08},
	{0x23b2, 0x00},
	{0x23b3, 0x18},
	{0x23b4, 0x00},
	{0x23b5, 0x38},
	{0x23b6, 0x04},
	{0x23b7, 0x08},
	{0x23b8, 0x04},
	{0x23b9, 0x18},
	{0x23ba, 0x04},
	{0x23bb, 0x38},
	{0x23c0, 0x04},
	{0x23c1, 0x00},
	{0x23c2, 0x04},
	{0x23c3, 0x18},
	{0x23c4, 0x04},
	{0x23c5, 0x78},
	{0x23c6, 0x04},
	{0x23c7, 0x08},
	{0x23c8, 0x04},
	{0x23c9, 0x78},
	{0x3018, 0x3b},
	{0x3019, 0x0c},
	{0x301e, 0xf0},
	{0x301f, 0x08},
	{0x302c, 0x00},
	{0x3032, 0x20},
	{0x30b8, 0x44},
	{0x3200, 0x00},
	{0x3201, 0x00},
	{0x3202, 0x00},
	{0x3203, 0xd4},
	{0x3204, 0x0a},
	{0x3205, 0x87},
	{0x3206, 0x06},
	{0x3207, 0xcb},
	{0x3208, 0x0a},
	{0x3209, 0x80},
	{0x320a, 0x05},
	{0x320b, 0xf0},
	{0x320c, 0x05},
	{0x320d, 0xdc},
	{0x320e, 0x07},
	{0x320f, 0xd0},
	{0x3210, 0x00},
	{0x3211, 0x04},
	{0x3212, 0x00},
	{0x3213, 0x04},
	{0x3214, 0x11},
	{0x3215, 0x11},
	{0x3223, 0xc0},
	{0x3250, 0x40},
	{0x327f, 0x3f},
	{0x32e0, 0x00},
	{0x3301, 0x12},
	{0x3302, 0x20},
	{0x3304, 0xc0},
	{0x3306, 0xb0},
	{0x3309, 0xf0},
	{0x330a, 0x01},
	{0x330b, 0x70},
	{0x330d, 0x10},
	{0x3310, 0x18},
	{0x331e, 0xb1},
	{0x331f, 0xe1},
	{0x3333, 0x10},
	{0x3334, 0x40},
	{0x3364, 0x56},
	{0x338f, 0x80},
	{0x3393, 0x1c},
	{0x3394, 0x2c},
	{0x3395, 0x3c},
	{0x3399, 0x0c},
	{0x339a, 0x10},
	{0x339b, 0x18},
	{0x339c, 0x80},
	{0x33ac, 0x10},
	{0x33ad, 0x2c},
	{0x33ae, 0xb0},
	{0x33af, 0xe0},
	{0x33b0, 0x0f},
	{0x33b1, 0x80},
	{0x33b2, 0x2c},
	{0x33b3, 0x02},
	{0x349f, 0x03},
	{0x34a8, 0x02},
	{0x34a9, 0x08},
	{0x34aa, 0x01},
	{0x34ab, 0x70},
	{0x34ac, 0x01},
	{0x34ad, 0x70},
	{0x34f9, 0x12},
	{0x3631, 0x0f},
	{0x3632, 0x8d},
	{0x3633, 0x4d},
	{0x363b, 0x58},
	{0x363c, 0xd8},
	{0x363d, 0x20},
	{0x3641, 0x08},
	{0x3670, 0x32},
	{0x3671, 0x34},
	{0x3672, 0x26},
	{0x3673, 0x04},
	{0x3674, 0x08},
	{0x3675, 0x04},
	{0x3676, 0x18},
	{0x367e, 0x49},
	{0x367f, 0x49},
	{0x3680, 0x49},
	{0x3681, 0x04},
	{0x3682, 0x08},
	{0x3683, 0x04},
	{0x3684, 0x38},
	{0x3685, 0xc1},
	{0x3686, 0xc2},
	{0x3687, 0xc1},
	{0x3688, 0xc1},
	{0x3689, 0xc1},
	{0x368a, 0xc1},
	{0x368b, 0xc4},
	{0x368c, 0xc1},
	{0x368d, 0x00},
	{0x368e, 0x08},
	{0x368f, 0x00},
	{0x3690, 0x18},
	{0x3691, 0x04},
	{0x3692, 0x00},
	{0x3693, 0x04},
	{0x3694, 0x08},
	{0x3695, 0x04},
	{0x3696, 0x18},
	{0x3697, 0x04},
	{0x3698, 0x38},
	{0x3699, 0x04},
	{0x369a, 0x78},
	{0x36d0, 0x0d},
	{0x36ea, 0x0a},
	{0x36eb, 0x0c},
	{0x36ec, 0x43},
	{0x36ed, 0xaa},
	{0x370f, 0x13},
	{0x3721, 0x6c},
	{0x3722, 0x8b},
	{0x3724, 0xd1},
	{0x3729, 0x34},
	{0x37b0, 0x17},
	{0x37b1, 0x17},
	{0x37b2, 0x13},
	{0x37b3, 0x04},
	{0x37b4, 0x08},
	{0x37b5, 0x04},
	{0x37b6, 0x38},
	{0x37b7, 0x1d},
	{0x37b8, 0x1f},
	{0x37b9, 0x1f},
	{0x37ba, 0x04},
	{0x37bb, 0x04},
	{0x37bc, 0x04},
	{0x37bd, 0x04},
	{0x37be, 0x08},
	{0x37bf, 0x04},
	{0x37c0, 0x38},
	{0x37c1, 0x04},
	{0x37c2, 0x08},
	{0x37c3, 0x04},
	{0x37c4, 0x38},
	{0x37fa, 0x09},
	{0x37fb, 0x22},
	{0x37fc, 0x30},
	{0x37fd, 0x26},
	{0x3900, 0x05},
	{0x3901, 0x00},
	{0x3902, 0xc0},
	{0x3903, 0x40},
	{0x3905, 0x2d},
	{0x391a, 0x72},
	{0x391b, 0x39},
	{0x391c, 0x22},
	{0x391d, 0x00},
	{0x391f, 0x41},
	{0x3926, 0xe0},
	{0x3933, 0x80},
	{0x3934, 0x03},
	{0x3935, 0x01},
	{0x3936, 0xc0},
	{0x3937, 0x6a},
	{0x3938, 0x6b},
	{0x3939, 0x0f},
	{0x393a, 0xf6},
	{0x393d, 0x05},
	{0x393e, 0x30},
	{0x39dd, 0x00},
	{0x39de, 0x06},
	{0x39e7, 0x04},
	{0x39e8, 0x04},
	{0x39e9, 0x80},
	{0x3e00, 0x00},
	{0x3e01, 0x7c},
	{0x3e02, 0x80},
	{0x3e03, 0x0b},
	{0x3e16, 0x01},
	{0x3e17, 0x44},
	{0x3e18, 0x01},
	{0x3e19, 0x44},
	{0x440e, 0x02},
	{0x4509, 0x18},
	{0x450d, 0x07},
	{0x480f, 0x03},
	{0x5000, 0x06},
	{0x5780, 0x76},
	{0x5784, 0x10},
	{0x5785, 0x08},
	{0x5787, 0x16},
	{0x5788, 0x16},
	{0x5789, 0x15},
	{0x578a, 0x16},
	{0x578b, 0x16},
	{0x578c, 0x15},
	{0x578d, 0x41},
	{0x5790, 0x11},
	{0x5791, 0x0f},
	{0x5792, 0x0f},
	{0x5793, 0x11},
	{0x5794, 0x0f},
	{0x5795, 0x0f},
	{0x5799, 0x46},
	{0x579a, 0x77},
	{0x57a1, 0x04},
	{0x57a8, 0xd2},
	{0x57aa, 0x2a},
	{0x57ab, 0x7f},
	{0x57ac, 0x00},
	{0x57ad, 0x00},
	{0x3032, 0xa0},
	{0x36e9, 0x53},
	{0x37f9, 0x00},
	/* {0x0100, 0x01}, */
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};
/*
 * the order of the sc438hai_win_sizes is [full_resolution, preview_resolution].
 */
static struct tx_isp_sensor_win_setting sc438hai_win_sizes[] = {
	/* 2688*1520 [0] */
	{
		.width = 2688,
		.height = 1520,
		.fps = 30 << 16 | 1,
		.mbus_code = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs = sc438hai_init_regs_2688_1520_30fps_mipi,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &sc438hai_win_sizes[0];

/*
 * the part of driver was fixed.
 */

static struct regval_list sc438hai_stream_on_mipi[] = {
	{0x0100, 0x01},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

static struct regval_list sc438hai_stream_off_mipi[] = {
	{0x0100, 0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

#ifdef SENSOR_I2C_REG_8BIT
int sc438hai_read(struct tx_isp_subdev *sd, unsigned char reg,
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

int sc438hai_write(struct tx_isp_subdev *sd, unsigned char reg,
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
static int sc438hai_read_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	unsigned char val;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = sc438hai_read(sd, vals->reg_num, &val);
			/* printk("{0x%x, 0x%x}\n", vals->reg_num, val); */
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif

static int sc438hai_write_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = sc438hai_write(sd, vals->reg_num, vals->value);
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif /* SENSOR_I2C_REG_8BIT */

#ifdef SENSOR_I2C_REG_16BIT

int sc438hai_read(struct tx_isp_subdev *sd, uint16_t reg,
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

int sc438hai_write(struct tx_isp_subdev *sd, uint16_t reg,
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

#if 1
static int sc438hai_read_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	unsigned char val;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = sc438hai_read(sd, vals->reg_num, &val);
			if (ret < 0) {
				pr_err("sc438hai read reg 0x%04x fail, ret=%d\n", vals->reg_num, ret);
				return ret;
			}
		}
		vals++;
	}
	printk("sc438hai: 初始化序列读取完成!\n");
	return 0;
}
#endif

static int sc438hai_write_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret1;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret1 = sc438hai_write(sd, vals->reg_num, vals->value);
			if (ret1 < 0) {
				return ret1; // 写失败直接返回错误
			}

			// 读回验证：读刚才写的同一个寄存器
			unsigned char read_val;
			int ret2 = sc438hai_read(sd, vals->reg_num, &read_val);
			if (ret2 < 0) {
				return ret2; // 读失败直接返回错误
			}
		}
		vals++;
	}

	return 0;
}
#endif /* SENSOR_I2C_REG_16BIT */

static const char *sc438hai_get_divisible_clk_name(struct device *dev, int mclk)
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

static int sc438hai_clk_set(struct tx_isp_subdev *sd, struct clk *sclka, int mclk)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	const char *parent_name = NULL;
	struct clk *parent = NULL;
	unsigned long rate;
	int ret = ISP_SUCCESS;

	rate = clk_get_rate(sensor->mclk);
	if (((rate / 1000) % (mclk / 1000)) != 0) {
		parent_name = sc438hai_get_divisible_clk_name(&client->dev, mclk);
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

static int sc438hai_attr_set(struct tx_isp_subdev *sd, struct tx_isp_sensor_win_setting *wise)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	int ret = ISP_SUCCESS;

	sensor->video.vi_max_width = wsize->width;
	sensor->video.vi_max_height = wsize->height;

	sensor->video.mbus.width = wsize->width;
	sensor->video.mbus.height = wsize->height;
	sensor->video.mbus.field = TISP_FIELD_NONE;
	sensor->video.mbus.colorspace = wsize->colorspace;

	sensor->video.fps.min = SENSOR_OUTPUT_MIN_FPS << 16 | 1;

#ifdef SENSOR_WDR_2_FRAME
	sensor->video.wdr = 1;
#else
	sensor->video.wdr = 0;
#endif

	return ret;
}

// VTS=2000.000000,HTS=3000.000000
static int sc438hai_setting_select(struct tx_isp_subdev *sd, int deboot)
{
	int ret = ISP_SUCCESS;

	switch (deboot) {
		case 0:
			wsize = &sc438hai_win_sizes[0];
			sc438hai_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

			sc438hai_attr.again.value = 1024;
			sc438hai_attr.again.max = 49674;
			sc438hai_attr.again.min = 1024;
			sc438hai_attr.again.apply_delay = 2;
			sc438hai_attr.dgain.value = 1024;
			sc438hai_attr.dgain.max = 1024;
			sc438hai_attr.dgain.min = 1024;

			sc438hai_attr.integration_time.value = 0x7c8;
			sc438hai_attr.integration_time.max = 2000 - 8;
			sc438hai_attr.integration_time.min = 2;
			sc438hai_attr.integration_time.apply_delay = 2;

			sc438hai_attr.total_width = 3000;
			sc438hai_attr.total_height = 2000;

			sc438hai_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
			sc438hai_attr.hcg.base_gain = ;
			sc438hai_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
			sc438hai_attr.again_short.value = ;
			sc438hai_attr.again_short.max = ;
			sc438hai_attr.again_short.min = ;
			sc438hai_attr.again_short.apply_delay = ;

			sc438hai_attr.integration_time_short.value = ;
			sc438hai_attr.integration_time_short.max = ;
			sc438hai_attr.integration_time_short.min = ;
			sc438hai_attr.integration_time_short.apply_delay = ;

			sc438hai_attr.wdr_cache = wdr_line * sc438hai_attr.total_width;

#ifdef SENSOR_HCG
			sc438hai_attr.hcg_short.base_gain = ;
			sc438hai_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

			memcpy((void *)(&(sc438hai_attr.mipi)), (void *)(&sc438hai_mipi_linear), sizeof(sc438hai_attr.mipi));
			break;
		default:
			ISP_ERROR("Have no this Setting Source!!!\n");
			break;
	}

	return ret;
}

static int sc438hai_attr_check(struct tx_isp_subdev *sd)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	struct clk *sclka;
	int ret = ISP_SUCCESS;

	sc438hai_setting_select(sd, info->default_boot);

	switch (info->video_interface) {
		case TISP_SENSOR_VI_MIPI_CSI0:
			sc438hai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
			sc438hai_attr.mipi.index = 0;
			break;
		case TISP_SENSOR_VI_MIPI_CSI1:
			sc438hai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
			sc438hai_attr.mipi.index = 1;
			break;
		case TISP_SENSOR_VI_DVP:
			sc438hai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
			break;
		default:
			ISP_ERROR("Have no this interface!!!\n");
	}

	if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
		switch (info->mclk) {
			case TISP_SENSOR_MCLK0:
			case TISP_SENSOR_MCLK1:
			case TISP_SENSOR_MCLK2:
				sclka = devm_clk_get(&client->dev, SEN_MCLK);
				sensor->mclk = devm_clk_get(&client->dev, SEN_BCLK);
				set_sensor_mclk_function(0);
				break;
			default:
				ISP_ERROR("Have no this MCLK Source!!!\n");
		}

		if (IS_ERR(sensor->mclk)) {
			ISP_ERROR("Cannot get sensor input clock cgu_cim\n");
			goto err_get_mclk;
		}

		ret = sc438hai_clk_set(sd, sclka, SENSOR_MCLK);
		if (ret) {
			ISP_ERROR("MCLK configuration failed!!!\n");
		}
	}

	sensor->video.mbus.code = wsize->mbus_code;
	sensor->video.fps.value = wsize->fps;
	sensor->video.fps.max = wsize->fps;
	sensor->video.fps.apply_delay = 1;
	sc438hai_attr_set(sd, wsize);
	sensor->priv = wsize;

	return 0;

err_get_mclk:
	return -1;
}

static int sc438hai_detect(struct tx_isp_subdev *sd, unsigned int *ident)
{
	unsigned char v;
	int ret;

	ret = sc438hai_read(sd, 0x3107, &v);
	pr_debug("-----%s: %d ret = %d, v = 0x%02x\n", __func__, __LINE__, ret, v);
	if (ret < 0)
		return ret;
	if (v != SENSOR_CHIP_ID_H)
		return -ENODEV;
	*ident = v;

	ret = sc438hai_read(sd, 0x3108, &v);
	pr_debug("-----%s: %d ret = %d, v = 0x%02x\n", __func__, __LINE__, ret, v);
	if (ret < 0)
		return ret;
	if (v != SENSOR_CHIP_ID_L)
		return -ENODEV;
	*ident = (*ident << 8) | v;

	return 0;
}

static int sc438hai_g_chip_ident(struct tx_isp_subdev *sd,
								 struct tx_isp_chip_ident *chip)
{
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	unsigned int ident = 0;
	int ret = ISP_SUCCESS;

	sc438hai_attr_check(sd);
	if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
		if (info->rst_gpio != -1) {
			ret = private_gpio_request(info->rst_gpio, "sc438hai_reset");
			if (!ret) {
				#if defined(CONFIG_PLATFORM_PRJ009_ATLAS) || defined(CONFIG_DT_ATLAS_PRJ009) || defined(CONFIG_DT_PRJ009_ATLAS)
				private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_LOW);
				private_msleep(5);
				private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_HIGH);
				private_msleep(5);
				private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_LOW);
				private_msleep(5);
				#else
				private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_HIGH);
				private_msleep(5);
				private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_LOW);
				private_msleep(5);
				private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_HIGH);
				private_msleep(5);
				#endif
			} else {
				ISP_ERROR("gpio requrest fail %d\n", info->rst_gpio);
			}
		}
		if (info->pwdn_gpio != -1) {
			ret = private_gpio_request(info->pwdn_gpio, "sc438hai_pwdn");
			if (!ret) {
				private_gpio_direction_output(info->pwdn_gpio, 0);
				private_msleep(5);
				private_gpio_direction_output(info->pwdn_gpio, 1);
				private_msleep(5);
			} else {
				ISP_ERROR("gpio requrest fail %d\n", info->pwdn_gpio);
			}
		}
		ret = sc438hai_detect(sd, &ident);
		if (ret) {
			ISP_ERROR("chip found @ 0x%x (%s) is not an sc438hai chip.\n",
					  client->addr, client->adapter->name);
			return ret;
		}
	}

	ISP_WARNING("===================================================\n");
	ISP_WARNING("Template version is %s\n", TVERSION);
	ISP_WARNING("Sensor driver version is %s\n", SENSOR_VERSION);
	ISP_WARNING("Sensor name is %s\n", sc438hai_attr.name);
	ISP_WARNING("Sensor chip found @ 0x%02x (%s)\n", client->addr, client->adapter->name);
	ISP_WARNING("Sensor video interface is %d\n", info->video_interface);
	ISP_WARNING("Sensor default boot is [%d-->%dx%d@(%d/%d)fps]\n",
				info->default_boot, wsize->width, wsize->height, wsize->fps >> 16, wsize->fps & 0xffff);
	ISP_WARNING("===================================================\n");

	if (chip) {
		memcpy(chip->name, "sc438hai", sizeof("sc438hai"));
		chip->ident = ident;
		chip->revision = SENSOR_VERSION;
	}

	if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
		ret = sc438hai_write_array(sd, wsize->regs);
		if (ret)
			return ret;
		sensor->video.state = TX_ISP_MODULE_INFO_INIT;
	}

	return 0;
}

static int sc438hai_reset(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	return 0;
}

static int sc438hai_init(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	int ret = ISP_SUCCESS;

	if (!init->enable) {
		sensor->video.state = TX_ISP_MODULE_INFO_DEINIT;
		return ISP_SUCCESS;
	} else {
		sensor->video.mbus.code = wsize->mbus_code;
		sensor->video.fps.value = wsize->fps;
		sensor->video.fps.max = wsize->fps;
		sensor->video.fps.apply_delay = 1;
		ret = sc438hai_attr_set(sd, wsize);
		sensor->video.state = TX_ISP_MODULE_INFO_DEINIT;
	}

	return ret;
}

static int sc438hai_g_register(struct tx_isp_subdev *sd, struct tx_isp_dbg_register *reg)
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
	ret = sc438hai_read(sd, reg->reg & 0xffff, &val);
	reg->val = val;
	reg->size = 2;

	return ret;
}

static int sc438hai_s_register(struct tx_isp_subdev *sd, const struct tx_isp_dbg_register *reg)
{
	int len = 0;

	len = strlen(sd->chip.name);
	if (len && strncmp(sd->chip.name, reg->name, len)) {
		return -EINVAL;
	}
	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;
	sc438hai_write(sd, reg->reg & 0xffff, reg->val & 0xff);

	return 0;
}

static int sc438hai_s_stream(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	int ret = ISP_SUCCESS;

	if (init->enable) {
		if (sensor->video.state == TX_ISP_MODULE_INFO_INIT) {

			ret = sc438hai_write_array(sd, sc438hai_stream_on_mipi);
			sensor->video.state = TX_ISP_MODULE_INFO_BUSY;
			pr_debug("sc438hai stream on\n");
		}

	} else {
		if (sensor->video.state > TX_ISP_MODULE_INFO_SLAKE) {
			ret = sc438hai_write_array(sd, sc438hai_stream_off_mipi);
			sensor->video.state = TX_ISP_MODULE_INFO_INIT;
			pr_debug("sc438hai stream off\n");
		}
	}

	return ret;
}

#ifndef SENSOR_TEST
#ifdef SENSOR_EXPO
static int sc438hai_set_expo(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;
	int it = value & 0xffff;
	int again = (value & 0xffff0000) >> 16;

	it = it << 1;
	ret += sc438hai_write(sd, 0x3e00, (unsigned char)((it >> 12) & 0xf));
	ret += sc438hai_write(sd, 0x3e01, (unsigned char)((it >> 4) & 0xff));
	ret += sc438hai_write(sd, 0x3e02, (unsigned char)((it & 0xf) << 4));

	ret += sc438hai_write(sd, 0x3e08, (unsigned char)((again >> 8) & 0xff));
	ret += sc438hai_write(sd, 0x3e09, (unsigned char)(again & 0xff));

	return ret;
}
#else
static int sc438hai_set_integration_time(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	value = value << 1;
	ret += sc438hai_write(sd, 0x3e00, (unsigned char)((value >> 12) & 0xf));
	ret += sc438hai_write(sd, 0x3e01, (unsigned char)((value >> 4) & 0xff));
	ret += sc438hai_write(sd, 0x3e02, (unsigned char)((value & 0xf) << 4));

	return ret;
}

static int sc438hai_set_analog_gain(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	ret += sc438hai_write(sd, 0x3e08, (unsigned char)((value >> 8) & 0xff));
	ret += sc438hai_write(sd, 0x3e09, (unsigned char)(value & 0xff));

	return ret;
}
#endif /* SENSOR_EXPO */

static int sc438hai_set_digital_gain(struct tx_isp_subdev *sd, int value)
{
	return 0;
}

static int sc438hai_get_black_pedestal(struct tx_isp_subdev *sd, int value)
{
	return 0;
}

static int sc438hai_set_mode(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	if (wsize) {
		ret = sc438hai_attr_set(sd, wsize);
	}

	return ret;
}

// VTS=2000.000000,HTS=3000.000000
static int sc438hai_set_fps(struct tx_isp_subdev *sd, int fps)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	unsigned int sclk = 0;
	unsigned int hts = 0;
	unsigned int vts = 0;
	unsigned char val = 0;
	unsigned int newformat = 0; // the format is 24.8
	unsigned int max_fps = 0;
	int ret = ISP_SUCCESS;

	switch (info->default_boot) {
		case 0:
			sclk = 3000 * 2000 * 30; /**< HTS * VTS * FPS */
			max_fps = wsize->fps;
			break;
		default:
			ret = -1;
			ISP_ERROR("Now we do not support this framerate!!!\n");
	}

	newformat = (((fps >> 16) / (fps & 0xffff)) << 8) + ((((fps >> 16) % (fps & 0xffff)) << 8) / (fps & 0xffff));
	if (newformat > (max_fps << 8) || newformat < (SENSOR_OUTPUT_MIN_FPS << 8)) {
		ISP_ERROR("warn: fps(%d/%d) no in range\n", fps >> 16, fps & 0xffff);
		return -1;
	}

	val = 0;
	ret += sc438hai_read(sd, 0x320c, &val);
	hts = val << 8;
	val = 0;
	ret += sc438hai_read(sd, 0x320d, &val);
	hts |= val;
	if (0 != ret) {
		ISP_ERROR("err: sc438hai read err\n");
		return ret;
	}

	vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

	sc438hai_write(sd, 0x320f, (unsigned char)(vts & 0xff));
	sc438hai_write(sd, 0x320e, (unsigned char)(vts >> 8));

	if (0 != ret) {
		ISP_ERROR("err: sc438hai_write err\n");
		return ret;
	}

	sensor->video.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
	/* Linear mode */
	sensor->video.attr->total_height = vts;
	sensor->video.attr->integration_time.max = vts - 6;
#else
	/* WDR mode */
	switch (info->default_boot) {
		case 0:
			sensor->video.attr->total_height = vts;
			sensor->video.attr->integration_time.max = vts - xx;
			break;
		case 1:
			sensor->video.attr->total_height = vts;
			sensor->video.attr->integration_time.max = vts - xx;
			sensor->video.attr->integration_time_short.max = vts - xx;
			break;
		default:
			ret = -1;
			ISP_ERROR("Now we do not support this framerate!!!\n");
	}
#endif /* SENSOR_WDR_2_FRAME */

	return ret;
}

static int sc438hai_set_hvflip(struct tx_isp_subdev *sd, void *arg)
{
#ifdef SENSOR_MIR_FLIP
	struct tx_isp_hvflip_par *par = (struct tx_isp_hvflip_par *)arg;
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
	int ret = ISP_SUCCESS;
	unsigned int mbus_code = wsize->mbus_code;
	unsigned char val = 0;

	par->drop_frame = 0;
	par->reset = 0;

	/* 2'b01:mirror,2'b10:filp */
	ret = sc438hai_read(sd, 0x3221, &val);
	switch (par->hvflip) {
		case TX_ISP_SENSOR_HVFLIP_NOMAL:
			val &= 0x99;
			break;
		case TX_ISP_SENSOR_HVFLIP_HFLIP:
			val = ((val & 0x99) | 0x06);
			break;
		case TX_ISP_SENSOR_HVFLIP_VFLIP:
			val = ((val & 0x99) | 0x60);
			break;
		case TX_ISP_SENSOR_HVFLIP_HVFLIP:
			val |= 0x66;
			break;
	}
	ret += sc438hai_write(sd, 0x3221, val);

	/* Sensor翻转时要确认Bayer阵列是否跟着变化；本Sensor只翻转寄存器，不需要切Bayer格式。 */
	sensor->video.hvflip_mode = par->hvflip;
	if (ret == ISP_SUCCESS) {
		sensor->video.mbus.code = mbus_code;
		sensor->video.mbus_change = 0;
	}

	return ret;
#else
	return -1;
#endif /* SENSOR_MIR_FLIP */
}

#ifdef SENSOR_WDR_2_FRAME
#ifdef SENSOR_EXPO
static int sc438hai_set_expo_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}
#else
static int sc438hai_set_analog_gain_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}

static int sc438hai_set_integration_time_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}
#endif /* SENSOR_EXPO */

static int sc438hai_set_wdr_stop(struct tx_isp_subdev *sd, void *arg)
{
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	struct tx_isp_wdr_par *par = (struct tx_isp_wdr_par *)arg;
	int ret = ISP_SUCCESS;

	ret = sc438hai_write_array(sd, sc438hai_stream_off_mipi);
	if (par->wdr_en == 1) {
		if (par->boot == -1) {
			info->default_boot = 1;
		}
		sc438hai_setting_select(sd, 1);
		sc438hai_attr_set(sd, wsize);
	} else if (par->wdr_en == 0) {
		if (par->boot == -1) {
			info->default_boot = 0;
		}
		sc438hai_setting_select(sd, 0);
		sc438hai_attr_set(sd, wsize);
	} else {
		ISP_ERROR("Can not support this data type!!!");
		return -1;
	}

	return 0;
}

static int sc438hai_set_wdr(struct tx_isp_subdev *sd, void *arg)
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

	ret = sc438hai_write_array(sd, wsize->regs);
	ret = sc438hai_write_array(sd, sc438hai_stream_on_mipi);

	return 0;
}
#endif /* SENSOR_WDR_2_FRAME */

static int sc438hai_pm_s_stream_ctrl(struct tx_isp_subdev *sd, void *arg)
{
	int ret = ISP_SUCCESS;
	IMPISPUserCtl *data = (IMPISPUserCtl *)arg;
	if (data->cmd == TX_SENSOR_PM_RESUME) {
		ret = sc438hai_write_array(sd, sc438hai_stream_on_mipi);
		if (ret != 0) {
			printk("%s streamon failed\n", sc438hai_attr.name);
			return ret;
		}
		printk("%s TX_SENSOR_PM_RESUME\n", sc438hai_attr.name);
	} else if (data->cmd == TX_SENSOR_PM_SUSPEND) {
		ret = sc438hai_write_array(sd, sc438hai_stream_off_mipi);
		if (ret < 0) {
			printk("\n TX_SENSOR_PM_SUSPEND error !!!\n");
			return ret;
		}
		printk("%s TX_SENSOR_PM_SUSPEND.\n", sc438hai_attr.name);
	} else if (data->cmd == TX_SENSOR_PM_PREPARE) {
		printk("%s TX_SENSOR_PM_PREPARE.\n", sc438hai_attr.name);
	} else if (data->cmd == TX_SENSOR_PM_COMPLETE) {
		printk("%s TX_SENSOR_PM_COMPLETE.\n", sc438hai_attr.name);

	} else if (data->cmd == TX_SENSOR_PM_STREAMON) {
		ret = sc438hai_write_array(sd, sc438hai_stream_on_mipi);
		if (ret < 0) {
			printk("\n TX_SENSOR_PM_STREAMON error !!!\n");
			return ret;
		}
		printk("%s TX_SENSOR_PM_STREAMON.\n", sc438hai_attr.name);
	} else if (data->cmd == TX_SENSOR_PM_STREAMOFF) {
		ret = sc438hai_write_array(sd, sc438hai_stream_off_mipi);
		if (ret < 0) {
			printk("\n [%s %d] TX_SENSOR_PM_STREAMOFF error !!!\n", __func__, __LINE__);
			return ret;
		}
		printk("%s TX_SENSOR_PM_STREAMOFF.\n", sc438hai_attr.name);
	} else {
		printk("[%s]Don't Support this function.\n", __func__);
		return -EINVAL;
	}

	return ret;
}

static int sc438hai_subdev_sensor_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
{
	long ret = 0;
	struct tx_isp_cmd_argdata *sensor_val = arg;

	if (IS_ERR_OR_NULL(sd)) {
		ISP_ERROR("[%d]The pointer is invalid!\n", __LINE__);
		return -EINVAL;
	}
	switch (cmd) {
#ifdef SENSOR_EXPO
		case TX_ISP_IOCTL_SENSOR_EXPO:
			if (arg)
				ret = sc438hai_set_expo(sd, sensor_val->value);
			break;
#else
		case TX_ISP_IOCTL_SENSOR_INT_TIME:
			if (arg)
				ret = sc438hai_set_integration_time(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_AGAIN:
			if (arg)
				ret = sc438hai_set_analog_gain(sd, sensor_val->value);
			break;
#endif /* SENSOR_EXPO */
		case TX_ISP_IOCTL_SENSOR_DGAIN:
			if (arg)
				ret = sc438hai_set_digital_gain(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_BLACK_LEVEL:
			if (arg)
				ret = sc438hai_get_black_pedestal(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_RESIZE:
			if (arg)
				ret = sc438hai_set_mode(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_PREPARE_CHANGE:
			if (arg)
				ret = sc438hai_write_array(sd, sc438hai_stream_off_mipi);
			break;
		case TX_ISP_IOCTL_SENSOR_FINISH_CHANGE:
			if (arg)
				ret = sc438hai_write_array(sd, sc438hai_stream_on_mipi);
			break;
		case TX_ISP_IOCTL_SENSOR_FPS:
			if (arg)
				ret = sc438hai_set_fps(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_HVFLIP:
			if (arg)
				ret = sc438hai_set_hvflip(sd, (void *)sensor_val->value);
			break;
		case TX_ISP_IOCTL_PM_S_STREAM_CTRL:
			if (arg)
				ret = sc438hai_pm_s_stream_ctrl(sd, arg);
			break;
#ifdef SENSOR_WDR_2_FRAME
#ifdef SENSOR_EXPO
		case TX_ISP_IOCTL_SENSOR_EXPO_SHORT:
			if (arg)
				ret = sc438hai_set_expo_short(sd, sensor_val->value);
			break;
#else
		case TX_ISP_IOCTL_SENSOR_INT_TIME_SHORT:
			if (arg)
				ret = sc438hai_set_integration_time_short(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_AGAIN_SHORT:
			if (arg)
				ret = sc438hai_set_analog_gain_short(sd, sensor_val->value);
			break;
#endif /* SENSOR_EXPO */
		case TX_ISP_IOCTL_SENSOR_WDR:
			if (arg)
				ret = sc438hai_set_wdr(sd, (void *)sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_WDR_STOP:
			if (arg)
				ret = sc438hai_set_wdr_stop(sd, (void *)sensor_val->value);
			break;
#endif /* SENSOR_WDR_2_FRAME */
		default:
			break;
	}

	return ret;
}

static int sc438hai_subdev_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
{
	long ret = 0;

	if (IS_ERR_OR_NULL(sd)) {
		ISP_ERROR("[%d]The pointer is invalid!\n", __LINE__);
		return -EINVAL;
	}

	switch (cmd) {
		case TX_ISP_IOCTL_SENSOR_REGISTER:
			if (arg)
				ret = sc438hai_g_chip_ident(sd, (struct tx_isp_chip_ident *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_G_REGISTER:
			if (arg)
				ret = sc438hai_g_register(sd, (struct tx_isp_dbg_register *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_S_REGISTER:
			if (arg)
				ret = sc438hai_s_register(sd, (const struct tx_isp_dbg_register *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_STREAM:
			if (arg)
				ret = sc438hai_s_stream(sd, (struct tx_isp_cmd_argdata *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_RELEASE:
			sd_to_sensor_device(sd)->video.state = TX_ISP_MODULE_INFO_DEINIT;
			break;
		default:
			ret = sc438hai_subdev_sensor_ioctl(sd, cmd, arg);
			break;
	}

	return ret;
}
#endif /* SENSOR_TEST */

static int sc438hai_probe(struct i2c_client *client,
						  const struct i2c_device_id *id)
{
	struct tx_isp_subdev *sd;
	struct tx_isp_video_in *video;
	struct tx_isp_sensor *sensor;

	sensor = (struct tx_isp_sensor *)kzalloc(sizeof(*sensor), GFP_KERNEL);
	if (!sensor) {
		ISP_ERROR("Failed to allocate sensor subdev.\n");
		return -ENOMEM;
	}
	memset(sensor, 0, sizeof(*sensor));
	sd = &sensor->sd;
	video = &sensor->video;

#ifdef SENSOR_MIR_FLIP
	sensor->video.hvflip_mode = TX_ISP_SENSOR_HVFLIP_NOMAL;
#endif /* SENSOR_MIR_FLIP */
	sensor->video.attr = &sc438hai_attr;
	sensor->video.state = TX_ISP_MODULE_INFO_SLAKE;
	sensor->dev = &client->dev;
	sd->ioctl = sc438hai_subdev_ioctl;
	tx_isp_set_subdevdata(sd, client);
	tx_isp_set_subdev_hostdata(sd, sensor);
	private_i2c_set_clientdata(client, sd);
#ifdef ZRT_SENSOR_WITHOUT_INIT
	if (zrt_sensor == 1) {
		zrt_sensor = 0;
		sensor->video.state = TX_ISP_MODULE_INFO_INIT;
	}
#endif /* ZRT_SENSOR_WITHOUT_INIT */

	pr_debug("probe ok ------->sc438hai\n");

	return 0;
}

static int sc438hai_remove(struct i2c_client *client)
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

static const struct i2c_device_id sc438hai_id[] = {
	{"sc438hai", 0},
	{}};
#ifndef CONFIG_ZERATUL
MODULE_DEVICE_TABLE(i2c, sc438hai_id);
#endif /* CONFIG_ZERATUL */

static struct i2c_driver sc438hai_driver = {
	.driver = {
#ifdef CONFIG_ZERATUL
		.owner = NULL,
#else
		.owner = THIS_MODULE,
#endif /* CONFIG_ZERATUL */
		.name = "sc438hai",
	},
	.probe = sc438hai_probe,
	.remove = sc438hai_remove,
	.id_table = sc438hai_id,
};

#ifndef CONFIG_ZERATUL
static __init int init_sc438hai(void)
{
	return private_i2c_add_driver(&sc438hai_driver);
}

static __exit void exit_sc438hai(void)
{
	private_i2c_del_driver(&sc438hai_driver);
}

module_init(init_sc438hai);
module_exit(exit_sc438hai);
#endif /* CONFIG_ZERATUL */

#ifdef CONFIG_ZERATUL
static int init_first_sc438hai(void)
{
	zrt_sensor = 1;
	return private_i2c_add_driver(&sc438hai_driver);
}

static void exit_first_sc438hai(void)
{
	private_i2c_del_driver(&sc438hai_driver);
}

struct tx_isp_sensor_fast_attr sensor0 = {
	.name = "sc438hai",
	.i2c_addr = 0x30,
	.width = 2688,
	.height = 1520,
#ifdef SENSOR_WDR_2_FRAME
	.wdr = 1,
#else
	.wdr = 0,
#endif /* SENSOR_WDR_2_FRAME */
	.init_sensor = init_first_sc438hai,
	.exit_sensor = exit_first_sc438hai};
#endif /* CONFIG_ZERATUL */

MODULE_DESCRIPTION("A low-level driver for sc438hai sensor");
MODULE_LICENSE("GPL");
