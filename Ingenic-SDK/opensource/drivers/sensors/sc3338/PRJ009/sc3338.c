/*
 * sc3338.c
 *
 * Copyright (C) 2022 Ingenic Semiconductor Co., Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * Settings:
 * sboot        resolution      fps       interface              mode
 *   0          2304*1296       30        mipi_2lane            linear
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

#define SENSOR_CHIP_ID_H	(0xcc)
#define SENSOR_CHIP_ID_L	(0x41)
#define SENSOR_MCLK 24000000
#define SC3338_REG_END		0xffff
#define SC3338_REG_DELAY	0xfffe
#define SENSOR_OUTPUT_MIN_FPS 5
#define SENSOR_VERSION	"H20220817a"

#ifdef CONFIG_ZERATUL
#define ZRT_SENSOR_WITHOUT_INIT
static uint8_t zrt_sensor = 0;
#endif


/* mode: 0表示不同步,不区分主从 1表示主机模式, 2表示从机模式, 3表示中继模式 */
static int sensor_mode = 0;
#ifndef CONFIG_ZERATUL
module_param_named(mode, sensor_mode, int, 0644);
MODULE_PARM_DESC(mode, "sensor global mode parameter");
#endif
static int reset_gpio = GPIO_PA(18);
static int pwdn_gpio = GPIO_PA(19);

struct regval_list {
	uint16_t reg_num;
	unsigned char value;
};

/*
 * the part of driver maybe modify about different sensor and different board.
 */
struct again_lut {
	unsigned int value;
	unsigned int gain;
};

struct again_lut sc3338_again_lut[] = {
	{0x80, 1024},
	{0x84, 1056},
	{0x88, 1089},
	{0x8c, 1120},
	{0x90, 1152},
	{0x94, 1184},
	{0x98, 1216},
	{0x9c, 1248},
	{0xa0, 1280},
	{0xa4, 1312},
	{0xa8, 1344},
	{0xac, 1376},
	{0xb0, 1408},
	{0xb4, 1440},
	{0xb8, 1473},
	{0xbc, 1504},
	{0xc0, 1536},
	{0x4080, 1556},
	{0x4084, 1605},
	{0x4088, 1655},
	{0x408c, 1703},
	{0x4090, 1751},
	{0x4094, 1799},
	{0x4098, 1849},
	{0x409c, 1897},
	{0x40a0, 1946},
	{0x40a4, 1994},
	{0x40a8, 2044},
	{0x40ac, 2092},
	{0x40b0, 2140},
	{0x40b4, 2188},
	{0x40b8, 2238},
	{0x40bc, 2287},
	{0x40c0, 2335},
	{0x40c4, 2383},
	{0x40c8, 2433},
	{0x40cc, 2481},
	{0x40d0, 2529},
	{0x40d4, 2577},
	{0x40d8, 2628},
	{0x40dc, 2676},
	{0x40e0, 2724},
	{0x40e4, 2772},
	{0x40e8, 2822},
	{0x40ec, 2870},
	{0x40f0, 2918},
	{0x40f4, 2966},
	{0x40f8, 3017},
	{0x40fc, 3065},
	{0x4880, 3113},
	{0x4884, 3209},
	{0x4888, 3310},
	{0x488c, 3406},
	{0x4890, 3502},
	{0x4894, 3598},
	{0x4898, 3699},
	{0x489c, 3795},
	{0x48a0, 3891},
	{0x48a4, 3987},
	{0x48a8, 4088},
	{0x48ac, 4184},
	{0x48b0, 4280},
	{0x48b4, 4377},
	{0x48b8, 4477},
	{0x48bc, 4573},
	{0x48c0, 4669},
	{0x48c4, 4766},
	{0x48c8, 4866},
	{0x48cc, 4962},
	{0x48d0, 5059},
	{0x48d4, 5155},
	{0x48d8, 5255},
	{0x48dc, 5351},
	{0x48e0, 5448},
	{0x48e4, 5544},
	{0x48e8, 5644},
	{0x48ec, 5741},
	{0x48f0, 5837},
	{0x48f4, 5933},
	{0x48f8, 6033},
	{0x48fc, 6130},
	{0x4980, 6226},
	{0x4984, 6418},
	{0x4988, 6618},
	{0x498c, 6812},
	{0x4990, 7004},
	{0x4994, 7197},
	{0x4998, 7396},
	{0x499c, 7590},
	{0x49a0, 7782},
	{0x49a4, 7975},
	{0x49a8, 8175},
	{0x49ac, 8368},
	{0x49b0, 8561},
	{0x49b4, 8753},
	{0x49b8, 8953},
	{0x49bc, 9146},
	{0x49c0, 9339},
	{0x49c4, 9531},
	{0x49c8, 9731},
	{0x49cc, 9925},
	{0x49d0, 10117},
	{0x49d4, 10310},
	{0x49d8, 10509},
	{0x49dc, 10703},
	{0x49e0, 10895},
	{0x49e4, 11088},
	{0x49e8, 11287},
	{0x49ec, 11481},
	{0x49f0, 11674},
	{0x49f4, 11866},
	{0x49f8, 12066},
	{0x49fc, 12259},
	{0x4b80, 12452},
	{0x4b84, 12838},
	{0x4b88, 13236},
	{0x4b8c, 13622},
	{0x4b90, 14008},
	{0x4b94, 14394},
	{0x4b98, 14793},
	{0x4b9c, 15179},
	{0x4ba0, 15565},
	{0x4ba4, 15951},
	{0x4ba8, 16349},
	{0x4bac, 16735},
	{0x4bb0, 17121},
	{0x4bb4, 17507},
	{0x4bb8, 17906},
	{0x4bbc, 18292},
	{0x4bc0, 18678},
	{0x4bc4, 19064},
	{0x4bc8, 19462},
	{0x4bcc, 19848},
	{0x4bd0, 20234},
	{0x4bd4, 20620},
	{0x4bd8, 21019},
	{0x4bdc, 21405},
	{0x4be0, 21791},
	{0x4be4, 22177},
	{0x4be8, 22575},
	{0x4bec, 22961},
	{0x4bf0, 23347},
	{0x4bf4, 23733},
	{0x4bf8, 24131},
	{0x4bfc, 24518},
	{0x4f80, 24904},
	{0x4f84, 25676},
	{0x4f88, 26472},
	{0x4f8c, 27244},
	{0x4f90, 28016},
	{0x4f94, 28788},
	{0x4f98, 29585},
	{0x4f9c, 30357},
	{0x4fa0, 31130},
	{0x4fa4, 31901},
	{0x4fa8, 32698},
	{0x4fac, 33470},
	{0x4fb0, 34242},
	{0x4fb4, 35014},
	{0x4fb8, 35811},
	{0x4fbc, 36583},
	{0x4fc0, 37355},
	{0x4fc4, 38127},
	{0x4fc8, 38924},
	{0x4fcc, 39696},
	{0x4fd0, 40468},
	{0x4fd4, 41240},
	{0x4fd8, 42037},
	{0x4fdc, 42809},
	{0x4fe0, 43581},
	{0x4fe4, 44353},
	{0x4fe8, 45150},
	{0x4fec, 45922},
	{0x4ff0, 46694},
	{0x4ff4, 47467},
	{0x4ff8, 48263},
	{0x4ffc, 49035},
};

