/*
 * imx415.c
 *
 * Copyright (C) 2024 Ingenic Semiconductor Co., Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * @Settings:
 * sboot        resolution      fps       interface     mode    raw     max_fps		dvdd
 *   0           3840x2160      20          mipi       linear    10      20
 *
 * @I2C addr: 0x1a
 *
 * @FSync: None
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
#define SENSOR_VERSION  "H20250211a"





/* mode: 0表示不同步,不区分主从 1表示主机模式, 2表示从机模式, 3表示中继模式 */
static int sensor_mode = 0;
#ifndef CONFIG_ZERATUL
module_param_named(mode, sensor_mode, int, 0644);
MODULE_PARM_DESC(mode, "sensor global mode parameter");
#endif
/* #define SENSOR_TEST */

//#define SENSOR_I2C_REG_8BIT   /**< 选择Sensor寄存器地址位宽(8bit/16bit) */
//#define SENSOR_AGAIN_TABLE    /**< 选择Sensor AGain匹配方式(AGain表/非AGain表) */
//#define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
/* #define SENSOR_EXPO */
#define SENSOR_MIR_FLIP         /**< 镜像翻转功能开关 */
/* #define SENSOR_HCG */
#define SENSOR_HCG_SHORT

#define SENSOR_CHIP_ID_H    (0x28)
#define SENSOR_CHIP_ID_L    (0x23)
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MCLK 37125000
#define AGAIN_MAX_DB 0x64
#define DGAIN_MAX_DB 0x64
#define LOG2_GAIN_SHIFT 16

#ifdef CONFIG_ZERATUL
#define ZRT_SENSOR_WITHOUT_INIT
static uint8_t zrt_sensor = 0;
#endif

#ifdef SENSOR_WDR_2_FRAME
static int wdr_line = 1850;
#endif

#ifndef SENSOR_I2C_REG_8BIT
#define SENSOR_I2C_REG_16BIT
#endif /* SENSOR_I2C_REG_8BIT */
#ifdef SENSOR_I2C_REG_8BIT
#define SENSOR_REG_END    0xff
#define SENSOR_REG_DELAY  0xfe
#endif /* SENSOR_I2C_REG_8BIT */
#ifdef SENSOR_I2C_REG_16BIT
#define SENSOR_REG_END    0xffff
#define SENSOR_REG_DELAY  0xfffe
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

struct tx_isp_sensor_attribute imx415_attr;

/*
 * The part of driver maybe modify about different sensor and different board.
 */
struct again_lut {
    unsigned int value;
    unsigned int gain;
};

static struct again_lut imx415_again_lut[] = {
	{0x00, 1024},
	{0x01, 1060},
	{0x02, 1097},
	{0x03, 1136},
	{0x04, 1176},
	{0x05, 1218},
	{0x06, 1261},
	{0x07, 1305},
	{0x08, 1351},
	{0x09, 1399},
	{0x0a, 1448},
	{0x0b, 1499},
	{0x0c, 1552},
	{0x0d, 1607},
	{0x0e, 1663},
	{0x0f, 1722},
	{0x10, 1783},
	{0x11, 1846},
	{0x12, 1911},
	{0x13, 1978},
	{0x14, 2048},
	{0x15, 2120},
	{0x16, 2195},
	{0x17, 2272},
	{0x18, 2353},
	{0x19, 2435},
	{0x1a, 2521},
	{0x1b, 2610},
	{0x1c, 2702},
	{0x1d, 2798},
	{0x1e, 2896},
	{0x1f, 2998},
	{0x20, 3104},
	{0x21, 3214},
	{0x22, 3327},
	{0x23, 3444},
	{0x24, 3566},
	{0x25, 3692},
	{0x26, 3822},
	{0x27, 3956},
	{0x28, 4096},
	{0x29, 4240},
	{0x2a, 4390},
	{0x2b, 4545},
	{0x2c, 4705},
	{0x2d, 4871},
	{0x2e, 5043},
	{0x2f, 5221},
	{0x30, 5405},
	{0x31, 5595},
	{0x32, 5793},
	{0x33, 5997},
	{0x34, 6208},
	{0x35, 6427},
	{0x36, 6654},
	{0x37, 6889},
	{0x38, 7132},
	{0x39, 7383},
	{0x3a, 7643},
	{0x3b, 7913},
	{0x3c, 8192},
	{0x3d, 8481},
	{0x3e, 8780},
	{0x3f, 9090},
	{0x40, 9410},
	{0x41, 9742},
	{0x42, 10086},
	{0x43, 10441},
	{0x44, 10809},
	{0x45, 11191},
	{0x46, 11585},
	{0x47, 11994},
	{0x48, 12417},
	{0x49, 12855},
	{0x4a, 13308},
	{0x4b, 13777},
	{0x4c, 14263},
	{0x4d, 14766},
	{0x4e, 15287},
	{0x4f, 15826},
	{0x50, 16384},
	{0x51, 16962},
	{0x52, 17560},
	{0x53, 18179},
	{0x54, 18820},
	{0x55, 19484},
	{0x56, 20171},
	{0x57, 20882},
	{0x58, 21619},
	{0x59, 22381},
	{0x5a, 23170},
	{0x5b, 23988},
	{0x5c, 24834},
	{0x5d, 25709},
	{0x5e, 26616},
	{0x5f, 27554},
	{0x60, 28526},
	{0x61, 29532},
	{0x62, 30574},
	{0x63, 31652},
	{0x64, 32768},
	{0x65, 33924},
	{0x66, 35120},
	{0x67, 36358},
	{0x68, 37641},
	{0x69, 38968},
	{0x6a, 40342},
	{0x6b, 41765},
	{0x6c, 43238},
	{0x6d, 44762},
	{0x6e, 46341},
	{0x6f, 47975},
	{0x70, 49667},
	{0x71, 51419},
	{0x72, 53232},
	{0x73, 55109},
	{0x74, 57052},
	{0x75, 59064},
	{0x76, 61147},
	{0x77, 63304},
	{0x78, 65536},
	{0x79, 67847},
	{0x7a, 70240},
	{0x7b, 72717},
};

