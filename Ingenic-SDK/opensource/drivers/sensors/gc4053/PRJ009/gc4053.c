/*
 * gc4053.c
 *
 * Copyright (C) 2024 Ingenic Semiconductor Co., Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * @Settings:
 * sboot        resolution      fps       interface     mode    raw     max_fps        dvdd
 *  0           2560*1440       30        mipi_2lane    linear  10        30           null
 *
 * @I2C addr:0x31 (7-bit), write/read bytes 0x62/0x63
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

#define SENSOR_VERSION "H20260806a"

/* mode: 0表示不同步,不区分主从 1表示主机模式, 2表示从机模式, 3表示中继模式 */
static int sensor_mode = 0;
#ifndef CONFIG_ZERATUL
module_param_named(mode, sensor_mode, int, 0644);
MODULE_PARM_DESC(mode, "sensor global mode parameter");
#endif
// #define SENSOR_TEST

// #define SENSOR_I2C_REG_8BIT   /**< 选择Sensor寄存器地址位宽(8bit/16bit) */
// #define SENSOR_AGAIN_TABLE /**< GC4053 uses direct 16-bit gain writes, gain=64 means 1x. */
// #define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_EXPO
#define SENSOR_MIR_FLIP /**< GC4053 mirror/flip uses 0x022c[1:0] per datasheet. */
// #define SENSOR_HCG
// #define SENSOR_HCG_SHORT

#define SENSOR_CHIP_ID_H (0x40)
#define SENSOR_CHIP_ID_L (0x53)
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MCLK 24000000

#ifdef CONFIG_ZERATUL
#define ZRT_SENSOR_WITHOUT_INIT
static uint8_t zrt_sensor = 0;
#endif

#ifdef SENSOR_WDR_2_FRAME
static int wdr_line = 0;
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

struct tx_isp_sensor_attribute gc4053_attr;

/*
 * The part of driver maybe modify about different sensor and different board.
 */
#define GC4053_SENSOR_GAIN_BASE 64
#define GC4053_ISP_GAIN_BASE 1024
#define GC4053_SENSOR_AGAIN_MAX (255 * GC4053_SENSOR_GAIN_BASE)
#define GC4053_ISP_AGAIN_MAX (255 * GC4053_ISP_GAIN_BASE)

unsigned int gc4053_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	unsigned int isp_again = isp_gain;
	unsigned int reg_again;

	if (isp_again < GC4053_ISP_GAIN_BASE)
		isp_again = GC4053_ISP_GAIN_BASE;
	if (isp_again > GC4053_ISP_AGAIN_MAX)
		isp_again = GC4053_ISP_AGAIN_MAX;

	/* Vendor AEC defines gain=64 as 1x; tx-isp gain is 1024-based. */
	reg_again = (isp_again * GC4053_SENSOR_GAIN_BASE + GC4053_ISP_GAIN_BASE / 2) / GC4053_ISP_GAIN_BASE;
	if (reg_again < GC4053_SENSOR_GAIN_BASE)
		reg_again = GC4053_SENSOR_GAIN_BASE;
	if (reg_again > GC4053_SENSOR_AGAIN_MAX)
		reg_again = GC4053_SENSOR_AGAIN_MAX;

	*sensor_again = reg_again;
	return reg_again * GC4053_ISP_GAIN_BASE / GC4053_SENSOR_GAIN_BASE;
}

#ifdef SENSOR_WDR_2_FRAME
unsigned int gc4053_alloc_again_short(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	return gc4053_alloc_again(isp_gain, shift, sensor_again);
}
#endif /* SENSOR_WDR_2_FRAME */

unsigned int gc4053_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

#ifdef SENSOR_HCG
unsigned int gc4053_alloc_hcg(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg)
{
	return isp_gain;
}
#endif /* SENSOR_HCG */

#ifdef SENSOR_HCG_SHORT
unsigned int gc4053_alloc_hcg_short(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg)
{
	return isp_gain;
}
#endif /* SENSOR_HCG_SHORT */

struct tx_isp_mipi_bus gc4053_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 864,
	.lans = 2,
	.image_twidth = 2560,
	.image_theight = 1440,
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

