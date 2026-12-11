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
	unsigned char reg614;
	unsigned char reg615;
	unsigned char reg225;
	unsigned char reg1467;
	unsigned char reg1468;
	unsigned char regb8;
	unsigned char regb9;
	unsigned int gain;
};

struct again_lut gc5613_again_lut[] = {
	//index,0614,0615, 0225, 1467, 1468, 00b8, 00b9, gain
	{ 0x00, 0x00, 0x00, 0x04, 0x18, 0x18, 0x01, 0x00, 0},                 //1.000000
	{ 0x01, 0x90, 0x02, 0x04, 0x19, 0x19, 0x01, 0x0a, 13726},             //1.156250
	{ 0x02, 0x00, 0x00, 0x00, 0x18, 0x18, 0x01, 0x12, 23431},             //1.281250
	{ 0x03, 0x90, 0x02, 0x00, 0x19, 0x19, 0x01, 0x20, 38335},             //1.500000
	{ 0x04, 0x01, 0x00, 0x00, 0x18, 0x18, 0x01, 0x30, 52910},             //1.750000
	{ 0x05, 0x91, 0x02, 0x00, 0x18, 0x18, 0x02, 0x05, 69158},             //2.078125
	{ 0x06, 0x02, 0x00, 0x00, 0x18, 0x18, 0x02, 0x19, 82403},             //2.390625
	{ 0x07, 0x92, 0x02, 0x00, 0x19, 0x19, 0x02, 0x3f, 103377},             //2.984375
	{ 0x08, 0x03, 0x00, 0x00, 0x19, 0x19, 0x03, 0x20, 118446},             //3.500000
	{ 0x09, 0x93, 0x02, 0x00, 0x19, 0x19, 0x04, 0x0a, 134694},             //4.156250
	{ 0x0a, 0x00, 0x00, 0x01, 0x1c, 0x1c, 0x05, 0x02, 152758},             //5.031250
	{ 0x0b, 0x90, 0x02, 0x01, 0x1c, 0x1c, 0x05, 0x39, 167667},             //5.890625
	{ 0x0c, 0x01, 0x00, 0x01, 0x1c, 0x1c, 0x06, 0x3c, 183134},             //6.937500
	{ 0x0d, 0x91, 0x02, 0x01, 0x1d, 0x1d, 0x08, 0x0d, 198977},             //8.203125
	{ 0x0e, 0x02, 0x00, 0x01, 0x1d, 0x1d, 0x09, 0x21, 213010},             //9.515625
	{ 0x0f, 0x92, 0x02, 0x01, 0x1e, 0x1e, 0x0b, 0x0f, 228710},             //11.234375
	{ 0x10, 0x03, 0x00, 0x01, 0x1f, 0x1f, 0x0d, 0x17, 245089},             //13.359375
	{ 0x11, 0x93, 0x02, 0x01, 0x20, 0x20, 0x0f, 0x33, 260934},             //15.796875
	{ 0x12, 0x04, 0x00, 0x01, 0x20, 0x20, 0x12, 0x30, 277139},             //18.750000
	{ 0x13, 0x94, 0x02, 0x01, 0x21, 0x21, 0x16, 0x10, 293321},             //22.250000
	{ 0x14, 0x05, 0x00, 0x01, 0x21, 0x21, 0x1a, 0x19, 309456},             //26.390625
	{ 0x15, 0x95, 0x02, 0x01, 0x22, 0x22, 0x1f, 0x13, 325578},             //31.296875
	{ 0x16, 0x06, 0x00, 0x01, 0x22, 0x22, 0x25, 0x08, 341724},             //37.125000
	{ 0x17, 0x96, 0x02, 0x01, 0x23, 0x23, 0x2c, 0x03, 357889},             //44.046875
	{ 0x18, 0xb6, 0x04, 0x01, 0x23, 0x23, 0x34, 0x0f, 374007},             //52.234375
	{ 0x19, 0x86, 0x06, 0x01, 0x24, 0x24, 0x3d, 0x3d, 390142},             //61.953125
};
#endif /* SENSOR_AGAIN_TABLE */