#define IMX415_AGAIN_MAX (imx415_again_lut[ARRAY_SIZE(imx415_again_lut) - 1].gain)

static unsigned int imx415_alloc_again_lut(unsigned int isp_gain, unsigned int *sensor_again)
{
    int i;

    if (isp_gain == 0) {
        *sensor_again = imx415_again_lut[0].value;
        return 0;
    }

    for (i = 1; i < ARRAY_SIZE(imx415_again_lut); i++) {
        if (isp_gain < imx415_again_lut[i].gain) {
            *sensor_again = imx415_again_lut[i - 1].value;
            return imx415_again_lut[i - 1].gain;
        }
    }

    *sensor_again = imx415_again_lut[ARRAY_SIZE(imx415_again_lut) - 1].value;
    return IMX415_AGAIN_MAX;
}

unsigned int imx415_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
    return imx415_alloc_again_lut(isp_gain, sensor_again);
#endif /* SENSOR_TEST */

    return isp_gain;
}

#ifdef SENSOR_WDR_2_FRAME
unsigned int imx415_alloc_again_short(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
    return imx415_alloc_again_lut(isp_gain, sensor_again);
#endif /* SENSOR_TEST */

    return isp_gain;
}
#endif /* SENSOR_WDR_2_FRAME */

unsigned int imx415_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
    return 0;
}

#ifdef SENSOR_HCG
unsigned int imx415_alloc_hcg(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg)
{

    return isp_gain;
}
#endif /* SENSOR_HCG */

#ifdef SENSOR_HCG_SHORT
unsigned int imx415_alloc_hcg_short(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg)
{

    return isp_gain;
}
#endif /* SENSOR_HCG_SHORT */

struct tx_isp_mipi_bus imx415_mipi_linear = {
    .mode = SENSOR_MIPI_SONY_MODE,
    .clk = 891,
    .lans = 2,
    .image_twidth = 3840,
    .image_theight = 2160,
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
    .mipi_sc.data_type_en = 1,
    .mipi_sc.data_type_value = RAW10,
    .mipi_sc.del_start = 0,
    .mipi_sc.sensor_frame_mode = TX_SENSOR_DEFAULT_FRAME_MODE,
    .mipi_sc.sensor_fid_mode = 0,
    .mipi_sc.sensor_mode = TX_SENSOR_DEFAULT_MODE,
};

struct tx_isp_dvp_bus imx415_dvp = {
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

struct tx_isp_sensor_attribute imx415_attr = {
    .name = "imx415",
    .chip_id = 0x2823,
    .cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
    .cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
    .cbus_device = 0x1a,
    .sensor_ctrl.alloc_again = imx415_alloc_again,
    .sensor_ctrl.alloc_dgain = imx415_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
    .sensor_ctrl.alloc_again_short = imx415_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