struct tx_isp_dvp_bus gc4053_dvp = {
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

struct tx_isp_sensor_attribute gc4053_attr = {
	.name = "gc4053",
	.chip_id = 0x4053,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x31,
	.sensor_ctrl.alloc_again = gc4053_alloc_again,
	.sensor_ctrl.alloc_dgain = gc4053_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = gc4053_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct regval_list gc4053_init_regs_2560_1440_30fps_mipi[] = {
	{0x03fe, 0xff},
	{0x03fe, 0x00},
	{0x03fe, 0x10},
	{0x03b0, 0x06},
	{0x0b4d, 0x02},
	{0x0d40, 0x01},
	{0x031c, 0x17},
	{0x03be, 0xff},
	{0x0d12, 0x05},
	{0x0d15, 0x03},
	{0x0d17, 0xa2},
	{0x0d18, 0x24},
	{0x0d19, 0x48},
	{0x03bb, 0xff},
	{0x0d10, 0x06},
	{0x0d10, 0x07},
	{0x0d38, 0x37},
	{0x0d39, 0x06},
	{0x0b4e, 0x77},
	{0x0e0b, 0xe0},
	{0x0e4d, 0x80},
	{0x0e4c, 0x85},
	{0x0e0c, 0x00},
	{0x0e0f, 0x00},
	{0x0b40, 0x68},
	{0x0b43, 0xff},
	{0x0b41, 0x11},
	{0x0d31, 0x05},
	{0x0e34, 0xc3},
	{0x0e35, 0xce},
	{0x0e38, 0x04},
	{0x0b42, 0x01},
	{0x0e49, 0x0c},
	{0x0e50, 0x80},
	{0x0e15, 0x20},
	{0x0e3f, 0x26},
	{0x0e1a, 0x12},
	{0x0e4e, 0x5a},
	{0x0e4f, 0x52},
	{0x0e51, 0x21},
	{0x0e52, 0x21},
	{0x0e53, 0x21},
	{0x0e54, 0x21},
	{0x0e40, 0x1c},
	{0x03bf, 0x08},
	{0x0d30, 0x38},
	{0x0d2f, 0x05},
	{0x0e3d, 0x1f},
	{0x0e55, 0x16},
	{0x0e56, 0xc9},
	{0x0c23, 0x40},
	{0x0e1d, 0x1d},
	{0x0e1f, 0x01},
	{0x0e19, 0x0f},
	{0x0e23, 0x0f},
	{0x0e3b, 0x1c},
	{0x0e3e, 0x1c},
	{0x0485, 0x5a},
	{0x0e37, 0x00},
	{0x0e39, 0x00},
	{0x0b47, 0x01},
	{0x0e72, 0x0e},
	{0x0e73, 0x12},
	{0x0e74, 0x0e},
	{0x0e33, 0x0a},
	{0x0e2f, 0x0b},
	{0x0b45, 0x06},
	{0x03bd, 0x47},
	{0x0151, 0x0a},
	{0x03bf, 0x00},
	{0x0121, 0x01},
	{0x0219, 0xc2},
	{0x0217, 0x82},
	{0x0259, 0x05},
	{0x025a, 0xbc},
	{0x0340, 0x06},
	{0x0341, 0x1a},
	{0x0342, 0x03},
	{0x0343, 0x60},
	{0x0212, 0x1c},
	{0x0213, 0x04},
	{0x0350, 0x1e},
	{0x0346, 0x00},
	{0x0347, 0x00},
	{0x0348, 0x0a},
	{0x0349, 0x08},
	{0x034e, 0x0a},
	{0x034f, 0x28},
	{0x0b0c, 0x00},
	{0x0b0d, 0x03},
	{0x0c14, 0x03},
	{0x0b0e, 0x05},
	{0x0b0f, 0x05},
	{0x0094, 0x0a},
	{0x0095, 0x00},
	{0x0099, 0x04},
	{0x009b, 0x04},
	{0x0002, 0xd0},
	{0x0004, 0x0f},
	{0x0080, 0x02},
	{0x05be, 0x01},
	{0x0038, 0x00},
	{0x0039, 0x00},
	{0x003a, 0x00},
	{0x003b, 0x00},
	{0x0070, 0x40},
	{0x0d04, 0x00},
	{0x0d05, 0x02},
	{0x0202, 0x00},
	{0x0203, 0x10},
	{0x0800, 0x01},
	{0x0810, 0x01},
	{0x0810, 0x00},
	{0x0801, 0xdd},
	{0x0803, 0xc0},
	{0x080b, 0x9a},
	{0x0880, 0x00},
	{0x0881, 0x00},
	{0x0885, 0x00},
	{0x0886, 0x40},
	{0x0885, 0x00},
	{0x0886, 0x59},
	{0x0885, 0x00},
	{0x0886, 0x80},
	{0x0885, 0x00},
	{0x0886, 0xb3},
	{0x0885, 0x01},
	{0x0886, 0x00},
	{0x0885, 0x01},
	{0x0886, 0x66},
	{0x0885, 0x01},
	{0x0886, 0xf4},
	{0x0885, 0x02},
	{0x0886, 0xc8},
	{0x0885, 0x03},
	{0x0886, 0xdf},
	{0x0885, 0x05},
	{0x0886, 0x7a},
	{0x0885, 0x07},
	{0x0886, 0xaa},
	{0x0885, 0x0a},
	{0x0886, 0xd7},
	{0x0885, 0x0e},
	{0x0886, 0xe0},
	{0x0880, 0x00},
	{0x0881, 0x0d},
	{0x0885, 0x0d},
	{0x0886, 0x04},
	{0x0885, 0x0d},
	{0x0886, 0x05},
	{0x0885, 0x0e},
	{0x0886, 0x3b},
	{0x0885, 0x0e},
	{0x0886, 0x3e},
	{0x0885, 0x04},
	{0x0886, 0x36},
	{0x0885, 0x00},
	{0x0886, 0x70},
	{0x0885, 0x00},
	{0x0886, 0x53},
	{0x0885, 0x00},
	{0x0886, 0x52},
	{0x0885, 0x0e},
	{0x0886, 0x0c},
	{0x0885, 0x00},
	{0x0886, 0x52},
	{0x0880, 0x00},
	{0x0881, 0x17},
	{0x0885, 0x02},
	{0x0886, 0x00},
	{0x0885, 0x1c},
	{0x0886, 0x1c},
	{0x0885, 0x40},
	{0x0886, 0x20},
	{0x0885, 0x00},
	{0x0886, 0x50},
	{0x0885, 0x00},
	{0x0886, 0x00},
	{0x0880, 0x00},
	{0x0881, 0x1c},
	{0x0885, 0x03},
	{0x0886, 0x00},
	{0x0885, 0x1d},
	{0x0886, 0x1d},
	{0x0885, 0x40},
	{0x0886, 0x20},
	{0x0885, 0x00},
	{0x0886, 0x50},
	{0x0885, 0x00},
	{0x0886, 0x00},
	{0x0880, 0x00},
	{0x0881, 0x21},
	{0x0885, 0x04},
	{0x0886, 0x00},
	{0x0885, 0x1e},
	{0x0886, 0x1e},
	{0x0885, 0x40},
	{0x0886, 0x20},
	{0x0885, 0x00},
	{0x0886, 0x40},
	{0x0885, 0x00},
	{0x0886, 0x00},
	{0x0880, 0x00},
	{0x0881, 0x26},
	{0x0885, 0x05},
	{0x0886, 0x00},
	{0x0885, 0x1f},
	{0x0886, 0x1f},
	{0x0885, 0x40},
	{0x0886, 0x20},
	{0x0885, 0x00},
	{0x0886, 0x64},
	{0x0885, 0x00},
	{0x0886, 0x80},
	{0x0880, 0x00},
	{0x0881, 0x2b},
	{0x0885, 0x06},
	{0x0886, 0x00},
	{0x0885, 0x20},
	{0x0886, 0x20},
	{0x0885, 0x40},
	{0x0886, 0x20},
	{0x0885, 0x00},
	{0x0886, 0x64},
	{0x0885, 0x00},
	{0x0886, 0x80},
	{0x0880, 0x00},
	{0x0881, 0x30},
	{0x0885, 0x07},
	{0x0886, 0x00},
	{0x0885, 0x20},
	{0x0886, 0x20},
	{0x0885, 0x40},
	{0x0886, 0x20},
	{0x0885, 0x00},
	{0x0886, 0x59},
	{0x0885, 0x00},
	{0x0886, 0x80},
	{0x0880, 0x00},
	{0x0881, 0x35},
	{0x0885, 0x97},
	{0x0886, 0x04},
	{0x0885, 0x21},
	{0x0886, 0x21},
	{0x0885, 0x40},
	{0x0886, 0x20},
	{0x0885, 0x00},
	{0x0886, 0x6b},
	{0x0885, 0x00},
	{0x0886, 0x80},
	{0x0880, 0x00},
	{0x0881, 0x3a},
	{0x0885, 0x07},
	{0x0886, 0x08},
	{0x0885, 0x22},
	{0x0886, 0x22},
	{0x0885, 0x40},
	{0x0886, 0x20},
	{0x0885, 0x00},
	{0x0886, 0x43},
	{0x0885, 0x00},
	{0x0886, 0x80},
	{0x0880, 0x00},
	{0x0881, 0x3f},
	{0x0885, 0x4f},
	{0x0886, 0x0a},
	{0x0885, 0x22},
	{0x0886, 0x22},
	{0x0885, 0x40},
	{0x0886, 0x20},
	{0x0885, 0x00},
	{0x0886, 0x44},
	{0x0885, 0x00},
	{0x0886, 0x80},
	{0x0880, 0x00},
	{0x0881, 0x44},
	{0x0885, 0x07},
	{0x0886, 0x0c},
	{0x0885, 0x23},
	{0x0886, 0x23},
	{0x0885, 0x40},
	{0x0886, 0x30},
	{0x0885, 0x00},
	{0x0886, 0x48},
	{0x0885, 0x00},
	{0x0886, 0x80},
	{0x0880, 0x00},
	{0x0881, 0x49},
	{0x0885, 0x2f},
	{0x0886, 0x0d},
	{0x0885, 0x24},
	{0x0886, 0x24},
	{0x0885, 0x3f},
	{0x0886, 0x30},
	{0x0885, 0x00},
	{0x0886, 0x4a},
	{0x0885, 0x00},
	{0x0886, 0x80},
	{0x0880, 0x00},
	{0x0881, 0x4e},
	{0x0885, 0x07},
	{0x0886, 0x0e},
	{0x0885, 0x24},
	{0x0886, 0x24},
	{0x0885, 0x3f},
	{0x0886, 0x40},
	{0x0885, 0x00},
	{0x0886, 0x30},
	{0x0885, 0x00},
	{0x0886, 0x80},
	{0x0880, 0x00},
	{0x0881, 0x53},
	{0x0885, 0x97},
	{0x0886, 0x0e},
	{0x0885, 0x24},
	{0x0886, 0x24},
	{0x0885, 0x3e},
	{0x0886, 0x60},
	{0x0885, 0x10},
	{0x0886, 0x30},
	{0x0885, 0x10},
	{0x0886, 0x80},
	{0x080c, 0x41},
	{0x0803, 0xc1},
	{0x0807, 0x00},
	{0x0808, 0x40},
	{0x021a, 0x10},
	{0x0476, 0x01},
	{0x0438, 0x3c},
	{0x0439, 0x3c},
	{0x044c, 0x7c},
	{0x044d, 0x7c},
	{0x044e, 0x7c},
	{0x044f, 0x7c},
	{0x0443, 0x02},
	{0x0448, 0x04},
	{0x0449, 0x04},
	{0x044a, 0x04},
	{0x044b, 0x04},
	{0x0436, 0x70},
	{0x043a, 0x03},
	{0x043b, 0x03},
	{0x0434, 0x40},
	{0x0437, 0x03},
	{0x0431, 0xa0},
	{0x045c, 0x08},
	{0x0004, 0x0f},
	{0x0052, 0x00},
	{0x0053, 0x50},
	{0x0055, 0x24},
	{0x0040, 0x24},
	{0x0043, 0x76},
	{0x0044, 0x69},
	{0x0045, 0x58},
	{0x0046, 0x57},
	{0x0047, 0x36},
	{0x0049, 0xc1},
	{0x0072, 0x89},
	{0x0073, 0x85},
	{0x0c20, 0x05},
	{0x0c1d, 0x02},
	{0x0c1e, 0xa5},
	{0x0c1f, 0xb4},
	{0x0c1b, 0x00},
	{0x0c1c, 0x80},
	{0x0a67, 0x80},
	{0x0a58, 0x0c},
	{0x0a59, 0x0c},
	{0x0a53, 0x04},
	{0x0a74, 0x0c},
	{0x0a68, 0x08},
	{0x0a6f, 0x08},
	{0x0a4e, 0x00},
	{0x0a4f, 0x00},
	{0x031c, 0x1f},
	{0x05be, 0x00},
	{0x05a9, 0x01},
	{0x002e, 0x00},
	{0x0a90, 0x83},
	{0x0aac, 0x00},
	{0x0aad, 0xe0},
	{0x0ac3, 0x02},
	{0x0028, 0x0a},
	{0x0029, 0x08},
	{0x002a, 0x05},
	{0x002b, 0xa8},
	{0x0a94, 0x80},
	{SENSOR_REG_DELAY, 20},
	{0x05be, 0x01},
	{0x0080, 0x02},
	{0x0020, 0xc0},
	{0x0261, 0x13},
	{SENSOR_REG_END, 0x00},
};

/*
 * the order of the gc4053_win_sizes is [full_resolution, preview_resolution].
 */
static struct tx_isp_sensor_win_setting gc4053_win_sizes[] = {
	{
		.width = 2560,
		.height = 1440,
		.fps = 30 << 16 | 1,
		.mbus_code = TISP_VI_FMT_SGRBG10_1X10,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs = gc4053_init_regs_2560_1440_30fps_mipi,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &gc4053_win_sizes[0];

/*
 * the part of driver was fixed.
 */

static struct regval_list gc4053_stream_on_mipi[] = {
	{0x0100, 0x03},
	{0x010a, 0x01},
	{0x010b, 0x01},
	{0x010c, 0x2b},
	{0x010d, 0x0c},
	{0x010e, 0x80},
	{0x0102, 0x10},
	{0x0141, 0x06},
	{0x0142, 0x05},
	{0x0143, 0x16},
	{0x0144, 0x02},
	{0x0145, 0x1c},
	{0x0146, 0x08},
	{0x0147, 0x08},
	{0x0149, 0x06},
	{0x014a, 0x08},
	{0x014b, 0x07},
	{0x0320, 0x13},
	{0x0327, 0x46},
	{0x0336, 0x01},
	{0x0336, 0x00},
	{0x03fe, 0x00},
	{SENSOR_REG_END, 0x00},
};

static struct regval_list gc4053_stream_off_mipi[] = {
	{0x0100, 0x00},
	{SENSOR_REG_END, 0x00},
};

#ifdef SENSOR_I2C_REG_16BIT

int gc4053_read(struct tx_isp_subdev *sd, uint16_t reg,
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

int gc4053_write(struct tx_isp_subdev *sd, uint16_t reg,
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

static int gc4053_write_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = gc4053_write(sd, vals->reg_num, vals->value);
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif /* SENSOR_I2C_REG_16BIT */

static const char *gc4053_get_divisible_clk_name(struct device *dev, int mclk)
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

static int gc4053_clk_set(struct tx_isp_subdev *sd, struct clk *sclka, int mclk)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	const char *parent_name = NULL;
	struct clk *parent = NULL;
	unsigned long rate;
	int ret = ISP_SUCCESS;

	rate = clk_get_rate(sensor->mclk);
	if (((rate / 1000) % (mclk / 1000)) != 0) {
		parent_name = gc4053_get_divisible_clk_name(&client->dev, mclk);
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

static int gc4053_attr_set(struct tx_isp_subdev *sd, struct tx_isp_sensor_win_setting *wise)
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

	//
	return ret;
}

static int gc4053_setting_select(struct tx_isp_subdev *sd, int deboot)
{
	int ret = ISP_SUCCESS;

	switch (deboot) {
		case 0:
			wsize = &gc4053_win_sizes[0];
			gc4053_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

			gc4053_attr.again.value = GC4053_ISP_GAIN_BASE;
			gc4053_attr.again.max = GC4053_ISP_AGAIN_MAX;
			gc4053_attr.again.min = GC4053_ISP_GAIN_BASE;
			gc4053_attr.again.apply_delay = 2;
			gc4053_attr.dgain.value = GC4053_ISP_GAIN_BASE;
			gc4053_attr.dgain.max = GC4053_ISP_GAIN_BASE;
			gc4053_attr.dgain.min = GC4053_ISP_GAIN_BASE;

			gc4053_attr.integration_time.value = 0x10;
			gc4053_attr.integration_time.max = 1562 - 8;
			gc4053_attr.integration_time.min = 2;
			gc4053_attr.integration_time.apply_delay = 2;

			gc4053_attr.total_width = 864;
			gc4053_attr.total_height = 1562;

			gc4053_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_WDR_2_FRAME
			gc4053_attr.wdr_cache = wdr_line * gc4053_attr.total_width;
#endif /* SENSOR_WDR_2_FRAME */

			memcpy((void *)(&(gc4053_attr.mipi)), (void *)(&gc4053_mipi_linear), sizeof(gc4053_attr.mipi));
			break;
		default:
			ISP_ERROR("Have no this Setting Source!!!\n");
			break;
	}

	return ret;
}

static int gc4053_attr_check(struct tx_isp_subdev *sd)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	struct clk *sclka;
	int ret = ISP_SUCCESS;

	gc4053_setting_select(sd, info->default_boot);

	switch (info->video_interface) {
		case TISP_SENSOR_VI_MIPI_CSI0:
			gc4053_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
			gc4053_attr.mipi.index = 0;
			break;
		case TISP_SENSOR_VI_MIPI_CSI1:
			gc4053_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
			gc4053_attr.mipi.index = 1;
			break;
		case TISP_SENSOR_VI_DVP:
			gc4053_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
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

		ret = gc4053_clk_set(sd, sclka, SENSOR_MCLK);
		if (ret) {
			ISP_ERROR("MCLK configuration failed!!!\n");
		}
	}

	sensor->video.mbus.code = wsize->mbus_code;
	sensor->video.fps.value = wsize->fps;
	sensor->video.fps.max = wsize->fps;
	sensor->video.fps.apply_delay = 1;
	gc4053_attr_set(sd, wsize);
	sensor->priv = wsize;

	return 0;

err_get_mclk:
	return -1;
}

static int gc4053_detect(struct tx_isp_subdev *sd, unsigned int *ident)
{
	unsigned char v;
	int ret;

	ret = gc4053_read(sd, 0x03f0, &v);
	pr_debug("-----%s: %d ret = %d, v = 0x%02x\n", __func__, __LINE__, ret, v);
	if (ret < 0)
		return ret;
	if (v != SENSOR_CHIP_ID_H)
		return -ENODEV;
	*ident = v;

	ret = gc4053_read(sd, 0x03f1, &v);
	pr_debug("-----%s: %d ret = %d, v = 0x%02x\n", __func__, __LINE__, ret, v);
	if (ret < 0)
		return ret;
	if (v != SENSOR_CHIP_ID_L)
		return -ENODEV;
	*ident = (*ident << 8) | v;

	return 0;
}

static int gc4053_g_chip_ident(struct tx_isp_subdev *sd,
							   struct tx_isp_chip_ident *chip)
{
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	unsigned int ident = 0;
	int ret = ISP_SUCCESS;

	gc4053_attr_check(sd);
	if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
		if (info->rst_gpio != -1) {
			ret = private_gpio_request(info->rst_gpio, "gc4053_reset");
			if (!ret) {
#if defined(CONFIG_PLATFORM_PRJ009_ATLAS) || defined(CONFIG_DT_ATLAS_PRJ009) || defined(CONFIG_DT_PRJ009_ATLAS)
				private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_LOW);
				private_msleep(10);
				private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_HIGH);
				private_msleep(20);
				private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_LOW);
				private_msleep(10);
#else
				private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_HIGH);
				private_msleep(10);
				private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_LOW);
				private_msleep(20);
				private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_HIGH);
				private_msleep(10);
#endif
			} else {
				ISP_ERROR("gpio requrest fail %d\n", info->rst_gpio);
			}
		}
		if (info->pwdn_gpio != -1) {
			ret = private_gpio_request(info->pwdn_gpio, "gc4053_pwdn");
			if (!ret) {
				private_gpio_direction_output(info->pwdn_gpio, 1);
				private_msleep(10);
				private_gpio_direction_output(info->pwdn_gpio, 0);
				private_msleep(10);
				private_gpio_direction_output(info->pwdn_gpio, 1);
				private_msleep(10);
			} else {
				ISP_ERROR("gpio requrest fail %d\n", info->pwdn_gpio);
			}
		}
		ret = gc4053_detect(sd, &ident);
		if (ret) {
			ISP_ERROR("chip found @ 0x%x (%s) is not an gc4053 chip.\n",
					  client->addr, client->adapter->name);
			return ret;
		}
	}

	ISP_WARNING("===================================================\n");
	ISP_WARNING("Template version is %s\n", TVERSION);
	ISP_WARNING("Sensor driver version is %s\n", SENSOR_VERSION);
	ISP_WARNING("Sensor name is %s\n", gc4053_attr.name);
	ISP_WARNING("Sensor chip found @ 0x%02x (%s)\n", client->addr, client->adapter->name);
	ISP_WARNING("Sensor video interface is %d\n", info->video_interface);
	ISP_WARNING("Sensor default boot is [%d-->%dx%d@(%d/%d)fps]\n",
				info->default_boot, wsize->width, wsize->height, wsize->fps >> 16, wsize->fps & 0xffff);
	ISP_WARNING("===================================================\n");

	if (chip) {
		memcpy(chip->name, "gc4053", sizeof("gc4053"));
		chip->ident = ident;
		chip->revision = SENSOR_VERSION;
	}

	if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
		ret = gc4053_write_array(sd, wsize->regs);
		if (ret)
			return ret;
		sensor->video.state = TX_ISP_MODULE_INFO_INIT;
	}

	return 0;
}