struct tx_isp_sensor_attribute gc5613_attr;
unsigned int gc5613_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = gc5613_again_lut;
	while (lut->gain <= gc5613_attr.again.max) {
		if (isp_gain == 0) {
			*sensor_again = lut[0].index;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->index;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == gc5613_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->index;
				return lut->gain;
			}
		}

		lut++;
	}

	return isp_gain;
}

unsigned int gc5613_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus gc5613_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 846,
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

struct tx_isp_mipi_bus gc5613_mipi_wdr = {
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

struct tx_isp_dvp_bus gc5613_dvp = {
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

struct tx_isp_sensor_attribute gc5613_attr = {
	.name = "gc5613",
	.chip_id = 0x5603,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x31,
	.sensor_ctrl.alloc_again = gc5613_alloc_again,
	.sensor_ctrl.alloc_dgain = gc5613_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = gc5613_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
	.attr = &gc5613_attr,
};

static struct tx_isp_sensor_win_setting gc5613_win_sizes[] = {
	{
		.width          = 2880,
		.height         = 1620,
		.fps            = 30 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		/* .regs           = gc5613_init_regs_2880_1620_30fps_mipi, */
		.regs           = NULL,
	},
	{
		.width          = 2880,
		.height         = 1620,
		.fps            = 20 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		/* .regs           = gc5613_init_regs_2880_1620_20fps_mipi, */
		.regs           = NULL,
	},
	{
		.width          = 2960,
		.height         = 1666,
		.fps            = 25 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		/* .regs           = gc5613_init_regs_2960_1666_25fps_mipi, */
		.regs           = NULL,
	}
};

static struct tx_isp_sensor_win_setting *wsize = &gc5613_win_sizes[0];

static struct regval_list gc5613_stream_on_mipi[] = {
	{0x0100,0x09},
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list gc5613_stream_off_mipi[] = {
	{0x0100,0x00},
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

//不修改
static int gc5613_write(unsigned int vinum, uint16_t reg, uint16_t val)
{
	return actual_sensor_write(vinum, reg, val);
}

static int gc5613_read(unsigned int vinum, uint16_t reg, unsigned char *val)
{
	int ret = actual_sensor_read(vinum, reg);

	if (ret < 0)
		return ret;
	*val = ret & 0xff;
	return 0;
}

static int gc5613_write_array(unsigned int vinum, void *reglist)
{
	uint32_t ret=0;
	struct regval_list *vals = (struct regval_list *)reglist;
#ifdef SENSOR_I2C_REG_8BIT
	while((uint8_t)vals->reg_num != SENSOR_REG_END)
	{
		if((uint8_t)vals->reg_num == SENSOR_REG_DELAY){
			printf("gc5613 send reg_delay:%d\n",vals->value);
			riscv_mdelay((uint32_t)vals->value);
		}else{
			/* printf("{0x%04x, 0x%02x}\n", vals->reg_num, vals->value); */
			ret = gc5613_write(g_vinum, vals->reg_num, vals->value);
			if(ret != 0){
				return -1;
			}
		}
		vals++;
	}
#else
	while(vals->reg_num != SENSOR_REG_END)
	{
		if(vals->reg_num == SENSOR_REG_DELAY){
			printf("gc5613 send reg_delay:%d\n",vals->value);
			riscv_mdelay((uint32_t)vals->value);
		}else{
			/* printf("{0x%02x, 0x%02x}\n",(uint8_t)vals->reg_num,(uint8_t)vals->value); */
			ret = gc5613_write(g_vinum, vals->reg_num, vals->value );
			if(ret != 0){
				return -1;
			}
		}
		vals++;
	}
#endif
	return 0;
}

static int gc5613_attr_set(struct tx_isp_sensor_win_setting *wise)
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
		wsize = &gc5613_win_sizes[0];
		gc5613_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		gc5613_attr.again.value = 65536;
		gc5613_attr.again.max = 390142;
		gc5613_attr.again.min = 0;
		gc5613_attr.again.apply_delay = 2;

		gc5613_attr.integration_time.value = 0xb54;
		gc5613_attr.integration_time.max = 2917 - 8;
		gc5613_attr.integration_time.min = 2;
		gc5613_attr.integration_time.apply_delay = 2;

		gc5613_attr.total_width = 1200;
		gc5613_attr.total_height = 2917;

		gc5613_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		gc5613_attr.hcg.base_gain = ;
		gc5613_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */
		memcpy((void *)(&(gc5613_attr.mipi)), (void *)(&gc5613_mipi_linear), sizeof(gc5613_attr.mipi));
		break;

	case 1:
		wsize = &gc5613_win_sizes[1];
		gc5613_attr.data_type = TX_SENSOR_DATA_TYPE_WDR_DOL;

		gc5613_attr.again.value = 65536;
		gc5613_attr.again.max = 390142;
		gc5613_attr.again.min = 0;
		gc5613_attr.again.apply_delay = 2;

		gc5613_attr.integration_time.value = 0xa0;
		gc5613_attr.integration_time.max = 1488; // ( < (1750 - 94) and (93 * 16))
		gc5613_attr.integration_time.min = 2;
		gc5613_attr.integration_time.apply_delay = 2;

		gc5613_attr.total_width = 0x372;
		gc5613_attr.total_height = 1750;

		gc5613_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		gc5613_attr.hcg.base_gain = ;
		gc5613_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		gc5613_attr.again_short.value = 65536;
		gc5613_attr.again_short.max = 390142;
		gc5613_attr.again_short.min = 2;
		gc5613_attr.again_short.apply_delay = 2;

		gc5613_attr.integration_time_short.value = 0x10;
		gc5613_attr.integration_time_short.max = 93; //1750 - 1620- 16 -20 - 1 ps: 20 is dummy / 16 is Redundant data
		gc5613_attr.integration_time_short.min = 2;
		gc5613_attr.integration_time_short.apply_delay = 2;

		gc5613_attr.wdr_cache = 93 * 1750 * 2; //no use

#ifdef SENSOR_HCG
		gc5613_attr.hcg_short.base_gain = ;
		gc5613_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(gc5613_attr.mipi)), (void *)(&gc5613_mipi_wdr), sizeof(gc5613_attr.mipi));
		break;