    .dgain = {0},
    .dgain_short = {0},
};

static struct regval_list imx415_init_regs_3840_2160_20fps_mipi[] = {
	{0x3008, 0x7F},
	{0x300A, 0x5B},
	{0x301C, 0x04},
	{0x3024, 0xB2},//vts = 0x8b2 = 2262
	{0x3025, 0x08},//
	{0x3028, 0x84},//hts = 0x684 = 1668
	{0x3029, 0x06},//
	{0x3031, 0x00},
	{0x3032, 0x00},
	{0x3033, 0x05},
	{0x3040, 0x0C},
	{0x3042, 0x00},
	{0x3044, 0x20},
	{0x3046, 0xE0},
	{0x3047, 0x10},
	{0x3050, 0x08},
	{0x30C1, 0x00},
	{0x3116, 0x24},
	{0x311E, 0x24},
	{0x32D4, 0x21},
	{0x32EC, 0xA1},
	{0x344C, 0x2B},
	{0x344D, 0x01},
	{0x344E, 0xED},
	{0x344F, 0x01},
	{0x3450, 0xF6},
	{0x3451, 0x02},
	{0x3452, 0x7F},
	{0x3453, 0x03},
	{0x358A, 0x04},
	{0x35A1, 0x02},
	{0x35EC, 0x27},
	{0x35EE, 0x8D},
	{0x35F0, 0x8D},
	{0x35F2, 0x29},
	{0x36BC, 0x0C},
	{0x36CC, 0x53},
	{0x36CD, 0x00},
	{0x36CE, 0x3C},
	{0x36D0, 0x8C},
	{0x36D1, 0x00},
	{0x36D2, 0x71},
	{0x36D4, 0x3C},
	{0x36D6, 0x53},
	{0x36D7, 0x00},
	{0x36D8, 0x71},
	{0x36DA, 0x8C},
	{0x36DB, 0x00},
	{0x3701, 0x00},
	{0x3720, 0x00},
	{0x3724, 0x02},
	{0x3726, 0x02},
	{0x3732, 0x02},
	{0x3734, 0x03},
	{0x3736, 0x03},
	{0x3742, 0x03},
	{0x3862, 0xE0},
	{0x38CC, 0x30},
	{0x38CD, 0x2F},
	{0x395C, 0x0C},
	{0x39A4, 0x07},
	{0x39A8, 0x32},
	{0x39AA, 0x32},
	{0x39AC, 0x32},
	{0x39AE, 0x32},
	{0x39B0, 0x32},
	{0x39B2, 0x2F},
	{0x39B4, 0x2D},
	{0x39B6, 0x28},
	{0x39B8, 0x30},
	{0x39BA, 0x30},
	{0x39BC, 0x30},
	{0x39BE, 0x30},
	{0x39C0, 0x30},
	{0x39C2, 0x2E},
	{0x39C4, 0x2B},
	{0x39C6, 0x25},
	{0x3A42, 0xD1},
	{0x3A4C, 0x77},
	{0x3AE0, 0x02},
	{0x3AEC, 0x0C},
	{0x3B00, 0x2E},
	{0x3B06, 0x29},
	{0x3B98, 0x25},
	{0x3B99, 0x21},
	{0x3B9B, 0x13},
	{0x3B9C, 0x13},
	{0x3B9D, 0x13},
	{0x3B9E, 0x13},
	{0x3BA1, 0x00},
	{0x3BA2, 0x06},
	{0x3BA3, 0x0B},
	{0x3BA4, 0x10},
	{0x3BA5, 0x14},
	{0x3BA6, 0x18},
	{0x3BA7, 0x1A},
	{0x3BA8, 0x1A},
	{0x3BA9, 0x1A},
	{0x3BAC, 0xED},
	{0x3BAD, 0x01},
	{0x3BAE, 0xF6},
	{0x3BAF, 0x02},
	{0x3BB0, 0xA2},
	{0x3BB1, 0x03},
	{0x3BB2, 0xE0},
	{0x3BB3, 0x03},
	{0x3BB4, 0xE0},
	{0x3BB5, 0x03},
	{0x3BB6, 0xE0},
	{0x3BB7, 0x03},
	{0x3BB8, 0xE0},
	{0x3BBA, 0xE0},
	{0x3BBC, 0xDA},
	{0x3BBE, 0x88},
	{0x3BC0, 0x44},
	{0x3BC2, 0x7B},
	{0x3BC4, 0xA2},
	{0x3BC8, 0xBD},
	{0x3BCA, 0xBD},
	{0x4001, 0x01},
	{0x4004, 0x48},
	{0x4005, 0x09},
	{0x400C, 0x00},
	{0x4018, 0x7F},
	{0x401A, 0x37},
	{0x401C, 0x37},
	{0x401E, 0xF7},
	{0x401F, 0x00},
	{0x4020, 0x3F},
	{0x4022, 0x6F},
	{0x4024, 0x3F},
	{0x4026, 0x5F},
	{0x4028, 0x2F},
	{0x4074, 0x01},
    {0x3030, 0x02},
    /* {0x3000, 0x00}, */
    {SENSOR_REG_DELAY, 0x1e},
    {0x3002, 0x00},
    {SENSOR_REG_END, 0x00},/* END MARKER */
};

/*
 * the order of the imx415_win_sizes is [full_resolution, preview_resolution].
 */
static struct tx_isp_sensor_win_setting imx415_win_sizes[] = {
    /* 3840*2160@25fps [0] */
    {
        .width          = 3840,
        .height         = 2160,
        .fps            = 20 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SGBRG10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        .regs           = imx415_init_regs_3840_2160_20fps_mipi,
    },
};

static struct tx_isp_sensor_win_setting *wsize = &imx415_win_sizes[0];

/*
 * the part of driver was fixed.
 */

static struct regval_list imx415_stream_on_mipi[] = {
    {0x3000, 0x00},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list imx415_stream_off_mipi[] = {
    {0x3000, 0x01},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

#ifdef SENSOR_I2C_REG_8BIT
int imx415_read(struct tx_isp_subdev *sd, unsigned char reg,
                  unsigned char *value)
{
    struct i2c_client *client = tx_isp_get_subdevdata(sd);
    struct i2c_msg msg[2] = {
        [0] = {
            .addr	= client->addr,
            .flags	= 0,
            .len	= 1,
            .buf	= &reg,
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

int imx415_write(struct tx_isp_subdev *sd, unsigned char reg,
                   unsigned char value)
{
    struct i2c_client *client = tx_isp_get_subdevdata(sd);
    unsigned char buf[2] = {reg, value};
    struct i2c_msg msg = {
        .addr	= client->addr,
        .flags	= 0,
        .len	= 2,
        .buf	= buf,
    };
    int ret;
    ret = private_i2c_transfer(client->adapter, &msg, 1);
    if (ret > 0)
        ret = 0;

    return ret;
}

#if 0
static int imx415_read_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
    int ret;
    unsigned char val;
    while (vals->reg_num != SENSOR_REG_END) {
        if (vals->reg_num == SENSOR_REG_DELAY) {
            private_msleep(vals->value);
        } else {
            ret = imx415_read(sd, vals->reg_num, &val);
            /* printk("{0x%x, 0x%x}\n", vals->reg_num, val); */
            if (ret < 0)
                return ret;
        }
        vals++;
    }

    return 0;
}
#endif

static int imx415_write_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
    int ret;
    while (vals->reg_num != SENSOR_REG_END) {
        if (vals->reg_num == SENSOR_REG_DELAY) {
            private_msleep(vals->value);
        } else {
            ret = imx415_write(sd, vals->reg_num, vals->value);
            if (ret < 0)
                return ret;
        }
        vals++;
    }

    return 0;
}
#endif  /* SENSOR_I2C_REG_8BIT */

#ifdef SENSOR_I2C_REG_16BIT

int imx415_read(struct tx_isp_subdev *sd, uint16_t reg,
                  unsigned char *value) {
    int ret;
    struct i2c_client *client = tx_isp_get_subdevdata(sd);
    uint8_t buf[2] = {(reg >> 8) & 0xff, reg & 0xff};
    struct i2c_msg msg[2] = {
        [0] = {
            .addr   = client->addr,
            .flags  = 0,
            .len    = 2,
            .buf    = buf,
        },
        [1] = {
            .addr   = client->addr,
            .flags  = I2C_M_RD,
            .len    = 1,
            .buf    = value,
        }
    };

    ret = private_i2c_transfer(client->adapter, msg, 2);
    if (ret > 0)
        ret = 0;

    return ret;
}

int imx415_write(struct tx_isp_subdev *sd, uint16_t reg,
                   unsigned char value)
{
    struct i2c_client *client = tx_isp_get_subdevdata(sd);
    uint8_t buf[3] = {(reg >> 8) & 0xff, reg & 0xff, value};
    struct i2c_msg msg = {
        .addr   = client->addr,
        .flags  = 0,
        .len    = 3,
        .buf    = buf,
    };
    int ret;
    ret = private_i2c_transfer(client->adapter, &msg, 1);
    if (ret > 0)
        ret = 0;

    return ret;
}

#if 0
static int imx415_read_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
    int ret;
    unsigned char val;
    while (vals->reg_num != SENSOR_REG_END) {
        if (vals->reg_num == SENSOR_REG_DELAY) {
            private_msleep(vals->value);
        } else {
            ret = imx415_read(sd, vals->reg_num, &val);
            if (ret < 0)
                return ret;
        }
        vals++;
    }
    return 0;
}
#endif

static int imx415_write_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
    int ret;
    while (vals->reg_num != SENSOR_REG_END) {
        if (vals->reg_num == SENSOR_REG_DELAY) {
            private_msleep(vals->value);
        } else {
            ret = imx415_write(sd, vals->reg_num, vals->value);
            if (ret < 0)
                return ret;
        }
        vals++;
    }

    return 0;
}
#endif  /* SENSOR_I2C_REG_16BIT */

static const char *imx415_get_divisible_clk_name(struct device *dev, int mclk)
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

static int imx415_clk_set(struct tx_isp_subdev *sd, struct clk *sclka, int mclk)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	const char *parent_name = NULL;
	struct clk *parent = NULL;
	unsigned long rate;
	int ret = ISP_SUCCESS;

