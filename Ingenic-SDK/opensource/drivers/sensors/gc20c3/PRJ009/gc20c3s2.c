/*
 * gc20c3s2.c
 *
 * Copyright (C) 2024 Ingenic Semiconductor Co., Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * @Settings:
 * sboot        resolution      fps       interface     mode    raw     max_fps		dvdd
 *   0          1920*1080       15        mipi 2lane    Linear  10      15  		null
 *
 * @I2C addr:0x31
 *
 * @FSync:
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

#define TVERSION "V20260625a"
#define SENSOR_VERSION "H20260625a"

// #define SENSOR_TEST
// #define SENSOR_SLAVE
// #define SENSOR_PM
#define TX_SENSOR_RST_GPIO_HIGH 1
#define TX_SENSOR_RST_GPIO_LOW 0

// #define SENSOR_I2C_REG_8BIT   /**< 选择Sensor寄存器地址位宽(8bit/16bit) */
#define SENSOR_AGAIN_TABLE /**< 选择Sensor AGain匹配方式(AGain表/非AGain表) */
// #define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_EXPO
#define SENSOR_MIR_FLIP /**< 镜像翻转功能开关 */
// #define SENSOR_HCG
// #define SENSOR_HCG_SHORT

#define SENSOR_CHIP_ID_H (0x20)
#define SENSOR_CHIP_ID_L1 (0x03)
#define SENSOR_CHIP_ID_L2 (0xC3)
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MCLK 24000000

#ifdef CONFIG_ZERATUL
#define ZRT_SENSOR_WITHOUT_INIT
static uint8_t zrt_sensor = 0;
#endif

/*
 * FSYNC role mode for T32Pro multi-camera debug:
 * 0: disabled, 1: master, 2: slave/reserved.
 * GC20C3S2 dedicated FSYNC register table is not available yet, so this
 * parameter is accepted for loader/config compatibility and the fsync
 * callback only logs the selected role for now.
 */
static int sensor_mode = 0;
module_param_named(mode, sensor_mode, int, 0644);
MODULE_PARM_DESC(mode, "sensor global fsync mode: 0=disable, 1=master, 2=slave/reserved");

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

struct tx_isp_sensor_attribute gc20c3s2_attr;

/*
 * The part of driver maybe modify about different sensor and different board.
 */
#ifdef SENSOR_AGAIN_TABLE
struct again_lut {
	unsigned int index;
	unsigned int reg0d04;
	unsigned int reg0d05;
	unsigned int reg0e36;
	unsigned int reg0e39;
	unsigned int reg04a8;
	unsigned int reg04a9;
	unsigned int reg0052;
	unsigned int gain;
};

/*
 * GC20C3S2 AEC linear gain table from vendor release_AEC_v2.0.0.
 * gain uses PRJ009/GC5603 style 1024-based linear scale.
 * Vendor gainLevelTable is 64-based, so multiply by 16 here.
 */
struct again_lut gc20c3s2_again_lut[] = {
	/*index 0d04 0d05 0e36 0e39 04a8 04a9 0052 gain*/
	{0x00, 0x00, 0x01, 0x15, 0x15, 0x01, 0x00, 0x64, 1024}, /* X1.00 */
	{0x01, 0x00, 0x02, 0x15, 0x15, 0x01, 0x1b, 0x64, 1456}, /* X1.43 */
	{0x02, 0x00, 0x03, 0x16, 0x16, 0x02, 0x00, 0x64, 2048}, /* X2.01 */
	{0x03, 0x00, 0x04, 0x17, 0x17, 0x02, 0x37, 0x64, 2928}, /* X2.87 */
	{0x04, 0x00, 0x05, 0x17, 0x17, 0x04, 0x02, 0x84, 4112}, /* X4.03 */
	{0x05, 0x00, 0x06, 0x18, 0x18, 0x05, 0x32, 0x84, 5920}, /* X5.79 */
	{0x06, 0x00, 0x07, 0x19, 0x19, 0x08, 0x05, 0x84, 8272}, /* X8.09 */
	{0x07, 0x04, 0x97, 0x1a, 0x1a, 0x0b, 0x10, 0x84, 11520}, /* X11.25 */
	{0x08, 0x08, 0x07, 0x1b, 0x1b, 0x10, 0x04, 0x84, 16448}, /* X16.07 */
	{0x09, 0x0a, 0x4f, 0x1c, 0x1c, 0x16, 0x22, 0x88, 23072}, /* X22.54 */
	{0x0a, 0x0c, 0x07, 0x1d, 0x1d, 0x20, 0x06, 0x88, 32864}, /* X32.10 */
	{0x0b, 0x0d, 0x2f, 0x1e, 0x1e, 0x2d, 0x10, 0x88, 46336}, /* X45.26 */
	{0x0c, 0x0e, 0x07, 0x20, 0x20, 0x3f, 0x23, 0x72, 65072}, /* X63.56 */
};
#endif /* SENSOR_AGAIN_TABLE */

unsigned int gc20c3s2_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
	struct again_lut *lut = gc20c3s2_again_lut;
	unsigned int index = 0;
	unsigned int dgain = 0x400;
	unsigned int actual_gain = 1024;
	unsigned int max_index = ARRAY_SIZE(gc20c3s2_again_lut) - 1;

	if (isp_gain <= lut[0].gain) {
		*sensor_again = (lut[0].index << 12) | dgain;
		return lut[0].gain;
	}

	for (index = 0; index < max_index; index++) {
		if (isp_gain < lut[index + 1].gain)
			break;
	}

	if (index >= max_index && isp_gain >= lut[max_index].gain) {
		index = max_index;
		dgain = 0x400;
		actual_gain = lut[max_index].gain;
	} else {
		dgain = isp_gain * 1024 / lut[index].gain;
		if (dgain < 0x400)
			dgain = 0x400;
		if (dgain > 0xfff)
			dgain = 0xfff;
		actual_gain = lut[index].gain * dgain / 1024;
	}

	/* high 4 bits: analog gain table index, low 12 bits: digital gain */
	*sensor_again = ((lut[index].index & 0xf) << 12) | (dgain & 0xfff);
	return actual_gain;
