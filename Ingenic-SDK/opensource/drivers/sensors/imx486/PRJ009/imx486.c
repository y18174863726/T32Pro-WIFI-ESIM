/*
 * imx486.c
 *
 * Copyright (C) 2024 Ingenic Semiconductor Co., Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * @Settings:
 * sboot        resolution      fps       interface     mode    raw     max_fps
 *  0           4032*3016       30        mipi_4lane    linear  10      30
 *  1           2016*1508       30        mipi_4lane    linear  10      30
 *  2           2016*1508       120       mipi_4lane    linear  10      120
 *  3           3840*2160       30        mipi_4lane    linear  10      30
 *  4           1920*1080       120       mipi_4lane    linear  10      120
 *
 * @I2C addr:0x20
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

#define SENSOR_VERSION "H20260617a"



/* mode: 0表示不同步,不区分主从 1表示主机模式, 2表示从机模式, 3表示中继模式 */
static int sensor_mode = 0;
#ifndef CONFIG_ZERATUL
module_param_named(mode, sensor_mode, int, 0644);
MODULE_PARM_DESC(mode, "sensor global mode parameter");
#endif
// #define SENSOR_TEST

// #define SENSOR_I2C_REG_8BIT	/**< 选择Sensor寄存器地址位宽(8bit/16bit) */
#define SENSOR_AGAIN_TABLE /**< 选择Sensor AGain匹配方式(AGain表/非AGain表) */
// #define SENSOR_WDR_2_FRAME	/**< WDR两帧融合 */
#define SENSOR_EXPO
#define SENSOR_MIR_FLIP /**< 镜像翻转功能开关 */
// #define SENSOR_HCG
// #define SENSOR_HCG_SHORT

#define SENSOR_CHIP_ID_H (0x04)
#define SENSOR_CHIP_ID_L (0x86)
#define SENSOR_OUTPUT_MIN_FPS 5
#define SENSOR_MCLK 24000000
#define SENSOR_MARGIN 10
#define SENSOR_MIN_SHUTTER 4
#define SENSOR_MAX_VTS 0xff00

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

struct tx_isp_sensor_attribute imx486_attr;

/*
 * The part of driver maybe modify about different sensor and different board.
 */
#ifdef SENSOR_AGAIN_TABLE
struct again_lut {
	unsigned int value;
	unsigned int gain;
};

struct again_lut imx486_again_lut[] = {
	{0, 1024},
    {8, 1040},
    {16, 1056},
    {25, 1072},
    {30, 1088},
    {37, 1104},
    {45, 1120},
    {51, 1136},
    {57, 1152},
    {63, 1168},
    {67, 1184},
    {75, 1200},
    {81, 1216},
    {85, 1232},
    {92, 1248},
    {96, 1264},
    {103, 1280},
    {107, 1296},
    {112, 1312},
    {118, 1328},
    {122, 1344},
    {133, 1376},
    {140, 1408},
    {144, 1424},
    {148, 1440},
    {159, 1488},
    {171, 1536},
    {175, 1552},
    {182, 1584},
    {188, 1616},
    {192, 1632},
    {197, 1664},
    {202, 1696},
    {206, 1712},
    {211, 1744},
    {220, 1792},
    {222, 1808},
    {228, 1840},
    {235, 1888},
    {239, 1920},
    {250, 2000},
    {252, 2016},
    {256, 2048},
    {258, 2064},
    {260, 2080},
    {264, 2112},
    {266, 2128},
    {269, 2160},
    {271, 2176},
    {274, 2208},
    {276, 2224},
    {279, 2256},
    {282, 2272},
    {285, 2304},
    {286, 2320},
    {290, 2352},
    {292, 2384},
    {294, 2400},
    {300, 2480},
    {303, 2512},
    {305, 2528},
    {309, 2576},
    {311, 2608},
    {319, 2720},
    {322, 2752},
    {324, 2784},
    {326, 2816},
    {329, 2864},
    {331, 2896},
    {335, 2960},
    {339, 3024},
    {342, 3088},
    {344, 3120},
    {345, 3136},
    {348, 3200},
    {350, 3232},
    {352, 3280},
    {354, 3312},
    {356, 3360},
    {357, 3376},
    {359, 3424},
    {361, 3472},
    {362, 3488},
    {364, 3536},
    {366, 3584},
    {370, 3696},
    {374, 3792},
    {379, 3936},
    {381, 4000},
    {382, 4032},
    {384, 4096},
    {386, 4160},
    {387, 4192},
    {392, 4368},
    {393, 4400},
    {395, 4480},
    {399, 4640},
    {405, 4896},
    {407, 4992},
    {410, 5136},
    {413, 5296},
    {417, 5520},
    {419, 5632},
    {421, 5760},
    {422, 5824},
    {424, 5952},
    {427, 6176},
    {430, 6400},
    {432, 6560},
    {434, 6720},
    {436, 6896},
    {437, 6992},
    {439, 7184},
    {440, 7280},
    {441, 7376},
    {442, 7488},
    {443, 7600},
    {444, 7712},
    {445, 7824},
    {446, 7936},
    {447, 8064},
    {448, 8192},
    {449, 8320},
    {450, 8464},
    {451, 8592},
    {452, 8736},
    {453, 8880},
    {454, 9040},
    {455, 9200},
    {456, 9360},
    {457, 9536},
    {458, 9712},
    {459, 9888},
    {460, 10080},
    {461, 10272},
    {462, 10480},
    {463, 10704},
    {464, 10928},
    {465, 11152},
    {466, 11408},
    {467, 11648},
    {468, 11920},
    {469, 12192},
    {470, 12480},
    {471, 12784},
    {472, 13104},
    {473, 13440},
    {474, 13792},
    {475, 14176},
    {476, 14560},
    {477, 14976},
    {478, 15424},
    {479, 15888},
    {480, 16384},
};
#endif /* SENSOR_AGAIN_TABLE */

unsigned int imx486_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
	struct again_lut *lut = imx486_again_lut;

	while (lut->gain <= imx486_attr.again.max) {
		if (isp_gain == 0) {
			*sensor_again = lut[0].value;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == imx486_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->value;
				return lut->gain;
			}
		}

		lut++;
	}

#else
	...;
#endif /* SENSOR_AGAIN_TABLE */
#endif /* SENSOR_TEST */

	return isp_gain;
}

#ifdef SENSOR_WDR_2_FRAME
unsigned int imx486_alloc_again_short(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
	struct again_lut *lut = imx486_again_lut;

	while (lut->gain <= imx486_attr.again_short.max) {
		if (isp_gain == 0) {
			*sensor_again = 0;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == imx486_attr.again_short.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->value;
				return lut->gain;
			}
		}

		lut++;
	}

	...;
#else
	...;
#endif /* SENSOR_AGAIN_TABLE */
#endif /* SENSOR_TEST */

	return isp_gain;
}
#endif /* SENSOR_WDR_2_FRAME */

unsigned int imx486_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

#ifdef SENSOR_HCG
unsigned int imx486_alloc_hcg(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg)
{

	return isp_gain;
}
#endif /* SENSOR_HCG */

#ifdef SENSOR_HCG_SHORT
unsigned int imx486_alloc_hcg_short(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg)
{

	return isp_gain;
}
#endif /* SENSOR_HCG_SHORT */