static int __maybe_unused gc4053_reset(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	return 0;
}

static int __maybe_unused gc4053_init(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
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
		ret = gc4053_attr_set(sd, wsize);
		sensor->video.state = TX_ISP_MODULE_INFO_DEINIT;
	}

	return ret;
}

static int gc4053_g_register(struct tx_isp_subdev *sd, struct tx_isp_dbg_register *reg)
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
	ret = gc4053_read(sd, reg->reg & 0xffff, &val);
	reg->val = val;
	reg->size = 2;

	return ret;
}

static int gc4053_s_register(struct tx_isp_subdev *sd, const struct tx_isp_dbg_register *reg)
{
	int len = 0;

	len = strlen(sd->chip.name);
	if (len && strncmp(sd->chip.name, reg->name, len)) {
		return -EINVAL;
	}
	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;
	gc4053_write(sd, reg->reg & 0xffff, reg->val & 0xff);

	return 0;
}

static int gc4053_s_stream(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	int ret = ISP_SUCCESS;

	if (init->enable) {
		if (sensor->video.state == TX_ISP_MODULE_INFO_INIT) {
			ret = gc4053_write_array(sd, gc4053_stream_on_mipi);
			sensor->video.state = TX_ISP_MODULE_INFO_BUSY;
			pr_debug("gc4053 stream on\n");
		}

	} else {
		if (sensor->video.state > TX_ISP_MODULE_INFO_SLAKE) {
			ret = gc4053_write_array(sd, gc4053_stream_off_mipi);
			sensor->video.state = TX_ISP_MODULE_INFO_INIT;
			pr_debug("gc4053 stream off\n");
		}
	}

	return ret;
}