#else
	/* Non analog gain table */
#endif /* SENSOR_AGAIN_TABLE */
#endif /* SENSOR_TEST */

	return isp_gain;
}

#ifdef SENSOR_WDR_2_FRAME
unsigned int gc20c3s2_alloc_again_short(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
	/* Analog gain table */
	struct again_lut *lut = gc20c3s2_again_lut;
	while (lut->gain <= gc20c3s2_attr.again_short.max) {
		if (isp_gain == 0) {
			*sensor_again = 0;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == gc20c3s2_attr.again_short.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->value;
				return lut->gain;
			}
		}

		lut++;
	}

	...;
#else
	/* Non analog gain table */

	...;
#endif /* SENSOR_AGAIN_TABLE */
#endif /* SENSOR_TEST */

	return isp_gain;
}
#endif /* SENSOR_WDR_2_FRAME */

unsigned int gc20c3s2_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

#ifdef SENSOR_HCG
unsigned int gc20c3s2_alloc_hcg(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg)
{

	return isp_gain;
}
#endif /* SENSOR_HCG */

#ifdef SENSOR_HCG_SHORT
unsigned int gc20c3s2_alloc_hcg_short(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg)
{

	return isp_gain;
}
#endif /* SENSOR_HCG_SHORT */

struct tx_isp_mipi_bus gc20c3s2_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 825,
	.lans = 2,
	.image_twidth = 1920,
	.image_theight = 1080,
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

