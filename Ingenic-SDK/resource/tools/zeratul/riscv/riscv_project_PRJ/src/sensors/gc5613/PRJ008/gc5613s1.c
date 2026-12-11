#include "riscv.h"
#include "sensor_common.h"
#include "riscv_sensor.h"
#include "tx-isp-common.h"
#include "tx-isp-core.h"

//#define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MIR_FLIP /**< 镜像翻转功能开关 */
static uint32_t g_default_boot = 0;
static uint32_t g_vinum = 1;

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

struct again_lut gc5613s1_again_lut[] = {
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

struct tx_isp_sensor_attribute gc5613s1_attr;
unsigned int gc5613s1_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = gc5613s1_again_lut;
	while (lut->gain <= gc5613s1_attr.again.max) {
		if (isp_gain == 0) {
			*sensor_again = lut[0].index;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->index;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == gc5613s1_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->index;
				return lut->gain;
			}
		}

		lut++;
	}

	return isp_gain;
}

unsigned int gc5613s1_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus gc5613s1_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 1392,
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

struct tx_isp_mipi_bus gc5613s1_mipi_wdr = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 696,
	.lans = 4,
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

struct tx_isp_dvp_bus gc5613s1_dvp = {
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

struct tx_isp_sensor_attribute gc5613s1_attr = {
	.name = "gc5613s1",
	.chip_id = 0x5603,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x10,
	.sensor_ctrl.alloc_again = gc5613s1_alloc_again,
	.sensor_ctrl.alloc_dgain = gc5613s1_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = gc5613s1_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
	.attr = &gc5613s1_attr,
};

static struct tx_isp_sensor_win_setting gc5613s1_win_sizes[] = {
	{
		.width          = 2880,
		.height         = 1620,
		.fps            = 30 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SGRBG10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		.regs           = NULL,
	},
	{
		.width          = 2880,
		.height         = 1620,
		.fps            = 25 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SGRBG10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		.regs           = NULL,
	},
	{
		.width          = 2960,
		.height         = 1666,
		.fps            = 25 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		.regs           = NULL,
	}
};

static struct tx_isp_sensor_win_setting *wsize = &gc5613s1_win_sizes[0];

static struct regval_list gc5613s1_stream_on_mipi[] = {
	{0x0100,0x09},
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list gc5613s1_stream_off_mipi[] = {
	{0x0100,0x00},
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

//不修改
static int gc5613s1_write_array(unsigned int vinum, void *reglist)
{
	uint32_t ret=0;
	struct regval_list *vals = (struct regval_list *)reglist;
#ifdef SENSOR_I2C_REG_8BIT
	while((uint8_t)vals->reg_num != SENSOR_REG_END)
	{
		if((uint8_t)vals->reg_num == SENSOR_REG_DELAY){
			printf("gc5613s1 send reg_delay:%d\n",vals->value);
			riscv_mdelay((uint32_t)vals->value);
		}else{
			/* printf("{0x%04x, 0x%02x}\n", vals->reg_num, vals->value); */
			ret = actual_sensor_write(g_vinum, vals->reg_num, vals->value);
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
			printf("gc5613s1 send reg_delay:%d\n",vals->value);
			riscv_mdelay((uint32_t)vals->value);
		}else{
			/* printf("{0x%02x, 0x%02x}\n",(uint8_t)vals->reg_num,(uint8_t)vals->value); */
			ret = actual_sensor_write(g_vinum, vals->reg_num, vals->value );
			if(ret != 0){
				return -1;
			}
		}
		vals++;
	}
#endif
	return 0;
}

static int gc5613s1_attr_set(struct tx_isp_sensor_win_setting *wise)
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
			wsize = &gc5613s1_win_sizes[0];
			gc5613s1_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
	
			gc5613s1_attr.again.value = 65536;
			gc5613s1_attr.again.max = 390142;
			gc5613s1_attr.again.min = 0;
			gc5613s1_attr.again.apply_delay = 2;
	
			gc5613s1_attr.integration_time.value = 0xb54;
			gc5613s1_attr.integration_time.max = 2917 - 8;
			gc5613s1_attr.integration_time.min = 2;
			gc5613s1_attr.integration_time.apply_delay = 2;
	
			gc5613s1_attr.total_width = 1200;
			gc5613s1_attr.total_height = 2917;
	
			gc5613s1_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;
	
#ifdef SENSOR_HCG
			gc5613s1_attr.hcg.base_gain = ;
			gc5613s1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */
			memcpy((void *)(&(gc5613s1_attr.mipi)), (void *)(&gc5613s1_mipi_linear), sizeof(gc5613s1_attr.mipi));
			break;
	
		case 1:
			wsize = &gc5613s1_win_sizes[1];
			gc5613s1_attr.data_type = TX_SENSOR_DATA_TYPE_WDR_DOL;
	
			gc5613s1_attr.again.value = 65536;
			gc5613s1_attr.again.max = 390142;
			gc5613s1_attr.again.min = 0;
			gc5613s1_attr.again.apply_delay = 2;
	
			gc5613s1_attr.integration_time.value = 0xa0;
			gc5613s1_attr.integration_time.max = 1488; // ( < (1750 - 94) and (93 * 16))
			gc5613s1_attr.integration_time.min = 2;
			gc5613s1_attr.integration_time.apply_delay = 2;
	
			gc5613s1_attr.total_width = 0x372;
			gc5613s1_attr.total_height = 1750;
	
			gc5613s1_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;
	
#ifdef SENSOR_HCG
			gc5613s1_attr.hcg.base_gain = ;
			gc5613s1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */
	
#ifdef SENSOR_WDR_2_FRAME
			gc5613s1_attr.again_short.value = 65536;
			gc5613s1_attr.again_short.max = 390142;
			gc5613s1_attr.again_short.min = 2;
			gc5613s1_attr.again_short.apply_delay = 2;
	
			gc5613s1_attr.integration_time_short.value = 0x10;
			gc5613s1_attr.integration_time_short.max = 93; //1750 - 1620- 16 -20 - 1 ps: 20 is dummy / 16 is Redundant data
			gc5613s1_attr.integration_time_short.min = 2;
			gc5613s1_attr.integration_time_short.apply_delay = 2;
	
			gc5613s1_attr.wdr_cache = 93 * 1750 * 2; //no use
	
#ifdef SENSOR_HCG
			gc5613s1_attr.hcg_short.base_gain = ;
			gc5613s1_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */
	
			memcpy((void *)(&(gc5613s1_attr.mipi)), (void *)(&gc5613s1_mipi_wdr), sizeof(gc5613s1_attr.mipi));
			break;
	
		case 2:
			wsize = &gc5613s1_win_sizes[2];
			gc5613s1_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
	
			gc5613s1_attr.again.value = 65536;
			gc5613s1_attr.again.max = 390142;
			gc5613s1_attr.again.min = 0;
			gc5613s1_attr.again.apply_delay = 2;
	
			gc5613s1_attr.integration_time.value = 0x6c6;
			gc5613s1_attr.integration_time.max = 2100 - 8;
			gc5613s1_attr.integration_time.min = 2;
			gc5613s1_attr.integration_time.apply_delay = 2;
	
			gc5613s1_attr.total_width = 0x372;
			gc5613s1_attr.total_height = 3500;
	
			gc5613s1_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;
	
#ifdef SENSOR_HCG
			gc5613s1_attr.hcg.base_gain = ;
			gc5613s1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */
			memcpy((void *)(&(gc5613s1_attr.mipi)), (void *)(&gc5613s1_mipi_linear), sizeof(gc5613s1_attr.mipi));
			gc5613s1_attr.mipi.image_twidth = 2960;
			gc5613s1_attr.mipi.image_theight = 1666;
			break;
	default:
		printf("Have no this Setting Source!!!\n");

	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		gc5613s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		gc5613s1_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		gc5613s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		gc5613s1_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		gc5613s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

	gc5613s1_attr_set(wsize);
	return 0;
}

int gc5613s1_set_integration_time(int value)
{
	int ret = 0;
	int it = value;

	ret += actual_sensor_write(g_vinum,0x0203, it & 0xff);
	ret += actual_sensor_write(g_vinum,0x0202, it >> 8);
	if (ret < 0) {
		printf("gc5613s1_write error  %d\n" ,__LINE__ );
		return ret;
	}

	//int i3e00 = actual_sensor_read(g_vinum, 0x3e00);
	//int i3e01 = actual_sensor_read(g_vinum, 0x3e01);
	//int i3e02 = actual_sensor_read(g_vinum, 0x3e02);
	//printf("gc5613s1_set_integration_time %d read 3e00:0x%x 3e01:0x%x 3e02:0x%x \n", value, i3e00, i3e01, i3e02);
	return 0;
}

int gc5613s1_set_analog_gain(int value)
{
	int ret = ISP_SUCCESS;
	int again = value;
	struct again_lut *val_lut = gc5613s1_again_lut;

	ret += actual_sensor_write(g_vinum, 0x031d ,0x2d);
	ret += actual_sensor_write(g_vinum, 0x0614, val_lut[again].reg614);
	ret += actual_sensor_write(g_vinum, 0x0615, val_lut[again].reg615);
	ret += actual_sensor_write(g_vinum, 0x0225, val_lut[again].reg225);
	ret += actual_sensor_write(g_vinum, 0x031d, 0x28);

	ret += actual_sensor_write(g_vinum, 0x1467, val_lut[again].reg1467);
	ret += actual_sensor_write(g_vinum, 0x1468, val_lut[again].reg1468);
	ret += actual_sensor_write(g_vinum, 0x00b8, val_lut[again].regb8);
	ret += actual_sensor_write(g_vinum, 0x00b9, val_lut[again].regb9);

	//int i3e08 = actual_sensor_read(g_vinum, 0x3e08);
	//int i3e09 = actual_sensor_read(g_vinum, 0x3e09);
	//printf("gc5613s1_set_analog_gain 0x%x read 3e08:0x%x 3e09:0x%x\n", value, i3e08, i3e09);
	return ret;
}

static int gc5613s1_set_fps(int fps)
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
		sclk = 1478 * 810 * 30;  /**< HTS * VTS * FPS */
		max_fps = 30;
		break;
	case 1:
		sclk = 1500 * 406 * 60;  /**< HTS * VTS * FPS */
		max_fps = 60;
		break;
	default:
		ret = -1;
		printf("Now we do not support this framerate!!!\n");
	}