#ifndef SENSOR_TEST
#ifdef SENSOR_EXPO
static int gc4053_set_expo(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;
	int it = value & 0xffff;
	int again = (value & 0xffff0000) >> 16;

	if (again < GC4053_SENSOR_GAIN_BASE)
		again = GC4053_SENSOR_GAIN_BASE;
	if (again > GC4053_SENSOR_AGAIN_MAX)
		again = GC4053_SENSOR_AGAIN_MAX;

	ret = gc4053_write(sd, 0x0202, (it >> 8) & 0xff);
	ret += gc4053_write(sd, 0x0203, it & 0xff);
	ret += gc4053_write(sd, 0x0807, (again >> 8) & 0xff);
	ret += gc4053_write(sd, 0x0808, again & 0xff);

	return ret;
}
#else
static int gc4053_set_integration_time(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	ret = gc4053_write(sd, 0x0202, (value >> 8) & 0xff);
	ret += gc4053_write(sd, 0x0203, value & 0xff);

	return ret;
}

static int gc4053_set_analog_gain(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	if (value < GC4053_SENSOR_GAIN_BASE)
		value = GC4053_SENSOR_GAIN_BASE;
	if (value > GC4053_SENSOR_AGAIN_MAX)
		value = GC4053_SENSOR_AGAIN_MAX;

	ret = gc4053_write(sd, 0x0807, (value >> 8) & 0xff);
	ret += gc4053_write(sd, 0x0808, value & 0xff);

	return ret;
}
#endif /* SENSOR_EXPO */