struct tx_isp_dvp_bus gc20c3s2_dvp = {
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

struct tx_isp_sensor_attribute gc20c3s2_attr = {
	.name = "gc20c3s2",
	.chip_id = 0x2003,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x31,
	.sensor_ctrl.alloc_again = gc20c3s2_alloc_again,
	.sensor_ctrl.alloc_dgain = gc20c3s2_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = gc20c3s2_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct regval_list gc20c3s2_init_regs_1920_1080_15fps_mipi[] = {
	{0x03fe, 0xff},
	{0x03fe, 0x00},
	{0x03fe, 0x10},
	{0x0190, 0x03},
	{0x0b4d, 0x02},
	{0x0d40, 0x01},
	{0x0087, 0x50},
	{0x0209, 0x00},
	{0x03b5, 0x11},
	{0x031c, 0x18},
	{0x03b2, 0x03},
	{0x03bb, 0xff},
	{0x03be, 0xff},
	{0x0d11, 0x0b},
	{0x0d15, 0x00},
	{0x0d12, 0x05},
	{0x0d16, 0x01},
	{0x0d17, 0x13},
	{0x0d10, 0x06},
	{0x0d10, 0x07},
	{0x0d1a, 0x02},
	{0x0d18, 0x22},
	{0x0d19, 0x28},
	{0x0145, 0x0d},
	{0x0144, 0x02},
	{0x0142, 0x07},
	{0x0143, 0x1c},
	{0x0146, 0x08},
	{0x0141, 0x08},
	{0x0149, 0x07},
	{0x014a, 0x0b},
	{0x014b, 0x08},
	{0x0b4e, 0x88},
	{0x0e0c, 0x00},
	{0x0e0f, 0x00},
	{0x0e3a, 0x98},
	{0x0b45, 0x06},
	{0x0b47, 0xf0},
	{0x0d30, 0x06},
	{0x0d2f, 0x05},
	{0x0b40, 0x57},
	{0x0b43, 0x00},
	{0x0b41, 0x0c},
	{0x0d31, 0x03},
	{0x0b4f, 0x00},
	{0x0c23, 0x40},
	{0x0e23, 0x1a},
	{0x0e2a, 0x09},
	{0x0e2b, 0xc9},
	{0x0e41, 0x87},
	{0x0e3b, 0xb5},
	{0x0e3a, 0x15},
	{0x0e37, 0x1f},
	{0x0e0f, 0x00},
	{0x0e13, 0x00},
	{0x03bd, 0x40},
	{0x0d41, 0x00},
	{0x0217, 0x02},
	{0x0213, 0x04},
	{0x0219, 0xc2},
	{0x0259, 0x04},
	{0x025a, 0x5e},
	{0x0211, 0x01},
	{0x0340, 0x0d},
	{0x0341, 0xea},
	{0x0342, 0x02},
	{0x0343, 0x83},
	{0x0212, 0x14},
	{0x0350, 0x06},
	{0x0348, 0x07},
	{0x0349, 0x88},
	{0x034a, 0x04},
	{0x034b, 0x40},
	{0x0347, 0x00},
	{0x0b0c, 0x00},
	{0x0b0d, 0x02},
	{0x0b0e, 0x07},
	{0x0b0f, 0x8a},
	{0x034e, 0x07},
	{0x034f, 0xa8},
	{0x0004, 0x0f},
	{0x0444, 0x00},
	{0x0038, 0x20},
	{0x0039, 0x20},
	{0x003a, 0x20},
	{0x003b, 0x20},
	{0x0492, 0x00},
	{0x0493, 0x00},
	{0x0070, 0x00},
	{0x0094, 0x07},
	{0x0095, 0x80},
	{0x0096, 0x04},
	{0x0097, 0x38},
	{0x0099, 0x04},
	{0x009b, 0x04},
	{0x0438, 0x0f},
	{0x0439, 0xf0},
	{0x021a, 0x10},
	{0x0476, 0x01},
	{0x0430, 0x23},
	{0x0443, 0x02},
	{0x0038, 0x00},
	{0x0039, 0x00},
	{0x003a, 0x00},
	{0x003b, 0x00},
	{0x0070, 0x80},
	{0x0448, 0x0d},
	{0x0449, 0x0d},
	{0x044a, 0x0d},
	{0x044b, 0x0d},
	{0x044c, 0x74},
	{0x044d, 0x74},
	{0x044e, 0x74},
	{0x044f, 0x74},
	{0x0485, 0x68},
	{0x0d38, 0x07},
	{0x0d39, 0x57},
	{0x0e4e, 0xa9},
	{0x0072, 0x09},
	{0x0073, 0x05},
	{0x0c20, 0x09},
	{0x0c1d, 0x02},
	{0x0c1e, 0x2c},
	{0x0c1f, 0xe6},
	{0x0c19, 0x00},
	{0x0c1a, 0x11},
	{0x0c1b, 0x00},
	{0x0c1c, 0x80},
	{0x0261, 0x13},
	{0x0004, 0x0f},
	{0x0040, 0x2c},
	{0x004c, 0x10},
	{0x004d, 0x40},
	{0x004e, 0xc0},
	{0x0043, 0x03},
	{0x0044, 0x11},
	{0x0045, 0x58},
	{0x0046, 0x57},
	{0x0052, 0x84},
	{0x0053, 0xa0},
	{0x0055, 0x20},
	{0x0152, 0x14},
	{0x0100, 0x00},
	{0x031c, 0x1f},
	{0x0336, 0x01},
	{0x0336, 0x00},
	{0x03fe, 0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

/*
 * the order of the gc20c3s2_win_sizes is [full_resolution, preview_resolution].
 */
static struct tx_isp_sensor_win_setting gc20c3s2_win_sizes[] = {
	/* 3840*2880 [0] */
	{
		.width = 1920,
		.height = 1080,
		.fps = 15 << 16 | 1,
		.mbus_code = TISP_VI_FMT_SGRBG10_1X10,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs = gc20c3s2_init_regs_1920_1080_15fps_mipi,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &gc20c3s2_win_sizes[0];

/*
 * the part of driver was fixed.
 */

static struct regval_list gc20c3s2_stream_on_mipi[] = {
	{0x0100, 0x03},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

static struct regval_list gc20c3s2_stream_off_mipi[] = {
	{0x0100, 0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

#ifdef SENSOR_I2C_REG_8BIT
int gc20c3s2_read(struct tx_isp_subdev *sd, unsigned char reg,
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

int gc20c3s2_write(struct tx_isp_subdev *sd, unsigned char reg,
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
static int gc20c3s2_read_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	unsigned char val;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = gc20c3s2_read(sd, vals->reg_num, &val);
			/* ISP_WARNING("{0x%x, 0x%x}\n", vals->reg_num, val); */
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif

static int gc20c3s2_write_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = gc20c3s2_write(sd, vals->reg_num, vals->value);
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif /* SENSOR_I2C_REG_8BIT */

#ifdef SENSOR_I2C_REG_16BIT

int gc20c3s2_read(struct tx_isp_subdev *sd, uint16_t reg,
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

int gc20c3s2_write(struct tx_isp_subdev *sd, uint16_t reg,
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
static int gc20c3s2_read_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	unsigned char val;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = gc20c3s2_read(sd, vals->reg_num, &val);
			if (ret < 0)
				return ret;
		}
		vals++;
	}
	return 0;
}
#endif

static int gc20c3s2_write_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = gc20c3s2_write(sd, vals->reg_num, vals->value);
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif /* SENSOR_I2C_REG_16BIT */

static const char *gc20c3s2_get_divisible_clk_name(struct device *dev, int mclk)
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

static int gc20c3s2_clk_set(struct tx_isp_subdev *sd, struct clk *sclka, int mclk)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	const char *parent_name = NULL;
	struct clk *parent = NULL;
	unsigned long rate;
	int ret = ISP_SUCCESS;

	rate = clk_get_rate(sensor->mclk);
	if (((rate / 1000) % (mclk / 1000)) != 0) {
		parent_name = gc20c3s2_get_divisible_clk_name(&client->dev, mclk);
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
	if (ret)
		ISP_ERROR("[%s %d] Unable to allocate the required MCLK %d !!!\n",
				  __func__, __LINE__, mclk);
	return ret;
}

static int gc20c3s2_attr_set(struct tx_isp_subdev *sd, struct tx_isp_sensor_win_setting *wise)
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

static int gc20c3s2_setting_select(struct tx_isp_subdev *sd, int deboot)
{
	int ret = ISP_SUCCESS;

	switch (deboot) {
		case 0:
			wsize = &gc20c3s2_win_sizes[0];
			gc20c3s2_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

			gc20c3s2_attr.again.value = 1024;
			gc20c3s2_attr.again.max = 65072;
			gc20c3s2_attr.again.min = 1024;
			gc20c3s2_attr.again.apply_delay = 2;

			gc20c3s2_attr.integration_time.value = 0xad0;
			gc20c3s2_attr.integration_time.max = 3564 - 32;
			gc20c3s2_attr.integration_time.min = 8;
			gc20c3s2_attr.integration_time.apply_delay = 2;

			gc20c3s2_attr.total_width = 643;
			gc20c3s2_attr.total_height = 3564;

			gc20c3s2_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
			gc20c3s2_attr.hcg.base_gain = ;
			gc20c3s2_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
			gc20c3s2_attr.again_short.value = ;
			gc20c3s2_attr.again_short.max = ;
			gc20c3s2_attr.again_short.min = ;
			gc20c3s2_attr.again_short.apply_delay = ;

			gc20c3s2_attr.integration_time_short.value = ;
			gc20c3s2_attr.integration_time_short.max = ;
			gc20c3s2_attr.integration_time_short.min = ;
			gc20c3s2_attr.integration_time_short.apply_delay = ;

			gc20c3s2_attr.wdr_cache = wdr_line * gc20c3s2_attr.total_width;

#ifdef SENSOR_HCG
			gc20c3s2_attr.hcg_short.base_gain = ;
			gc20c3s2_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

			memcpy((void *)(&(gc20c3s2_attr.mipi)), (void *)(&gc20c3s2_mipi_linear), sizeof(gc20c3s2_attr.mipi));
			break;
		default:
			ISP_ERROR("Have no this Setting Source!!!\n");
			break;
	}

	return ret;
}

static int gc20c3s2_attr_check(struct tx_isp_subdev *sd)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	struct clk *sclka;
	int ret = ISP_SUCCESS;

	gc20c3s2_setting_select(sd, info->default_boot);

	switch (info->video_interface) {
		case TISP_SENSOR_VI_MIPI_CSI0:
			gc20c3s2_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
			gc20c3s2_attr.mipi.index = 0;
			break;
		case TISP_SENSOR_VI_MIPI_CSI1:
			gc20c3s2_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
			gc20c3s2_attr.mipi.index = 1;
			break;
		case TISP_SENSOR_VI_DVP:
			gc20c3s2_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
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
			case TISP_SENSOR_MCLK2:
				sclka = devm_clk_get(&client->dev, SEN_MCLK);
				sensor->mclk = devm_clk_get(&client->dev, SEN_BCLK);
				set_sensor_mclk_function(2);
				break;
			default:
				ISP_ERROR("Have no this MCLK Source!!!\n");
		}

		if (IS_ERR(sensor->mclk)) {
			ISP_ERROR("Cannot get sensor input clock cgu_cim\n");
			goto err_get_mclk;
		}

		ret = gc20c3s2_clk_set(sd, sclka, SENSOR_MCLK);
		if (ret) {
			ISP_ERROR("MCLK configuration failed!!!\n");
		}
	}

	sensor->video.attr->fsync_attr.call_times = 1;
	sensor->video.mbus.code = wsize->mbus_code;
	sensor->video.fps.value = wsize->fps;
	sensor->video.fps.max = wsize->fps;
	sensor->video.fps.apply_delay = 1;
	gc20c3s2_attr_set(sd, wsize);
	sensor->priv = wsize;

	return 0;

err_get_mclk:
	return -1;
}

static int gc20c3s2_detect(struct tx_isp_subdev *sd, unsigned int *ident)
{
	unsigned char v;
	int ret;

	ret = gc20c3s2_read(sd, 0x03f0, &v);
	pr_debug("-----%s: %d ret = %d, v = 0x%02x\n", __func__, __LINE__, ret, v);
	if (ret < 0)
		return ret;
	if (v != SENSOR_CHIP_ID_H)
		return -ENODEV;
	*ident = v;

	ret = gc20c3s2_read(sd, 0x03f1, &v);
	pr_debug("-----%s: %d ret = %d, v = 0x%02x\n", __func__, __LINE__, ret, v);
	if (ret < 0)
		return ret;

	if (v != SENSOR_CHIP_ID_L1 && v != SENSOR_CHIP_ID_L2)
		return -ENODEV;
	*ident = (*ident << 8) | v;

	return 0;
}

static int gc20c3s2_g_chip_ident(struct tx_isp_subdev *sd,
								 struct tx_isp_chip_ident *chip)
{
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	unsigned int ident = 0;
	int ret = ISP_SUCCESS;

	gc20c3s2_attr_check(sd);
#ifndef ZRT_SENSOR_WITHOUT_INIT
	if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
		if (info->rst_gpio != -1) {
			ret = private_gpio_request(info->rst_gpio, "gc20c3s2_reset");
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
			ret = private_gpio_request(info->pwdn_gpio, "gc20c3s2_pwdn");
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
		ret = gc20c3s2_detect(sd, &ident);
		if (ret) {
			ISP_ERROR("chip found @ 0x%x (%s) is not an gc20c3s2 chip.\n",
					  client->addr, client->adapter->name);
			return ret;
		}
	}
#endif /* ZRT_SENSOR_WITHOUT_INIT */

	ISP_WARNING("===================================================\n");
#ifdef AUTHOR
	ISP_WARNING("gc20c3s2 version is %s from %s\n", TVERSION, AUTHOR);
#else
	ISP_WARNING("gc20c3s2 version is %s\n", TVERSION);
#endif /* AUTHOR */
	ISP_WARNING("Sensor driver version is %s\n", SENSOR_VERSION);
	ISP_WARNING("Sensor name is %s\n", gc20c3s2_attr.name);
	ISP_WARNING("Sensor chip found @ 0x%02x (%s)\n", client->addr, client->adapter->name);
	ISP_WARNING("Sensor video interface is %d\n", info->video_interface);
	ISP_WARNING("Sensor default boot is [%d-->%dx%d@(%d/%d)fps]\n",
				info->default_boot, wsize->width, wsize->height, wsize->fps >> 16, wsize->fps & 0xffff);
	ISP_WARNING("===================================================\n");

	if (chip) {
		memcpy(chip->name, "gc20c3s2", sizeof("gc20c3s2"));
		chip->ident = ident;
		chip->revision = SENSOR_VERSION;
	}

	if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
#ifndef ZRT_SENSOR_WITHOUT_INIT
		ret = gc20c3s2_write_array(sd, wsize->regs);
		if (ret)
			return ret;
#endif /* ZRT_SENSOR_WITHOUT_INIT */
		sensor->video.state = TX_ISP_MODULE_INFO_INIT;
	}

	return 0;
}

static int __maybe_unused gc20c3s2_reset(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	return 0;
}

static int __maybe_unused gc20c3s2_init(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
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
		ret = gc20c3s2_attr_set(sd, wsize);
		sensor->video.state = TX_ISP_MODULE_INFO_DEINIT;
	}

	return ret;
}

static int gc20c3s2_g_register(struct tx_isp_subdev *sd, struct tx_isp_dbg_register *reg)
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
	ret = gc20c3s2_read(sd, reg->reg & 0xffff, &val);
	reg->val = val;
	reg->size = 2;

	return ret;
}

static int gc20c3s2_s_register(struct tx_isp_subdev *sd, const struct tx_isp_dbg_register *reg)
{
	int len = 0;

	len = strlen(sd->chip.name);
	if (len && strncmp(sd->chip.name, reg->name, len)) {
		return -EINVAL;
	}
	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;
	gc20c3s2_write(sd, reg->reg & 0xffff, reg->val & 0xff);

	return 0;
}

static struct regval_list gc20c3s2_fsync_slave_regs[] = {
	/* GC20C3S2 slave FSYNC config from vendor table */
	{0x0252, 0x15},
	{0x0253, 0x70},
	{0x0254, 0x00},
	{0x0280, 0x02},
	{0x027f, 0x03},
	{0x0295, 0x02},
	{0x0291, 0x90},
	{0x0273, 0x03},
	{SENSOR_REG_END, 0x00},
};

static int gc20c3s2_fsync(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *sync)
{
	int ret = ISP_SUCCESS;

	if (!sync || !(sync->enable & 0x1))
		return 0;

	switch (sensor_mode) {
		case 0:
			ISP_WARNING("gc20c3s2 fsync disabled, mode=0\n");
			return 0;
		case 1:
			ISP_WARNING("gc20c3s2 mode is master, fsync register table is not implemented yet\n");
			return 0;
		case 2:
			ISP_WARNING("gc20c3s2 mode is slave, enable fsync !!!\n");
			ret = gc20c3s2_write_array(sd, gc20c3s2_fsync_slave_regs);
			break;
		default:
			ISP_ERROR("gc20c3s2 unsupported fsync mode=%d\n", sensor_mode);
			return -EINVAL;
	}

	if (ret)
		ISP_ERROR("gc20c3s2 fsync write failed\n");

	return ret;
}

static int gc20c3s2_s_stream(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	int ret = ISP_SUCCESS;

	if (init->enable) {
		if (sensor->video.state == TX_ISP_MODULE_INFO_INIT) {
			ret = gc20c3s2_write_array(sd, gc20c3s2_stream_on_mipi);
			sensor->video.state = TX_ISP_MODULE_INFO_BUSY;
			pr_debug("gc20c3s2 stream on\n");
		}
	} else {
		if (sensor->video.state > TX_ISP_MODULE_INFO_SLAKE) {
			ret = gc20c3s2_write_array(sd, gc20c3s2_stream_off_mipi);
			sensor->video.state = TX_ISP_MODULE_INFO_INIT;
			pr_debug("gc20c3s2 stream off\n");
		}
	}

	return ret;
}

#ifndef SENSOR_TEST
#ifdef SENSOR_EXPO
static int gc20c3s2_set_expo(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;
	int it = value & 0xffff;
	unsigned int again = (value & 0xffff0000) >> 16;
	unsigned int again_index = (again >> 12) & 0xf;
	unsigned int dgain = again & 0xfff;
	struct again_lut *val_lut = gc20c3s2_again_lut;

	if (again_index >= ARRAY_SIZE(gc20c3s2_again_lut))
		again_index = ARRAY_SIZE(gc20c3s2_again_lut) - 1;
	if (dgain < 0x400)
		dgain = 0x400;

	/* set integration time */
	ret = gc20c3s2_write(sd, 0x0202, (it >> 8) & 0xff);
	ret += gc20c3s2_write(sd, 0x0203, it & 0xff);

	/* set analog gain */
	ret += gc20c3s2_write(sd, 0x0d04, val_lut[again_index].reg0d04);
	ret += gc20c3s2_write(sd, 0x0d05, val_lut[again_index].reg0d05);
	ret += gc20c3s2_write(sd, 0x0e36, val_lut[again_index].reg0e36);
	ret += gc20c3s2_write(sd, 0x0e39, val_lut[again_index].reg0e39);
	ret += gc20c3s2_write(sd, 0x04a8, val_lut[again_index].reg04a8);
	ret += gc20c3s2_write(sd, 0x04a9, val_lut[again_index].reg04a9);
	ret += gc20c3s2_write(sd, 0x0052, val_lut[again_index].reg0052);

	/* set digital gain, same as vendor tol_dig_gain */
	ret += gc20c3s2_write(sd, 0x0474, (dgain >> 8) & 0xff);
	ret += gc20c3s2_write(sd, 0x0475, dgain & 0xff);

	return ret;
}
#else
static int gc20c3s2_set_integration_time(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	gc20c3s2_write(sd, 0x0202, (value >> 8) & 0xff);
	gc20c3s2_write(sd, 0x0203, value & 0xff);

	return ret;
}

static int gc20c3s2_set_analog_gain(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;
	unsigned int again_index = (value >> 12) & 0xf;
	unsigned int dgain = value & 0xfff;
	struct again_lut *val_lut = gc20c3s2_again_lut;

	if (again_index >= ARRAY_SIZE(gc20c3s2_again_lut))
		again_index = ARRAY_SIZE(gc20c3s2_again_lut) - 1;
	if (dgain < 0x400)
		dgain = 0x400;

	ret = gc20c3s2_write(sd, 0x0d04, val_lut[again_index].reg0d04);
	ret += gc20c3s2_write(sd, 0x0d05, val_lut[again_index].reg0d05);
	ret += gc20c3s2_write(sd, 0x0e36, val_lut[again_index].reg0e36);
	ret += gc20c3s2_write(sd, 0x0e39, val_lut[again_index].reg0e39);
	ret += gc20c3s2_write(sd, 0x04a8, val_lut[again_index].reg04a8);
	ret += gc20c3s2_write(sd, 0x04a9, val_lut[again_index].reg04a9);
	ret += gc20c3s2_write(sd, 0x0052, val_lut[again_index].reg0052);
	ret += gc20c3s2_write(sd, 0x0474, (dgain >> 8) & 0xff);
	ret += gc20c3s2_write(sd, 0x0475, dgain & 0xff);

	return ret;
}
#endif /* SENSOR_EXPO */

static int gc20c3s2_set_digital_gain(struct tx_isp_subdev *sd, int value)
{
	return 0;
}

static int gc20c3s2_get_black_pedestal(struct tx_isp_subdev *sd, int value)
{
	return 0;
}

static int gc20c3s2_set_mode(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	if (wsize) {
		ret = gc20c3s2_attr_set(sd, wsize);
	}

	return ret;
}

static int gc20c3s2_set_fps(struct tx_isp_subdev *sd, int fps)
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
			sclk = 643 * 3564 * 15; /**< HTS * VTS * FPS */
			max_fps = 15;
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
	ret += gc20c3s2_read(sd, 0x0342, &val);
	hts = val << 8;
	val = 0;
	ret += gc20c3s2_read(sd, 0x0343, &val);
	hts |= val;
	if (0 != ret) {
		ISP_ERROR("err: gc20c3s2 read err\n");
		return ret;
	}

	vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

	ret += gc20c3s2_write(sd, 0x0340, (unsigned char)((vts & 0xff00) >> 8));
	ret += gc20c3s2_write(sd, 0x0341, (unsigned char)(vts & 0xff));

	if (0 != ret) {
		ISP_ERROR("err: gc20c3s2_write err\n");
		return ret;
	}

	sensor->video.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
	/* Linear mode */
	sensor->video.attr->total_height = vts;
	sensor->video.attr->integration_time.max = vts - 32;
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

static int gc20c3s2_set_hvflip(struct tx_isp_subdev *sd, void *arg)
{
#ifdef SENSOR_MIR_FLIP
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
	struct tx_isp_hvflip_par *par = (struct tx_isp_hvflip_par *)arg;
	int ret = ISP_SUCCESS;

	par->drop_frame = 0;
	par->reset = 0;

	/* 2'b01:mirror,2'b10:filp */
	switch (par->hvflip) {
		case TX_ISP_SENSOR_HVFLIP_NOMAL:
			ret = gc20c3s2_write(sd, 0x022c, 0x00); /*normal*/
			sensor->video.mbus.code = TISP_VI_FMT_SGRBG10_1X10;
			break;
		case TX_ISP_SENSOR_HVFLIP_HFLIP:
			ret = gc20c3s2_write(sd, 0x022c, 0x01); /*mirror*/
			sensor->video.mbus.code = TISP_VI_FMT_SRGGB10_1X10;
			break;
		case TX_ISP_SENSOR_HVFLIP_VFLIP:
			ret = gc20c3s2_write(sd, 0x022c, 0x02); /*flip*/
			sensor->video.mbus.code = TISP_VI_FMT_SBGGR10_1X10;
			break;
		case TX_ISP_SENSOR_HVFLIP_HVFLIP:
			ret = gc20c3s2_write(sd, 0x022c, 0x03); /*mirror and flip*/
			sensor->video.mbus.code = TISP_VI_FMT_SGBRG10_1X10;
			break;
	}

	sensor->video.hvflip_mode = par->hvflip;
	gc20c3s2_attr_set(sd, wsize);

	return ret;
#else
	return -1;
#endif /* SENSOR_MIR_FLIP */
}

#ifdef SENSOR_PM
static int gc20c3s2_pm(struct tx_isp_subdev *sd, void *arg)
{
	int ret = ISP_SUCCESS;
	IMPISPUserCtl *data = (IMPISPUserCtl *)arg;

	switch (data->cmd) {
		case TX_SENSOR_PM_RESUME:
			ret = gc20c3s2_write_array(sd, gc20c3s2_sensor_pm_resume);
			if (ret < 0) {
				ISP_WARNING("TX_SENSOR_PM_RESUME error !!!\n", __func__, __LINE__);
			}
			ISP_WARNING("[%s %d] TX_SENSOR_PM_RESUME\n", __func__, __LINE__);
			break;
		case TX_SENSOR_PM_SUSPEND:
			ret = gc20c3s2_write_array(sd, gc20c3s2_sensor_pm_suspend);
			if (ret < 0) {
				ISP_WARNING("TX_SENSOR_PM_SUSPEND error !!!\n", __func__, __LINE__);
			}
			ISP_WARNING("[%s %d] TX_SENSOR_PM_SUSPEND !!!\n", __func__, __LINE__);
			break;
		case TX_SENSOR_PM_PREPARE:
			/* if (ret < 0) { */
			/* 	ISP_WARNING("TX_SENSOR_PM_PREPARE error !!!\n", __func__, __LINE__); */
			/* } */
			ISP_WARNING("[%s %d] TX_SENSOR_PM_PREPARE !!!\n", __func__, __LINE__);
			break;
		case TX_SENSOR_PM_COMPLETE:
			/* if (ret < 0) { */
			/* 	ISP_WARNING("TX_SENSOR_PM_SUSPEND error !!!\n", __func__, __LINE__); */
			/* } */
			ISP_WARNING("[%s %d] TX_SENSOR_PM_COMPLETE !!!\n", __func__, __LINE__);
			break;
		case TX_SENSOR_PM_STREAMON:
			ret = gc20c3s2_write_array(sd, gc20c3s2_stream_on_mipi);
			if (ret < 0) {
				ISP_WARNING("TX_SENSOR_PM_STREAMON error !!!\n", __func__, __LINE__);
			}
			ISP_WARNING("[%s %d] TX_SENSOR_PM_STREAMON !!!\n", __func__, __LINE__);
			break;
		case TX_SENSOR_PM_STREAMOFF:
			ret = gc20c3s2_write_array(sd, gc20c3s2_stream_off_mipi);
			if (ret < 0) {
				ISP_WARNING("[%s %d] TX_SENSOR_PM_STREAMOFF error !!!\n", __func__, __LINE__);
			}
			ISP_WARNING("[%s %d] TX_SENSOR_PM_STREAMOFF !!!\n", __func__, __LINE__);
			break;
		default:
			ISP_WARNING("[%s %d] Don't Support this function !!! \n", __func__, __LINE__);
			return -EINVAL;
			break;
	}

	return ret;
}
#endif /* SENSOR_PM */

#ifdef SENSOR_WDR_2_FRAME
#ifdef SENSOR_EXPO
static int gc20c3s2_set_expo_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}
#else
static int gc20c3s2_set_analog_gain_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}

static int gc20c3s2_set_integration_time_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}
#endif /* SENSOR_EXPO */

static int gc20c3s2_set_wdr_stop(struct tx_isp_subdev *sd, void *arg)
{
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	struct tx_isp_wdr_par *par = (struct tx_isp_wdr_par *)arg;
	int ret = ISP_SUCCESS;

	ret = gc20c3s2_write_array(sd, gc20c3s2_stream_off_mipi);
	if (par->wdr_en == 1) {
		if (par->boot == -1) {
			info->default_boot = 1;
		}
		gc20c3s2_setting_select(sd, 1);
		gc20c3s2_attr_set(sd, wsize);
	} else if (par->wdr_en == 0) {
		if (par->boot == -1) {
			info->default_boot = 0;
		}
		gc20c3s2_setting_select(sd, 0);
		gc20c3s2_attr_set(sd, wsize);
	} else {
		ISP_ERROR("Can not support this data type!!!");
		return -1;
	}

	return 0;
}

static int gc20c3s2_set_wdr(struct tx_isp_subdev *sd, void *arg)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_wdr_par *par = (struct tx_isp_wdr_par *)arg;
	struct tx_isp_sensor_register_info *info = &sensor->info;
	int ret = ISP_SUCCESS;