	rate = clk_get_rate(sensor->mclk);
	if (((rate / 1000) % (mclk / 1000)) != 0) {
		parent_name = imx415_get_divisible_clk_name(&client->dev, mclk);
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

static int imx415_attr_set(struct tx_isp_subdev *sd, struct tx_isp_sensor_win_setting *wise)
{
    struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);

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

    return ISP_SUCCESS;
}

static int imx415_setting_select(struct tx_isp_subdev *sd, int deboot)
{
    int ret = ISP_SUCCESS;

    switch (deboot) {
    case 0:
        wsize = &imx415_win_sizes[0];
        imx415_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        imx415_attr.again.value = 0;
        imx415_attr.again.max = IMX415_AGAIN_MAX;
        imx415_attr.again.min = 0;
        imx415_attr.again.apply_delay = 2;
        imx415_attr.dgain.value = 1024;
        imx415_attr.dgain.max = 1024;
        imx415_attr.dgain.min = 1024;

        imx415_attr.integration_time.value = 1374;
        imx415_attr.integration_time.max = 2262 - 8;
        imx415_attr.integration_time.min = 4;
        imx415_attr.integration_time.apply_delay = 2;

        imx415_attr.total_width = 1168;
        imx415_attr.total_height = 2262;

        imx415_attr.expo_fs = 1;

#ifdef SENSOR_HCG
        imx415_attr.hcg.base_gain = ;
        imx415_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

        memcpy((void *)(&(imx415_attr.mipi)), (void *)(&imx415_mipi_linear), sizeof(imx415_attr.mipi));
        break;
    default:
        ISP_ERROR("Have no this Setting Source!!!\n");
        break;
    }

    return ret;
}

static int imx415_attr_check(struct tx_isp_subdev *sd)
{
    struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
    struct tx_isp_sensor_register_info *info = &sensor->info;
    struct i2c_client *client = tx_isp_get_subdevdata(sd);
    struct clk *sclka;
    int ret = ISP_SUCCESS;

    imx415_setting_select(sd, info->default_boot);

    switch (info->video_interface) {
    case TISP_SENSOR_VI_MIPI_CSI0:
        imx415_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
        imx415_attr.mipi.index = 0;
        break;
    case TISP_SENSOR_VI_MIPI_CSI1:
        imx415_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
        imx415_attr.mipi.index = 1;
        break;
    case TISP_SENSOR_VI_DVP:
        imx415_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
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

	    ret = imx415_clk_set(sd, sclka, SENSOR_MCLK);
	    if (ret) {
	        ISP_ERROR("MCLK configuration failed!!!\n");
	    }
	}

    sensor->video.mbus.code = wsize->mbus_code;
    sensor->video.fps.value = wsize->fps;
    sensor->video.fps.max = wsize->fps;
    sensor->video.fps.apply_delay = 1;
    imx415_attr_set(sd, wsize);
    sensor->priv = wsize;

    return 0;

err_get_mclk:
    return -1;
}

static int imx415_detect(struct tx_isp_subdev *sd, unsigned int *ident)
{
    unsigned char v;
    int ret;

    ret = imx415_read(sd, 0x3b00, &v);
    pr_debug("-----%s: %d ret = %d, v = 0x%02x\n", __func__, __LINE__, ret, v);
    if (ret < 0)
        return ret;
    if (v != SENSOR_CHIP_ID_H)
        return -ENODEV;
    *ident = v;

    ret = imx415_read(sd, 0x3b06, &v);
    pr_debug("-----%s: %d ret = %d, v = 0x%02x\n", __func__, __LINE__, ret, v);
    if (ret < 0)
        return ret;
    if (v != SENSOR_CHIP_ID_L)
        return -ENODEV;
    *ident = (*ident << 8) | v;

    return 0;
}

static int imx415_g_chip_ident(struct tx_isp_subdev *sd,
                                 struct tx_isp_chip_ident *chip)
{
    struct i2c_client *client = tx_isp_get_subdevdata(sd);
    struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
    struct tx_isp_sensor_register_info *info = &sensor->info;
    unsigned int ident = 0;
    int ret = ISP_SUCCESS;