static int gc4053_set_digital_gain(struct tx_isp_subdev *sd, int value)
{
	return 0;
}

static int gc4053_get_black_pedestal(struct tx_isp_subdev *sd, int value)
{
	return 0;
}

static int gc4053_set_mode(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	if (wsize) {
		ret = gc4053_attr_set(sd, wsize);
	}

	return ret;
}

static int gc4053_set_fps(struct tx_isp_subdev *sd, int fps)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	unsigned int sclk = 864 * 1562 * 30;
	unsigned int hts = 0;
	unsigned int vts = 0;
	unsigned char val = 0;
	unsigned int newformat = 0;
	unsigned int max_fps = 30;
	int ret = ISP_SUCCESS;

	if ((fps & 0xffff) == 0) {
		ISP_ERROR("err: gc4053 fps denominator is 0\n");
		return -1;
	}

	newformat = (((fps >> 16) / (fps & 0xffff)) << 8) +
				((((fps >> 16) % (fps & 0xffff)) << 8) / (fps & 0xffff));
	if (newformat > (max_fps << 8) || newformat < (SENSOR_OUTPUT_MIN_FPS << 8)) {
		ISP_ERROR("warn: fps(%d/%d) no in range\n", fps >> 16, fps & 0xffff);
		return -1;
	}

	ret += gc4053_read(sd, 0x0342, &val);
	hts = (val & 0x0f) << 8;
	val = 0;
	ret += gc4053_read(sd, 0x0343, &val);
	hts |= val;
	if (ret != ISP_SUCCESS) {
		ISP_ERROR("err: gc4053 read hts err\n");
		return ret;
	}
	if (hts == 0) {
		ISP_ERROR("err: gc4053 hts is 0\n");
		return -1;
	}

	vts = sclk * (fps & 0xffff) / hts / (fps >> 16);

	ret = gc4053_write(sd, 0x0340, (unsigned char)((vts >> 8) & 0x3f));
	ret += gc4053_write(sd, 0x0341, (unsigned char)(vts & 0xff));
	if (ret != ISP_SUCCESS) {
		ISP_ERROR("err: gc4053 write vts err\n");
		return ret;
	}

	sensor->video.fps.value = fps;
	sensor->video.attr->total_height = vts;
	sensor->video.attr->integration_time.max = vts - 8;

	return ret;
}