	case 2:
		wsize = &gc5613_win_sizes[2];
		gc5613_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		gc5613_attr.again.value = 65536;
		gc5613_attr.again.max = 390142;
		gc5613_attr.again.min = 0;
		gc5613_attr.again.apply_delay = 2;

		gc5613_attr.integration_time.value = 0x6c6;
		gc5613_attr.integration_time.max = 2100 - 8;
		gc5613_attr.integration_time.min = 2;
		gc5613_attr.integration_time.apply_delay = 2;

		gc5613_attr.total_width = 0x372;
		gc5613_attr.total_height = 3500;

		gc5613_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		gc5613_attr.hcg.base_gain = ;
		gc5613_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */
		memcpy((void *)(&(gc5613_attr.mipi)), (void *)(&gc5613_mipi_linear), sizeof(gc5613_attr.mipi));
		gc5613_attr.mipi.image_twidth = 2960;
		gc5613_attr.mipi.image_theight = 1666;
		gc5613_attr.mipi.clk = 848;
		break;
	default:
		printf("Have no this Setting Source!!!\n");

	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		gc5613_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		gc5613_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		gc5613_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		gc5613_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		gc5613_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

	gc5613_attr_set(wsize);
	return 0;
}

int gc5613_set_integration_time(int value)
{
	int ret = 0;
	int it = value;

	ret += gc5613_write(g_vinum,0x0203, it & 0xff);
	ret += gc5613_write(g_vinum,0x0202, it >> 8);
	if (ret < 0) {
		printf("gc5613_write error  %d\n" ,__LINE__ );
		return ret;
	}

	//int i3e00 = actual_sensor_read(g_vinum, 0x3e00);
	//int i3e01 = actual_sensor_read(g_vinum, 0x3e01);
	//int i3e02 = actual_sensor_read(g_vinum, 0x3e02);
	//printf("gc5613_set_integration_time %d read 3e00:0x%x 3e01:0x%x 3e02:0x%x \n", value, i3e00, i3e01, i3e02);
	return 0;
}

int gc5613_set_analog_gain(int value)
{
	int ret = ISP_SUCCESS;
	int again = value;
	struct again_lut *val_lut = gc5613_again_lut;

	ret += gc5613_write(g_vinum, 0x031d ,0x2d);
	ret += gc5613_write(g_vinum, 0x0614, val_lut[again].reg614);
	ret += gc5613_write(g_vinum, 0x0615, val_lut[again].reg615);
	ret += gc5613_write(g_vinum, 0x0225, val_lut[again].reg225);
	ret += gc5613_write(g_vinum, 0x031d, 0x28);

	ret += gc5613_write(g_vinum, 0x1467, val_lut[again].reg1467);
	ret += gc5613_write(g_vinum, 0x1468, val_lut[again].reg1468);
	ret += gc5613_write(g_vinum, 0x00b8, val_lut[again].regb8);
	ret += gc5613_write(g_vinum, 0x00b9, val_lut[again].regb9);

	//int i3e08 = actual_sensor_read(g_vinum, 0x3e08);
	//int i3e09 = actual_sensor_read(g_vinum, 0x3e09);
	//printf("gc5613_set_analog_gain 0x%x read 3e08:0x%x 3e09:0x%x\n", value, i3e08, i3e09);
	return ret;
}

static int gc5613_set_fps(int fps)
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
		sclk = 1250 * 1350 * 30;  /**< HTS * VTS * FPS */
		max_fps = 30;
		break;
	case 1:
		sclk = 1250 * 1360 * 30;  /**< HTS * VTS * FPS */
		max_fps = 30;
		break;
	case 2:
		sclk = 1250 * 675 * 60;  /**< HTS * VTS * FPS */
		max_fps = 60;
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
	gc5613_read(g_vinum, 0x320c, &val);
	hts = val << 8;
	gc5613_read(g_vinum, 0x320d, &val);
	hts |= val;
	if (0 != ret) {
		printf("err: gc5613 read err\n");
		return ret;
	}

	vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

	gc5613_write(g_vinum, 0x320f, (unsigned char)(vts & 0xff));
	gc5613_write(g_vinum, 0x320e, (unsigned char)(vts >> 8));
	if (0 != ret) {
		printf("err: gc5613_write err\n");
		return ret;
	}

	videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
	/* Linear mode */
	gc5613_attr.total_height = vts;
	gc5613_attr.integration_time.max = vts - 8;
#else
	/* WDR mode */
	gc5613_attr.total_height = vts;
	gc5613_attr.integration_time.max = vts - xx;
	gc5613_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

	return ret;
}

void gc5613_stream_on()
{
	gc5613_write_array(g_vinum, gc5613_stream_on_mipi);
	return;
}

void gc5613_stream_off()
{
	gc5613_write_array(g_vinum, gc5613_stream_off_mipi);
	return;
}

#if 0
static struct regval_list gc5613_init_regs_2304_1296_30fps_24M_mipi[] = {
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
static struct regval_list gc5613_init_regs_2304_1296_30fps_mipi_master[] = {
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

void gc5613_to_large()
{
	/* gc5613_write_array(g_vinum, gc5613_init_regs_2304_1296_30fps_24M_mipi); */
	gc5613_write_array(g_vinum, gc5613_init_regs_2304_1296_30fps_mipi_master);
	return;
}

void gc5613_set_deboot(int deboot)
{
	g_default_boot = deboot;
	sensor_attr_check(g_default_boot, 0);
	return;
}

static int gc5613_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
#ifdef SENSOR_MIR_FLIP
	struct tx_isp_video_in *video = g_ispcore->vin[vinum];
	int ret = ISP_SUCCESS;
	unsigned int mbus_code = wsize->mbus_code;
	unsigned char val = 0;
	unsigned char val1 = 0;
	unsigned char val2 = 0;