    imx415_attr_check(sd);
	if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
	    if (info->rst_gpio != -1) {
	        ret = private_gpio_request(info->rst_gpio, "imx415_reset");
	        if (!ret) {
	            #if defined(CONFIG_PLATFORM_PRJ009_ATLAS) || defined(CONFIG_DT_ATLAS_PRJ009) || defined(CONFIG_DT_PRJ009_ATLAS)
	            private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_HIGH);
	            private_msleep(10);
	            private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_LOW);
	            private_msleep(10);
	            #else
	            private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_LOW);
	            private_msleep(10);
	            private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_HIGH);
	            private_msleep(10);
	            #endif
	        } else {
	            ISP_ERROR("gpio requrest fail %d\n", info->rst_gpio);
	        }
	    }
	    if (info->pwdn_gpio != -1) {
	        ret = private_gpio_request(info->pwdn_gpio, "imx415_pwdn");
	        if (!ret) {
	            private_gpio_direction_output(info->pwdn_gpio, 1);
	            private_msleep(10);
	            private_gpio_direction_output(info->pwdn_gpio, 0);
	            private_msleep(10);
	        } else {
	            ISP_ERROR("gpio requrest fail %d\n", info->pwdn_gpio);
	        }
	    }
	    ret = imx415_detect(sd, &ident);
	    if (ret) {
	        ISP_ERROR("chip found @ 0x%x (%s) is not an imx415 chip.\n",
	                  client->addr, client->adapter->name);
	        return ret;
	    }
	}

    ISP_WARNING("===================================================\n");
    ISP_WARNING("Template version is %s\n", TVERSION);
    ISP_WARNING("Sensor driver version is %s\n", SENSOR_VERSION);
    ISP_WARNING("Sensor name is %s\n", imx415_attr.name);
    ISP_WARNING("Sensor chip found @ 0x%02x (%s)\n", client->addr, client->adapter->name);
    ISP_WARNING("Sensor video interface is %d\n", info->video_interface);
    ISP_WARNING("Sensor default boot is [%d-->%dx%d@(%d/%d)fps]\n",
                info->default_boot, wsize->width, wsize->height, wsize->fps >> 16, wsize->fps&0xffff);
    ISP_WARNING("===================================================\n");

    if (chip) {
        memcpy(chip->name, "imx415", sizeof("imx415"));
        chip->ident = ident;
        chip->revision = SENSOR_VERSION;
    }

    if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
        ret = imx415_write_array(sd, wsize->regs);
        if (ret)
            return ret;
        sensor->video.state = TX_ISP_MODULE_INFO_INIT;
    }

    return 0;
}

static int __maybe_unused imx415_reset(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
    return 0;
}

static int __maybe_unused imx415_init(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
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
        ret = imx415_attr_set(sd, wsize);
        sensor->video.state = TX_ISP_MODULE_INFO_DEINIT;
    }

    return ret;
}

static int imx415_g_register(struct tx_isp_subdev *sd, struct tx_isp_dbg_register *reg)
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
    ret = imx415_read(sd, reg->reg & 0xffff, &val);
    reg->val = val;
    reg->size = 2;

    return ret;
}