static int gc4053_set_hvflip(struct tx_isp_subdev *sd, void *arg)
{
#ifdef SENSOR_MIR_FLIP
	struct tx_isp_hvflip_par *par = (struct tx_isp_hvflip_par *)arg;
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
	int ret = ISP_SUCCESS;
	unsigned int mbus_code = wsize->mbus_code;
	unsigned char val = 0;
	unsigned char hv = 0;

	par->drop_frame = 0;
	par->reset = 0;

	/* Datasheet: 0x022c[1:0], bit0 mirror, bit1 flip. */
	switch (par->hvflip) {
	case TX_ISP_SENSOR_HVFLIP_NOMAL:
		hv = 0x00;
		mbus_code = TISP_VI_FMT_SGRBG10_1X10;
		break;
	case TX_ISP_SENSOR_HVFLIP_HFLIP:
		hv = 0x01;
		mbus_code = TISP_VI_FMT_SRGGB10_1X10;
		break;
	case TX_ISP_SENSOR_HVFLIP_VFLIP:
		hv = 0x02;
		mbus_code = TISP_VI_FMT_SBGGR10_1X10;
		break;
	case TX_ISP_SENSOR_HVFLIP_HVFLIP:
		hv = 0x03;
		mbus_code = TISP_VI_FMT_SGBRG10_1X10;
		break;
	default:
		return -EINVAL;
	}

	ret = gc4053_read(sd, 0x022c, &val);
	if (ret != ISP_SUCCESS) {
		ISP_ERROR("err: gc4053 read mirror/flip register err\n");
		return ret;
	}

	val = (val & 0xfc) | hv;
	ret = gc4053_write(sd, 0x022c, val);
	if (ret != ISP_SUCCESS) {
		ISP_ERROR("err: gc4053 write mirror/flip register err\n");
		return ret;
	}

	/* GC4053 changes Bayer first pixel with 0x022c[1:0]. */
	sensor->video.hvflip_mode = par->hvflip;
	sensor->video.mbus.code = mbus_code;
	sensor->video.mbus_change = 1;

	return ret;
#else
	return -1;
#endif /* SENSOR_MIR_FLIP */
}