struct tx_isp_sensor_attribute sc3338_attr;

unsigned int sc3338_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = sc3338_again_lut;
	while (lut->gain <= sc3338_attr.again.max) {
		if(isp_gain == 0) {
			*sensor_again = lut[0].value;
			return lut[0].gain;
		}
		else if(isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		}
		else{
			if ((lut->gain == sc3338_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->value;
				return lut->gain;
			}
		}

		lut++;
	}

	return isp_gain;
}

unsigned int sc3338_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus sc3338_mipi={
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 506,
	.lans = 2,
	.settle_time_apative_en = 1,
	.mipi_sc.sensor_csi_fmt = TX_SENSOR_RAW10,//RAW10
	.mipi_sc.hcrop_diff_en = 0,
	.mipi_sc.mipi_vcomp_en = 0,
	.mipi_sc.mipi_hcomp_en = 0,
	.mipi_sc.line_sync_mode = 0,
	.mipi_sc.work_start_flag = 0,
	.image_twidth = 2304,
	.image_theight = 1296,
	.mipi_sc.mipi_crop_start0x = 0,
	.mipi_sc.mipi_crop_start0y = 0,
	.mipi_sc.mipi_crop_start1x = 0,
	.mipi_sc.mipi_crop_start1y = 0,
	.mipi_sc.mipi_crop_start2x = 0,
	.mipi_sc.mipi_crop_start2y = 0,
	.mipi_sc.mipi_crop_start3x = 0,
	.mipi_sc.mipi_crop_start3y = 0,
	.mipi_sc.data_type_en = 0,
	.mipi_sc.data_type_value = RAW10,
	.mipi_sc.del_start = 0,
	.mipi_sc.sensor_frame_mode = TX_SENSOR_DEFAULT_FRAME_MODE,
	.mipi_sc.sensor_fid_mode = 0,
	.mipi_sc.sensor_mode = TX_SENSOR_DEFAULT_MODE,
};