	/* max_fps = wsize->fps; */
	newformat = (((fps >> 16) / (fps & 0xffff)) << 8) + ((((fps >> 16) % (fps & 0xffff)) << 8) / (fps & 0xffff));
	if (newformat > (max_fps << 8) || newformat < (SENSOR_OUTPUT_MIN_FPS << 8)) {
		printf("warn: fps(%d/%d) no in range\n", fps >> 16, fps & 0xffff);
		return -1;
	}

	actual_sensor_write(g_vinum, 0xfd, (unsigned char)(0x01));

	val = 0;
	val = actual_sensor_read(g_vinum, 0x380c);
	hts = val << 8;
	val = actual_sensor_read(g_vinum, 0x380d);
	hts |= val;
	if (0 != ret) {
		printf("err: gc5613s1 read err\n");
		return ret;
	}

	vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

	actual_sensor_write(g_vinum, 0x380f, (unsigned char) (vts & 0xff));
	actual_sensor_write(g_vinum, 0x380e, (unsigned char) (vts >> 8));
	if (0 != ret) {
		printf("err: gc5613s1_write err\n");
		return ret;
	}

	videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
	/* Linear mode */
	gc5613s1_attr.total_height = vts;
	gc5613s1_attr.integration_time.max = vts - 4;
#else
	/* WDR mode */
	gc5613s1_attr.total_height = vts;
	gc5613s1_attr.integration_time.max = vts - xx;
	gc5613s1_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