static int imx415_s_register(struct tx_isp_subdev *sd, const struct tx_isp_dbg_register *reg)
{
    int len = 0;

    len = strlen(sd->chip.name);
    if (len && strncmp(sd->chip.name, reg->name, len)) {
        return -EINVAL;
    }
    if (!capable(CAP_SYS_ADMIN))
        return -EPERM;
    imx415_write(sd, reg->reg & 0xffff, reg->val & 0xff);

    return 0;
}

static int imx415_s_stream(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
    struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
    int ret = ISP_SUCCESS;

    if (init->enable) {
        if (sensor->video.state == TX_ISP_MODULE_INFO_INIT) {
            ret = imx415_write_array(sd, imx415_stream_on_mipi);
            sensor->video.state = TX_ISP_MODULE_INFO_BUSY;
            pr_debug("imx415 stream on\n");
        }

    } else {
        if (sensor->video.state > TX_ISP_MODULE_INFO_SLAKE) {
            ret = imx415_write_array(sd, imx415_stream_off_mipi);
            sensor->video.state = TX_ISP_MODULE_INFO_INIT;
            pr_debug("imx415 stream off\n");
        }
    }

    return ret;
}

#ifndef SENSOR_TEST
#ifdef SENSOR_EXPO
static int imx415_set_expo(struct tx_isp_subdev *sd, int value)
{
    int ret = ISP_SUCCESS;
    int it = value & 0xffff;
    int again = (value & 0xffff0000) >> 16;

    ...;

    return ret;
}
#else
static int imx415_set_integration_time(struct tx_isp_subdev *sd, int value)
{
    int ret = ISP_SUCCESS;
    unsigned short shs = 0;
    unsigned short vmax = 0;

	vmax = imx415_attr.total_height;
	shs = vmax - value;
	ret = imx415_write(sd, 0x3050, (unsigned char)(shs & 0xff));
	ret += imx415_write(sd, 0x3051, (unsigned char)((shs >> 8) & 0xff));
	ret += imx415_write(sd, 0x3052, (unsigned char)((shs >> 16) & 0x0f));

    return ret;
}

static int imx415_set_analog_gain(struct tx_isp_subdev *sd, int value)
{
    int ret = ISP_SUCCESS;

    ret += imx415_write(sd, 0x3090, (unsigned char)(value & 0xff));
    ret += imx415_write(sd, 0x3091, (unsigned char)((value >> 8) & 0xff));

    return ret;
}
#endif /* SENSOR_EXPO */

static int imx415_set_digital_gain(struct tx_isp_subdev *sd, int value)
{
    return 0;
}

static int imx415_get_black_pedestal(struct tx_isp_subdev *sd, int value)
{
    return 0;
}

static int imx415_set_mode(struct tx_isp_subdev *sd, int value)
{
    int ret = ISP_SUCCESS;

    if (wsize) {
        ret = imx415_attr_set(sd, wsize);
    }

    return ret;
}

static int imx415_set_fps(struct tx_isp_subdev *sd, int fps)
{
    struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
    struct tx_isp_sensor_register_info *info = &sensor->info;
    unsigned int sclk = 0;
    unsigned int hts = 0;
    unsigned int vts = 0;
    unsigned char val = 0;
    unsigned int newformat = 0; //the format is 24.8
    unsigned int max_fps = 0;
    int ret = ISP_SUCCESS;

    switch (info->default_boot) {
    case 0:
        sclk = 1688 * 2262 * 20;
        break;
    default:
        ret = -1;
        ISP_ERROR("Now we do not support this framerate!!!\n");
    }

    max_fps = wsize->fps;
    newformat = (((fps >> 16) / (fps & 0xffff)) << 8) + ((((fps >> 16) % (fps & 0xffff)) << 8) / (fps & 0xffff));
    if (newformat > (max_fps << 8) || newformat < (SENSOR_OUTPUT_MIN_FPS << 8)) {
        ISP_ERROR("warn: fps(%d/%d) no in range\n", fps >> 16, fps & 0xffff);
        return -1;
    }

    val = 0;
    ret += imx415_read(sd, 0x3029, &val);
    hts = val << 8;
    val = 0;
    ret += imx415_read(sd, 0x3028, &val);
    hts |= val;
    if (0 != ret) {
        ISP_ERROR("err: imx415 read err\n");
        return ret;
    }

    vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

    ret += imx415_write(sd, 0x3001, 0x01);
    ret += imx415_write(sd, 0x3026, (unsigned char)((vts & 0xf0000) >> 16));
    ret += imx415_write(sd, 0x3025, (unsigned char)((vts & 0xff00) >> 8));
    ret += imx415_write(sd, 0x3024, (unsigned char)(vts & 0xff));
    ret += imx415_write(sd, 0x3001, 0x00);

    if (0 != ret) {
        ISP_ERROR("err: imx415_write err\n");
        return ret;
    }

    sensor->video.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
    /* Linear mode */
    sensor->video.attr->total_height = vts;
    sensor->video.attr->integration_time.max = vts - 8;
#else
    /* WDR mode */
    switch (info->default_boot) {
    case 0:
        sensor->video.attr->total_height = vts;
        sensor->video.attr->integration_time.max = vts - 8;
        break;
    case 1:
        sensor->video.attr->total_height = vts;
        sensor->video.attr->integration_time.max = vts - 8 - 232;
        sensor->video.attr->integration_time_short.max = 232;
        break;
    default:
        ret = -1;
        ISP_ERROR("Now we do not support this framerate!!!\n");
    }
#endif /* SENSOR_WDR_2_FRAME */

    return ret;
}