struct tx_isp_sensor_attribute sc3338_attr = {
	.name = "sc3338",
	.chip_id = 0xcc41,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x30,
	.sensor_ctrl.alloc_again = sc3338_alloc_again,
	.sensor_ctrl.alloc_dgain = sc3338_alloc_dgain,
	.dgain = {0},
	.dgain_short = {0},
};

static struct regval_list sc3338_init_regs_2304_1296_30fps_mipi_2lane[] = {
	{0x0103,0x01},
	{0x36e9,0x80},
	{0x37f9,0x80},
	{0x301f,0x01},
	{0x30b8,0x33},
	{0x320c,0x04},//hts 1250
	{0x320d,0xe2},//
	{0x320e,0x05},//vts 1350
	{0x320f,0x46},//
	{0x3253,0x10},
	{0x325f,0x20},
	{0x3301,0x04},
	{0x3306,0x50},
	{0x3309,0xa8},
	{0x330a,0x00},
	{0x330b,0xd8},
	{0x3314,0x13},
	{0x331f,0x99},
	{0x3333,0x10},
	{0x3334,0x40},
	{0x335e,0x06},
	{0x335f,0x0a},
	{0x3364,0x5e},
	{0x337c,0x02},
	{0x337d,0x0e},
	{0x3390,0x01},
	{0x3391,0x03},
	{0x3392,0x07},
	{0x3393,0x04},
	{0x3394,0x04},
	{0x3395,0x04},
	{0x3396,0x08},
	{0x3397,0x0b},
	{0x3398,0x1f},
	{0x3399,0x04},
	{0x339a,0x0a},
	{0x339b,0x3a},
	{0x339c,0xa0},
	{0x33a2,0x04},
	{0x33ac,0x08},
	{0x33ad,0x1c},
	{0x33ae,0x10},
	{0x33af,0x30},
	{0x33b1,0x80},
	{0x33b3,0x48},
	{0x33f9,0x60},
	{0x33fb,0x74},
	{0x33fc,0x4b},
	{0x33fd,0x5f},
	{0x349f,0x03},
	{0x34a6,0x4b},
	{0x34a7,0x5f},
	{0x34a8,0x20},
	{0x34a9,0x18},
	{0x34ab,0xe8},
	{0x34ac,0x01},
	{0x34ad,0x00},
	{0x34f8,0x5f},
	{0x34f9,0x18},
	{0x3630,0xc0},
	{0x3631,0x84},
	{0x3632,0x64},
	{0x3633,0x32},
	{0x363b,0x03},
	{0x363c,0x08},
	{0x3641,0x38},
	{0x3670,0x4e},
	{0x3674,0xc0},
	{0x3675,0xc0},
	{0x3676,0xc0},
	{0x3677,0x86},
	{0x3678,0x86},
	{0x3679,0x86},
	{0x367c,0x48},
	{0x367d,0x49},
	{0x367e,0x4b},
	{0x367f,0x5f},
	{0x3690,0x32},
	{0x3691,0x32},
	{0x3692,0x42},
	{0x369c,0x4b},
	{0x369d,0x5f},
	{0x36b0,0x87},
	{0x36b1,0x90},
	{0x36b2,0xa1},
	{0x36b3,0xd8},
	{0x36b4,0x49},
	{0x36b5,0x4b},
	{0x36b6,0x4f},
	{0x370f,0x01},
	{0x3722,0x09},
	{0x3724,0x41},
	{0x3725,0xc1},
	{0x3771,0x09},
	{0x3772,0x09},
	{0x3773,0x05},
	{0x377a,0x48},
	{0x377b,0x5f},
	{0x3904,0x04},
	{0x3905,0x8c},
	{0x391d,0x04},
	{0x3921,0x20},
	{0x3926,0x21},
	{0x3933,0x80},
	{0x3934,0x0a},
	{0x3935,0x00},
	{0x3936,0x2a},
	{0x3937,0x6a},
	{0x3938,0x6a},
	{0x39dc,0x02},
	{0x3e01,0x53},
	{0x3e02,0xe0},
	{0x3e09,0x00},
	{0x440e,0x02},
	{0x4509,0x20},
	{0x5ae0,0xfe},
	{0x5ae1,0x40},
	{0x5ae2,0x38},
	{0x5ae3,0x30},
	{0x5ae4,0x28},
	{0x5ae5,0x38},
	{0x5ae6,0x30},
	{0x5ae7,0x28},
	{0x5ae8,0x3f},
	{0x5ae9,0x34},
	{0x5aea,0x2c},
	{0x5aeb,0x3f},
	{0x5aec,0x34},
	{0x5aed,0x2c},
	{0x36e9,0x54},
	{0x37f9,0x27},
	/* {0x0100, 0x01}, */
	{SC3338_REG_DELAY,0x01},
	{SC3338_REG_END, 0x00},/* END MARKER */
};