	return ret;
}

void gc5613s1_stream_on()
{
	gc5613s1_write_array(g_vinum, gc5613s1_stream_on_mipi);
	return;
}

void gc5613s1_stream_off()
{
	gc5613s1_write_array(g_vinum, gc5613s1_stream_off_mipi);
	return;
}

static struct regval_list gc5613s1_init_regs_1280_720_30fps_mipi_slave[] = {
#if 0
    {0x0103, 0x01},
    {0x0100, 0x00},
    {0x3001, 0x00},
    {0x3002, 0x00},
    {0x3007, 0x1f},
    {0x3008, 0xff},
    {0x3009, 0x02},
    {0x3010, 0x00},
    {0x3011, 0x08},
    {0x3014, 0x22},
    {0x301e, 0x15},
    {0x3030, 0x19},
    {0x3080, 0x02},
    {0x3081, 0x3e},
    {0x3082, 0x04},
    {0x3083, 0x00},
    {0x3084, 0x02},
    {0x3085, 0x01},
    {0x3086, 0x01},
    {0x3089, 0x01},
    {0x308a, 0x00},
    {0x3103, 0x01},
    {0x3600, 0xf6},
    {0x3601, 0x72},
    {0x3605, 0x66},
    {0x3610, 0x0c},
    {0x3611, 0x60},
    {0x3612, 0x35},
    {0x3654, 0x10},
    {0x3655, 0x77},
    {0x3656, 0x77},
    {0x3657, 0x07},
    {0x3658, 0x22},
    {0x3659, 0x22},
    {0x365a, 0x02},
    {0x3700, 0x1f},
    {0x3701, 0x10},
    {0x3702, 0x0c},
    {0x3703, 0x0b},
    {0x3704, 0x3c},
    {0x3705, 0x51},
    {0x370d, 0x20},
    {0x3710, 0x0d},
    {0x3782, 0x58},
    {0x3783, 0x60},
    {0x3784, 0x05},
    {0x3785, 0x55},
    {0x37c0, 0x07},
    {0x3800, 0x00},
    {0x3801, 0x04},
    {0x3802, 0x00},
    {0x3803, 0x04},
    {0x3804, 0x05},
    {0x3805, 0x0b},
    {0x3806, 0x02},
    {0x3807, 0xdb},
    {0x3808, 0x05},
    {0x3809, 0x00},
    {0x380a, 0x02},
    {0x380b, 0xd0},
    {0x380c, 0x05},//hts = 0x5c6 = 1478
    {0x380d, 0xc6},//
    {0x380e, 0x06},//30fps@vts=0x348=840 15fps@vts=0x690=1680
    {0x380f, 0x90},//
    {0x3810, 0x00},
    {0x3811, 0x04},
    {0x3812, 0x00},
    {0x3813, 0x04},
    {0x3816, 0x00},
    {0x3817, 0x00},
    {0x3818, 0x00},
    {0x3819, 0x04},
    {0x3820, 0x10},
    {0x3821, 0x00},
    {0x382c, 0x06},
    {0x3500, 0x00},
    {0x3501, 0x31},
    {0x3502, 0x00},
    {0x3503, 0x03},
    {0x3504, 0x00},
    {0x3505, 0x00},
    {0x3509, 0x10},
    {0x350a, 0x00},
    {0x350b, 0x40},
    {0x3d00, 0x00},
    {0x3d01, 0x00},
    {0x3d02, 0x00},
    {0x3d03, 0x00},
    {0x3d04, 0x00},
    {0x3d05, 0x00},
    {0x3d06, 0x00},
    {0x3d07, 0x00},
    {0x3d08, 0x00},
    {0x3d09, 0x00},
    {0x3d0a, 0x00},
    {0x3d0b, 0x00},
    {0x3d0c, 0x00},
    {0x3d0d, 0x00},
    {0x3d0e, 0x00},
    {0x3d0f, 0x00},
    {0x3d80, 0x00},
    {0x3d81, 0x00},
    {0x3d82, 0x38},
    {0x3d83, 0xa4},
    {0x3d84, 0x00},
    {0x3d85, 0x00},
    {0x3d86, 0x1f},
    {0x3d87, 0x03},
    {0x3d8b, 0x00},
    {0x3d8f, 0x00},
    {0x4001, 0xe0},
    {0x4004, 0x00},
    {0x4005, 0x02},
    {0x4006, 0x01},
    {0x4007, 0x40},
    {0x4009, 0x0b},
    {0x4300, 0x03},
    {0x4301, 0xff},
    {0x4304, 0x00},
    {0x4305, 0x00},
    {0x4309, 0x00},
    {0x4600, 0x00},
    {0x4601, 0x04},
    {0x4800, 0x00},
    {0x4805, 0x00},
    {0x4821, 0x50},
    {0x4823, 0x50},
    {0x4837, 0x2b},
    {0x4a00, 0x00},
    {0x4f00, 0x80},
    {0x4f01, 0x10},
    {0x4f02, 0x00},
    {0x4f03, 0x00},
    {0x4f04, 0x00},
    {0x4f05, 0x00},
    {0x4f06, 0x00},
    {0x4f07, 0x00},
    {0x4f08, 0x00},
    {0x4f09, 0x00},
    {0x5000, 0x07},
    {0x500c, 0x00},
    {0x500d, 0x00},
    {0x500e, 0x00},
    {0x500f, 0x00},
    {0x5010, 0x00},
    {0x5011, 0x00},
    {0x5012, 0x00},
    {0x5013, 0x00},
    {0x5014, 0x00},
    {0x5015, 0x00},
    {0x5016, 0x00},
    {0x5017, 0x00},
    {0x5080, 0x00},
    {0x5180, 0x01},
    {0x5181, 0x00},
    {0x5182, 0x01},
    {0x5183, 0x00},
    {0x5184, 0x01},
    {0x5185, 0x00},
    {0x5708, 0x06},
    {0x5781, 0x0e},
    {0x5783, 0x0f},
    {0x3603, 0x70},
    {0x3620, 0x1e},
    {0x400a, 0x01},
    {0x400b, 0xc0},
//    {0x0100, 0x01},
	{0x3001, 0x00},
	{0x381c, 0x25},