	par->drop_frame = 0;
	par->reset = 0;

	ret = gc5613_read(vinum, 0x022c, &val);
	ret = gc5613_read(vinum, 0x0063, &val1);
	ret = gc5613_read(vinum, 0x0a73, &val2);

	val &= 0;
	val1 &= 0;
	val2 &= 0;

	/* 2'b01:mirror,2'b10:filp */
	switch (par->hvflip) {
		case TX_ISP_SENSOR_HVFLIP_NOMAL:
			ret = gc5613_write(vinum, 0x022c, val | 0x00); /*mirror*/
			ret = gc5613_write(vinum, 0x0063, val1 | 0x00);
			ret = gc5613_write(vinum, 0x0a73, val2 | 0x60);
			break;
		case TX_ISP_SENSOR_HVFLIP_HFLIP:
			ret = gc5613_write(vinum, 0x022c, val | 0x01); /*mirror*/
			ret = gc5613_write(vinum, 0x0063, val1 | 0x01);
			ret = gc5613_write(vinum, 0x0a73, val2 | 0x61);
			break;
		case TX_ISP_SENSOR_HVFLIP_VFLIP:
			ret = gc5613_write(vinum, 0x022c, val | 0x02); /*filp*/
			ret = gc5613_write(vinum, 0x0063, val1 | 0x02);
			ret = gc5613_write(vinum, 0x0a73, val2 | 0x62);
			break;
		case TX_ISP_SENSOR_HVFLIP_HVFLIP:
			ret = gc5613_write(vinum, 0x022c, val | 0x03); /*mirror & filp*/
			ret = gc5613_write(vinum, 0x0063, val1 | 0x03);
			ret = gc5613_write(vinum, 0x0a73, val2 | 0x63);
			break;
	}

	/* Sensor翻转时要确认Bayer阵列是否跟着变化；本Sensor只翻转寄存器，不需要切Bayer格式。 */
	video->hvflip_mode = par->hvflip;
	if (ret == ISP_SUCCESS) {
		video->mbus.code = mbus_code;
		video->mbus_change = 0;
	}

	return ret;
#else
	return -1;
#endif /* SENSOR_MIR_FLIP */
}
struct tx_isp_video_in *init_sensor0(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("gc5613 init default boot:%d fps:0x%x(%dfps)\n", g_default_boot, gc5613_win_sizes[g_default_boot].fps, (gc5613_win_sizes[g_default_boot].fps>>16)/(gc5613_win_sizes[g_default_boot].fps&0xffff));
	gc5613_attr.dgain.min = 1024;
	gc5613_attr.dgain.max = 8192;

	gc5613_attr.sensor_ctrl.set_integration_time = gc5613_set_integration_time;
	gc5613_attr.sensor_ctrl.set_analog_gain = gc5613_set_analog_gain;
	gc5613_attr.sensor_ctrl.set_fps = gc5613_set_fps;

	sensor_attr_check(g_default_boot, vi_interface);
	//cbus type mipi clk相关参数
	/* sensor_attr_set(); */
	//copy sensor参数和函数指针
	/* sensor_param_set(); */
	sensor_common->set_intt_common = gc5613_set_integration_time;
	sensor_common->set_again_common = gc5613_set_analog_gain;
	sensor_common->array_func = gc5613_write_array;
	sensor_common->small_to_large_common = gc5613_to_large;
	sensor_common->set_deboot_common = gc5613_set_deboot;
	sensor_common->sensor_stream_on = gc5613_stream_on;
	sensor_common->sensor_stream_off = gc5613_stream_off;
	sensor_common->set_hvflip_common = gc5613_set_hvflip;

	return &videoin;
}