static struct tx_isp_sensor_win_setting sc3338_win_sizes[] = {
	{
		.width		= 2304,
		.height		= 1296,
		.fps		= 30 << 16 | 1,
		.mbus_code	= TISP_VI_FMT_SBGGR10_1X10,
		.colorspace	= TISP_COLORSPACE_SRGB,
		.regs 		= sc3338_init_regs_2304_1296_30fps_mipi_2lane,
	}
};
struct tx_isp_sensor_win_setting *wsize = &sc3338_win_sizes[0];

static struct regval_list sc3338_stream_on_mipi[] = {
	{0x0100, 0x01},
	{SC3338_REG_END, 0x00},	/* END MARKER */
};

static struct regval_list sc3338_stream_off_mipi[] = {
	{0x0100, 0x00},
	{SC3338_REG_END, 0x00},	/* END MARKER */
};

int sc3338_read(struct tx_isp_subdev *sd, uint16_t reg,
		unsigned char *value)
{
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	uint8_t buf[2] = {(reg >> 8) & 0xff, reg & 0xff};
	struct i2c_msg msg[2] = {
		[0] = {
			.addr	= client->addr,
			.flags	= 0,
			.len	= 2,
			.buf	= buf,
		},
		[1] = {
			.addr	= client->addr,
			.flags	= I2C_M_RD,
			.len	= 1,
			.buf	= value,
		}
	};
	int ret;
	ret = private_i2c_transfer(client->adapter, msg, 2);
	if (ret > 0)
		ret = 0;

	return ret;
}

int sc3338_write(struct tx_isp_subdev *sd, uint16_t reg,
		 unsigned char value)
{
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	uint8_t buf[3] = {(reg >> 8) & 0xff, reg & 0xff, value};
	struct i2c_msg msg = {
		.addr	= client->addr,
		.flags	= 0,
		.len	= 3,
		.buf	= buf,
	};
	int ret;
	ret = private_i2c_transfer(client->adapter, &msg, 1);
	if (ret > 0)
		ret = 0;

	return ret;
}

#if 0
static int sc3338_read_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	unsigned char val;
	while (vals->reg_num != SC3338_REG_END) {
		if (vals->reg_num == SC3338_REG_DELAY) {
			msleep(vals->value);
		} else {
			ret = sc3338_read(sd, vals->reg_num, &val);
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif

static int sc3338_write_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;

	while (vals->reg_num != SC3338_REG_END) {
		if (vals->reg_num == SC3338_REG_DELAY) {
			msleep(vals->value);
		} else {
			ret = sc3338_write(sd, vals->reg_num, vals->value);
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}

static int __maybe_unused sc3338_reset(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	return 0;
}

static int sc3338_detect(struct tx_isp_subdev *sd, unsigned int *ident)
{
	int ret;
	unsigned char v;

	ret = sc3338_read(sd, 0x3107, &v);
	ISP_WARNING("-----%s: %d ret = %d, v = 0x%02x\n", __func__, __LINE__, ret,v);
	if (ret < 0)
		return ret;
	if (v != SENSOR_CHIP_ID_H)
		return -ENODEV;
	*ident = v;

	ret = sc3338_read(sd, 0x3108, &v);
	ISP_WARNING("-----%s: %d ret = %d, v = 0x%02x\n", __func__, __LINE__, ret,v);
	if (ret < 0)
		return ret;
	if (v != SENSOR_CHIP_ID_L)
		return -ENODEV;
	*ident = (*ident << 8) | v;

	return 0;
}

static int sc3338_set_expo(struct tx_isp_subdev *sd, int value)
{
	int ret = -1;
	int it = (value & 0xffff);
	int again = (value & 0xffff0000) >> 16;

	ret += sc3338_write(sd, 0x3e00, (unsigned char)((it >> 12) & 0xf));
	ret += sc3338_write(sd, 0x3e01, (unsigned char)((it >> 4) & 0xff));
	ret += sc3338_write(sd, 0x3e02, (unsigned char)((it & 0x0f) << 4));
	ret = sc3338_write(sd, 0x3e07, (unsigned char)(again & 0xff));
	ret += sc3338_write(sd, 0x3e09, (unsigned char)(((again >> 8) & 0xff)));

	return 0;
}

#if 0
static int sc3338_set_integration_time(struct tx_isp_subdev *sd, int value)
{
       int ret = 0;
       ret = sc3338_write(sd, 0x3e00, (unsigned char)((value >> 12) & 0x0f));
       ret += sc3338_write(sd, 0x3e01, (unsigned char)((value >> 4) & 0xff));
       ret += sc3338_write(sd, 0x3e02, (unsigned char)((value & 0x0f) << 4));
       if (ret < 0)
               return ret;

       return 0;
}

static int sc3338_set_analog_gain(struct tx_isp_subdev *sd, int value)
{
       int ret = 0;

       ret += sc3338_write(sd, 0x3e07, (unsigned char)(value & 0xff));
       ret += sc3338_write(sd, 0x3e09, (unsigned char)((value & 0xff00) >> 8));
       if (ret < 0)
               return ret;

       return 0;
}
#endif

static int sc3338_set_digital_gain(struct tx_isp_subdev *sd, int value)
{
	return 0;
}

static int sc3338_get_black_pedestal(struct tx_isp_subdev *sd, int value)
{
	return 0;
}

static int sensor_set_attr(struct tx_isp_subdev *sd, struct tx_isp_sensor_win_setting *wise)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);

	sensor->video.vi_max_width = wise->width;
	sensor->video.vi_max_height = wise->height;
	sensor->video.mbus.width = wise->width;
	sensor->video.mbus.height = wise->height;
	sensor->video.mbus.code = wise->mbus_code;
	sensor->video.mbus.field = TISP_FIELD_NONE;
	sensor->video.mbus.colorspace = wise->colorspace;
	sensor->video.fps.min = SENSOR_OUTPUT_MIN_FPS << 16 | 1;

	return 0;
}

static int __maybe_unused sc3338_init(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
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
		ret = sensor_set_attr(sd, wsize);
		sensor->video.state = TX_ISP_MODULE_INFO_DEINIT;
	}

	sensor->priv = wsize;
	return ret;
}