struct tx_isp_mipi_bus imx486_mipi_linear_full = {
	.mode = SENSOR_MIPI_SONY_MODE,
	.clk = 984,
	.lans = 4,
	.image_twidth = 4032,
	.image_theight = 3016,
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

struct tx_isp_mipi_bus imx486_mipi_linear_preview = {
	.mode = SENSOR_MIPI_SONY_MODE,
	.clk = 504,
	.lans = 4,
	.image_twidth = 2016,
	.image_theight = 1508,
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

struct tx_isp_mipi_bus imx486_mipi_linear_hs = {
	.mode = SENSOR_MIPI_SONY_MODE,
	.clk = 1080,
	.lans = 4,
	.image_twidth = 2016,
	.image_theight = 1508,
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

struct tx_isp_mipi_bus imx486_mipi_linear_3840_2160 = {
	.mode = SENSOR_MIPI_SONY_MODE,
	.clk = 936,
	.lans = 4,
	.image_twidth = 3856,
	.image_theight = 2176,
	.mipi_sc.sensor_csi_fmt = TX_SENSOR_RAW10,
	.mipi_sc.hcrop_diff_en = 0,
	.mipi_sc.mipi_vcomp_en = 0,
	.mipi_sc.mipi_hcomp_en = 0,
	.mipi_sc.mipi_crop_start0x = 8,
	.mipi_sc.mipi_crop_start0y = 8,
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

struct tx_isp_mipi_bus imx486_mipi_linear_1920_1080_120fps = {
	.mode = SENSOR_MIPI_SONY_MODE,
	.clk = 1080,
	.lans = 4,
	.image_twidth = 1936,
	.image_theight = 1096,
	.mipi_sc.sensor_csi_fmt = TX_SENSOR_RAW10,
	.mipi_sc.hcrop_diff_en = 0,
	.mipi_sc.mipi_vcomp_en = 0,
	.mipi_sc.mipi_hcomp_en = 0,
	.mipi_sc.mipi_crop_start0x = 8,
	.mipi_sc.mipi_crop_start0y = 8,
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

struct tx_isp_dvp_bus imx486_dvp = {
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

struct tx_isp_sensor_attribute imx486_attr = {
	.name = "imx486",
	.chip_id = 0x0486,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x10,
	.sensor_ctrl.alloc_again = imx486_alloc_again,
	.sensor_ctrl.alloc_dgain = imx486_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = imx486_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct regval_list imx486_init_regs_4032_3016_30fps_mipi[] = {
	{0x0100, 0x00},
	{0x0136, 0x18},
	{0x0137, 0x00},
	{0x3040, 0x02},
	{0x3041, 0x04},
	{0x4340, 0x01},
	{0x4341, 0x02},
	{0x4342, 0x04},
	{0x4344, 0x00},
	{0x4345, 0x2C},
	{0x4346, 0x00},
	{0x4347, 0x26},
	{0x434C, 0x00},
	{0x434D, 0x31},
	{0x434E, 0x00},
	{0x434F, 0x2C},
	{0x4350, 0x00},
	{0x4351, 0x0A},
	{0x4354, 0x00},
	{0x4355, 0x2A},
	{0x4356, 0x00},
	{0x4357, 0x1F},
	{0x435C, 0x00},
	{0x435D, 0x2F},
	{0x435E, 0x00},
	{0x435F, 0x2A},
	{0x4360, 0x00},
	{0x4361, 0x0A},
	{0x4600, 0x2A},
	{0x4601, 0x30},
	{0x4920, 0x0A},
	{0x4926, 0x01},
	{0x4929, 0x01},
	{0x4938, 0x01},
	{0x4959, 0x15},
	{0x4A38, 0x0A},
	{0x4A39, 0x05},
	{0x4A3C, 0x0F},
	{0x4A3D, 0x05},
	{0x4A3E, 0x05},
	{0x4A40, 0x0F},
	{0x4A4A, 0x01},
	{0x4A4B, 0x01},
	{0x4A4C, 0x01},
	{0x4A4D, 0x01},
	{0x4A4E, 0x01},
	{0x4A4F, 0x01},
	{0x4A50, 0x01},
	{0x4A51, 0x01},
	{0x4A76, 0x16},
	{0x4A77, 0x16},
	{0x4A78, 0x16},
	{0x4A79, 0x16},
	{0x4A7A, 0x16},
	{0x4A7B, 0x16},
	{0x4A7C, 0x16},
	{0x4A7D, 0x16},
	{0x555E, 0x01},
	{0x5563, 0x01},
	{0x70DA, 0x02},
	{0x0112, 0x0A},
	{0x0113, 0x0A},
	{0x0114, 0x03},
	{0x0342, 0x10},
	{0x0343, 0x60},
	{0x0340, 0x0B},
	{0x0341, 0xFC},
	{0x0344, 0x00},
	{0x0345, 0x00},
	{0x0346, 0x00},
	{0x0347, 0x00},
	{0x0348, 0x0F},
	{0x0349, 0xBF},
	{0x034A, 0x0B},
	{0x034B, 0xC7},
	{0x0220, 0x00},
	{0x0222, 0x01},
	{0x0900, 0x00},
	{0x0901, 0x11},
	{0x0902, 0x00},
	{0x3130, 0x01},
	{0x034C, 0x0F},
	{0x034D, 0xC0},
	{0x034E, 0x0B},
	{0x034F, 0xC8},
	{0x0301, 0x06},
	{0x0303, 0x02},
	{0x0305, 0x04},
	{0x0306, 0x00},
	{0x0307, 0xC1},
	{0x030B, 0x01},
	{0x030D, 0x02},
	{0x030E, 0x00},
	{0x030F, 0x52},
	{0x0310, 0x01},
	{0x0700, 0x00},
	{0x0701, 0x50},
	{0x0820, 0x0F},
	{0x0821, 0x60},
	{0x3100, 0x06},
	{0x7036, 0x00},
	{0x704E, 0x00},
	{0x0202, 0x0B},
	{0x0203, 0xF2},
	{0x0224, 0x01},
	{0x0225, 0xF4},
	{0x0204, 0x00},
	{0x0205, 0x00},
	{0x020F, 0x00},
	{0x0216, 0x00},
	{0x0217, 0x00},
	{0x0226, 0x01},
	{0x0227, 0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};
static struct regval_list imx486_init_regs_2016_1508_30fps_mipi[] = {
	{0x0100, 0x00},
	{0x0136, 0x18},
	{0x0137, 0x00},
	{0x3040, 0x02},
	{0x3041, 0x04},
	{0x4340, 0x01},
	{0x4341, 0x02},
	{0x4342, 0x04},
	{0x4344, 0x00},
	{0x4345, 0x2C},
	{0x4346, 0x00},
	{0x4347, 0x26},
	{0x434C, 0x00},
	{0x434D, 0x31},
	{0x434E, 0x00},
	{0x434F, 0x2C},
	{0x4350, 0x00},
	{0x4351, 0x0A},
	{0x4354, 0x00},
	{0x4355, 0x2A},
	{0x4356, 0x00},
	{0x4357, 0x1F},
	{0x435C, 0x00},
	{0x435D, 0x2F},
	{0x435E, 0x00},
	{0x435F, 0x2A},
	{0x4360, 0x00},
	{0x4361, 0x0A},
	{0x4600, 0x2A},
	{0x4601, 0x30},
	{0x4920, 0x0A},
	{0x4926, 0x01},
	{0x4929, 0x01},
	{0x4938, 0x01},
	{0x4959, 0x15},
	{0x4A38, 0x0A},
	{0x4A39, 0x05},
	{0x4A3C, 0x0F},
	{0x4A3D, 0x05},
	{0x4A3E, 0x05},
	{0x4A40, 0x0F},
	{0x4A4A, 0x01},
	{0x4A4B, 0x01},
	{0x4A4C, 0x01},
	{0x4A4D, 0x01},
	{0x4A4E, 0x01},
	{0x4A4F, 0x01},
	{0x4A50, 0x01},
	{0x4A51, 0x01},
	{0x4A76, 0x16},
	{0x4A77, 0x16},
	{0x4A78, 0x16},
	{0x4A79, 0x16},
	{0x4A7A, 0x16},
	{0x4A7B, 0x16},
	{0x4A7C, 0x16},
	{0x4A7D, 0x16},
	{0x555E, 0x01},
	{0x5563, 0x01},
	{0x70DA, 0x02},
	{0x0112, 0x0A},
	{0x0113, 0x0A},
	{0x0114, 0x03},
	{0x0342, 0x08},
	{0x0343, 0x30},
	{0x0340, 0x0A},
	{0x0341, 0x6E},
	{0x0344, 0x00},
	{0x0345, 0x00},
	{0x0346, 0x00},
	{0x0347, 0x00},
	{0x0348, 0x0F},
	{0x0349, 0xBF},
	{0x034A, 0x0B},
	{0x034B, 0xC7},
	{0x0220, 0x00},
	{0x0222, 0x01},
	{0x0900, 0x01},
	{0x0901, 0x22},
	{0x0902, 0x00},
	{0x3130, 0x01},
	{0x034C, 0x07},
	{0x034D, 0xE0},
	{0x034E, 0x05},
	{0x034F, 0xE4},
	{0x0301, 0x06},
	{0x0303, 0x02},
	{0x0305, 0x04},
	{0x0306, 0x00},
	{0x0307, 0x54},
	{0x030B, 0x01},
	{0x030D, 0x02},
	{0x030E, 0x00},
	{0x030F, 0x2A},
	{0x0310, 0x01},
	{0x0700, 0x01},
	{0x0701, 0x50},
	{0x0820, 0x07},
	{0x0821, 0xE0},
	{0x3100, 0x06},
	{0x7036, 0x02},
	{0x704E, 0x02},
	{0x0202, 0x0A},
	{0x0203, 0x64},
	{0x0224, 0x01},
	{0x0225, 0xF4},
	{0x0204, 0x00},
	{0x0205, 0x00},
	{0x020E, 0x01},
	{0x020F, 0x00},
	{0x0216, 0x00},
	{0x0217, 0x00},
	{0x0226, 0x01},
	{0x0227, 0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};
static struct regval_list imx486_init_regs_2016_1508_120fps_mipi[] = {
	{0x0100, 0x00},
	{0x0136, 0x18},
	{0x0137, 0x00},
	{0x3040, 0x02},
	{0x3041, 0x04},
	{0x4340, 0x01},
	{0x4341, 0x02},
	{0x4342, 0x04},
	{0x4344, 0x00},
	{0x4345, 0x2C},
	{0x4346, 0x00},
	{0x4347, 0x26},
	{0x434C, 0x00},
	{0x434D, 0x31},
	{0x434E, 0x00},
	{0x434F, 0x2C},
	{0x4350, 0x00},
	{0x4351, 0x0A},
	{0x4354, 0x00},
	{0x4355, 0x2A},
	{0x4356, 0x00},
	{0x4357, 0x1F},
	{0x435C, 0x00},
	{0x435D, 0x2F},
	{0x435E, 0x00},
	{0x435F, 0x2A},
	{0x4360, 0x00},
	{0x4361, 0x0A},
	{0x4600, 0x2A},
	{0x4601, 0x30},
	{0x4920, 0x0A},
	{0x4926, 0x01},
	{0x4929, 0x01},
	{0x4938, 0x01},
	{0x4959, 0x15},
	{0x4A38, 0x0A},
	{0x4A39, 0x05},
	{0x4A3C, 0x0F},
	{0x4A3D, 0x05},
	{0x4A3E, 0x05},
	{0x4A40, 0x0F},
	{0x4A4A, 0x01},
	{0x4A4B, 0x01},
	{0x4A4C, 0x01},
	{0x4A4D, 0x01},
	{0x4A4E, 0x01},
	{0x4A4F, 0x01},
	{0x4A50, 0x01},
	{0x4A51, 0x01},
	{0x4A76, 0x16},
	{0x4A77, 0x16},
	{0x4A78, 0x16},
	{0x4A79, 0x16},
	{0x4A7A, 0x16},
	{0x4A7B, 0x16},
	{0x4A7C, 0x16},
	{0x4A7D, 0x16},
	{0x555E, 0x01},
	{0x5563, 0x01},
	{0x70DA, 0x02},
	{0x0112, 0x0A},
	{0x0113, 0x0A},
	{0x0114, 0x03},
	{0x0342, 0x08},
	{0x0343, 0x30},
	{0x0340, 0x06},
	{0x0341, 0x36},
	{0x0344, 0x00},
	{0x0345, 0x00},
	{0x0346, 0x00},
	{0x0347, 0x00},
	{0x0348, 0x0F},
	{0x0349, 0xBF},
	{0x034A, 0x0B},
	{0x034B, 0xC7},
	{0x0220, 0x00},
	{0x0222, 0x01},
	{0x0900, 0x01},
	{0x0901, 0x22},
	{0x0902, 0x00},
	{0x3130, 0x01},
	{0x034C, 0x07},
	{0x034D, 0xE0},
	{0x034E, 0x05},
	{0x034F, 0xE4},
	{0x0301, 0x06},
	{0x0303, 0x02},
	{0x0305, 0x02},
	{0x0306, 0x00},
	{0x0307, 0x64},
	{0x030B, 0x01},
	{0x030D, 0x02},
	{0x030E, 0x00},
	{0x030F, 0x5A},
	{0x0310, 0x01},
	{0x0700, 0x00},
	{0x0701, 0x98},
	{0x0820, 0x10},
	{0x0821, 0xE0},
	{0x3100, 0x06},
	{0x7036, 0x00},
	{0x704E, 0x00},
	{0x0202, 0x06},
	{0x0203, 0x2C},
	{0x0224, 0x01},
	{0x0225, 0xF4},
	{0x0204, 0x00},
	{0x0205, 0x00},
	{0x020F, 0x00},
	{0x0216, 0x00},
	{0x0217, 0x00},
	{0x0226, 0x01},
	{0x0227, 0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};
static struct regval_list imx486_init_regs_3840_2160_30fps_mipi[] = {
	{0x0100, 0x00},
	{0x0136, 0x18},
	{0x0137, 0x00},
	{0x3040, 0x02},
	{0x3041, 0x04},
	{0x4340, 0x01},
	{0x4341, 0x02},
	{0x4342, 0x04},
	{0x4344, 0x00},
	{0x4345, 0x2C},
	{0x4346, 0x00},
	{0x4347, 0x26},
	{0x434C, 0x00},
	{0x434D, 0x31},
	{0x434E, 0x00},
	{0x434F, 0x2C},
	{0x4350, 0x00},
	{0x4351, 0x0A},
	{0x4354, 0x00},
	{0x4355, 0x2A},
	{0x4356, 0x00},
	{0x4357, 0x1F},
	{0x435C, 0x00},
	{0x435D, 0x2F},
	{0x435E, 0x00},
	{0x435F, 0x2A},
	{0x4360, 0x00},
	{0x4361, 0x0A},
	{0x4600, 0x2A},
	{0x4601, 0x30},
	{0x4920, 0x0A},
	{0x4926, 0x01},
	{0x4929, 0x01},
	{0x4938, 0x01},
	{0x4959, 0x15},
	{0x4A38, 0x0A},
	{0x4A39, 0x05},
	{0x4A3C, 0x0F},
	{0x4A3D, 0x05},
	{0x4A3E, 0x05},
	{0x4A40, 0x0F},
	{0x4A4A, 0x01},
	{0x4A4B, 0x01},
	{0x4A4C, 0x01},
	{0x4A4D, 0x01},
	{0x4A4E, 0x01},
	{0x4A4F, 0x01},
	{0x4A50, 0x01},
	{0x4A51, 0x01},
	{0x4A76, 0x16},
	{0x4A77, 0x16},
	{0x4A78, 0x16},
	{0x4A79, 0x16},
	{0x4A7A, 0x16},
	{0x4A7B, 0x16},
	{0x4A7C, 0x16},
	{0x4A7D, 0x16},
	{0x555E, 0x01},
	{0x5563, 0x01},
	{0x70DA, 0x02},
	{0x0112, 0x0A},
	{0x0113, 0x0A},
	{0x0114, 0x03},
	{0x0342, 0x10},
	{0x0343, 0x60},
	{0x0340, 0x0B},
	{0x0341, 0xFC},
	{0x0344, 0x00},
	{0x0345, 0x58},
	{0x0346, 0x01},
	{0x0347, 0xA4},
	{0x0348, 0x0F},
	{0x0349, 0x67},
	{0x034A, 0x0A},
	{0x034B, 0x23},
	{0x0220, 0x00},
	{0x0222, 0x01},
	{0x0900, 0x00},
	{0x0901, 0x11},
	{0x0902, 0x00},
	{0x3130, 0x01},
	{0x034C, 0x0F},
	{0x034D, 0x10},
	{0x034E, 0x08},
	{0x034F, 0x80},
	{0x0301, 0x06},
	{0x0303, 0x02},
	{0x0305, 0x04},
	{0x0306, 0x00},
	{0x0307, 0xC1},
	{0x030B, 0x01},
	{0x030D, 0x02},
	{0x030E, 0x00},
	{0x030F, 0x4E},
	{0x0310, 0x01},
	{0x0700, 0x00},
	{0x0701, 0x50},
	{0x0820, 0x0E},
	{0x0821, 0xA0},
	{0x3100, 0x06},
	{0x7036, 0x00},
	{0x704E, 0x00},
	{0x0202, 0x0B},
	{0x0203, 0xF2},
	{0x0224, 0x01},
	{0x0225, 0xF4},
	{0x0204, 0x00},
	{0x0205, 0x00},
	{0x020F, 0x00},
	{0x0216, 0x00},
	{0x0217, 0x00},
	{0x0226, 0x01},
	{0x0227, 0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};
static struct regval_list imx486_init_regs_1920_1080_120fps_mipi[] = {
	{0x0100, 0x00},
	{0x0136, 0x18},
	{0x0137, 0x00},
	{0x3040, 0x02},
	{0x3041, 0x04},
	{0x4340, 0x01},
	{0x4341, 0x02},
	{0x4342, 0x04},
	{0x4344, 0x00},
	{0x4345, 0x2C},
	{0x4346, 0x00},
	{0x4347, 0x26},
	{0x434C, 0x00},
	{0x434D, 0x31},
	{0x434E, 0x00},
	{0x434F, 0x2C},
	{0x4350, 0x00},
	{0x4351, 0x0A},
	{0x4354, 0x00},
	{0x4355, 0x2A},
	{0x4356, 0x00},
	{0x4357, 0x1F},
	{0x435C, 0x00},
	{0x435D, 0x2F},
	{0x435E, 0x00},
	{0x435F, 0x2A},
	{0x4360, 0x00},
	{0x4361, 0x0A},
	{0x4600, 0x2A},
	{0x4601, 0x30},
	{0x4920, 0x0A},
	{0x4926, 0x01},
	{0x4929, 0x01},
	{0x4938, 0x01},
	{0x4959, 0x15},
	{0x4A38, 0x0A},
	{0x4A39, 0x05},
	{0x4A3C, 0x0F},
	{0x4A3D, 0x05},
	{0x4A3E, 0x05},
	{0x4A40, 0x0F},
	{0x4A4A, 0x01},
	{0x4A4B, 0x01},
	{0x4A4C, 0x01},
	{0x4A4D, 0x01},
	{0x4A4E, 0x01},
	{0x4A4F, 0x01},
	{0x4A50, 0x01},
	{0x4A51, 0x01},
	{0x4A76, 0x16},
	{0x4A77, 0x16},
	{0x4A78, 0x16},
	{0x4A79, 0x16},
	{0x4A7A, 0x16},
	{0x4A7B, 0x16},
	{0x4A7C, 0x16},
	{0x4A7D, 0x16},
	{0x555E, 0x01},
	{0x5563, 0x01},
	{0x70DA, 0x02},
	{0x0112, 0x0A},
	{0x0113, 0x0A},
	{0x0114, 0x03},
	{0x0342, 0x08},
	{0x0343, 0x30},
	{0x0340, 0x06},
	{0x0341, 0x36},
	{0x0344, 0x00},
	{0x0345, 0x50},
	{0x0346, 0x01},
	{0x0347, 0x9C},
	{0x0348, 0x0F},
	{0x0349, 0x6F},
	{0x034A, 0x0A},
	{0x034B, 0x2B},
	{0x0220, 0x00},
	{0x0222, 0x01},
	{0x0900, 0x01},
	{0x0901, 0x22},
	{0x0902, 0x00},
	{0x3130, 0x01},
	{0x034C, 0x07},
	{0x034D, 0x90},
	{0x034E, 0x04},
	{0x034F, 0x48},
	{0x0301, 0x06},
	{0x0303, 0x02},
	{0x0305, 0x02},
	{0x0306, 0x00},
	{0x0307, 0x64},
	{0x030B, 0x01},
	{0x030D, 0x02},
	{0x030E, 0x00},
	{0x030F, 0x5A},
	{0x0310, 0x01},
	{0x0700, 0x00},
	{0x0701, 0x98},
	{0x0820, 0x10},
	{0x0821, 0xE0},
	{0x3100, 0x06},
	{0x7036, 0x00},
	{0x704E, 0x00},
	{0x0202, 0x06},
	{0x0203, 0x2C},
	{0x0224, 0x01},
	{0x0225, 0xF4},
	{0x0204, 0x00},
	{0x0205, 0x00},
	{0x020F, 0x00},
	{0x0216, 0x00},
	{0x0217, 0x00},
	{0x0226, 0x01},
	{0x0227, 0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};
/*
 * the order of the imx486_win_sizes is [full_resolution, preview_resolution, hs_resolution, crop_3840x2160, crop_1920x1080].
 */
static struct tx_isp_sensor_win_setting imx486_win_sizes[] = {
	{
		.width      = 4032,
		.height     = 3016,
		.fps        = 30 << 16 | 1,
		.mbus_code  = TISP_VI_FMT_SGBRG10_1X10,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs       = imx486_init_regs_4032_3016_30fps_mipi,
	},
	{
		.width      = 2016,
		.height     = 1508,
		.fps        = 30 << 16 | 1,
		.mbus_code  = TISP_VI_FMT_SGBRG10_1X10,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs       = imx486_init_regs_2016_1508_30fps_mipi,
	},
	{
		.width      = 2016,
		.height     = 1508,
		.fps        = 120 << 16 | 1,
		.mbus_code  = TISP_VI_FMT_SGBRG10_1X10,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs       = imx486_init_regs_2016_1508_120fps_mipi,
	},
	{
		.width      = 3840,
		.height     = 2160,
		.fps        = 30 << 16 | 1,
		.mbus_code  = TISP_VI_FMT_SGBRG10_1X10,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs       = imx486_init_regs_3840_2160_30fps_mipi,
	},
	{
		.width      = 1920,
		.height     = 1080,
		.fps        = 120 << 16 | 1,
		.mbus_code  = TISP_VI_FMT_SGBRG10_1X10,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs       = imx486_init_regs_1920_1080_120fps_mipi,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &imx486_win_sizes[0];

/*
 * the part of driver was fixed.
 */

static struct regval_list imx486_stream_on_mipi[] = {
	{0x0100, 0x01},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

static struct regval_list imx486_stream_off_mipi[] = {
	{0x0100, 0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

#ifdef SENSOR_I2C_REG_8BIT
int imx486_read(struct tx_isp_subdev *sd, unsigned char reg,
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

int imx486_write(struct tx_isp_subdev *sd, unsigned char reg,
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

static int imx486_write_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = imx486_write(sd, vals->reg_num, vals->value);
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif /* SENSOR_I2C_REG_8BIT */

#ifdef SENSOR_I2C_REG_16BIT
int imx486_read(struct tx_isp_subdev *sd, uint16_t reg,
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

int imx486_write(struct tx_isp_subdev *sd, uint16_t reg,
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

static int imx486_write_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = imx486_write(sd, vals->reg_num, vals->value);
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif /* SENSOR_I2C_REG_16BIT */

static int imx486_clk_set(struct tx_isp_subdev *sd, struct clk *sclka, int mclk)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	unsigned long rate;
	int ret = ISP_SUCCESS;

	rate = private_clk_get_rate(sensor->mclk);
	if (((rate / 1000) % (mclk / 1000)) != 0) {
		ret = clk_set_parent(sclka, clk_get(NULL, SEN_TCLK));
		sclka = private_devm_clk_get(&client->dev, SEN_TCLK);
		if (IS_ERR(sclka)) {
			pr_err("get sclka failed\n");
		} else {
			rate = private_clk_get_rate(sclka);
			if (((rate / 1000) % (mclk / 1000)) != 0) {
				switch (mclk) {
				case 24000000:
					private_clk_set_rate(sclka, 1200000000);
					break;
				case 27000000:
				case 37125000:
					private_clk_set_rate(sclka, 1188000000);
					break;
				default:
					ret = -1;
					goto error;
				}
			} else {
				if ((mclk != 24000000) && (mclk != 27000000) && (mclk != 37125000)) {
					ret = -1;
					goto error;
				}
			}
		}
	}

	private_clk_set_rate(sensor->mclk, mclk);
	private_clk_prepare_enable(sensor->mclk);

error:
	return ret;
}

static int imx486_attr_set(struct tx_isp_subdev *sd, struct tx_isp_sensor_win_setting *wise)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	int ret = ISP_SUCCESS;

	sensor->video.vi_max_width = wise->width;
	sensor->video.vi_max_height = wise->height;
	sensor->video.mbus.width = wise->width;
	sensor->video.mbus.height = wise->height;
	sensor->video.mbus.field = TISP_FIELD_NONE;
	sensor->video.mbus.colorspace = wise->colorspace;
	sensor->video.fps.min = SENSOR_OUTPUT_MIN_FPS << 16 | 1;

#ifdef SENSOR_WDR_2_FRAME
	sensor->video.wdr = 1;
#else
	sensor->video.wdr = 0;
#endif

	return ret;
}

static int imx486_setting_select(struct tx_isp_subdev *sd, int deboot)
{
	int ret = ISP_SUCCESS;

	switch (deboot) {
	case 0:
		wsize = &imx486_win_sizes[0];
		imx486_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
		imx486_attr.again.value = 1024;
		imx486_attr.again.max = 16384;
		imx486_attr.again.min = 1024;
		imx486_attr.again.apply_delay = 2;
		imx486_attr.dgain.value = 1024;
		imx486_attr.dgain.max = 1024;
		imx486_attr.dgain.min = 1024;
		imx486_attr.integration_time.value = 0x0BF2;
		imx486_attr.integration_time.max = 3068 - SENSOR_MARGIN;
		imx486_attr.integration_time.min = SENSOR_MIN_SHUTTER;
		imx486_attr.integration_time.apply_delay = 2;
		imx486_attr.total_width = 4192;
		imx486_attr.total_height = 3068;
		imx486_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;
		memcpy((void *)(&(imx486_attr.mipi)), (void *)(&imx486_mipi_linear_full), sizeof(imx486_attr.mipi));
		break;
	case 1:
		wsize = &imx486_win_sizes[1];
		imx486_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
		imx486_attr.again.value = 1024;
		imx486_attr.again.max = 16384;
		imx486_attr.again.min = 1024;
		imx486_attr.again.apply_delay = 2;
		imx486_attr.dgain.value = 1024;
		imx486_attr.dgain.max = 1024;
		imx486_attr.dgain.min = 1024;
		imx486_attr.integration_time.value = 0x0A64;
		imx486_attr.integration_time.max = 2670 - SENSOR_MARGIN;
		imx486_attr.integration_time.min = SENSOR_MIN_SHUTTER;
		imx486_attr.integration_time.apply_delay = 2;
		imx486_attr.total_width = 2096;
		imx486_attr.total_height = 2670;
		imx486_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;
		memcpy((void *)(&(imx486_attr.mipi)), (void *)(&imx486_mipi_linear_preview), sizeof(imx486_attr.mipi));
		break;
	case 2:
		wsize = &imx486_win_sizes[2];
		imx486_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
		imx486_attr.again.value = 1024;
		imx486_attr.again.max = 16384;
		imx486_attr.again.min = 1024;
		imx486_attr.again.apply_delay = 2;
		imx486_attr.dgain.value = 1024;
		imx486_attr.dgain.max = 1024;
		imx486_attr.dgain.min = 1024;
		imx486_attr.integration_time.value = 0x062C;
		imx486_attr.integration_time.max = 1590 - SENSOR_MARGIN;
		imx486_attr.integration_time.min = SENSOR_MIN_SHUTTER;
		imx486_attr.integration_time.apply_delay = 2;
		imx486_attr.total_width = 2096;
		imx486_attr.total_height = 1590;
		imx486_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;
		memcpy((void *)(&(imx486_attr.mipi)), (void *)(&imx486_mipi_linear_hs), sizeof(imx486_attr.mipi));
		break;
	case 3:
		wsize = &imx486_win_sizes[3];
		imx486_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
		imx486_attr.again.value = 1024;
		imx486_attr.again.max = 16384;
		imx486_attr.again.min = 1024;
		imx486_attr.again.apply_delay = 2;
		imx486_attr.dgain.value = 1024;
		imx486_attr.dgain.max = 1024;
		imx486_attr.dgain.min = 1024;
		imx486_attr.integration_time.value = 0x0BF2;
		imx486_attr.integration_time.max = 3068 - SENSOR_MARGIN;
		imx486_attr.integration_time.min = SENSOR_MIN_SHUTTER;
		imx486_attr.integration_time.apply_delay = 2;
		imx486_attr.total_width = 4192;
		imx486_attr.total_height = 3068;
		imx486_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;
		memcpy((void *)(&(imx486_attr.mipi)), (void *)(&imx486_mipi_linear_3840_2160), sizeof(imx486_attr.mipi));
		break;
	case 4:
		wsize = &imx486_win_sizes[4];
		imx486_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
		imx486_attr.again.value = 1024;
		imx486_attr.again.max = 16384;
		imx486_attr.again.min = 1024;
		imx486_attr.again.apply_delay = 2;
		imx486_attr.dgain.value = 1024;
		imx486_attr.dgain.max = 1024;
		imx486_attr.dgain.min = 1024;
		imx486_attr.integration_time.value = 0x062C;
		imx486_attr.integration_time.max = 1590 - SENSOR_MARGIN;
		imx486_attr.integration_time.min = SENSOR_MIN_SHUTTER;
		imx486_attr.integration_time.apply_delay = 2;
		imx486_attr.total_width = 2096;
		imx486_attr.total_height = 1590;
		imx486_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;
		memcpy((void *)(&(imx486_attr.mipi)), (void *)(&imx486_mipi_linear_1920_1080_120fps), sizeof(imx486_attr.mipi));
		break;
	default:
		ISP_ERROR("Have no this Setting Source!!!\n");
		break;
	}

	return ret;
}

static int imx486_attr_check(struct tx_isp_subdev *sd)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	struct clk *sclka;
	int ret = ISP_SUCCESS;

	imx486_setting_select(sd, info->default_boot);

	switch (info->video_interface) {
	case TISP_SENSOR_VI_MIPI_CSI0:
		imx486_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		imx486_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		imx486_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		imx486_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		imx486_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		ISP_ERROR("Have no this interface!!!\n");
	}

#ifndef ZRT_SENSOR_WITHOUT_INIT
	switch (info->mclk) {
	case TISP_SENSOR_MCLK0:
	case TISP_SENSOR_MCLK1:
	case TISP_SENSOR_MCLK2:
		sclka = private_devm_clk_get(&client->dev, SEN_MCLK);
		sensor->mclk = private_devm_clk_get(sensor->dev, SEN_BCLK);
		set_sensor_mclk_function(0);
		break;
	default:
		ISP_ERROR("Have no this MCLK Source!!!\n");
	}

	if (IS_ERR(sensor->mclk)) {
		ISP_ERROR("Cannot get sensor input clock cgu_cim\n");
		goto err_get_mclk;
	}

	ret = imx486_clk_set(sd, sclka, SENSOR_MCLK);
	if (ret)
		ISP_ERROR("MCLK configuration failed!!!\n");
#endif /* ZRT_SENSOR_WITHOUT_INIT */

	sensor->video.mbus.code = wsize->mbus_code;
	sensor->video.fps.value = wsize->fps;
	sensor->video.fps.max = wsize->fps;
	sensor->video.fps.apply_delay = 1;
	imx486_attr_set(sd, wsize);
	sensor->priv = wsize;

	return 0;

err_get_mclk:
	return -1;
}

static int imx486_detect(struct tx_isp_subdev *sd, unsigned int *ident)
{
	unsigned char ready = 0;
	unsigned char id_high = 0;
	unsigned char id_low = 0;
	int retry = 10;
	int ret;

	ret = imx486_write(sd, 0x0A02, 0x0B);
	ret += imx486_write(sd, 0x0A00, 0x01);
	if (ret < 0)
		return ret;

	while (retry--) {
		ret = imx486_read(sd, 0x0A01, &ready);
		if (ret < 0)
			return ret;
		if (ready == 0x01)
			break;
		private_msleep(1);
	}
	if (ready != 0x01)
		return -ENODEV;

	ret = imx486_read(sd, 0x0A29, &id_high);
	if (ret < 0)
		return ret;
	ret = imx486_read(sd, 0x0A2A, &id_low);
	if (ret < 0)
		return ret;

	*ident = ((unsigned int)id_high << 4) | (id_low >> 4);
	if (((*ident >> 8) != SENSOR_CHIP_ID_H) || ((*ident & 0xff) != SENSOR_CHIP_ID_L))
		return -ENODEV;

	return 0;
}

static int imx486_g_chip_ident(struct tx_isp_subdev *sd,
				 struct tx_isp_chip_ident *chip)
{
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	unsigned int ident = 0;
	int ret = ISP_SUCCESS;

	imx486_attr_check(sd);
#ifndef ZRT_SENSOR_WITHOUT_INIT
	if (info->rst_gpio != -1) {
		ret = private_gpio_request(info->rst_gpio, "imx486_reset");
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
		ret = private_gpio_request(info->pwdn_gpio, "imx486_pwdn");
		if (!ret) {
			private_gpio_direction_output(info->pwdn_gpio, 0);
			private_msleep(5);
			private_gpio_direction_output(info->pwdn_gpio, 1);
			private_msleep(5);
		} else {
			ISP_ERROR("gpio requrest fail %d\n", info->pwdn_gpio);
		}
	}
	ret = imx486_detect(sd, &ident);
	if (ret) {
		ISP_ERROR("chip found @ 0x%x (%s) is not an imx486 chip.\n",
			  client->addr, client->adapter->name);
		return ret;
	}
#endif /* ZRT_SENSOR_WITHOUT_INIT */

	ISP_WARNING("===================================================\n");
	ISP_WARNING("Template version is %s\n", TVERSION);
	ISP_WARNING("Sensor driver version is %s\n", SENSOR_VERSION);
	ISP_WARNING("Sensor name is %s\n", imx486_attr.name);
	ISP_WARNING("Sensor chip found @ 0x%02x (%s)\n", client->addr, client->adapter->name);
	ISP_WARNING("Sensor video interface is %d\n", info->video_interface);
	ISP_WARNING("Sensor default boot is [%d-->%dx%d@(%d/%d)fps]\n",
			info->default_boot, wsize->width, wsize->height,
			wsize->fps >> 16, wsize->fps & 0xffff);
	ISP_WARNING("===================================================\n");

	if (chip) {
		memcpy(chip->name, "imx486", sizeof("imx486"));
		chip->ident = ident;
		chip->revision = SENSOR_VERSION;
	}

	return 0;
}

static int __maybe_unused imx486_reset(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	return 0;
}

static int __maybe_unused imx486_init(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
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
		ret = imx486_attr_set(sd, wsize);
		sensor->video.state = TX_ISP_MODULE_INFO_DEINIT;
	}

	return ret;
}

static int imx486_g_register(struct tx_isp_subdev *sd, struct tx_isp_dbg_register *reg)
{
	unsigned char val = 0;
	int len = 0;
	int ret = ISP_SUCCESS;

	len = strlen(sd->chip.name);
	if (len && strncmp(sd->chip.name, reg->name, len))
		return -EINVAL;
	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;
	ret = imx486_read(sd, reg->reg & 0xffff, &val);
	reg->val = val;
	reg->size = 2;

	return ret;
}

static int imx486_s_register(struct tx_isp_subdev *sd, const struct tx_isp_dbg_register *reg)
{
	int len = 0;

	len = strlen(sd->chip.name);
	if (len && strncmp(sd->chip.name, reg->name, len))
		return -EINVAL;
	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;
	imx486_write(sd, reg->reg & 0xffff, reg->val & 0xff);

	return 0;
}

static int imx486_s_stream(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	int ret = ISP_SUCCESS;

	if (init->enable) {
		if (sensor->video.state == TX_ISP_MODULE_INFO_UNDEFINE) {
#ifndef ZRT_SENSOR_WITHOUT_INIT
			ret = imx486_write_array(sd, wsize->regs);
#endif /* ZRT_SENSOR_WITHOUT_INIT */
			if (ret)
				return ret;
			sensor->video.state = TX_ISP_MODULE_INFO_INIT;
		}
		if (sensor->video.state == TX_ISP_MODULE_INFO_INIT) {
			ret = imx486_write_array(sd, imx486_stream_on_mipi);
			sensor->video.state = TX_ISP_MODULE_INFO_BUSY;
			pr_debug("imx486 stream on\n");
		}
	} else {
		ret = imx486_write_array(sd, imx486_stream_off_mipi);
		sensor->video.state = TX_ISP_MODULE_INFO_INIT;
		pr_debug("imx486 stream off\n");
	}

	return ret;
}

#ifndef SENSOR_TEST
#ifdef SENSOR_EXPO
static int imx486_set_expo(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;
	int it = value & 0xffff;
	int again = (value & 0xffff0000) >> 16;

	ret = imx486_write(sd, 0x0104, 0x01);
	ret += imx486_write(sd, 0x0203, (unsigned char)(it & 0xff));
	ret += imx486_write(sd, 0x0202, (unsigned char)((it >> 8) & 0xff));
	ret += imx486_write(sd, 0x0205, (unsigned char)(again & 0xff));
	ret += imx486_write(sd, 0x0204, (unsigned char)((again >> 8) & 0xff));
	ret += imx486_write(sd, 0x0104, 0x00);

	return ret;
}
#else
static int imx486_set_integration_time(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;
	unsigned short it = value & 0xffff;

	ret = imx486_write(sd, 0x0104, 0x01);
	ret += imx486_write(sd, 0x0203, (unsigned char)(it & 0xff));
	ret += imx486_write(sd, 0x0202, (unsigned char)((it >> 8) & 0xff));
	ret += imx486_write(sd, 0x0104, 0x00);

	return ret;
}

static int imx486_set_analog_gain(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	ret = imx486_write(sd, 0x0104, 0x01);
	ret += imx486_write(sd, 0x0205, (unsigned char)(value & 0xff));
	ret += imx486_write(sd, 0x0204, (unsigned char)((value >> 8) & 0xff));
	ret += imx486_write(sd, 0x0104, 0x00);

	return ret;
}
#endif /* SENSOR_EXPO */

static int imx486_set_digital_gain(struct tx_isp_subdev *sd, int value)
{
	return 0;
}

static int imx486_get_black_pedestal(struct tx_isp_subdev *sd, int value)
{
	return 0;
}

static int imx486_set_mode(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	if (wsize)
		ret = imx486_attr_set(sd, wsize);

	return ret;
}

static int imx486_set_fps(struct tx_isp_subdev *sd, int fps)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	unsigned int sclk = 0;
	unsigned int hts = 0;
	unsigned int vts = 0;
	unsigned char val = 0;
	unsigned int newformat = 0;
	unsigned int max_fps = 0;
	int ret = ISP_SUCCESS;

	switch (info->default_boot) {
	case 0:
		sclk = 385831680;
		max_fps = 30;
		break;
	case 1:
		sclk = 167889600;
		max_fps = 30;
		break;
	case 2:
		sclk = 399916800;
		max_fps = 120;
		break;
	case 3:
		sclk = 385831680;
		max_fps = 30;
		break;
	case 4:
		sclk = 399916800;
		max_fps = 120;
		break;
	default:
		ret = -1;
		ISP_ERROR("Now we do not support this framerate!!!\n");
	}

	newformat = (((fps >> 16) / (fps & 0xffff)) << 8) +
		((((fps >> 16) % (fps & 0xffff)) << 8) / (fps & 0xffff));
	if (newformat > (max_fps << 8) || newformat < (SENSOR_OUTPUT_MIN_FPS << 8)) {
		ISP_ERROR("warn: fps(%d/%d) no in range\n", fps >> 16, fps & 0xffff);
		return -1;
	}

	ret += imx486_read(sd, 0x0342, &val);
	hts = val << 8;
	ret += imx486_read(sd, 0x0343, &val);
	hts |= val;
	if (ret) {
		ISP_ERROR("err: imx486 read err\n");
		return ret;
	}

	vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);
	if (vts > SENSOR_MAX_VTS)
		vts = SENSOR_MAX_VTS;

	ret = imx486_write(sd, 0x0340, (unsigned char)(vts >> 8));
	ret += imx486_write(sd, 0x0341, (unsigned char)(vts & 0xff));
	if (ret) {
		ISP_ERROR("err: imx486_write err\n");
		return ret;
	}

	sensor->video.fps.value = fps;
#ifndef SENSOR_WDR_2_FRAME
	sensor->video.attr->total_height = vts;
	sensor->video.attr->integration_time.max = vts - SENSOR_MARGIN;
#else
	...;
#endif /* SENSOR_WDR_2_FRAME */

	return ret;
}

static int imx486_set_hvflip(struct tx_isp_subdev *sd, void *arg)
{
#ifdef SENSOR_MIR_FLIP
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
	struct tx_isp_hvflip_par *par = (struct tx_isp_hvflip_par *)arg;
	int ret = ISP_SUCCESS;
	unsigned int mbus_code = wsize->mbus_code;
	unsigned char val = 0;

	par->drop_frame = 0;
	par->reset = 0;

	imx486_write(sd, 0x0100, 0x00);

	switch (par->hvflip) {
	case TX_ISP_SENSOR_HVFLIP_NOMAL:
		val = 0x00;
		mbus_code = TISP_VI_FMT_SRGGB10_1X10;
		break;
	case TX_ISP_SENSOR_HVFLIP_HFLIP:
		val = 0x01;
		mbus_code = TISP_VI_FMT_SGRBG10_1X10;
		break;
	case TX_ISP_SENSOR_HVFLIP_VFLIP:
		val = 0x02;
		mbus_code = TISP_VI_FMT_SGBRG10_1X10;
		break;
	case TX_ISP_SENSOR_HVFLIP_HVFLIP:
		val = 0x03;
		mbus_code = TISP_VI_FMT_SBGGR10_1X10;
		break;
	}
	ret = imx486_write(sd, 0x0101, val);

	/* Sensor翻转时要确认Bayer阵列是否跟着变化；本Sensor翻转会切Bayer格式，所以需要同步更新mbus格式。 */
	sensor->video.hvflip_mode = par->hvflip;
	if (ret == ISP_SUCCESS) {
		sensor->video.mbus.code = mbus_code;
		sensor->video.mbus_change = 1;
	}
	imx486_write(sd, 0x0100, 0x01);

	return ret;
#else
	return -1;
#endif /* SENSOR_MIR_FLIP */
}

#ifdef SENSOR_WDR_2_FRAME
#ifdef SENSOR_EXPO
static int imx486_set_expo_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}
#else
static int imx486_set_analog_gain_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}

static int imx486_set_integration_time_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}
#endif /* SENSOR_EXPO */

static int imx486_set_wdr_stop(struct tx_isp_subdev *sd, void *arg)
{
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	struct tx_isp_wdr_par *par = (struct tx_isp_wdr_par *)arg;
	int ret = ISP_SUCCESS;

	ret = imx486_write_array(sd, imx486_stream_off_mipi);
	if (par->wdr_en == 1) {
		if (par->boot == -1)
			info->default_boot = 1;
		imx486_setting_select(sd, 1);
		imx486_attr_set(sd, wsize);
	} else if (par->wdr_en == 0) {
		if (par->boot == -1)
			info->default_boot = 0;
		imx486_setting_select(sd, 0);
		imx486_attr_set(sd, wsize);
	} else {
		ISP_ERROR("Can not support this data type!!!");
		return -1;
	}

	return 0;
}

static int imx486_set_wdr(struct tx_isp_subdev *sd, void *arg)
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

	ret = imx486_write_array(sd, wsize->regs);
	ret = imx486_write_array(sd, imx486_stream_on_mipi);

	return 0;
}
#endif /* SENSOR_WDR_2_FRAME */

static int imx486_subdev_sensor_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
{
	long ret = 0;
	struct tx_isp_cmd_argdata *sensor_val = arg;

	switch (cmd) {
#ifdef SENSOR_EXPO
	case TX_ISP_IOCTL_SENSOR_EXPO:
		if (arg)
			ret = imx486_set_expo(sd, sensor_val->value);
		break;
#else
	case TX_ISP_IOCTL_SENSOR_INT_TIME:
		if (arg)
			ret = imx486_set_integration_time(sd, sensor_val->value);
		break;
	case TX_ISP_IOCTL_SENSOR_AGAIN:
		if (arg)
			ret = imx486_set_analog_gain(sd, sensor_val->value);
		break;
#endif /* SENSOR_EXPO */
	case TX_ISP_IOCTL_SENSOR_DGAIN:
		if (arg)
			ret = imx486_set_digital_gain(sd, sensor_val->value);
		break;
	case TX_ISP_IOCTL_SENSOR_BLACK_LEVEL:
		if (arg)
			ret = imx486_get_black_pedestal(sd, sensor_val->value);
		break;
	case TX_ISP_IOCTL_SENSOR_RESIZE:
		if (arg)
			ret = imx486_set_mode(sd, sensor_val->value);
		break;
	case TX_ISP_IOCTL_SENSOR_PREPARE_CHANGE:
		if (arg)
			ret = imx486_write_array(sd, imx486_stream_off_mipi);
		break;
	case TX_ISP_IOCTL_SENSOR_FINISH_CHANGE:
		if (arg)
			ret = imx486_write_array(sd, imx486_stream_on_mipi);
		break;
	case TX_ISP_IOCTL_SENSOR_FPS:
		if (arg)
			ret = imx486_set_fps(sd, sensor_val->value);
		break;
	case TX_ISP_IOCTL_SENSOR_HVFLIP:
		if (arg)
			ret = imx486_set_hvflip(sd, (void *)sensor_val->value);
		break;
#ifdef SENSOR_WDR_2_FRAME
#ifdef SENSOR_EXPO
	case TX_ISP_IOCTL_SENSOR_EXPO_SHORT:
		if (arg)
			ret = imx486_set_expo_short(sd, sensor_val->value);
		break;
#else
	case TX_ISP_IOCTL_SENSOR_INT_TIME_SHORT:
		if (arg)
			ret = imx486_set_integration_time_short(sd, sensor_val->value);
		break;
	case TX_ISP_IOCTL_SENSOR_AGAIN_SHORT:
		if (arg)
			ret = imx486_set_analog_gain_short(sd, sensor_val->value);
		break;
#endif /* SENSOR_EXPO */
	case TX_ISP_IOCTL_SENSOR_WDR:
		if (arg)
			ret = imx486_set_wdr(sd, (void *)sensor_val->value);
		break;
	case TX_ISP_IOCTL_SENSOR_WDR_STOP:
		if (arg)
			ret = imx486_set_wdr_stop(sd, (void *)sensor_val->value);
		break;
#endif /* SENSOR_WDR_2_FRAME */
	default:
		break;
	}

	return ret;
}

static int imx486_subdev_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
{
	long ret = 0;

	if (IS_ERR_OR_NULL(sd)) {
		ISP_ERROR("[%d]The pointer is invalid!\n", __LINE__);
		return -EINVAL;
	}
	switch (cmd) {
	case TX_ISP_IOCTL_SENSOR_REGISTER:
		if (arg)
			ret = imx486_g_chip_ident(sd, (struct tx_isp_chip_ident *)arg);
		break;
	case TX_ISP_IOCTL_SENSOR_G_REGISTER:
		if (arg)
			ret = imx486_g_register(sd, (struct tx_isp_dbg_register *)arg);
		break;
	case TX_ISP_IOCTL_SENSOR_S_REGISTER:
		if (arg)
			ret = imx486_s_register(sd, (const struct tx_isp_dbg_register *)arg);
		break;
	case TX_ISP_IOCTL_SENSOR_STREAM:
		if (arg)
			ret = imx486_s_stream(sd, (struct tx_isp_cmd_argdata *)arg);
		break;
	default:
		ret = imx486_subdev_sensor_ioctl(sd, cmd, arg);
		break;
	}
	return ret;
}
#endif /* SENSOR_TEST */

static int imx486_probe(struct i2c_client *client,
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
	sensor->video.attr = &imx486_attr;
	sensor->dev = &client->dev;
	sd->ioctl = imx486_subdev_ioctl;
	tx_isp_set_subdevdata(sd, client);
	tx_isp_set_subdev_hostdata(sd, sensor);
	private_i2c_set_clientdata(client, sd);
#ifdef ZRT_SENSOR_WITHOUT_INIT
	if (zrt_sensor == 1) {
		zrt_sensor = 0;
		sensor->video.state = TX_ISP_MODULE_INFO_INIT;
	}
#endif /* ZRT_SENSOR_WITHOUT_INIT */

	pr_debug("probe ok ------->imx486\n");

	return 0;
}

static int imx486_remove(struct i2c_client *client)
{
	struct tx_isp_subdev *sd = private_i2c_get_clientdata(client);
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;

	if (info->rst_gpio != -1)
		private_gpio_free(info->rst_gpio);
	if (info->pwdn_gpio != -1)
		private_gpio_free(info->pwdn_gpio);

	private_clk_disable_unprepare(sensor->mclk);
	sd->ioctl = NULL;
	kfree(sensor);

	return 0;
}

static const struct i2c_device_id imx486_id[] = {
	{"imx486", 0},
	{}
};
#ifndef CONFIG_ZERATUL
MODULE_DEVICE_TABLE(i2c, imx486_id);
#endif /* CONFIG_ZERATUL */

static struct i2c_driver imx486_driver = {
	.driver = {
#ifdef CONFIG_ZERATUL
		.owner = NULL,
#else
		.owner = THIS_MODULE,
#endif /* CONFIG_ZERATUL */
		.name = "imx486",
	},
	.probe = imx486_probe,
	.remove = imx486_remove,
	.id_table = imx486_id,
};

#ifndef CONFIG_ZERATUL
static __init int init_imx486(void)
{
	return private_i2c_add_driver(&imx486_driver);
}

static __exit void exit_imx486(void)
{
	private_i2c_del_driver(&imx486_driver);
}

module_init(init_imx486);
module_exit(exit_imx486);
#endif /* CONFIG_ZERATUL */

#ifdef CONFIG_ZERATUL
static int init_first_imx486(void)
{
	zrt_sensor = 1;
	return private_i2c_add_driver(&imx486_driver);
}

static void exit_first_imx486(void)
{
	private_i2c_del_driver(&imx486_driver);
}

struct tx_isp_sensor_fast_attr sensor0 = {
	.name = "imx486",
	.i2c_addr = 0x10,
	.width = 4032,
	.height = 3016,
#ifdef SENSOR_WDR_2_FRAME
	.wdr = 1,
#else
	.wdr = 0,
#endif /* SENSOR_WDR_2_FRAME */
	.init_sensor = init_first_imx486,
	.exit_sensor = exit_first_imx486,
};
#endif /* CONFIG_ZERATUL */

MODULE_DESCRIPTION("A low-level driver for Sony imx486 sensor");
MODULE_LICENSE("GPL");
