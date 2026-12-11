/*
 * sc533hais1.c
 *
 * Copyright (C) 2024 Ingenic Semiconductor Co., Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * @Settings:
 * sboot        resolution      fps       interface     mode    raw     max_fps		dvdd
 *  0           2880*1620       20        mipi_2lane    linear  10        20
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

#define TVERSION "V20260530a"
#define SENSOR_VERSION "H20260530a"



/* mode: 0表示不同步,不区分主从 1表示主机模式, 2表示从机模式, 3表示中继模式 */
static int sensor_mode = 0;
#ifndef CONFIG_ZERATUL
module_param_named(mode, sensor_mode, int, 0644);
MODULE_PARM_DESC(mode, "sensor global mode parameter");
#endif

// #define SENSOR_TEST

// #define SENSOR_I2C_REG_8BIT   /**< 选择Sensor寄存器地址位宽(8bit/16bit) */
#define SENSOR_AGAIN_TABLE /**< 选择Sensor AGain匹配方式(AGain表/非AGain表) */
// #define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_EXPO
#define SENSOR_MIR_FLIP /**< 镜像翻转功能开关 */
// #define SENSOR_HCG
// #define SENSOR_HCG_SHORT

#define SENSOR_CHIP_ID_H (0xce) /* read for logging; ini identifies the sensor via FlagReg */
#define SENSOR_CHIP_ID_L (0x7c) /* read for logging; ini identifies the sensor via FlagReg */
#define SENSOR_FLAG_REG 0x36ff
#define SENSOR_FLAG_MASK 0xff
#define SENSOR_FLAG_DATA 0x00
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MCLK 24000000
#define SENSOR_MAX_FPS_LINEAR 20
#define SENSOR_HTS_LINEAR 1000
#define SENSOR_VTS_LINEAR 5250
#define SENSOR_SCLK_LINEAR (SENSOR_HTS_LINEAR * SENSOR_VTS_LINEAR * SENSOR_MAX_FPS_LINEAR)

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

struct tx_isp_sensor_attribute sc533hais1_attr;

/*
 * The part of driver maybe modify about different sensor and different board.
 */
#ifdef SENSOR_AGAIN_TABLE
struct again_lut {
	unsigned int value;
	unsigned int gain;
};