static int sc3338_s_stream(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	int ret = ISP_SUCCESS;

	if (init->enable) {
		if (sensor->video.state == TX_ISP_MODULE_INFO_INIT) {
			ret = sc3338_write_array(sd, sc3338_stream_on_mipi);
			sensor->video.state = TX_ISP_MODULE_INFO_BUSY;
			ISP_WARNING("sc3338 stream on\n");
		}
	} else {
		if (sensor->video.state > TX_ISP_MODULE_INFO_SLAKE) {
			ret = sc3338_write_array(sd, sc3338_stream_off_mipi);
			sensor->video.state = TX_ISP_MODULE_INFO_INIT;
			ISP_WARNING("sc3338 stream off\n");
		}
	}

	return ret;
}

static int sc3338_set_fps(struct tx_isp_subdev *sd, int fps)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	unsigned int sclk = 0;
	unsigned int hts = 0;
	unsigned int vts = 0;
	unsigned int max_fps;
	unsigned char val = 0;
	unsigned int newformat = 0; //the format is 24.8
	int ret = 0;
	printk(" \nEnter sc3338_set_fps !\n ");
	switch(sensor->info.default_boot){
	case 0:
		sclk = 101250000; /* 1250 * 1350 * 30 * 2 */
		max_fps = 30;
		break;
	default:
		ISP_ERROR("Now we do not support this framerate!!!\n");
	}

	newformat = (((fps >> 16) / (fps & 0xffff)) << 8) + ((((fps >> 16) % (fps & 0xffff)) << 8) / (fps & 0xffff));
	if(newformat > (max_fps<< 8) || newformat < (SENSOR_OUTPUT_MIN_FPS << 8)) {
		ISP_ERROR("warn: fps(%x) no in range\n", fps);
		return -1;
	}

	ret += sc3338_read(sd, 0x320c, &val);
	hts = val << 8;
	ret += sc3338_read(sd, 0x320d, &val);
	hts = (hts | val);
	if (0 != ret) {
		ISP_ERROR("err: sc3338 read err\n");
		return -1;
	}
	hts = hts << 1;

	vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);
	ret = sc3338_write(sd, 0x320f, (unsigned char)(vts & 0xff));
	ret += sc3338_write(sd, 0x320e, (unsigned char)(vts >> 8));
	if (0 != ret) {
		ISP_ERROR("err: sc3338_write err\n");
		return ret;
	}
	sensor->video.fps.value = fps;
	sensor->video.attr->total_height = vts;
	sensor->video.attr->integration_time.max = vts - 8;

	return ret;
}

static int sc3338_set_mode(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	if (wsize) {
		ret = sensor_set_attr(sd, wsize);
	}

	return ret;
}

static int sc3338_set_vflip(struct tx_isp_subdev *sd, int enable)
{
	int ret = 0;
	unsigned int mbus_code = wsize->mbus_code;
	uint8_t val = 0;
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);

	/* 2'b01:mirror,2'b10:filp */
	ret = sc3338_read(sd, 0x3221, &val);
	switch (enable) {
	case 0:
		ret += sc3338_write(sd, 0x3221, val & 0x99);
		break;
	case 1:
		ret += sc3338_write(sd, 0x3221, val | 0x06);
		break;
	case 2:
		ret += sc3338_write(sd, 0x3221, val | 0x60);
		break;
	case 3:
		ret += sc3338_write(sd, 0x3221, val | 0x66);
		break;
	}

	/* Sensor翻转时要确认Bayer阵列是否跟着变化；本Sensor只翻转寄存器，不需要切Bayer格式。 */
	sensor->video.hvflip_mode = enable;
	if (ret == ISP_SUCCESS) {
		sensor->video.mbus.code = mbus_code;
		sensor->video.mbus_change = 0;
	}

	return ret;
}