static int imx415_set_hvflip(struct tx_isp_subdev *sd, void *arg)
{
#ifdef SENSOR_MIR_FLIP
    struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
    struct tx_isp_hvflip_par *par = (struct tx_isp_hvflip_par *)arg;
    int ret = ISP_SUCCESS;
	unsigned int mbus_code = wsize->mbus_code;
    uint8_t val = 0;

    par->drop_frame = 0;
    par->reset = 0;

    /* 2'b01:mirror,2'b10:filp */
    switch(par->hvflip) {
    case TX_ISP_SENSOR_HVFLIP_NOMAL:
        val &= 0xfc;
        break;
    case TX_ISP_SENSOR_HVFLIP_HFLIP:
        val |= 0x01;
        break;
    case TX_ISP_SENSOR_HVFLIP_VFLIP:
        val |= 0x02;
        break;
    case TX_ISP_SENSOR_HVFLIP_HVFLIP:
        val |= 0x03;
        break;
    }
    ret = imx415_write(sd, 0x3030, val);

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
static int imx415_set_expo_short(struct tx_isp_subdev *sd, int value)
{
    int ret = ISP_SUCCESS;

    ...;

    return ret;
}
#else
static int imx415_set_analog_gain_short(struct tx_isp_subdev *sd, int value)
{
    int ret = ISP_SUCCESS;

    ret += imx415_write(sd, 0x3092, (unsigned char)(value & 0xff));
    ret += imx415_write(sd, 0x3093, (unsigned char)((value >> 8) & 0xff));

    return ret;
}

static int imx415_set_integration_time_short(struct tx_isp_subdev *sd, int value)
{
    int ret = ISP_SUCCESS;
    unsigned short shs1 = 0;
    int rhs1 = 473;

    shs1 = rhs1 - (value << 1);
    ret = imx415_write(sd, 0x3054, (unsigned char)(shs1 & 0xff));
    ret += imx415_write(sd, 0x3055, (unsigned char)((shs1 >> 8) & 0xff));
    ret += imx415_write(sd, 0x3056, (unsigned char)((shs1 >> 16) & 0x3));

    return ret;
}
#endif /* SENSOR_EXPO */

static int imx415_set_wdr_stop(struct tx_isp_subdev *sd, void *arg)
{
    struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
    struct tx_isp_sensor_register_info *info = &sensor->info;
    struct tx_isp_wdr_par *par = (struct tx_isp_wdr_par *)arg;
    int ret = ISP_SUCCESS;

    ret = imx415_write_array(sd, imx415_stream_off_mipi);
    if (par->wdr_en == 1) {
        if (par->boot == -1) {
            info->default_boot = 1;
        }
        imx415_setting_select(sd, 1);
        imx415_attr_set(sd, wsize);
    } else if (par->wdr_en == 0) {
        if (par->boot == -1) {
            info->default_boot = 0;
        }
        imx415_setting_select(sd, 0);
        imx415_attr_set(sd, wsize);
    } else {
        ISP_ERROR("Can not support this data type!!!");
        return -1;
    }

    return 0;
}

static int imx415_set_wdr(struct tx_isp_subdev *sd, void *arg)
{
    struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
    /* struct tx_isp_wdr_par *par = (struct tx_isp_wdr_par *)arg; */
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

    ret = imx415_write_array(sd, wsize->regs);
    ret = imx415_write_array(sd, imx415_stream_on_mipi);

    return 0;
}
#endif /* SENSOR_WDR_2_FRAME */

static int imx415_subdev_sensor_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
{
    long ret = 0;
    struct tx_isp_cmd_argdata *sensor_val = arg;

    switch (cmd) {
#ifdef SENSOR_EXPO
    case TX_ISP_IOCTL_SENSOR_EXPO:
        if (arg)
            ret = imx415_set_expo(sd, sensor_val->value);
        break;
#else
    case TX_ISP_IOCTL_SENSOR_INT_TIME:
        if (arg)
            ret = imx415_set_integration_time(sd, sensor_val->value);
        break;
    case TX_ISP_IOCTL_SENSOR_AGAIN:
        if (arg)
            ret = imx415_set_analog_gain(sd, sensor_val->value);
        break;
#endif /* SENSOR_EXPO */
    case TX_ISP_IOCTL_SENSOR_DGAIN:
        if (arg)
            ret = imx415_set_digital_gain(sd, sensor_val->value);
        break;
    case TX_ISP_IOCTL_SENSOR_BLACK_LEVEL:
        if (arg)
            ret = imx415_get_black_pedestal(sd, sensor_val->value);
        break;
    case TX_ISP_IOCTL_SENSOR_RESIZE:
        if (arg)
            ret = imx415_set_mode(sd, sensor_val->value);
        break;
    case TX_ISP_IOCTL_SENSOR_PREPARE_CHANGE:
        if (arg)
            ret = imx415_write_array(sd, imx415_stream_off_mipi);
        break;
    case TX_ISP_IOCTL_SENSOR_FINISH_CHANGE:
        if (arg)
            ret = imx415_write_array(sd, imx415_stream_on_mipi);
        break;
    case TX_ISP_IOCTL_SENSOR_FPS:
        if (arg)
            ret = imx415_set_fps(sd, sensor_val->value);
        break;
    case TX_ISP_IOCTL_SENSOR_HVFLIP:
        if (arg)
            ret = imx415_set_hvflip(sd, (void *)sensor_val->value);
        break;
#ifdef SENSOR_WDR_2_FRAME
#ifdef SENSOR_EXPO
    case TX_ISP_IOCTL_SENSOR_EXPO_SHORT:
        if (arg)
            ret = imx415_set_expo_short(sd, sensor_val->value);
        break;
#else
    case TX_ISP_IOCTL_SENSOR_INT_TIME_SHORT:
        if (arg)
            ret = imx415_set_integration_time_short(sd, sensor_val->value);
        break;
    case TX_ISP_IOCTL_SENSOR_AGAIN_SHORT:
        if (arg)
            ret = imx415_set_analog_gain_short(sd, sensor_val->value);
        break;
#endif /* SENSOR_EXPO */
    case TX_ISP_IOCTL_SENSOR_WDR:
        if (arg)
            ret = imx415_set_wdr(sd, (void *)sensor_val->value);
        break;
    case TX_ISP_IOCTL_SENSOR_WDR_STOP:
        if (arg)
            ret = imx415_set_wdr_stop(sd, (void *)sensor_val->value);
        break;
#endif /* SENSOR_WDR_2_FRAME */
    default:
        break;
    }

    return ret;
}

static int imx415_subdev_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
{
    long ret = 0;

    if (IS_ERR_OR_NULL(sd)) {
        ISP_ERROR("[%d]The pointer is invalid!\n", __LINE__);
        return -EINVAL;
    }

    switch (cmd) {
    case TX_ISP_IOCTL_SENSOR_REGISTER:
        if (arg)
            ret = imx415_g_chip_ident(sd, (struct tx_isp_chip_ident *)arg);
        break;
    case TX_ISP_IOCTL_SENSOR_G_REGISTER:
        if (arg)
            ret = imx415_g_register(sd, (struct tx_isp_dbg_register *)arg);
        break;
    case TX_ISP_IOCTL_SENSOR_S_REGISTER:
        if (arg)
            ret = imx415_s_register(sd, (const struct tx_isp_dbg_register *)arg);
        break;
    case TX_ISP_IOCTL_SENSOR_STREAM:
        if (arg)
            ret = imx415_s_stream(sd, (struct tx_isp_cmd_argdata *)arg);
        break;
    case TX_ISP_IOCTL_SENSOR_RELEASE:
        sd_to_sensor_device(sd)->video.state = TX_ISP_MODULE_INFO_DEINIT;
        break;
    default:
        ret = imx415_subdev_sensor_ioctl(sd, cmd, arg);
        break;
    }

    return ret;
}
#endif /* SENSOR_TEST */

static int imx415_probe(struct i2c_client *client,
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
    sensor->video.attr = &imx415_attr;
    sensor->video.state = TX_ISP_MODULE_INFO_SLAKE;
    sensor->dev = &client->dev;
#ifndef SENSOR_TEST
    sd->ioctl = imx415_subdev_ioctl;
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

    pr_debug("probe ok ------->imx415\n");

    return 0;
}

static int imx415_remove(struct i2c_client *client)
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

static const struct i2c_device_id imx415_id[] = {
    {"imx415", 0},
    {}
};
#ifndef CONFIG_ZERATUL
MODULE_DEVICE_TABLE(i2c, imx415_id);
#endif  /* CONFIG_ZERATUL */

static struct i2c_driver imx415_driver = {
    .driver = {
#ifdef CONFIG_ZERATUL
        .owner  = NULL,
#else
        .owner  = THIS_MODULE,
#endif  /* CONFIG_ZERATUL */
        .name   = "imx415",
    },
    .probe          = imx415_probe,
    .remove         = imx415_remove,
    .id_table       = imx415_id,
};

#ifndef CONFIG_ZERATUL
static __init int init_imx415(void) {
    return private_i2c_add_driver(&imx415_driver);
}

static __exit void exit_imx415(void) {
    private_i2c_del_driver(&imx415_driver);
}

module_init(init_imx415);
module_exit(exit_imx415);
#endif  /* CONFIG_ZERATUL */

#ifdef CONFIG_ZERATUL
static int init_first_imx415(void) {
	zrt_sensor = 1;
    return private_i2c_add_driver(&imx415_driver);
}

static void exit_first_imx415(void) {
    private_i2c_del_driver(&imx415_driver);
}

struct tx_isp_sensor_fast_attr sensor0 = {
    .name = "imx415",
    .i2c_addr = 0x1a,
    .width = 3840,
    .height = 2160,
#ifdef SENSOR_WDR_2_FRAME
    .wdr = 1,
#else
    .wdr = 0,
#endif /* SENSOR_WDR_2_FRAME */
    .init_sensor = init_first_imx415,
    .exit_sensor = exit_first_imx415
};
#endif  /* CONFIG_ZERATUL */

MODULE_DESCRIPTION("A low-level driver for Sony imx415 sensor");
MODULE_LICENSE("GPL");