#ifdef SENSOR_WDR_2_FRAME
#ifdef SENSOR_EXPO
static int gc4053_set_expo_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	return -1;

	return ret;
}
#else
static int gc4053_set_analog_gain_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	return -1;

	return ret;
}

static int gc4053_set_integration_time_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	return -1;

	return ret;
}
#endif /* SENSOR_EXPO */

static int gc4053_set_wdr_stop(struct tx_isp_subdev *sd, void *arg)
{
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	struct tx_isp_wdr_par *par = (struct tx_isp_wdr_par *)arg;
	int ret = ISP_SUCCESS;

	ret = gc4053_write_array(sd, gc4053_stream_off_mipi);
	if (par->wdr_en == 1) {
		if (par->boot == -1) {
			info->default_boot = 1;
		}
		gc4053_setting_select(sd, 1);
		gc4053_attr_set(sd, wsize);
	} else if (par->wdr_en == 0) {
		if (par->boot == -1) {
			info->default_boot = 0;
		}
		gc4053_setting_select(sd, 0);
		gc4053_attr_set(sd, wsize);
	} else {
		ISP_ERROR("Can not support this data type!!!");
		return -1;
	}

	return 0;
}

static int gc4053_set_wdr(struct tx_isp_subdev *sd, void *arg)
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

	ret = gc4053_write_array(sd, wsize->regs);
	ret = gc4053_write_array(sd, gc4053_stream_on_mipi);

	return 0;
}
#endif /* SENSOR_WDR_2_FRAME */