static const char *sc3338_get_divisible_clk_name(struct device *dev, int mclk)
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

static int sensor_attr_check(struct tx_isp_subdev *sd)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	struct clk *sclka;
	unsigned long rate;
	int ret;

	switch (info->default_boot) {
	case 0:
		wsize = &sc3338_win_sizes[0];
		memcpy(&(sc3338_attr.mipi), &sc3338_mipi, sizeof(sc3338_mipi));
		sc3338_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
		sc3338_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc3338_attr.again.value = 1024;
		sc3338_attr.again.max = 49035;
		sc3338_attr.again.min = 1024;
		sc3338_attr.again.apply_delay = 2;
		sc3338_attr.dgain.value = 1024;
		sc3338_attr.dgain.max = 1024;
		sc3338_attr.dgain.min = 1024;
		sc3338_attr.integration_time.value = 0x700;
		sc3338_attr.integration_time.max = 1350 - 8;
		sc3338_attr.integration_time.min = 2;
		sc3338_attr.integration_time.apply_delay = 2;
		sc3338_attr.total_width = 2500;
		sc3338_attr.total_height = 1350;
		sc3338_attr.expo_fs = 1;
		break;
	default:
		ISP_ERROR("Have no this Setting Source!!!\n");
	}

	switch(info->video_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		sc3338_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc3338_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_DVP:
		sc3338_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		ISP_ERROR("Have no this Interface Source!!!\n");
	}

	switch(info->mclk){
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

	rate = clk_get_rate(sensor->mclk);
	switch(info->default_boot){
	case 0:
		{
			const char *parent_name = NULL;
			struct clk *parent = NULL;

			if (((rate / 1000) % (27000000 / 1000)) != 0) {
				parent_name = sc3338_get_divisible_clk_name(&client->dev, 27000000);
				if (parent_name) {
					parent = devm_clk_get(&client->dev, parent_name);
					if (IS_ERR(parent)) {
						ret = -1;
						goto err_get_mclk;
					}

					ret = clk_set_parent(sclka, parent);
					if (ret)
						goto err_get_mclk;
				} else {
					parent = devm_clk_get(&client->dev, SEN_TCLK);
					if (IS_ERR(parent)) {
						pr_err("get sclka failed\n");
						ret = -1;
						goto err_get_mclk;
					}

					ret = clk_set_parent(sclka, parent);
					if (ret)
						goto err_get_mclk;

					clk_set_rate(parent, 1080000000);
				}
			}

			clk_set_rate(sensor->mclk, 27000000);
			clk_prepare_enable(sensor->mclk);
			break;
		}
	}

	ISP_WARNING("\n====>[default_boot=%d] [resolution=%dx%d] [video_interface=%d] [MCLK=%d] \n", info->default_boot, wsize->width, wsize->height, info->video_interface, info->mclk);
	reset_gpio = info->rst_gpio;
	pwdn_gpio = info->pwdn_gpio;

	sensor_set_attr(sd, wsize);
	sensor->priv = wsize;
	sensor->video.fps.value = wsize->fps;
	sensor->video.fps.max = wsize->fps;
	sensor->video.fps.apply_delay = 1;
	return 0;

err_get_mclk:
	return -1;
}

static int sc3338_g_chip_ident(struct tx_isp_subdev *sd,
			       struct tx_isp_chip_ident *chip)
{
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	unsigned int ident = 0;
	int ret = ISP_SUCCESS;