    {0x3824, 0x07},
    {0x3825, 0x30},

	/* {0x3816, 0x00}, */
	/* {0x3817, 0x00}, */
	/* {0x3818, 0x00}, */
	/* {0x3819, 0x01}, */
	/* {0x3001, 0x04}, */
	/* {0x3007, 0x5b}, */
    {SENSOR_REG_END, 0x00},/* END MARKER */
#else
	{0x3081, 0x3e},
    {0x37c0, 0x07},
    {0x3801, 0x04},
    {0x3803, 0x04},
    {0x3805, 0x0b},
    {0x3807, 0xdb},
    {0x3808, 0x05},
    {0x3809, 0x00},
    {0x380a, 0x02},
    {0x380b, 0xd0},
    {0x380c, 0x05},//hts = 0x5c6 = 1478
    {0x380d, 0xc6},//
    {0x380e, 0x06},//30fps@vts=0x348=840 15fps@vts=0x690=1680
    {0x380f, 0x90},//
    {0x3820, 0x10},
    {0x3821, 0x00},
    {0x3501, 0x31},
    {0x4009, 0x0b},
    {0x3001, 0x00},
    {0x381c, 0x25},
    {0x3824, 0x07},
    {0x3825, 0x30},
    {SENSOR_REG_END, 0x00},/* END MARKER */
#endif
};