	private_gpio_direction_output(info->rst_gpio, 0);
	private_msleep(1);
	private_gpio_direction_output(info->rst_gpio, 1);
	private_msleep(1);

	ret = gc20c3s2_write_array(sd, wsize->regs);
	ret = gc20c3s2_write_array(sd, gc20c3s2_stream_on_mipi);

	return 0;
}
#endif /* SENSOR_WDR_2_FRAME */

static int gc20c3s2_subdev_sensor_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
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
				ret = gc20c3s2_set_expo(sd, sensor_val->value);
			break;
#else
		case TX_ISP_IOCTL_SENSOR_INT_TIME:
			if (arg)
				ret = gc20c3s2_set_integration_time(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_AGAIN:
			if (arg)
				ret = gc20c3s2_set_analog_gain(sd, sensor_val->value);
			break;
#endif /* SENSOR_EXPO */
		case TX_ISP_IOCTL_SENSOR_DGAIN:
			if (arg)
				ret = gc20c3s2_set_digital_gain(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_BLACK_LEVEL:
			if (arg)
				ret = gc20c3s2_get_black_pedestal(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_RESIZE:
			if (arg)
				ret = gc20c3s2_set_mode(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_PREPARE_CHANGE:
			if (arg)
				ret = gc20c3s2_write_array(sd, gc20c3s2_stream_off_mipi);
			break;
		case TX_ISP_IOCTL_SENSOR_FINISH_CHANGE:
			if (arg)
				ret = gc20c3s2_write_array(sd, gc20c3s2_stream_on_mipi);
			break;
		case TX_ISP_IOCTL_SENSOR_FPS:
			if (arg)
				ret = gc20c3s2_set_fps(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_HVFLIP:
			if (arg)
				ret = gc20c3s2_set_hvflip(sd, (void *)sensor_val->value);
			break;
#ifdef SENSOR_PM
		case TX_ISP_IOCTL_PM_S_STREAM_CTRL:
			if (arg)
				ret = gc20c3s2_pm(sd, arg);
			break;
#endif /* SENSOR_PM */
#ifdef SENSOR_WDR_2_FRAME
#ifdef SENSOR_EXPO
		case TX_ISP_IOCTL_SENSOR_EXPO_SHORT:
			if (arg)
				ret = gc20c3s2_set_expo_short(sd, sensor_val->value);
			break;
#else
		case TX_ISP_IOCTL_SENSOR_INT_TIME_SHORT:
			if (arg)
				ret = gc20c3s2_set_integration_time_short(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_AGAIN_SHORT:
			if (arg)
				ret = gc20c3s2_set_analog_gain_short(sd, sensor_val->value);
			break;
#endif /* SENSOR_EXPO */
		case TX_ISP_IOCTL_SENSOR_WDR:
			if (arg)
				ret = gc20c3s2_set_wdr(sd, (void *)sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_WDR_STOP:
			if (arg)
				ret = gc20c3s2_set_wdr_stop(sd, (void *)sensor_val->value);
			break;
#endif /* SENSOR_WDR_2_FRAME */
		default:
			break;
	}

	return ret;
}

static int gc20c3s2_subdev_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
{
	long ret = 0;

	if (IS_ERR_OR_NULL(sd)) {
		ISP_ERROR("[%d]The pointer is invalid!\n", __LINE__);
		return -EINVAL;
	}

	switch (cmd) {
		case TX_ISP_IOCTL_SENSOR_REGISTER:
			if (arg)
				ret = gc20c3s2_g_chip_ident(sd, (struct tx_isp_chip_ident *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_G_REGISTER:
			if (arg)
				ret = gc20c3s2_g_register(sd, (struct tx_isp_dbg_register *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_S_REGISTER:
			if (arg)
				ret = gc20c3s2_s_register(sd, (const struct tx_isp_dbg_register *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_STREAM:
			if (arg)
				ret = gc20c3s2_s_stream(sd, (struct tx_isp_cmd_argdata *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_RELEASE:
			sd_to_sensor_device(sd)->video.state = TX_ISP_MODULE_INFO_DEINIT;
			break;
		case TX_ISP_IOCTL_FRAME_SYNC_MODE:
			if (arg)
				ret = gc20c3s2_fsync(sd, (struct tx_isp_cmd_argdata *)arg);
			break;
		default:
			ret = gc20c3s2_subdev_sensor_ioctl(sd, cmd, arg);
			break;
	}

	return ret;
}
#endif /* SENSOR_TEST */

static int gc20c3s2_probe(struct i2c_client *client,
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
	sensor->video.attr = &gc20c3s2_attr;
	sensor->video.state = TX_ISP_MODULE_INFO_SLAKE;
	sensor->dev = &client->dev;
	sd->ioctl = gc20c3s2_subdev_ioctl;
	tx_isp_set_subdevdata(sd, client);
	tx_isp_set_subdev_hostdata(sd, sensor);
	private_i2c_set_clientdata(client, sd);
#ifdef ZRT_SENSOR_WITHOUT_INIT
	if (zrt_sensor == 1) {
		zrt_sensor = 0;
		sensor->video.state = TX_ISP_MODULE_INFO_INIT;
	}
#endif /* ZRT_SENSOR_WITHOUT_INIT */

	pr_debug("probe ok ------->gc20c3s2\n");

	return 0;
}

static int gc20c3s2_remove(struct i2c_client *client)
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

static const struct i2c_device_id gc20c3s2_id[] = {
	{"gc20c3s2", 0},
	{}};
#ifndef CONFIG_ZERATUL
MODULE_DEVICE_TABLE(i2c, gc20c3s2_id);
#endif /* CONFIG_ZERATUL */

static struct i2c_driver gc20c3s2_driver = {
	.driver = {
#ifdef CONFIG_ZERATUL
		.owner = NULL,
#else
		.owner = THIS_MODULE,
#endif /* CONFIG_ZERATUL */
		.name = "gc20c3s2",
	},
	.probe = gc20c3s2_probe,
	.remove = gc20c3s2_remove,
	.id_table = gc20c3s2_id,
};

#ifndef CONFIG_ZERATUL
static __init int init_gc20c3s2(void)
{
	return private_i2c_add_driver(&gc20c3s2_driver);
}

static __exit void exit_gc20c3s2(void)
{
	private_i2c_del_driver(&gc20c3s2_driver);
}

module_init(init_gc20c3s2);
module_exit(exit_gc20c3s2);
#endif /* CONFIG_ZERATUL */

#ifdef CONFIG_ZERATUL
static int init_first_gc20c3s2(void)
{
	zrt_sensor = 1;
	return private_i2c_add_driver(&gc20c3s2_driver);
}

static void exit_first_gc20c3s2(void)
{
	private_i2c_del_driver(&gc20c3s2_driver);
}

struct tx_isp_sensor_fast_attr sensor1 = {
	.name = "gc20c3s2",
	.i2c_addr = 0x31,
	.width = 1920,
	.height = 1080,
#ifdef SENSOR_WDR_2_FRAME
	.wdr = 1,
#else
	.wdr = 0,
#endif /* SENSOR_WDR_2_FRAME */
	.init_sensor = init_first_gc20c3s2,
	.exit_sensor = exit_first_gc20c3s2};
#endif /* CONFIG_ZERATUL */

MODULE_DESCRIPTION("A gc20c3s2 low-level CIS driver");
MODULE_LICENSE("GPL");