	sensor_attr_check(sd);
	if(reset_gpio != -1){
		ret = private_gpio_request(reset_gpio,"sc3338_reset");
		if(!ret){
			#if defined(CONFIG_PLATFORM_PRJ009_ATLAS) || defined(CONFIG_DT_ATLAS_PRJ009) || defined(CONFIG_DT_PRJ009_ATLAS)
			private_gpio_direction_output(reset_gpio, TX_SENSOR_RST_GPIO_LOW);
			private_msleep(5);
			private_gpio_direction_output(reset_gpio, TX_SENSOR_RST_GPIO_HIGH);
			private_msleep(5);
			private_gpio_direction_output(reset_gpio, TX_SENSOR_RST_GPIO_LOW);
			private_msleep(5);
			#else
			private_gpio_direction_output(reset_gpio, TX_SENSOR_RST_GPIO_HIGH);
			private_msleep(5);
			private_gpio_direction_output(reset_gpio, TX_SENSOR_RST_GPIO_LOW);
			private_msleep(5);
			private_gpio_direction_output(reset_gpio, TX_SENSOR_RST_GPIO_HIGH);
			private_msleep(5);
			#endif
		}else{
			ISP_ERROR("gpio requrest fail %d\n",reset_gpio);
		}
	}
	if(pwdn_gpio != -1){
		ret = private_gpio_request(pwdn_gpio,"sc3338_pwdn");
		if(!ret){
			private_gpio_direction_output(pwdn_gpio, 0);
			private_msleep(5);
			private_gpio_direction_output(pwdn_gpio, 1);
			private_msleep(5);
		}else{
			ISP_ERROR("gpio requrest fail %d\n",pwdn_gpio);
		}
	}
	ret = sc3338_detect(sd, &ident);
	if (ret) {
		ISP_ERROR("chip found @ 0x%x (%s) is not an sc3338 chip.\n",
			  client->addr, client->adapter->name);
		return ret;
	}
	ISP_WARNING("sc3338 chip found @ 0x%02x (%s)\n", client->addr, client->adapter->name);
	ISP_WARNING("sensor driver version %s\n", SENSOR_VERSION);
	if (chip) {
		memcpy(chip->name, "sc3338", sizeof("sc3338"));
		chip->ident = ident;
		chip->revision = SENSOR_VERSION;
	}

	if (sd_to_sensor_device(sd)->video.state == TX_ISP_MODULE_INFO_SLAKE) {
		ret = sc3338_write_array(sd, wsize->regs);
		if (ret)
			return ret;
		sd_to_sensor_device(sd)->video.state = TX_ISP_MODULE_INFO_INIT;
	}

	return 0;
}

static int sc3338_g_register(struct tx_isp_subdev *sd, struct tx_isp_dbg_register *reg);
static int sc3338_s_register(struct tx_isp_subdev *sd, const struct tx_isp_dbg_register *reg);

static int sc3338_subdev_sensor_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
{
	long ret = 0;
	struct tx_isp_cmd_argdata *sensor_val = arg;

	if (IS_ERR_OR_NULL(sd)) {
		ISP_ERROR("[%d]The pointer is invalid!\n", __LINE__);
		return -EINVAL;
	}
	switch (cmd) {
	case TX_ISP_IOCTL_SENSOR_EXPO:
		if (arg)
			ret = sc3338_set_expo(sd, sensor_val->value);
		break;
	case TX_ISP_IOCTL_SENSOR_INT_TIME:
		break;
	case TX_ISP_IOCTL_SENSOR_AGAIN:
		break;
	case TX_ISP_IOCTL_SENSOR_DGAIN:
		if (arg)
			ret = sc3338_set_digital_gain(sd, sensor_val->value);
		break;
	case TX_ISP_IOCTL_SENSOR_BLACK_LEVEL:
		if (arg)
			ret = sc3338_get_black_pedestal(sd, sensor_val->value);
		break;
	case TX_ISP_IOCTL_SENSOR_RESIZE:
		if (arg)
			ret = sc3338_set_mode(sd, sensor_val->value);
		break;
	case TX_ISP_IOCTL_SENSOR_PREPARE_CHANGE:
		if (arg)
			ret = sc3338_write_array(sd, sc3338_stream_off_mipi);
		break;
	case TX_ISP_IOCTL_SENSOR_FINISH_CHANGE:
		if (arg)
			ret = sc3338_write_array(sd, sc3338_stream_on_mipi);
		break;
	case TX_ISP_IOCTL_SENSOR_FPS:
		if (arg)
			ret = sc3338_set_fps(sd, sensor_val->value);
		break;
	case TX_ISP_IOCTL_SENSOR_HVFLIP:
		if (arg)
			ret = sc3338_set_vflip(sd, sensor_val->value);
		break;
	default:
		break;
	}

	return ret;
}

static int sc3338_subdev_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
{
	long ret = 0;

	if (IS_ERR_OR_NULL(sd)) {
		ISP_ERROR("[%d]The pointer is invalid!\n", __LINE__);
		return -EINVAL;
	}

	switch (cmd) {
	case TX_ISP_IOCTL_SENSOR_REGISTER:
		if (arg)
			ret = sc3338_g_chip_ident(sd, (struct tx_isp_chip_ident *)arg);
		break;
	case TX_ISP_IOCTL_SENSOR_G_REGISTER:
		if (arg)
			ret = sc3338_g_register(sd, (struct tx_isp_dbg_register *)arg);
		break;
	case TX_ISP_IOCTL_SENSOR_S_REGISTER:
		if (arg)
			ret = sc3338_s_register(sd, (const struct tx_isp_dbg_register *)arg);
		break;
	case TX_ISP_IOCTL_SENSOR_STREAM:
		if (arg)
			ret = sc3338_s_stream(sd, (struct tx_isp_cmd_argdata *)arg);
		break;
	case TX_ISP_IOCTL_SENSOR_RELEASE:
		sd_to_sensor_device(sd)->video.state = TX_ISP_MODULE_INFO_DEINIT;
		break;
	default:
		ret = sc3338_subdev_sensor_ioctl(sd, cmd, arg);
		break;
	}

	return ret;
}

