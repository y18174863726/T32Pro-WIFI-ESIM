#include "riscv.h"
#include "sensor_common.h"
#include "riscv_sensor.h"
#include "tx-isp-common.h"
#include "tx-isp-core.h"

//#define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MIR_FLIP /**< 镜像翻转功能开关 */
static uint32_t g_default_boot = 0;
static uint32_t g_vinum = 0;

//#define SENSOR_I2C_REG_8BIT   /**< 选择Sensor寄存器地址位宽(8bit/16bit) */
#define SENSOR_AGAIN_TABLE    /**< 选择Sensor AGain匹配方式(AGain表/非AGain表) */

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

#ifdef SENSOR_AGAIN_TABLE
struct again_lut {
	unsigned int index;
	unsigned char reg0614;
	unsigned char reg0615;
	unsigned char reg0225;
	unsigned char reg1467;
	unsigned char reg1468;
	unsigned char reg00b8;
	unsigned char reg00b9;
	unsigned char reg1447;
	unsigned int gain;
};

struct again_lut gc8613a_again_lut[] = {
	{0x00, 0x00, 0x00, 0x00, 0x07, 0x07, 0x01, 0x00, 0x77, 0}, // 1.000000
	{0x01, 0x90, 0x02, 0x00, 0x07, 0x07, 0x01, 0x09, 0x77, 12439}, // 1.140625
	{0x02, 0x01, 0x00, 0x00, 0x08, 0x08, 0x01, 0x19, 0x77, 31177}, // 1.390625
	{0x03, 0x91, 0x02, 0x00, 0x08, 0x08, 0x01, 0x2a, 0x77, 48592}, // 1.671875
	{0x04, 0x02, 0x00, 0x00, 0x09, 0x09, 0x01, 0x3d, 0x77, 64046}, // 1.968750
	{0x05, 0x00, 0x00, 0x00, 0x07, 0x07, 0x02, 0x10, 0x75, 76671}, // 2.250000
	{0x06, 0x90, 0x02, 0x00, 0x07, 0x07, 0x02, 0x29, 0x75, 92365}, // 2.656250
	{0x07, 0x01, 0x00, 0x00, 0x08, 0x08, 0x03, 0x0b, 0x75, 109603}, // 3.187500
	{0x08, 0x91, 0x02, 0x00, 0x08, 0x08, 0x03, 0x2f, 0x75, 124574}, // 3.734375
	{0x09, 0x02, 0x00, 0x00, 0x08, 0x08, 0x04, 0x1c, 0x75, 140885}, // 4.437500
	{0x0a, 0x92, 0x02, 0x00, 0x09, 0x09, 0x05, 0x11, 0x75, 157343}, // 5.281250
	{0x0b, 0x03, 0x00, 0x00, 0x0a, 0x0a, 0x06, 0x20, 0x75, 176975}, // 6.500000
	{0x0c, 0x93, 0x02, 0x00, 0x0b, 0x0b, 0x07, 0x25, 0x75, 191680}, // 7.593750
	{0x0d, 0x00, 0x00, 0x01, 0x0c, 0x0c, 0x08, 0x1e, 0x75, 202165}, // 8.484375
	{0x0e, 0x90, 0x02, 0x01, 0x0d, 0x0d, 0x09, 0x3b, 0x75, 216963}, // 9.921875
	{0x0f, 0x01, 0x00, 0x01, 0x0d, 0x0d, 0x0b, 0x3b, 0x75, 234325}, // 11.921875
	{0x10, 0x91, 0x02, 0x01, 0x0e, 0x0e, 0x0e, 0x03, 0x75, 249833}, // 14.046875
	{0x11, 0x02, 0x00, 0x01, 0x0f, 0x0f, 0x10, 0x25, 0x75, 265498}, // 16.578125
	{0x12, 0x92, 0x02, 0x01, 0x10, 0x10, 0x13, 0x35, 0x75, 282499}, // 19.843750
	{0x13, 0x03, 0x00, 0x01, 0x11, 0x11, 0x17, 0x30, 0x75, 299550}, // 23.765625
	{0x14, 0x93, 0x02, 0x01, 0x13, 0x13, 0x1c, 0x06, 0x75, 315369}, // 28.093750
	{0x15, 0x04, 0x00, 0x01, 0x14, 0x14, 0x21, 0x07, 0x75, 330900}, // 33.109375
	{0x16, 0x94, 0x02, 0x01, 0x15, 0x15, 0x27, 0x38, 0x75, 348480}, // 39.875000
	{0x17, 0x05, 0x00, 0x01, 0x17, 0x17, 0x2f, 0x18, 0x75, 364806}, // 47.390625
	{0x18, 0x95, 0x02, 0x01, 0x19, 0x19, 0x38, 0x09, 0x75, 380826}, // 56.140625
	{0x19, 0x06, 0x00, 0x01, 0x1a, 0x1a, 0x41, 0x37, 0x75, 395945}, // 65.875000
};
#endif /* SENSOR_AGAIN_TABLE */