struct again_lut sc533hais1_again_lut[] = {
	{0x340, 1024},
	{0x341, 1040},
	{0x342, 1056},
	{0x343, 1072},
	{0x344, 1089},
	{0x345, 1104},
	{0x346, 1120},
	{0x347, 1136},
	{0x348, 1152},
	{0x349, 1168},
	{0x34a, 1184},
	{0x34b, 1200},
	{0x34c, 1216},
	{0x34d, 1232},
	{0x34e, 1248},
	{0x34f, 1264},
	{0x350, 1280},
	{0x351, 1296},
	{0x352, 1312},
	{0x353, 1328},
	{0x354, 1344},
	{0x355, 1360},
	{0x356, 1376},
	{0x357, 1392},
	{0x358, 1408},
	{0x359, 1424},
	{0x35a, 1440},
	{0x35b, 1456},
	{0x35c, 1473},
	{0x35d, 1488},
	{0x35e, 1504},
	{0x35f, 1520},
	{0x360, 1536},
	{0x2340, 1552},
	{0x2341, 1577},
	{0x2342, 1601},
	{0x2343, 1625},
	{0x2344, 1650},
	{0x2345, 1673},
	{0x2346, 1698},
	{0x2347, 1722},
	{0x2348, 1747},
	{0x2349, 1770},
	{0x234a, 1795},
	{0x234b, 1820},
	{0x234c, 1843},
	{0x234d, 1868},
	{0x234e, 1892},
	{0x234f, 1916},
	{0x2350, 1940},
	{0x2351, 1965},
	{0x2352, 1989},
	{0x2353, 2013},
	{0x2354, 2038},
	{0x2355, 2061},
	{0x2356, 2086},
	{0x2357, 2110},
	{0x2358, 2135},
	{0x2359, 2159},
	{0x235a, 2183},
	{0x235b, 2208},
	{0x235c, 2231},
	{0x235d, 2256},
	{0x235e, 2280},
	{0x235f, 2304},
	{0x2360, 2329},
	{0x2361, 2353},
	{0x2362, 2377},
	{0x2363, 2401},
	{0x2364, 2426},
	{0x2365, 2449},
	{0x2366, 2474},
	{0x2367, 2499},
	{0x2368, 2523},
	{0x2369, 2547},
	{0x236a, 2571},
	{0x236b, 2596},
	{0x236c, 2619},
	{0x236d, 2644},
	{0x236e, 2669},
	{0x236f, 2692},
	{0x2370, 2717},
	{0x2371, 2741},
	{0x2372, 2765},
	{0x2373, 2789},
	{0x2374, 2814},
	{0x2375, 2837},
	{0x2376, 2862},
	{0x2377, 2887},
	{0x2378, 2911},
	{0x2379, 2935},
	{0x237a, 2959},
	{0x237b, 2984},
	{0x237c, 3007},
	{0x237d, 3032},
	{0x237e, 3057},
	{0x237f, 3080},
	{0x2740, 3105},
	{0x2741, 3153},
	{0x2742, 3202},
	{0x2743, 3250},
	{0x2744, 3299},
	{0x2745, 3347},
	{0x2746, 3396},
	{0x2747, 3445},
	{0x2748, 3493},
	{0x2749, 3541},
	{0x274a, 3590},
	{0x274b, 3638},
	{0x274c, 3687},
	{0x274d, 3736},
	{0x274e, 3784},
	{0x274f, 3833},
	{0x2750, 3881},
	{0x2751, 3929},
	{0x2752, 3978},
	{0x2753, 4026},
	{0x2754, 4076},
	{0x2755, 4124},
	{0x2756, 4172},
	{0x2757, 4221},
	{0x2758, 4269},
	{0x2759, 4317},
	{0x275a, 4366},
	{0x275b, 4414},
	{0x275c, 4464},
	{0x275d, 4512},
	{0x275e, 4560},
	{0x275f, 4609},
	{0x2760, 4657},
	{0x2761, 4705},
	{0x2762, 4754},
	{0x2763, 4803},
	{0x2764, 4852},
	{0x2765, 4900},
	{0x2766, 4948},
	{0x2767, 4997},
	{0x2768, 5045},
	{0x2769, 5093},
	{0x276a, 5142},
	{0x276b, 5191},
	{0x276c, 5240},
	{0x276d, 5288},
	{0x276e, 5336},
	{0x276f, 5385},
	{0x2770, 5433},
	{0x2771, 5481},
	{0x2772, 5531},
	{0x2773, 5579},
	{0x2774, 5628},
	{0x2775, 5676},
	{0x2776, 5724},
	{0x2777, 5773},
	{0x2778, 5821},
	{0x2779, 5870},
	{0x277a, 5919},
	{0x277b, 5967},
	{0x277c, 6016},
	{0x277d, 6064},
	{0x277e, 6112},
	{0x277f, 6161},
	{0x2f40, 6210},
	{0x2f41, 6307},
	{0x2f42, 6404},
	{0x2f43, 6500},
	{0x2f44, 6598},
	{0x2f45, 6695},
	{0x2f46, 6792},
	{0x2f47, 6888},
	{0x2f48, 6986},
	{0x2f49, 7083},
	{0x2f4a, 7180},
	{0x2f4b, 7276},
	{0x2f4c, 7374},
	{0x2f4d, 7471},
	{0x2f4e, 7568},
	{0x2f4f, 7665},
	{0x2f50, 7762},
	{0x2f51, 7859},
	{0x2f52, 7956},
	{0x2f53, 8053},
	{0x2f54, 8150},
	{0x2f55, 8247},
	{0x2f56, 8345},
	{0x2f57, 8441},
	{0x2f58, 8538},
	{0x2f59, 8635},
	{0x2f5a, 8733},
	{0x2f5b, 8829},
	{0x2f5c, 8926},
	{0x2f5d, 9023},
	{0x2f5e, 9121},
	{0x2f5f, 9217},
	{0x2f60, 9314},
	{0x2f61, 9412},
	{0x2f62, 9509},
	{0x2f63, 9605},
	{0x2f64, 9702},
	{0x2f65, 9800},
	{0x2f66, 9897},
	{0x2f67, 9993},
	{0x2f68, 10090},
	{0x2f69, 10188},
	{0x2f6a, 10285},
	{0x2f6b, 10381},
	{0x2f6c, 10479},
	{0x2f6d, 10576},
	{0x2f6e, 10673},
	{0x2f6f, 10769},
	{0x2f70, 10867},
	{0x2f71, 10964},
	{0x2f72, 11061},
	{0x2f73, 11157},
	{0x2f74, 11255},
	{0x2f75, 11352},
	{0x2f76, 11449},
	{0x2f77, 11545},
	{0x2f78, 11643},
	{0x2f79, 11740},
	{0x2f7a, 11837},
	{0x2f7b, 11934},
	{0x2f7c, 12031},
	{0x2f7d, 12128},
	{0x2f7e, 12226},
	{0x2f7f, 12322},
	{0x3f40, 12419},
	{0x3f41, 12614},
	{0x3f42, 12807},
	{0x3f43, 13002},
	{0x3f44, 13195},
	{0x3f45, 13390},
	{0x3f46, 13583},
	{0x3f47, 13778},
	{0x3f48, 13971},
	{0x3f49, 14166},
	{0x3f4a, 14360},
	{0x3f4b, 14554},
	{0x3f4c, 14748},
	{0x3f4d, 14942},
	{0x3f4e, 15136},
	{0x3f4f, 15330},
	{0x3f50, 15524},
	{0x3f51, 15718},
	{0x3f52, 15912},
	{0x3f53, 16106},
	{0x3f54, 16300},
	{0x3f55, 16495},
	{0x3f56, 16688},
	{0x3f57, 16883},
	{0x3f58, 17076},
	{0x3f59, 17271},
	{0x3f5a, 17464},
	{0x3f5b, 17659},
	{0x3f5c, 17852},
	{0x3f5d, 18047},
	{0x3f5e, 18240},
	{0x3f5f, 18435},
	{0x3f60, 18629},
	{0x3f61, 18823},
	{0x3f62, 19017},
	{0x3f63, 19211},
	{0x3f64, 19405},
	{0x3f65, 19599},
	{0x3f66, 19793},
	{0x3f67, 19987},
	{0x3f68, 20181},
	{0x3f69, 20375},
	{0x3f6a, 20569},
	{0x3f6b, 20764},
	{0x3f6c, 20957},
	{0x3f6d, 21152},
	{0x3f6e, 21345},
	{0x3f6f, 21540},
	{0x3f70, 21733},
	{0x3f71, 21928},
	{0x3f72, 22121},
	{0x3f73, 22316},
	{0x3f74, 22509},
	{0x3f75, 22704},
	{0x3f76, 22898},
	{0x3f77, 23092},
	{0x3f78, 23286},
	{0x3f79, 23480},
	{0x3f7a, 23674},
	{0x3f7b, 23868},
	{0x3f7c, 24062},
	{0x3f7d, 24256},
	{0x3f7e, 24450},
	{0x3f7f, 24644},
};
#endif /* SENSOR_AGAIN_TABLE */