static int sc3338_g_register(struct tx_isp_subdev *sd, struct tx_isp_dbg_register *reg)
{
	unsigned char val = 0;
	int len = 0;
	int ret = 0;

	len = strlen(sd->chip.name);
	if(len && strncmp(sd->chip.name, reg->name, len)){
		return -EINVAL;
	}
	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;
	ret = sc3338_read(sd, reg->reg & 0xffff, &val);
	reg->val = val;
	reg->size = 2;

	return ret;
}

static int sc3338_s_register(struct tx_isp_subdev *sd, const struct tx_isp_dbg_register *reg)
{
	int len = 0;

	len = strlen(sd->chip.name);
	if(len && strncmp(sd->chip.name, reg->name, len)){
		return -EINVAL;
	}
	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;
	sc3338_write(sd, reg->reg & 0xffff, reg->val & 0xff);

	return 0;
}

static int sc3338_probe(struct i2c_client *client,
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
	sensor->dev = &client->dev;
	sensor->video.hvflip_mode = 0;
	sensor->video.attr = &sc3338_attr;
	sensor->video.state = TX_ISP_MODULE_INFO_SLAKE;
	sd->ioctl = sc3338_subdev_ioctl;
	tx_isp_set_subdevdata(sd, client);
	tx_isp_set_subdev_hostdata(sd, sensor);
	private_i2c_set_clientdata(client, sd);
#ifdef ZRT_SENSOR_WITHOUT_INIT
	if (zrt_sensor == 1) {
		zrt_sensor = 0;
		sensor->video.state = TX_ISP_MODULE_INFO_INIT;
	}
#endif /* ZRT_SENSOR_WITHOUT_INIT */

	pr_debug("probe ok ------->sc3338\n");

	return 0;
}

static int sc3338_remove(struct i2c_client *client)
{
	struct tx_isp_subdev *sd = private_i2c_get_clientdata(client);
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);

	if (reset_gpio != -1)
		private_gpio_free(reset_gpio);
	if (pwdn_gpio != -1)
		private_gpio_free(pwdn_gpio);

	clk_disable_unprepare(sensor->mclk);
	sd->ioctl = NULL;
	kfree(sensor);

	return 0;
}

static const struct i2c_device_id sc3338_id[] = {
	{ "sc3338", 0 },
	{ }
};
#ifndef CONFIG_ZERATUL
MODULE_DEVICE_TABLE(i2c, sc3338_id);
#endif /* CONFIG_ZERATUL */

static struct i2c_driver sc3338_driver = {
	.driver = {
#ifdef CONFIG_ZERATUL
		.owner	= NULL,
#else
		.owner	= THIS_MODULE,
#endif /* CONFIG_ZERATUL */
		.name	= "sc3338",
	},
	.probe		= sc3338_probe,
	.remove		= sc3338_remove,
	.id_table	= sc3338_id,
};

#ifndef CONFIG_ZERATUL
static __init int init_sc3338(void)
{
	return private_i2c_add_driver(&sc3338_driver);
}

static __exit void exit_sc3338(void)
{
	private_i2c_del_driver(&sc3338_driver);
}

module_init(init_sc3338);
module_exit(exit_sc3338);
#endif /* CONFIG_ZERATUL */

#ifdef CONFIG_ZERATUL
static int init_first_sc3338(void)
{
	zrt_sensor = 1;
	return private_i2c_add_driver(&sc3338_driver);
}

static void exit_first_sc3338(void)
{
	private_i2c_del_driver(&sc3338_driver);
}

struct tx_isp_sensor_fast_attr sensor0 = {
	.name = "sc3338",
	.i2c_addr = 0x30,
	.width = 2304,
	.height = 1296,
#ifdef SENSOR_WDR_2_FRAME
	.wdr = 1,
#else
	.wdr = 0,
#endif /* SENSOR_WDR_2_FRAME */
	.init_sensor = init_first_sc3338,
	.exit_sensor = exit_first_sc3338};
#endif /* CONFIG_ZERATUL */

MODULE_DESCRIPTION("A low-level driver for Smartsens sc3338 sensors");
MODULE_LICENSE("GPL");