struct tx_isp_sensor_attribute gc8613a_attr;
unsigned int gc8613a_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = gc8613a_again_lut;
	while (lut->gain <= gc8613a_attr.again.max) {
		if (isp_gain == 0) {
			*sensor_again = lut[0].index;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->index;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == gc8613a_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->index;
				return lut->gain;
			}
		}

		lut++;
	}

	return isp_gain;
}

unsigned int gc8613a_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus gc8613a_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 1088,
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
	.mipi_sc.data_type_en = 0,
	.mipi_sc.data_type_value = RAW10,
	.mipi_sc.del_start = 0,
	.mipi_sc.sensor_frame_mode = TX_SENSOR_DEFAULT_FRAME_MODE,
	.mipi_sc.sensor_fid_mode = 0,
	.mipi_sc.sensor_mode = TX_SENSOR_DEFAULT_MODE,
};

struct tx_isp_mipi_bus gc8613a_mipi_wdr = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 1152,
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
	.mipi_sc.sensor_frame_mode = TX_SENSOR_WDR_2_FRAME_MODE,
	.mipi_sc.sensor_fid_mode = 0,
	.mipi_sc.sensor_mode = TX_SENSOR_VC_MODE,
};

struct tx_isp_dvp_bus gc8613a_dvp = {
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

struct tx_isp_sensor_attribute gc8613a_attr = {
	.name = "gc8613a",
	.chip_id = 0x8613,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x31,
	.sensor_ctrl.alloc_again = gc8613a_alloc_again,
	.sensor_ctrl.alloc_dgain = gc8613a_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = gc8613a_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
	.attr = &gc8613a_attr,
};

static struct regval_list gc8613a_init_regs_3840_2160_20fps_mipi[] = {
	{0x03fe, 0xf0},
	{0x03fe, 0x00},
	{0x03fe, 0x10},
	{0x0a38, 0x01},
	{0x0a20, 0x19},
	{0x061b, 0x17},
	{0x061c, 0x50},
	{0x061d, 0x05},
	{0x061e, 0x5a},
	{0x061f, 0x05},
	{0x0a21, 0x30},
	{0x0a30, 0x00},
	{0x0a31, 0x88},
	{0x0a34, 0x40},
	{0x0a35, 0x08},
	{0x0a37, 0x43},
	{0x0314, 0x50},
	{0x0315, 0x00},
	{0x031c, 0xce},
	{0x0219, 0x47},
	{0x0342, 0x04},
	{0x0343, 0xb0},
	{0x0259, 0x08},
	{0x025a, 0x96},
	{0x0340, 0x08},
	{0x0341, 0xca},
	{0x0351, 0x00},
	{0x0345, 0x02},
	{0x0347, 0x02},
	{0x0348, 0x0f},
	{0x0349, 0x18},
	{0x034a, 0x08},
	{0x034b, 0x88},
	{0x034f, 0xf0},
	{0x0094, 0x0f},
	{0x0095, 0x00},
	{0x0096, 0x08},
	{0x0097, 0x70},
	{0x0099, 0x0c},
	{0x009b, 0x0c},
	{0x060c, 0x06},
	{0x060e, 0x20},
	{0x060f, 0x0f},
	{0x070c, 0x06},
	{0x070e, 0x20},
	{0x070f, 0x0f},
	{0x0087, 0x50},
	{0x141b, 0x03},
	{0x0907, 0xd5},
	{0x0909, 0x06},
	{0x0901, 0x0e},
	{0x0902, 0x0b},
	{0x0904, 0x08},
	{0x0908, 0x09},
	{0x0903, 0xc5},
	{0x090c, 0x09},
	{0x0905, 0x10},
	{0x0906, 0x00},
	{0x072a, 0x7c},
	{0x0724, 0x2b},
	{0x0727, 0x2b},
	{0x072b, 0x1c},
	{0x073e, 0x40},
	{0x0078, 0x88},
	{0x0618, 0x01},
	{0x1466, 0x12},
	{0x1468, 0x07},
	{0x1467, 0x07},
	{0x0709, 0x40},
	{0x0719, 0x40},
	{0x1469, 0x80},
	{0x146a, 0xc0},
	{0x146b, 0x03},
	{0x1480, 0x02},
	{0x1481, 0x80},
	{0x1484, 0x08},
	{0x1485, 0xc0},
	{0x1430, 0x80},
	{0x1407, 0x10},
	{0x1408, 0x16},
	{0x1409, 0x03},
	{0x1434, 0x04},
	{0x1447, 0x75},
	{0x1470, 0x10},
	{0x1471, 0x13},
	{0x1438, 0x00},
	{0x143a, 0x00},
	{0x0220, 0x80},
	{0x024b, 0x02},
	{0x0245, 0xc7},
	{0x025b, 0x07},
	{0x02bb, 0x77},
	{0x0612, 0x01},
	{0x0613, 0x26},
	{0x0243, 0x66},
	{0x0087, 0x53},
	{0x0053, 0x05},
	{0x0089, 0x02},
	{0x0002, 0xeb},
	{0x005a, 0x0c},
	{0x0040, 0x83},
	{0x0075, 0x54},
	{0x0205, 0x0c},
	{0x0202, 0x01},
	{0x0203, 0x27},
	{0x061a, 0x02},
	{0x03fe, 0x00},
	{0x0106, 0x78},
	{0x0136, 0x00},
	{0x0181, 0xf0},
	{0x0185, 0x01},
	{0x0180, 0x46},
	{0x0106, 0x38},
	{0x010d, 0xc0},
	{0x010e, 0x12},
	{0x0113, 0x02},
	{0x0114, 0x01},
	{0x0115, 0x12},
	{0x0122, 0x0b},
	{0x0123, 0x30},
	{0x0124, 0x04},
	{0x0125, 0x30},
	{0x0126, 0x0b},
	{0x0127, 0x15},
	{0x0128, 0xa8},
	{0x0129, 0x0c},
	{0x012a, 0x18},
	{0x012b, 0x0c},
	{0x0004, 0x0f},
	{0x0219, 0x47},
	{0x0054, 0x98},
	{0x0076, 0x01},
	{0x0052, 0x02},
	{0x021a, 0x10},
	{0x0430, 0x10},
	{0x0431, 0x10},
	{0x0432, 0x10},
	{0x0433, 0x10},
	{0x0434, 0x6d},
	{0x0435, 0x6d},
	{0x0436, 0x6d},
	{0x0437, 0x6d},
	{0x0704, 0x03},
	{0x0706, 0x02},
	{0x0716, 0x02},
	{0x0708, 0xc8},
	{0x0718, 0xc8},
	{0x071d, 0xdc},
	{0x071e, 0x05},
	{0x031f, 0x01},
	{0x031f, 0x00},
	{0x0a67, 0x80},
	{0x0a54, 0x0e},
	{0x0a65, 0x10},
	{0x0a98, 0x04},
	{0x05be, 0x00},
	{0x05a9, 0x01},
	{0x0089, 0x02},
	{0x0aa0, 0x00},
	{0x0023, 0x00},
	{0x0022, 0x00},
	{0x0025, 0x00},
	{0x0024, 0x00},
	{0x0028, 0x0f},
	{0x0029, 0x18},
	{0x002a, 0x08},
	{0x002b, 0x88},
	{0x0317, 0x1c},
	{0x0a70, 0x03},
	{0x0a82, 0x00},
	{0x0a83, 0xe0},
	{0x0a71, 0x00},
	{0x0a72, 0x02},
	{0x0a73, 0x60},
	{0x0a75, 0x41},
	{0x0a70, 0x03},
	{0x0a5a, 0x80},
	{SENSOR_REG_DELAY, 20},
	{0x0089, 0x02},
	{0x05be, 0x01},
	{0x0a70, 0x00},
	{0x0080, 0x02},
	{0x0a67, 0x00},
	{0x0100, 0x09},
	{0x0058, 0x00},
	{0x0059, 0x04},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

static struct tx_isp_sensor_win_setting gc8613a_win_sizes[] = {
	{
		.width = 3840,
		.height = 2160,
		.fps = 20 << 16 | 1,
		.mbus_code = TISP_VI_FMT_SRGGB10_1X10,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs = gc8613a_init_regs_3840_2160_20fps_mipi,
	},
	/* 3840*2160 [1] */
	{
		.width = 3840,
		.height = 2160,
		.fps = 30 << 16 | 1,
		.mbus_code = TISP_VI_FMT_SRGGB10_1X10,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs = NULL,
	},
	/* 3840*2160 [2] 双摄使用 */
	{
		.width = 3840,
		.height = 2160,
		.fps = 15 << 16 | 1,
		.mbus_code = TISP_VI_FMT_SRGGB10_1X10,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs = NULL,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &gc8613a_win_sizes[0];

static struct regval_list gc8613a_stream_on_mipi[] = {
	{0x0100,0x09},
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list gc8613a_stream_off_mipi[] = {
	{0x0100,0x00},
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

//不修改
static int gc8613a_write_array(unsigned int vinum, void *reglist)
{
	uint32_t ret=0;
	struct regval_list *vals = (struct regval_list *)reglist;
#ifdef SENSOR_I2C_REG_8BIT
	while((uint8_t)vals->reg_num != SENSOR_REG_END)
	{
		if((uint8_t)vals->reg_num == SENSOR_REG_DELAY){
			printf("gc8613a send reg_delay:%d\n",vals->value);
			riscv_mdelay((uint32_t)vals->value);
		}else{
			/* printf("{0x%04x, 0x%02x}\n", vals->reg_num, vals->value); */
			ret = actual_sensor_write(g_vinum, vals->reg_num, vals->value);
			if(ret != 0){
#if 0
				printf("gc8613a write failed vinum:%u reg:0x%04x val:0x%02x\n",
					   vinum, vals->reg_num, vals->value);
#endif
				return -1;
			}
		}
		vals++;
	}
#else
	while(vals->reg_num != SENSOR_REG_END)
	{
		if(vals->reg_num == SENSOR_REG_DELAY){
			printf("gc8613a send reg_delay:%d\n",vals->value);
			riscv_mdelay((uint32_t)vals->value);
		}else{
			/* printf("{0x%02x, 0x%02x}\n",(uint8_t)vals->reg_num,(uint8_t)vals->value); */
			ret = actual_sensor_write(g_vinum, vals->reg_num, vals->value );
			if(ret != 0){
#if 0
				printf("gc8613a write failed vinum:%u reg:0x%04x val:0x%02x\n",
					   vinum, vals->reg_num, vals->value);
#endif
				return -1;
			}
		}
		vals++;
	}
#endif
	return 0;
}

static int gc8613a_attr_set(struct tx_isp_sensor_win_setting *wise)
{
	int ret = ISP_SUCCESS;

	videoin.vi_max_width = wsize->width;
	videoin.vi_max_height = wsize->height;
	videoin.mbus.width = wsize->width;
	videoin.mbus.height = wsize->height;
	videoin.mbus.code = wsize->mbus_code;
	videoin.mbus.field = TISP_FIELD_NONE;
	videoin.mbus.colorspace = wsize->colorspace;
	videoin.fps.value = wsize->fps;
	videoin.fps.min = SENSOR_OUTPUT_MIN_FPS << 16 | 1;
	videoin.fps.max = wsize->fps;
	videoin.fps.apply_delay = 1;

	return ret;
}

static int sensor_attr_check(int32_t default_boot, int32_t vi_interface)
{
	/* unsigned long rate; */
	switch(default_boot){
	case 0:
			wsize = &gc8613a_win_sizes[0];
			gc8613a_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

			gc8613a_attr.again.value = 0xffffffff;
			gc8613a_attr.again.max = 395945;
			gc8613a_attr.again.min = 0;
			gc8613a_attr.again.apply_delay = 2;

			gc8613a_attr.integration_time.value = 0x127;
			gc8613a_attr.integration_time.max = 2250 - 8;
			gc8613a_attr.integration_time.min = 2;
			gc8613a_attr.integration_time.apply_delay = 2;

			gc8613a_attr.total_width = 1200;
			gc8613a_attr.total_height = 2250;

			gc8613a_attr.expo_fs = 1;

#ifdef SENSOR_HCG
			gc8613a_attr.hcg.base_gain = ;
			gc8613a_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
			gc8613a_attr.again_short.value = ;
			gc8613a_attr.again_short.max = ;
			gc8613a_attr.again_short.min = ;
			gc8613a_attr.again_short.apply_delay = ;

			gc8613a_attr.integration_time_short.value = ;
			gc8613a_attr.integration_time_short.max = ;
			gc8613a_attr.integration_time_short.min = ;
			gc8613a_attr.integration_time_short.apply_delay = ;

			gc8613a_attr.wdr_cache = wdr_line * gc8613a_attr.total_width;

#ifdef SENSOR_HCG
			gc8613a_attr.hcg_short.base_gain = ;
			gc8613a_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(gc8613a_attr.mipi)), (void *)(&gc8613a_mipi_linear), sizeof(gc8613a_attr.mipi));
		break;

	case 2:
		wsize = &gc8613a_win_sizes[2];
		gc8613a_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		gc8613a_attr.again.value = 65536;
		gc8613a_attr.again.max = 390142;
		gc8613a_attr.again.min = 0;
		gc8613a_attr.again.apply_delay = 2;

		gc8613a_attr.integration_time.value = 0x6c6;
		gc8613a_attr.integration_time.max = 2100 - 8;
		gc8613a_attr.integration_time.min = 2;
		gc8613a_attr.integration_time.apply_delay = 2;

		gc8613a_attr.total_width = 0x372;
		gc8613a_attr.total_height = 3500;

		gc8613a_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		gc8613a_attr.hcg.base_gain = ;
		gc8613a_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */
		memcpy((void *)(&(gc8613a_attr.mipi)), (void *)(&gc8613a_mipi_linear), sizeof(gc8613a_attr.mipi));
		gc8613a_attr.mipi.image_twidth = 2960;
		gc8613a_attr.mipi.image_theight = 1666;
		gc8613a_attr.mipi.clk = 848;
		break;
	default:
		printf("Have no this Setting Source!!!\n");

	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		gc8613a_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		gc8613a_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		gc8613a_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		gc8613a_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		gc8613a_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

	gc8613a_attr_set(wsize);
#if 0
	printf("[SENSOR][gc8613a] default_boot:%d vi_if:%d win:%dx%d fps:0x%x mbus:0x%x total:%ux%u mipi_index:%u clk:%u lanes:%u mipi_size:%ux%u csi_fmt:%u data_type:%u\n",
		   default_boot, vi_interface,
		   (unsigned int)videoin.vi_max_width, (unsigned int)videoin.vi_max_height,
		   (unsigned int)videoin.fps.value, (unsigned int)videoin.mbus.code,
		   (unsigned int)gc8613a_attr.total_width, (unsigned int)gc8613a_attr.total_height,
		   (unsigned int)gc8613a_attr.mipi.index, (unsigned int)gc8613a_attr.mipi.clk,
		   (unsigned int)gc8613a_attr.mipi.lans,
		   (unsigned int)gc8613a_attr.mipi.image_twidth, (unsigned int)gc8613a_attr.mipi.image_theight,
		   (unsigned int)gc8613a_attr.mipi.mipi_sc.sensor_csi_fmt,
		   (unsigned int)gc8613a_attr.mipi.mipi_sc.data_type_value);
#endif
	return 0;
}

int gc8613a_set_integration_time(int value)
{

	int ret = 0;
	int it = value;

	ret += actual_sensor_write(g_vinum,0x0203, it & 0xff);
	ret += actual_sensor_write(g_vinum,0x0202, it >> 8);
	if (ret < 0) {
		printf("gc8613a_write error  %d\n" ,__LINE__ );
		return ret;
	}

	//int i3e00 = actual_sensor_read(g_vinum, 0x3e00);
	//int i3e01 = actual_sensor_read(g_vinum, 0x3e01);
	//int i3e02 = actual_sensor_read(g_vinum, 0x3e02);
	//printf("gc8613a_set_integration_time %d read 3e00:0x%x 3e01:0x%x 3e02:0x%x \n", value, i3e00, i3e01, i3e02);
	return 0;
}

int gc8613a_set_analog_gain(int value)
{

	int ret = ISP_SUCCESS;
	int again = value;
	struct again_lut *val_lut = gc8613a_again_lut;

	ret += actual_sensor_write(g_vinum, 0x031d ,0x2d);
	ret += actual_sensor_write(g_vinum, 0x0614, val_lut[again].reg0614);
	ret += actual_sensor_write(g_vinum, 0x0615, val_lut[again].reg0615);
	ret += actual_sensor_write(g_vinum, 0x0225, val_lut[again].reg0225);
	ret += actual_sensor_write(g_vinum, 0x031d, 0x28);

	ret += actual_sensor_write(g_vinum, 0x1467, val_lut[again].reg1467);
	ret += actual_sensor_write(g_vinum, 0x1468, val_lut[again].reg1468);
	ret += actual_sensor_write(g_vinum, 0x00b8, val_lut[again].reg00b8);
	ret += actual_sensor_write(g_vinum, 0x00b9, val_lut[again].reg00b9);
	ret += actual_sensor_write(g_vinum, 0x1447, val_lut[again].reg1447);

	//int i3e08 = actual_sensor_read(g_vinum, 0x3e08);
	//int i3e09 = actual_sensor_read(g_vinum, 0x3e09);
	//printf("gc8613a_set_analog_gain 0x%x read 3e08:0x%x 3e09:0x%x\n", value, i3e08, i3e09);
	return 0;
}

static int gc8613a_set_fps(int fps)
{
	printf("====>%s enter\n", __func__);
	return 0;
	unsigned int sclk = 0;
	unsigned int hts = 0;
	unsigned int vts = 0;
	unsigned char val = 0;
	unsigned int newformat = 0; //the format is 24.8
	unsigned int max_fps = 0;
	int ret = ISP_SUCCESS;

	switch (g_default_boot) {
	case 0:
			sclk = 1200 * 2250 * 20; /**< HTS * VTS * FPS */
			max_fps = 20;
			break;
		case 1:
			sclk = 800 * 2250 * 30; /**< HTS * VTS * FPS */
			max_fps = 30;
			break;
		case 2:
			sclk = 800 * 4500 * 15; /**< HTS * VTS * FPS */
			max_fps = 30;
			break;
	default:
		ret = -1;
		printf("Now we do not support this framerate!!!\n");
	}

	newformat = (((fps >> 16) / (fps & 0xffff)) << 8) + ((((fps >> 16) % (fps & 0xffff)) << 8) / (fps & 0xffff));
	if (newformat > (max_fps << 8) || newformat < (SENSOR_OUTPUT_MIN_FPS << 8)) {
		printf("warn: fps(%d/%d) no in range\n", fps >> 16, fps & 0xffff);
		return -1;
	}

	val = 0;
	val = actual_sensor_read(g_vinum, 0x0342);
	hts = val << 8;
	val = actual_sensor_read(g_vinum, 0x0343);
	hts |= val;
	if (0 != ret) {
		printf("err: gc8613a read err\n");
		return ret;
	}

	vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);
	actual_sensor_write(g_vinum, 0x0340, (unsigned char)(vts >> 8)&0x3f);
	actual_sensor_write(g_vinum, 0x0341, (unsigned char)(vts & 0xff));

	actual_sensor_write(g_vinum, 0x0259, (unsigned char)((vts-32) >> 8)&0x3f);
	actual_sensor_write(g_vinum, 0x025a, (unsigned char)((vts-32) & 0xff));
	if (0 != ret) {
		printf("err: gc8613a_write err\n");
		return ret;
	}

	videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
	/* Linear mode */
	gc8613a_attr.total_height = vts;
	gc8613a_attr.integration_time.max = vts - 8;
#else
	/* WDR mode */
	gc8613a_attr.total_height = vts;
	gc8613a_attr.integration_time.max = vts - xx;
	gc8613a_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

	return ret;
}

void gc8613a_stream_on()
{
#if 0
	int value = 0;
#endif

	gc8613a_write_array(g_vinum, gc8613a_stream_on_mipi);
#if 0
	value = actual_sensor_read(g_vinum, 0x0100);
	printf("[SENSOR][gc8613a] stream_on reg0100:0x%x\n", value);
#endif
	return;
}

void gc8613a_stream_off()
{
#if 0
	int value = 0;
#endif

	gc8613a_write_array(g_vinum, gc8613a_stream_off_mipi);
#if 0
	value = actual_sensor_read(g_vinum, 0x0100);
	printf("[SENSOR][gc8613a] stream_off reg0100:0x%x\n", value);
#endif
	return;
}

#if 0
static struct regval_list gc8613a_init_regs_2304_1296_30fps_24M_mipi[] = {
	//cleaned_0x02_SC3336_MIPI_24Minput_2Lane_10bit_510Mbps_2304x1296_30fps
	{0x0103,0x01},
	{0x36e9,0x80},
	{0x37f9,0x80},
	{0x301f,0x02},
	{0x30b8,0x33},
	{0x320c,0x04},//hts = 0x4e2 = 1250
	{0x320d,0xe2},//
	{0x320e,0x0a},//vts = 0xaa0 = 2720 15fps
	{0x320f,0xa0},//
	/* {0x320e,0x05},//vts = 0x550 = 1360 30fps */
	/* {0x320f,0x50},// */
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
	{0x36ea,0x11},
	{0x36eb,0x0d},
	{0x36ec,0x1c},
	{0x36ed,0x26},
	{0x370f,0x01},
	{0x3722,0x09},
	{0x3724,0x41},
	{0x3725,0xc1},
	{0x3771,0x09},
	{0x3772,0x09},
	{0x3773,0x05},
	{0x377a,0x48},
	{0x377b,0x5f},
	{0x37fa,0x11},
	{0x37fb,0x33},
	{0x37fc,0x11},
	{0x37fd,0x08},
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
	{0x3e01,0x54},
	{0x3e02,0x80},
	{0x3e09,0x00},
	{0x440d,0x10},
	{0x440e,0x01},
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
	{0x37f9,0x47},
	/* {0x0100,0x01}, */
	{SENSOR_REG_END, 0x00},/* END MARKER */
};
#endif
#if 0
static struct regval_list gc8613a_init_regs_2304_1296_30fps_mipi_master[] = {
	//Cleaned_0x41_SC3336_MIPI_24Minput_2Lane_10bit_742.5Mbps_2304x1296_15fps_外供1.5V
	{0x0103,0x01},
    {0x300a,0x24},
    {0x3032,0xa0},
	{0x36e9,0x80},
	{0x37f9,0x80},
	{0x301f,0x41},
	{0x30b8,0x33},
	{0x320c,0x04},
	{0x320d,0xe2},
	{0x320e,0x0f},
	{0x320f,0x78},
	{0x3253,0x10},
	{0x325f,0x20},
	{0x3301,0x06},
	{0x3304,0x70},
	{0x3306,0x50},
	{0x3308,0x10},
	{0x3309,0xf8},
	{0x330a,0x00},
	{0x330b,0xd8},
	{0x330d,0x10},
	{0x3314,0x13},
	{0x331e,0x61},
	{0x331f,0xe9},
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
	{0x3393,0x06},
	{0x3394,0x06},
	{0x3395,0x06},
	{0x3396,0x08},
	{0x3397,0x0b},
	{0x3398,0x1f},
	{0x3399,0x06},
	{0x339a,0x0c},
	{0x339b,0x3a},
	{0x339c,0x78},
	{0x33a2,0x04},
	{0x33ac,0x08},
	{0x33ad,0x1c},
	{0x33ae,0x28},
	{0x33af,0xa8},
	{0x33b1,0x80},
	{0x33b3,0x48},
	{0x33f9,0x60},
	{0x33fb,0x78},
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
	{0x363c,0xc8},
	{0x3641,0x08},
	{0x3670,0x4e},
	{0x3674,0xc0},
	{0x3675,0xc0},
	{0x3676,0xc0},
	{0x3677,0x86},
	{0x3678,0x86},
	{0x3679,0x8d},
	{0x367c,0x48},
	{0x367d,0x49},
	{0x367e,0x4b},
	{0x367f,0x5f},
	{0x3690,0x32},
	{0x3691,0x33},
	{0x3692,0x33},
	{0x369c,0x4b},
	{0x369d,0x5f},
	{0x36b0,0x87},
	{0x36b1,0x90},
	{0x36b2,0xa1},
	{0x36b3,0xd8},
	{0x36b4,0x49},
	{0x36b5,0x4b},
	{0x36b6,0x4f},
	{0x36ea,0x4b},
	{0x36eb,0x0c},
	{0x36ec,0x0c},
	{0x36ed,0x26},
	{0x370f,0x01},
	{0x3722,0x09},
	{0x3724,0x41},
	{0x3725,0xc1},
	{0x3771,0x09},
	{0x3772,0x09},
	{0x3773,0x05},
	{0x377a,0x48},
	{0x377b,0x5f},
	{0x37fa,0xcb},
	{0x37fb,0x33},
	{0x37fc,0x11},
	{0x37fd,0x08},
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
	{0x3e00,0x00},
	{0x3e01,0xf7},
	{0x3e02,0x00},
	{0x3e09,0x00},
	{0x440d,0x10},
	{0x440e,0x01},
	{0x4509,0x20},
	{0x4816,0x51},
	{0x4819,0x09},
	{0x481b,0x05},
	{0x481d,0x14},
	{0x481f,0x04},
	{0x4821,0x0a},
	{0x4823,0x05},
	{0x4825,0x04},
	{0x4827,0x05},
	{0x4829,0x08},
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
	{0x36e9,0x51},
	{0x37f9,0x23},
	/* {0x0100,0x01}, */
    {SENSOR_REG_END, 0x00},/* END MARKER */
};
#endif

void gc8613a_to_large()
{
	struct regval_list *regs = (NULL != wsize->regs) ? wsize->regs : gc8613a_init_regs_3840_2160_20fps_mipi;

	/* printf("gc8613a write init regs %dx%d fps:0x%x\n", wsize->width, wsize->height, wsize->fps); */
	gc8613a_write_array(g_vinum, regs);
	return;
}

void gc8613a_set_deboot(int deboot)
{
	g_default_boot = deboot;
	sensor_attr_check(g_default_boot, 0);
	return;
}

static int gc8613_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor0(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("gc8613a init default boot:%d fps:0x%x(%dfps)\n", g_default_boot, gc8613a_win_sizes[g_default_boot].fps, (gc8613a_win_sizes[g_default_boot].fps>>16)/(gc8613a_win_sizes[g_default_boot].fps&0xffff));
	gc8613a_attr.dgain.min = 1024;
	gc8613a_attr.dgain.max = 8192;

	gc8613a_attr.sensor_ctrl.set_integration_time = gc8613a_set_integration_time;
	gc8613a_attr.sensor_ctrl.set_analog_gain = gc8613a_set_analog_gain;
	gc8613a_attr.sensor_ctrl.set_fps = gc8613a_set_fps;

	sensor_attr_check(g_default_boot, vi_interface);
	//cbus type mipi clk相关参数
	/* sensor_attr_set(); */
	//copy sensor参数和函数指针
	/* sensor_param_set(); */
	sensor_common->set_intt_common = gc8613a_set_integration_time;
	sensor_common->set_again_common = gc8613a_set_analog_gain;
	sensor_common->array_func = gc8613a_write_array;
	sensor_common->small_to_large_common = gc8613a_to_large;
	sensor_common->set_deboot_common = gc8613a_set_deboot;
	sensor_common->sensor_stream_on = gc8613a_stream_on;
	sensor_common->sensor_stream_off = gc8613a_stream_off;
	sensor_common->set_hvflip_common = gc8613_set_hvflip;

	return &videoin;
}