static int gc4053_subdev_sensor_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
{
	long ret = 0;
	struct tx_isp_cmd_argdata *sensor_val = arg;

	switch (cmd) {
#ifdef SENSOR_EXPO
		case TX_ISP_IOCTL_SENSOR_EXPO:
			if (arg)
				ret = gc4053_set_expo(sd, sensor_val->value);
			break;
#else
		case TX_ISP_IOCTL_SENSOR_INT_TIME:
			if (arg)
				ret = gc4053_set_integration_time(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_AGAIN:
			if (arg)
				ret = gc4053_set_analog_gain(sd, sensor_val->value);
			break;
#endif /* SENSOR_EXPO */
		case TX_ISP_IOCTL_SENSOR_DGAIN:
			if (arg)
				ret = gc4053_set_digital_gain(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_BLACK_LEVEL:
			if (arg)
				ret = gc4053_get_black_pedestal(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_RESIZE:
			if (arg)
				ret = gc4053_set_mode(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_PREPARE_CHANGE:
			if (arg)
				ret = gc4053_write_array(sd, gc4053_stream_off_mipi);
			break;
		case TX_ISP_IOCTL_SENSOR_FINISH_CHANGE:
			if (arg)
				ret = gc4053_write_array(sd, gc4053_stream_on_mipi);
			break;
		case TX_ISP_IOCTL_SENSOR_FPS:
			if (arg)
				ret = gc4053_set_fps(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_HVFLIP:
			if (arg)
				ret = gc4053_set_hvflip(sd, (void *)sensor_val->value);
			break;
#ifdef SENSOR_WDR_2_FRAME
#ifdef SENSOR_EXPO
		case TX_ISP_IOCTL_SENSOR_EXPO_SHORT:
			if (arg)
				ret = gc4053_set_expo_short(sd, sensor_val->value);
			break;
#else
		case TX_ISP_IOCTL_SENSOR_INT_TIME_SHORT:
			if (arg)
				ret = gc4053_set_integration_time_short(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_AGAIN_SHORT:
			if (arg)
				ret = gc4053_set_analog_gain_short(sd, sensor_val->value);
			break;
#endif /* SENSOR_EXPO */
		case TX_ISP_IOCTL_SENSOR_WDR:
			if (arg)
				ret = gc4053_set_wdr(sd, (void *)sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_WDR_STOP:
			if (arg)
				ret = gc4053_set_wdr_stop(sd, (void *)sensor_val->value);
			break;
#endif /* SENSOR_WDR_2_FRAME */
		default:
			break;
	}

	return ret;
}

static int gc4053_subdev_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
{
	long ret = 0;

	if (IS_ERR_OR_NULL(sd)) {
		ISP_ERROR("[%d]The pointer is invalid!\n", __LINE__);
		return -EINVAL;
	}
	switch (cmd) {
		case TX_ISP_IOCTL_SENSOR_REGISTER:
			if (arg)
				ret = gc4053_g_chip_ident(sd, (struct tx_isp_chip_ident *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_G_REGISTER:
			if (arg)
				ret = gc4053_g_register(sd, (struct tx_isp_dbg_register *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_S_REGISTER:
			if (arg)
				ret = gc4053_s_register(sd, (const struct tx_isp_dbg_register *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_STREAM:
			if (arg)
				ret = gc4053_s_stream(sd, (struct tx_isp_cmd_argdata *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_RELEASE:
			sd_to_sensor_device(sd)->video.state = TX_ISP_MODULE_INFO_DEINIT;
			break;
		default:
			ret = gc4053_subdev_sensor_ioctl(sd, cmd, arg);
			break;
	}

	return ret;
}
#endif /* SENSOR_TEST */

static int gc4053_probe(struct i2c_client *client,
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
	sensor->video.attr = &gc4053_attr;
	sensor->video.state = TX_ISP_MODULE_INFO_SLAKE;
	sensor->dev = &client->dev;
	sd->ioctl = gc4053_subdev_ioctl;
	tx_isp_set_subdevdata(sd, client);
	tx_isp_set_subdev_hostdata(sd, sensor);
	private_i2c_set_clientdata(client, sd);
#ifdef ZRT_SENSOR_WITHOUT_INIT
	if (zrt_sensor == 1) {
		zrt_sensor = 0;
		sensor->video.state = TX_ISP_MODULE_INFO_INIT;
	}
#endif /* ZRT_SENSOR_WITHOUT_INIT */

	pr_debug("probe ok ------->gc4053\n");

	return 0;
}

static int gc4053_remove(struct i2c_client *client)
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

static const struct i2c_device_id gc4053_id[] = {
	{"gc4053", 0},
	{}};
#ifndef CONFIG_ZERATUL
MODULE_DEVICE_TABLE(i2c, gc4053_id);
#endif /* CONFIG_ZERATUL */

static struct i2c_driver gc4053_driver = {
	.driver = {
#ifdef CONFIG_ZERATUL
		.owner = NULL,
#else
		.owner = THIS_MODULE,
#endif /* CONFIG_ZERATUL */
		.name = "gc4053",
	},
	.probe = gc4053_probe,
	.remove = gc4053_remove,
	.id_table = gc4053_id,
};

#ifndef CONFIG_ZERATUL
static __init int init_gc4053(void)
{
	return private_i2c_add_driver(&gc4053_driver);
}

static __exit void exit_gc4053(void)
{
	private_i2c_del_driver(&gc4053_driver);
}

module_init(init_gc4053);
module_exit(exit_gc4053);
#endif /* CONFIG_ZERATUL */

#ifdef CONFIG_ZERATUL
static int init_first_gc4053(void)
{
	zrt_sensor = 1;
	return private_i2c_add_driver(&gc4053_driver);
}

static void exit_first_gc4053(void)
{
	private_i2c_del_driver(&gc4053_driver);
}

struct tx_isp_sensor_fast_attr sensor0 = {
	.name = "gc4053",
	.i2c_addr = 0x31,
	.width = 2560,
	.height = 1440,
#ifdef SENSOR_WDR_2_FRAME
	.wdr = 1,
#else
	.wdr = 0,
#endif /* SENSOR_WDR_2_FRAME */
	.init_sensor = init_first_gc4053,
	.exit_sensor = exit_first_gc4053};
#endif /* CONFIG_ZERATUL */

MODULE_DESCRIPTION("A low-level driver for gc4053 sensor");
MODULE_LICENSE("GPL");