unsigned int sc533hais1_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
	/* Analog gain table */
	struct again_lut *lut = sc533hais1_again_lut;
	while (lut->gain <= sc533hais1_attr.again.max) {
		if (isp_gain == 0) {
			*sensor_again = lut[0].value;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == sc533hais1_attr.again.max) && (isp_gain >= lut->gain)) {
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
unsigned int sc533hais1_alloc_again_short(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
	/* Analog gain table */
	struct again_lut *lut = sc533hais1_again_lut;
	while (lut->gain <= sc533hais1_attr.again_short.max) {
		if (isp_gain == 0) {
			*sensor_again = 0;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == sc533hais1_attr.again_short.max) && (isp_gain >= lut->gain)) {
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

unsigned int sc533hais1_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

#ifdef SENSOR_HCG
unsigned int sc533hais1_alloc_hcg(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg)
{

	return isp_gain;
}
#endif /* SENSOR_HCG */

#ifdef SENSOR_HCG_SHORT
unsigned int sc533hais1_alloc_hcg_short(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg)
{

	return isp_gain;
}
#endif /* SENSOR_HCG_SHORT */

struct tx_isp_mipi_bus sc533hais1_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 1656,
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

struct tx_isp_dvp_bus sc533hais1_dvp = {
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

struct tx_isp_sensor_attribute sc533hais1_attr = {
	.name = "sc533hais1",
	.chip_id = 0xce7c,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x30,
	.sensor_ctrl.alloc_again = sc533hais1_alloc_again,
	.sensor_ctrl.alloc_dgain = sc533hais1_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = sc533hais1_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct regval_list sc533hais1_init_regs_2880_1620_20fps_mipi[] = {
	{0x3105, 0x32},
	{0x0103, 0x01},
	{0x0100, 0x00},
	{0x302c, 0x0c},
	{0x302c, 0x00},
	{0x3021, 0x07},
	{0x3105, 0x12},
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
	{0x23bc, 0x04},
	{0x23bd, 0x08},
	{0x23be, 0x04},
	{0x23bf, 0x78},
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
	{0x301f, 0x37},
	{0x302c, 0x00},
	{0x30b0, 0x01},
	{0x30b8, 0x44},
	{0x3200, 0x00},
	{0x3201, 0xa0},
	{0x3202, 0x00},
	{0x3203, 0x96},
	{0x3204, 0x0b},
	{0x3205, 0xe7},
	{0x3206, 0x06},
	{0x3207, 0xef},
	{0x3208, 0x0b},
	{0x3209, 0x40},
	{0x320a, 0x06},
	{0x320b, 0x50},
	{0x320c, 0x03},
	{0x320d, 0xe8},
	{0x320e, 0x14},
	{0x320f, 0x82},
	{0x3210, 0x00},
	{0x3211, 0x04},
	{0x3212, 0x00},
	{0x3213, 0x04},
	{0x3214, 0x11},
	{0x3215, 0x11},
	{0x3223, 0xc0},
	{0x3250, 0x00},
	{0x3271, 0x10},
	{0x327f, 0x3f},
	{0x32e0, 0x00},
	{0x3301, 0x12},
	{0x3304, 0x50},
	{0x3305, 0x00},
	{0x3306, 0x70},
	{0x3308, 0x18},
	{0x3309, 0xb0},
	{0x330a, 0x01},
	{0x330b, 0x20},
	{0x331e, 0x39},
	{0x331f, 0x99},
	{0x3333, 0x10},
	{0x3334, 0x40},
	{0x3364, 0x5e},
	{0x338f, 0xa0},
	{0x3393, 0x18},
	{0x3394, 0x2c},
	{0x3395, 0x3c},
	{0x3399, 0x12},
	{0x339a, 0x16},
	{0x339b, 0x1e},
	{0x339c, 0x3e},
	{0x33ac, 0x0c},
	{0x33ad, 0x2c},
	{0x33ae, 0x30},
	{0x33af, 0x90},
	{0x33b0, 0x0f},
	{0x33b1, 0x80},
	{0x33b2, 0x24},
	{0x33b3, 0x10},
	{0x33f8, 0x00},
	{0x33f9, 0x70},
	{0x33fa, 0x00},
	{0x33fb, 0x70},
	{0x349f, 0x03},
	{0x34a8, 0x10},
	{0x34a9, 0x10},
	{0x34aa, 0x01},
	{0x34ab, 0x20},
	{0x34ac, 0x01},
	{0x34ad, 0x20},
	{0x34f9, 0x12},
	{0x3632, 0x6d},
	{0x3633, 0x4d},
	{0x363a, 0x80},
	{0x363b, 0x57},
	{0x363c, 0xd8},
	{0x363d, 0x40},
	{0x3670, 0x41},
	{0x3671, 0x31},
	{0x3672, 0x31},
	{0x3673, 0x04},
	{0x3674, 0x08},
	{0x3675, 0x04},
	{0x3676, 0x18},
	{0x367e, 0x69},
	{0x367f, 0x6d},
	{0x3680, 0x8d},
	{0x3681, 0x04},
	{0x3682, 0x08},
	{0x3683, 0x04},
	{0x3684, 0x78},
	{0x3685, 0x80},
	{0x3686, 0x80},
	{0x3687, 0x83},
	{0x3688, 0x82},
	{0x3689, 0x85},
	{0x368a, 0x8b},
	{0x368b, 0x97},
	{0x368c, 0xbf},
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
	{0x36ea, 0x17},
	{0x36eb, 0x45},
	{0x36ec, 0x4b},
	{0x36ed, 0x08},
	{0x370f, 0x13},
	{0x3721, 0x6c},
	{0x3722, 0x8b},
	{0x3724, 0xc1},
	{0x3726, 0x01},
	{0x3727, 0x24},
	{0x3729, 0xb4},
	{0x37b0, 0x7f},
	{0x37b1, 0x7f},
	{0x37b2, 0x73},
	{0x37b3, 0x04},
	{0x37b4, 0x08},
	{0x37b5, 0x04},
	{0x37b6, 0x38},
	{0x37b7, 0x11},
	{0x37b8, 0x11},
	{0x37b9, 0x00},
	{0x37ba, 0x94},
	{0x37bb, 0xd4},
	{0x37bc, 0x84},
	{0x37bd, 0x00},
	{0x37be, 0x08},
	{0x37bf, 0x04},
	{0x37c0, 0x00},
	{0x37c1, 0x04},
	{0x37c2, 0x18},
	{0x37c3, 0x04},
	{0x37c4, 0x3c},
	{0x37fa, 0x15},
	{0x37fb, 0x55},
	{0x37fc, 0x19},
	{0x37fd, 0x2a},
	{0x3900, 0x05},
	{0x3903, 0x60},
	{0x3905, 0x0d},
	{0x391a, 0x60},
	{0x391b, 0x40},
	{0x391c, 0x26},
	{0x391d, 0x00},
	{0x3926, 0xe0},
	{0x3933, 0x80},
	{0x3934, 0x06},
	{0x3935, 0x00},
	{0x3936, 0x72},
	{0x3937, 0x71},
	{0x3938, 0x75},
	{0x3939, 0x0f},
	{0x393a, 0xf3},
	{0x393b, 0x0f},
	{0x393c, 0xd8},
	{0x393f, 0x80},
	{0x3940, 0x0b},
	{0x3941, 0x00},
	{0x3942, 0x0b},
	{0x3943, 0x7e},
	{0x3944, 0x7f},
	{0x3945, 0x7f},
	{0x3946, 0x7e},
	{0x39dd, 0x00},
	{0x39de, 0x08},
	{0x39e7, 0x04},
	{0x39e8, 0x04},
	{0x39e9, 0x80},
	{0x3e00, 0x00},
	{0x3e01, 0x6d},
	{0x3e02, 0x60},
	{0x3e03, 0x0b},
	{0x3e08, 0x00},
	{0x3e16, 0x01},
	{0x3e17, 0x54},
	{0x3e18, 0x01},
	{0x3e19, 0x54},
	{0x3e1b, 0x29},
	{0x4402, 0x11},
	{0x450a, 0x80},
	{0x450d, 0x0a},
	{0x4800, 0x24},
	{0x480f, 0x03},
	{0x4837, 0x13},
	{0x5000, 0x26},
	{0x5780, 0x76},
	{0x5784, 0x10},
	{0x5785, 0x08},
	{0x5787, 0x0a},
	{0x5788, 0x0a},
	{0x5789, 0x08},
	{0x578a, 0x0a},
	{0x578b, 0x0a},
	{0x578c, 0x08},
	{0x578d, 0x41},
	{0x5790, 0x08},
	{0x5791, 0x04},
	{0x5792, 0x04},
	{0x5793, 0x08},
	{0x5794, 0x04},
	{0x5795, 0x04},
	{0x5799, 0x46},
	{0x579a, 0x77},
	{0x57a1, 0x04},
	{0x57a8, 0xd2},
	{0x57aa, 0x2a},
	{0x57ab, 0x7f},
	{0x57ac, 0x00},
	{0x57ad, 0x00},
	{0x58c0, 0x30},
	{0x58c1, 0x28},
	{0x58c2, 0x20},
	{0x58c3, 0x30},
	{0x58c4, 0x28},
	{0x58c5, 0x20},
	{0x58c6, 0x3c},
	{0x58c7, 0x30},
	{0x58c8, 0x28},
	{0x58c9, 0x3c},
	{0x58ca, 0x30},
	{0x58cb, 0x28},
	{0x3200, 0x00},
	{0x3201, 0xa0},
	{0x3202, 0x00},
	{0x3203, 0x96},
	{0x3204, 0x0b},
	{0x3205, 0xe7},
	{0x3206, 0x06},
	{0x3207, 0xf1},
	{0x3208, 0x0b},
	{0x3209, 0x40},
	{0x320a, 0x06},
	{0x320b, 0x54},
	{0x3210, 0x00},
	{0x3211, 0x04},
	{0x3212, 0x00},
	{0x3213, 0x04},
	{0x36e9, 0x03},
	{0x37f9, 0x20},
	{0x0100, 0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

/*
 * the order of the sc533hais1_win_sizes is [full_resolution, preview_resolution].
 */
static struct tx_isp_sensor_win_setting sc533hais1_win_sizes[] = {
	{
		.width = 2880,
		.height = 1620,
		.fps = 20 << 16 | 1,
		.mbus_code = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs = sc533hais1_init_regs_2880_1620_20fps_mipi,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &sc533hais1_win_sizes[0];

/*
 * the part of driver was fixed.
 */

static struct regval_list sc533hais1_stream_on_mipi[] = {
	{0x0100, 0x01},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

static struct regval_list sc533hais1_stream_off_mipi[] = {
	{0x0100, 0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

#ifdef SENSOR_I2C_REG_8BIT
int sc533hais1_read(struct tx_isp_subdev *sd, unsigned char reg,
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

int sc533hais1_write(struct tx_isp_subdev *sd, unsigned char reg,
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
static int sc533hais1_read_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	unsigned char val;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = sc533hais1_read(sd, vals->reg_num, &val);
			/* printk("{0x%x, 0x%x}\n", vals->reg_num, val); */
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif

static int sc533hais1_write_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = sc533hais1_write(sd, vals->reg_num, vals->value);
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif /* SENSOR_I2C_REG_8BIT */

#ifdef SENSOR_I2C_REG_16BIT

int sc533hais1_read(struct tx_isp_subdev *sd, uint16_t reg,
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

int sc533hais1_write(struct tx_isp_subdev *sd, uint16_t reg,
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
static int sc533hais1_read_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	unsigned char val;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = sc533hais1_read(sd, vals->reg_num, &val);
			if (ret < 0)
				return ret;
		}
		vals++;
	}
	return 0;
}
#endif

static int sc533hais1_write_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = sc533hais1_write(sd, vals->reg_num, vals->value);
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif /* SENSOR_I2C_REG_16BIT */

static const char *sc533hais1_get_divisible_clk_name(struct device *dev, int mclk)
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

static int sc533hais1_clk_set(struct tx_isp_subdev *sd, struct clk *sclka, int mclk)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	const char *parent_name = NULL;
	struct clk *parent = NULL;
	unsigned long rate;
	int ret = ISP_SUCCESS;

	rate = clk_get_rate(sensor->mclk);
	if (((rate / 1000) % (mclk / 1000)) != 0) {
		parent_name = sc533hais1_get_divisible_clk_name(&client->dev, mclk);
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

static int sc533hais1_attr_set(struct tx_isp_subdev *sd, struct tx_isp_sensor_win_setting *wise)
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

static int sc533hais1_setting_select(struct tx_isp_subdev *sd, int deboot)
{
	int ret = ISP_SUCCESS;

	switch (deboot) {
		case 0:
			wsize = &sc533hais1_win_sizes[0];
			sc533hais1_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

			sc533hais1_attr.again.value = 1024;
			sc533hais1_attr.again.max = 24644;
			sc533hais1_attr.again.min = 1024;
			sc533hais1_attr.again.apply_delay = 2;
			sc533hais1_attr.dgain.value = 1024;
			sc533hais1_attr.dgain.max = 1024;
			sc533hais1_attr.dgain.min = 1024;

			/* Linear timing keeps the same 105MHz sclk and stretches VTS for 20fps. */
			sc533hais1_attr.integration_time.value = 0x6d6;
			sc533hais1_attr.integration_time.max = SENSOR_VTS_LINEAR - 5;
			sc533hais1_attr.integration_time.min = 2;
			sc533hais1_attr.integration_time.apply_delay = 2;

			sc533hais1_attr.total_width = SENSOR_HTS_LINEAR;
			sc533hais1_attr.total_height = SENSOR_VTS_LINEAR;

			sc533hais1_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
			sc533hais1_attr.hcg.base_gain = ;
			sc533hais1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
			sc533hais1_attr.again_short.value = ;
			sc533hais1_attr.again_short.max = ;
			sc533hais1_attr.again_short.min = ;
			sc533hais1_attr.again_short.apply_delay = ;

			sc533hais1_attr.integration_time_short.value = ;
			sc533hais1_attr.integration_time_short.max = ;
			sc533hais1_attr.integration_time_short.min = ;
			sc533hais1_attr.integration_time_short.apply_delay = ;

			sc533hais1_attr.wdr_cache = wdr_line * sc533hais1_attr.total_width;

#ifdef SENSOR_HCG
			sc533hais1_attr.hcg_short.base_gain = ;
			sc533hais1_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

			memcpy((void *)(&(sc533hais1_attr.mipi)), (void *)(&sc533hais1_mipi_linear), sizeof(sc533hais1_attr.mipi));
			break;
		default:
			ISP_ERROR("Have no this Setting Source!!!\n");
			break;
	}

	return ret;
}

static int sc533hais1_attr_check(struct tx_isp_subdev *sd)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	struct clk *sclka;
	int ret = ISP_SUCCESS;

	sc533hais1_setting_select(sd, info->default_boot);

	switch (info->video_interface) {
		case TISP_SENSOR_VI_MIPI_CSI0:
			sc533hais1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
			sc533hais1_attr.mipi.index = 0;
			break;
		case TISP_SENSOR_VI_MIPI_CSI1:
			sc533hais1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
			sc533hais1_attr.mipi.index = 1;
			break;
		case TISP_SENSOR_VI_DVP:
			sc533hais1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
			break;
		default:
			ISP_ERROR("Have no this interface!!!\n");
	}

	if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
		switch (info->mclk) {
			case TISP_SENSOR_MCLK0:
				sclka = devm_clk_get(&client->dev, SEN_MCLK);
				sensor->mclk = devm_clk_get(&client->dev, SEN_BCLK);
				set_sensor_mclk_function(0);
				break;
			case TISP_SENSOR_MCLK1:
				sclka = devm_clk_get(&client->dev, SEN_MCLK);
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

		ret = sc533hais1_clk_set(sd, sclka, SENSOR_MCLK);
		if (ret) {
			ISP_ERROR("MCLK configuration failed!!!\n");
		}
	}

	sensor->video.attr->fsync_attr.call_times = 1;
	sensor->video.mbus.code = wsize->mbus_code;
	sensor->video.fps.value = wsize->fps;
	sensor->video.fps.max = wsize->fps;
	sensor->video.fps.apply_delay = 1;
	sc533hais1_attr_set(sd, wsize);
	sensor->priv = wsize;

	return 0;

err_get_mclk:
	return -1;
}

static int sc533hais1_detect(struct tx_isp_subdev *sd, unsigned int *ident)
{
	unsigned char flag = 0;
	unsigned char high = 0;
	unsigned char low = 0;
	int ret;

	ret = sc533hais1_read(sd, SENSOR_FLAG_REG, &flag);
	pr_debug("-----%s: %d ret = %d, flag = 0x%02x\n", __func__, __LINE__, ret, flag);
	if (ret < 0)
		return ret;
	if ((flag & SENSOR_FLAG_MASK) != SENSOR_FLAG_DATA)
		return -ENODEV;

	ret = sc533hais1_read(sd, 0x3107, &high);
	if (ret < 0)
		high = 0;
	ret = sc533hais1_read(sd, 0x3108, &low);
	if (ret < 0)
		low = 0;

	*ident = (high << 8) | low;
	pr_debug("-----%s: %d chip id = 0x%04x\n", __func__, __LINE__, *ident);
	if ((high != SENSOR_CHIP_ID_H) || (low != SENSOR_CHIP_ID_L)) {
		ISP_WARNING("sc533hais1 flag matched but chip id is 0x%04x; keeping ini-based detect.\n", *ident);
	}

	return 0;
}

static int sc533hais1_g_chip_ident(struct tx_isp_subdev *sd,
								   struct tx_isp_chip_ident *chip)
{
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	unsigned int ident = 0;
	int ret = ISP_SUCCESS;

	sc533hais1_attr_check(sd);
#ifndef ZRT_SENSOR_WITHOUT_INIT
	if (info->rst_gpio != -1) {
		ret = private_gpio_request(info->rst_gpio, "sc533hais1_reset");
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
		ret = private_gpio_request(info->pwdn_gpio, "sc533hais1_pwdn");
		if (!ret) {
			private_gpio_direction_output(info->pwdn_gpio, 0);
			private_msleep(5);
			private_gpio_direction_output(info->pwdn_gpio, 1);
			private_msleep(5);
		} else {
			ISP_ERROR("gpio requrest fail %d\n", info->pwdn_gpio);
		}
	}
#endif /* ZRT_SENSOR_WITHOUT_INIT */
	ret = sc533hais1_detect(sd, &ident);
	if (ret) {
		ISP_ERROR("chip found @ 0x%x (%s) is not an sc533hais1 chip.\n",
				  client->addr, client->adapter->name);
		return ret;
	}

	ISP_WARNING("===================================================\n");
	ISP_WARNING("Template version is %s\n", TVERSION);
	ISP_WARNING("Sensor driver version is %s\n", SENSOR_VERSION);
	ISP_WARNING("Sensor name is %s\n", sc533hais1_attr.name);
	ISP_WARNING("Sensor chip found @ 0x%02x (%s)\n", client->addr, client->adapter->name);
	ISP_WARNING("Sensor video interface is %d\n", info->video_interface);
	ISP_WARNING("Sensor default boot is [%d-->%dx%d@(%d/%d)fps]\n",
				info->default_boot, wsize->width, wsize->height, wsize->fps >> 16, wsize->fps & 0xffff);
	ISP_WARNING("===================================================\n");

	if (chip) {
		memcpy(chip->name, "sc533hais1", sizeof("sc533hais1"));
		chip->ident = ident;
		chip->revision = SENSOR_VERSION;
	}

	if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
#ifndef ZRT_SENSOR_WITHOUT_INIT
		ret = sc533hais1_write_array(sd, wsize->regs);
		if (ret)
			return ret;
#endif /* ZRT_SENSOR_WITHOUT_INIT */
		sensor->video.state = TX_ISP_MODULE_INFO_INIT;
	}

	return 0;
}

static int __maybe_unused sc533hais1_reset(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	return 0;
}

static int __maybe_unused sc533hais1_init(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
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
		ret = sc533hais1_attr_set(sd, wsize);
		sensor->video.state = TX_ISP_MODULE_INFO_DEINIT;
	}

	return ret;
}

static int sc533hais1_g_register(struct tx_isp_subdev *sd, struct tx_isp_dbg_register *reg)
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
	ret = sc533hais1_read(sd, reg->reg & 0xffff, &val);
	reg->val = val;
	reg->size = 2;

	return ret;
}

static int sc533hais1_s_register(struct tx_isp_subdev *sd, const struct tx_isp_dbg_register *reg)
{
	int len = 0;

	len = strlen(sd->chip.name);
	if (len && strncmp(sd->chip.name, reg->name, len)) {
		return -EINVAL;
	}
	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;
	sc533hais1_write(sd, reg->reg & 0xffff, reg->val & 0xff);

	return 0;
}

static int sc533hais1_s_stream(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	int ret = ISP_SUCCESS;

	if (init->enable) {
		if (sensor->video.state == TX_ISP_MODULE_INFO_INIT) {
			ret = sc533hais1_write_array(sd, sc533hais1_stream_on_mipi);
			sensor->video.state = TX_ISP_MODULE_INFO_BUSY;
			pr_debug("sc533hais1 stream on\n");
		}

	} else {
		if (sensor->video.state > TX_ISP_MODULE_INFO_SLAKE) {
			ret = sc533hais1_write_array(sd, sc533hais1_stream_off_mipi);
			sensor->video.state = TX_ISP_MODULE_INFO_INIT;
			pr_debug("sc533hais1 stream off\n");
		}
	}

	return ret;
}

#ifndef SENSOR_TEST
#ifdef SENSOR_EXPO
static int sc533hais1_set_expo(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;
	int it = value & 0xffff;
	int again = (value & 0xffff0000) >> 16;

	it = (it << 1) - 1;
	ret += sc533hais1_write(sd, 0x3e00, (unsigned char)((it >> 12) & 0xf));
	ret += sc533hais1_write(sd, 0x3e01, (unsigned char)((it >> 4) & 0xff));
	ret += sc533hais1_write(sd, 0x3e02, (unsigned char)((it & 0xf) << 4));

	ret += sc533hais1_write(sd, 0x3e08, (unsigned char)((again >> 8) & 0xff));
	ret += sc533hais1_write(sd, 0x3e09, (unsigned char)(again & 0xff));

	return ret;
}
#else
static int sc533hais1_set_integration_time(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	value = (value << 1) - 1;
	ret += sc533hais1_write(sd, 0x3e00, (unsigned char)((value >> 12) & 0xf));
	ret += sc533hais1_write(sd, 0x3e01, (unsigned char)((value >> 4) & 0xff));
	ret += sc533hais1_write(sd, 0x3e02, (unsigned char)((value & 0xf) << 4));

	return ret;
}

static int sc533hais1_set_analog_gain(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	ret += sc533hais1_write(sd, 0x3e08, (unsigned char)((value >> 8) & 0xff));
	ret += sc533hais1_write(sd, 0x3e09, (unsigned char)(value & 0xff));

	return ret;
}
#endif /* SENSOR_EXPO */

static int sc533hais1_set_digital_gain(struct tx_isp_subdev *sd, int value)
{
	return 0;
}

static int sc533hais1_get_black_pedestal(struct tx_isp_subdev *sd, int value)
{
	return 0;
}

static int sc533hais1_set_mode(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	if (wsize) {
		ret = sc533hais1_attr_set(sd, wsize);
	}

	return ret;
}

static int sc533hais1_set_fps(struct tx_isp_subdev *sd, int fps)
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
			sclk = SENSOR_SCLK_LINEAR; /**< HTS * VTS * FPS */
			max_fps = SENSOR_MAX_FPS_LINEAR;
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
	ret += sc533hais1_read(sd, 0x320c, &val);
	hts = val << 8;
	val = 0;
	ret += sc533hais1_read(sd, 0x320d, &val);
	hts |= val;
	if (0 != ret) {
		ISP_ERROR("err: sc533hais1 read err\n");
		return ret;
	}

	vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

	sc533hais1_write(sd, 0x320f, (unsigned char)(vts & 0xff));
	sc533hais1_write(sd, 0x320e, (unsigned char)(vts >> 8));

	if (0 != ret) {
		ISP_ERROR("err: sc533hais1_write err\n");
		return ret;
	}

	sensor->video.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
	/* Linear mode */
	sensor->video.attr->total_height = vts;
	sensor->video.attr->integration_time.max = vts - 5;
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

static int sc533hais1_set_hvflip(struct tx_isp_subdev *sd, void *arg)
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
	ret = sc533hais1_read(sd, 0x3221, &val);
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
	ret += sc533hais1_write(sd, 0x3221, val);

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
static int sc533hais1_set_expo_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}
#else
static int sc533hais1_set_analog_gain_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}

static int sc533hais1_set_integration_time_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}
#endif /* SENSOR_EXPO */

static int sc533hais1_set_wdr_stop(struct tx_isp_subdev *sd, void *arg)
{
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	struct tx_isp_wdr_par *par = (struct tx_isp_wdr_par *)arg;
	int ret = ISP_SUCCESS;

	ret = sc533hais1_write_array(sd, sc533hais1_stream_off_mipi);
	if (par->wdr_en == 1) {
		if (par->boot == -1) {
			info->default_boot = 1;
		}
		sc533hais1_setting_select(sd, 1);
		sc533hais1_attr_set(sd, wsize);
	} else if (par->wdr_en == 0) {
		if (par->boot == -1) {
			info->default_boot = 0;
		}
		sc533hais1_setting_select(sd, 0);
		sc533hais1_attr_set(sd, wsize);
	} else {
		ISP_ERROR("Can not support this data type!!!");
		return -1;
	}

	return 0;
}

static int sc533hais1_set_wdr(struct tx_isp_subdev *sd, void *arg)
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

	ret = sc533hais1_write_array(sd, wsize->regs);
	ret = sc533hais1_write_array(sd, sc533hais1_stream_on_mipi);

	return 0;
}
#endif /* SENSOR_WDR_2_FRAME */

static int sc533hais1_pm_s_stream_ctrl(struct tx_isp_subdev *sd, void *arg)
{
	int ret = ISP_SUCCESS;
	IMPISPUserCtl *data = (IMPISPUserCtl *)arg;
	if (data->cmd == TX_SENSOR_PM_RESUME) {
		printk("%s TX_SENSOR_PM_RESUME\n", sc533hais1_attr.name);
	} else if (data->cmd == TX_SENSOR_PM_SUSPEND) {
		printk("%s TX_SENSOR_PM_SUSPEND.\n", sc533hais1_attr.name);
	} else if (data->cmd == TX_SENSOR_PM_PREPARE) {
		printk("%s TX_SENSOR_PM_PREPARE.\n", sc533hais1_attr.name);
	} else if (data->cmd == TX_SENSOR_PM_COMPLETE) {
		printk("%s TX_SENSOR_PM_COMPLETE.\n", sc533hais1_attr.name);

	} else if (data->cmd == TX_SENSOR_PM_STREAMON) {
		printk("%s TX_SENSOR_PM_STREAMON.\n", sc533hais1_attr.name);
	} else if (data->cmd == TX_SENSOR_PM_STREAMOFF) {
		printk("%s TX_SENSOR_PM_STREAMOFF.\n", sc533hais1_attr.name);
	} else {
		printk("[%s]Don't Support this function.\n", __func__);
		return -EINVAL;
	}

	return ret;
}

static int sc533hais1_subdev_sensor_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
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
				ret = sc533hais1_set_expo(sd, sensor_val->value);
			break;
#else
		case TX_ISP_IOCTL_SENSOR_INT_TIME:
			if (arg)
				ret = sc533hais1_set_integration_time(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_AGAIN:
			if (arg)
				ret = sc533hais1_set_analog_gain(sd, sensor_val->value);
			break;
#endif /* SENSOR_EXPO */
		case TX_ISP_IOCTL_SENSOR_DGAIN:
			if (arg)
				ret = sc533hais1_set_digital_gain(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_BLACK_LEVEL:
			if (arg)
				ret = sc533hais1_get_black_pedestal(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_RESIZE:
			if (arg)
				ret = sc533hais1_set_mode(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_PREPARE_CHANGE:
			if (arg)
				ret = sc533hais1_write_array(sd, sc533hais1_stream_off_mipi);
			break;
		case TX_ISP_IOCTL_SENSOR_FINISH_CHANGE:
			if (arg)
				ret = sc533hais1_write_array(sd, sc533hais1_stream_on_mipi);
			break;
		case TX_ISP_IOCTL_SENSOR_FPS:
			if (arg)
				ret = sc533hais1_set_fps(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_HVFLIP:
			if (arg)
				ret = sc533hais1_set_hvflip(sd, (void *)sensor_val->value);
			break;
		case TX_ISP_IOCTL_PM_S_STREAM_CTRL:
			if (arg)
				ret = sc533hais1_pm_s_stream_ctrl(sd, arg);
			break;
#ifdef SENSOR_WDR_2_FRAME
#ifdef SENSOR_EXPO
		case TX_ISP_IOCTL_SENSOR_EXPO_SHORT:
			if (arg)
				ret = sc533hais1_set_expo_short(sd, sensor_val->value);
			break;
#else
		case TX_ISP_IOCTL_SENSOR_INT_TIME_SHORT:
			if (arg)
				ret = sc533hais1_set_integration_time_short(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_AGAIN_SHORT:
			if (arg)
				ret = sc533hais1_set_analog_gain_short(sd, sensor_val->value);
			break;
#endif /* SENSOR_EXPO */
		case TX_ISP_IOCTL_SENSOR_WDR:
			if (arg)
				ret = sc533hais1_set_wdr(sd, (void *)sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_WDR_STOP:
			if (arg)
				ret = sc533hais1_set_wdr_stop(sd, (void *)sensor_val->value);
			break;
#endif /* SENSOR_WDR_2_FRAME */
		default:
			break;
	}

	return ret;
}

static int sc533hais1_fsync(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *sync)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;

	if (1 == (sync->enable & 0x1)) {
		if (info->default_boot == 0) {
			if (2 == sensor_mode) {
				printk("sc533hais1 mode is slave !!!\n");
				sc533hais1_write(sd, 0x3222, 0x01);
				sc533hais1_write(sd, 0x322e, 0x00);
				sc533hais1_write(sd, 0x322f, 0x00);
				sc533hais1_write(sd, 0x3224, 0x83);
				sc533hais1_write(sd, 0x300a, 0x40);
				sc533hais1_write(sd, 0x3230, 0x0a);
				sc533hais1_write(sd, 0x3231, 0x5f);
			}
		}
	}

	return 0;
}

static int sc533hais1_subdev_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
{
	long ret = 0;

	if (IS_ERR_OR_NULL(sd)) {
		ISP_ERROR("[%d]The pointer is invalid!\n", __LINE__);
		return -EINVAL;
	}

	switch (cmd) {
		case TX_ISP_IOCTL_SENSOR_REGISTER:
			if (arg)
				ret = sc533hais1_g_chip_ident(sd, (struct tx_isp_chip_ident *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_G_REGISTER:
			if (arg)
				ret = sc533hais1_g_register(sd, (struct tx_isp_dbg_register *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_S_REGISTER:
			if (arg)
				ret = sc533hais1_s_register(sd, (const struct tx_isp_dbg_register *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_STREAM:
			if (arg)
				ret = sc533hais1_s_stream(sd, (struct tx_isp_cmd_argdata *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_RELEASE:
			sd_to_sensor_device(sd)->video.state = TX_ISP_MODULE_INFO_DEINIT;
			break;
		case TX_ISP_IOCTL_FRAME_SYNC_MODE:
			if (arg) {
				ret = sc533hais1_fsync(sd, (struct tx_isp_cmd_argdata *)arg);
			}
			break;
		default:
			ret = sc533hais1_subdev_sensor_ioctl(sd, cmd, arg);
			break;
	}

	return ret;
}
#endif /* SENSOR_TEST */

static int sc533hais1_probe(struct i2c_client *client,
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
	sensor->video.attr = &sc533hais1_attr;
	sensor->video.state = TX_ISP_MODULE_INFO_SLAKE;
	sensor->dev = &client->dev;
#ifndef SENSOR_TEST
	sd->ioctl = sc533hais1_subdev_ioctl;
#endif /* SENSOR_TEST */
	tx_isp_set_subdevdata(sd, client);
	tx_isp_set_subdev_hostdata(sd, sensor);
	private_i2c_set_clientdata(client, sd);
#ifdef ZRT_SENSOR_WITHOUT_INIT
	if (zrt_sensor == 1) {
		zrt_sensor = 0;
		sensor->video.state = TX_ISP_MODULE_INFO_INIT;
	}
#endif /* ZRT_SENSOR_WITHOUT_INIT */

	pr_debug("probe ok ------->sc533hais1\n");

	return 0;
}

static int sc533hais1_remove(struct i2c_client *client)
{
	struct tx_isp_subdev *sd = private_i2c_get_clientdata(client);
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;

	if (info->rst_gpio != -1)
		private_gpio_free(info->rst_gpio);
	if (info->pwdn_gpio != -1)
		private_gpio_free(info->pwdn_gpio);

	clk_disable_unprepare(sensor->mclk);
#ifndef SENSOR_TEST
	sd->ioctl = NULL;
#endif /* SENSOR_TEST */

	kfree(sensor);

	return 0;
}

static const struct i2c_device_id sc533hais1_id[] = {
	{"sc533hais1", 0},
	{}};
#ifndef CONFIG_ZERATUL
MODULE_DEVICE_TABLE(i2c, sc533hais1_id);
#endif /* CONFIG_ZERATUL */

static struct i2c_driver sc533hais1_driver = {
	.driver = {
#ifdef CONFIG_ZERATUL
		.owner = NULL,
#else
		.owner = THIS_MODULE,
#endif /* CONFIG_ZERATUL */
		.name = "sc533hais1",
	},
	.probe = sc533hais1_probe,
	.remove = sc533hais1_remove,
	.id_table = sc533hais1_id,
};

#ifndef CONFIG_ZERATUL
static __init int init_sc533hais1(void)
{
	return private_i2c_add_driver(&sc533hais1_driver);
}

static __exit void exit_sc533hais1(void)
{
	private_i2c_del_driver(&sc533hais1_driver);
}

module_init(init_sc533hais1);
module_exit(exit_sc533hais1);
#endif /* CONFIG_ZERATUL */

#ifdef CONFIG_ZERATUL
static int init_first_sc533hais1(void)
{
	zrt_sensor = 1;
	return private_i2c_add_driver(&sc533hais1_driver);
}

static void exit_first_sc533hais1(void)
{
	private_i2c_del_driver(&sc533hais1_driver);
}

struct tx_isp_sensor_fast_attr sensor1 = {
	.name = "sc533hais1",
	.i2c_addr = 0x30,
	.width = 2880,
	.height = 1620,
#ifdef SENSOR_WDR_2_FRAME
	.wdr = 1,
#else
	.wdr = 0,
#endif /* SENSOR_WDR_2_FRAME */
	.init_sensor = init_first_sc533hais1,
	.exit_sensor = exit_first_sc533hais1};
#endif /* CONFIG_ZERATUL */

MODULE_DESCRIPTION("A low-level driver for sc533hais1 sensor");
MODULE_LICENSE("GPL");