void gc5613s1_to_large()
{
	/* gc5613s1_write_array(g_vinum, gc5613s1_init_regs_1280_720_30fps_mipi); */
	gc5613s1_write_array(g_vinum, gc5613s1_init_regs_1280_720_30fps_mipi_slave);
	return;
}

void gc5613s1_set_deboot(int deboot)
{
	g_default_boot = deboot;
	sensor_attr_check(g_default_boot, 1);
	return;
}

static int gc5613s1_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor1(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("gc5613s1 init default boot:%d fps:0x%x(%dfps)\n", g_default_boot, gc5613s1_win_sizes[g_default_boot].fps, (gc5613s1_win_sizes[g_default_boot].fps>>16)/(gc5613s1_win_sizes[g_default_boot].fps&0xffff));
	gc5613s1_attr.dgain.min = 1024;
	gc5613s1_attr.dgain.max = 8192;

	gc5613s1_attr.sensor_ctrl.set_integration_time = gc5613s1_set_integration_time;
	gc5613s1_attr.sensor_ctrl.set_analog_gain = gc5613s1_set_analog_gain;
	gc5613s1_attr.sensor_ctrl.set_fps = gc5613s1_set_fps;
	sensor_common->small_to_large_common = gc5613s1_to_large;
	sensor_common->set_deboot_common = gc5613s1_set_deboot;

	sensor_attr_check(g_default_boot, vi_interface);
	sensor_common->set_intt_common = gc5613s1_set_integration_time;
	sensor_common->set_again_common = gc5613s1_set_analog_gain;
	sensor_common->array_func = gc5613s1_write_array;
	sensor_common->small_to_large_common = gc5613s1_to_large;
	sensor_common->set_deboot_common = gc5613s1_set_deboot;
	sensor_common->sensor_stream_on = gc5613s1_stream_on;
	sensor_common->sensor_stream_off = gc5613s1_stream_off;
	sensor_common->set_hvflip_common = gc5613s1_set_hvflip;

	return &videoin;
}
