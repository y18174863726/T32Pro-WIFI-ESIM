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

struct again_lut {
	int index;
	unsigned int again_pga;
	unsigned int exp_rate_darkc;
	unsigned int darks_g1;
	unsigned int darks_r1;
	unsigned int darks_b1;
	unsigned int darks_g2;
	unsigned int darkn_g1;
	unsigned int darkn_r1;
	unsigned int darkn_b1;
	unsigned int darkn_g2;
	unsigned int col_gain0;
	unsigned int col_gain1;
	unsigned int again_shift;
	unsigned int gain;
};

struct again_lut gc2083_again_lut[] = {
	//0x00d0 0x0155 0x0410 0x0411 0x0412 0x0413 0x0414 0x0415 0x0416 0x0417 0x00b8 0x00b9 0x0dc1
	{0x00, 0x00, 0x03, 0x11, 0x11, 0x11, 0x11, 0x6f, 0x6f, 0x6f, 0x6f, 0x01, 0x00, 0x00, 0},   // 1.000000
	{0x01, 0x10, 0x03, 0x11, 0x11, 0x11, 0x11, 0x6f, 0x6f, 0x6f, 0x6f, 0x01, 0x0c, 0x00, 16247},   // 1.187500
	{0x02, 0x01, 0x03, 0x11, 0x11, 0x11, 0x11, 0x6f, 0x6f, 0x6f, 0x6f, 0x01, 0x1a, 0x00, 32233},   // 1.406250
	{0x03, 0x11, 0x03, 0x11, 0x11, 0x11, 0x11, 0x6f, 0x6f, 0x6f, 0x6f, 0x01, 0x2b, 0x00, 48592},   // 1.671875
	{0x04, 0x02, 0x03, 0x11, 0x11, 0x11, 0x11, 0x6f, 0x6f, 0x6f, 0x6f, 0x02, 0x00, 0x00, 65536},   // 2.000000
	{0x05, 0x12, 0x03, 0x11, 0x11, 0x11, 0x11, 0x6f, 0x6f, 0x6f, 0x6f, 0x02, 0x18, 0x00, 81783},   // 2.375000
	{0x06, 0x03, 0x03, 0x11, 0x11, 0x11, 0x11, 0x6f, 0x6f, 0x6f, 0x6f, 0x02, 0x33, 0x00, 97243},   // 2.796875
	{0x07, 0x13, 0x03, 0x11, 0x11, 0x11, 0x11, 0x6f, 0x6f, 0x6f, 0x6f, 0x03, 0x15, 0x00, 113685},   // 3.328125
	{0x08, 0x04, 0x03, 0x11, 0x11, 0x11, 0x11, 0x6f, 0x6f, 0x6f, 0x6f, 0x04, 0x00, 0x00, 131072},   // 4.000000
	{0x09, 0x14, 0x03, 0x11, 0x11, 0x11, 0x11, 0x6f, 0x6f, 0x6f, 0x6f, 0x04, 0xe0, 0x00, 147629},   // 4.765625
	{0x0a, 0x05, 0x03, 0x11, 0x11, 0x11, 0x11, 0x6f, 0x6f, 0x6f, 0x6f, 0x05, 0x26, 0x00, 162779},   // 5.593750
	{0x0b, 0x15, 0x03, 0x11, 0x11, 0x11, 0x11, 0x6f, 0x6f, 0x6f, 0x6f, 0x06, 0x2b, 0x00, 179442},   // 6.671875
	{0x0c, 0x44, 0x03, 0x11, 0x11, 0x11, 0x11, 0x6f, 0x6f, 0x6f, 0x6f, 0x08, 0x00, 0x00, 196608},   // 8.000000
	{0x0d, 0x54, 0x03, 0x11, 0x11, 0x11, 0x11, 0x6f, 0x6f, 0x6f, 0x6f, 0x09, 0x22, 0x00, 213165},   // 9.531250
	{0x0e, 0x45, 0x03, 0x11, 0x11, 0x11, 0x11, 0x6f, 0x6f, 0x6f, 0x6f, 0x0b, 0x0d, 0x00, 228446},   // 11.203125
	{0x0f, 0x55, 0x03, 0x11, 0x11, 0x11, 0x11, 0x6f, 0x6f, 0x6f, 0x6f, 0x0d, 0x16, 0x00, 244978},   // 13.343750
	{0x10, 0x04, 0x19, 0x16, 0x16, 0x16, 0x16, 0x6f, 0x6f, 0x6f, 0x6f, 0x10, 0x00, 0x01, 262144},   // 16.000000
	{0x11, 0x14, 0x19, 0x16, 0x16, 0x16, 0x16, 0x6f, 0x6f, 0x6f, 0x6f, 0x13, 0x04, 0x01, 278701},   // 19.062500
	{0x12, 0x24, 0x19, 0x16, 0x16, 0x16, 0x16, 0x6f, 0x6f, 0x6f, 0x6f, 0x16, 0x1a, 0x01, 293982},   // 22.406250
	{0x13, 0x34, 0x19, 0x16, 0x16, 0x16, 0x16, 0x6f, 0x6f, 0x6f, 0x6f, 0x1a, 0x2b, 0x01, 310458},   // 26.671875
	{0x14, 0x44, 0x36, 0x18, 0x18, 0x18, 0x18, 0x6f, 0x6f, 0x6f, 0x6f, 0x20, 0x00, 0x01, 327680},   // 32.000000
	{0x15, 0x54, 0x36, 0x18, 0x18, 0x18, 0x18, 0x6f, 0x6f, 0x6f, 0x6f, 0x26, 0x07, 0x01, 344199},   // 38.109375
	{0x16, 0x64, 0x36, 0x18, 0x18, 0x18, 0x18, 0x6f, 0x6f, 0x6f, 0x6f, 0x2c, 0x33, 0x01, 359485},   // 44.796875
	{0x17, 0x74, 0x36, 0x18, 0x18, 0x18, 0x18, 0x6f, 0x6f, 0x6f, 0x6f, 0x35, 0x17, 0x01, 376022},   // 53.359375
	{0x18, 0x84, 0x64, 0x16, 0x16, 0x16, 0x16, 0x72, 0x72, 0x72, 0x72, 0x35, 0x17, 0x01, 393216},   // 64.000000
	{0x19, 0x94, 0x64, 0x16, 0x16, 0x16, 0x16, 0x72, 0x72, 0x72, 0x72, 0x35, 0x17, 0x01, 409735},   // 76.218750
	{0x1a, 0x85, 0x64, 0x16, 0x16, 0x16, 0x16, 0x72, 0x72, 0x72, 0x72, 0x35, 0x17, 0x01, 425021},   // 89.593750
	{0x1b, 0x95, 0x64, 0x16, 0x16, 0x16, 0x16, 0x72, 0x72, 0x72, 0x72, 0x35, 0x17, 0x01, 441558},   // 106.718750
	{0x1c, 0xa5, 0x64, 0x16, 0x16, 0x16, 0x16, 0x72, 0x72, 0x72, 0x72, 0x35, 0x17, 0x01, 456839},   // 125.437500
};

struct tx_isp_sensor_attribute gc2083_attr;

unsigned int gc2083_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = gc2083_again_lut;

	while(lut->gain <= gc2083_attr.again.max) {
		if(isp_gain == 0) {
			*sensor_again = lut[0].index;
			return lut[0].gain;
		} else if(isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->index;
			return (lut - 1)->gain;
		} else {
			if((lut->gain == gc2083_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->index;
				return lut->gain;
			}
		}

		lut++;
	}

	return isp_gain;
}

unsigned int gc2083_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus gc2083_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 675,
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

struct tx_isp_dvp_bus gc2083_dvp = {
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

struct tx_isp_sensor_attribute gc2083_attr = {
	.name = "gc2083",
	.chip_id = 0x2083,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x37,
	.sensor_ctrl.alloc_again = gc2083_alloc_again,
	.sensor_ctrl.alloc_dgain = gc2083_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = gc2083_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
	.attr = &gc2083_attr,
};

/*
 * the order of the gc2083_win_sizes is [full_resolution, preview_resolution].
 */
static struct tx_isp_sensor_win_setting gc2083_win_sizes[] = {
	{
		.width          = 1920,
		.height         = 1080,
		.fps            = 30 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SRGGB10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		.regs           = NULL,
	},
	{
		.width          = 1920,
		.height         = 1080,
		.fps            = 15 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SRGGB10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		.regs           = NULL,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &gc2083_win_sizes[0];

#if 0
static struct regval_list gc2083_stream_on_mipi[] = {
	{0x023e,0x99},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

static struct regval_list gc2083_stream_off_mipi[] = {
	{0x023e,0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};
#endif

//不修改
static int gc2083_write(unsigned int vinum, uint16_t reg, uint16_t val)
{
	return actual_sensor_write(vinum, reg, val);
}

static int gc2083_read(unsigned int vinum, uint16_t reg, unsigned char *val)
{
	int ret = actual_sensor_read(vinum, reg);

	if (ret < 0)
		return ret;
	*val = ret & 0xff;
	return 0;
}

static int gc2083_write_array(unsigned int vinum, void *regval_list)
{
	uint32_t ret=0;
	/* uint32_t i = 1; */
	struct regval_list *vals = (struct regval_list *)regval_list;
#ifdef SENSOR_I2C_REG_8BIT
	while((uint8_t)vals->reg_num != SENSOR_REG_END)
	{
		/* if((uint8_t)vals->reg_num == SENSOR_REG_DELAY){ */
		/* 	printf("gc2083 send reg_delay:%d\n",vals->value); */
		/* 	riscv_mdelay((uint32_t)vals->value); */
		/* }else{ */
		/* printf("{0x%04x, 0x%02x}\n", vals->reg_num, vals->value); */
		ret = gc2083_write(vinum, vals->reg_num, vals->value);
		if(ret != 0){
			return -1;
		}
		/* } */
		vals++;
	}
#else
	while(vals->reg_num != SENSOR_REG_END)
	{
		/* if(vals->reg_num == SENSOR_REG_DELAY){ */
		/* printf("send reg_delay:%d\n",vals->value); */
		/* riscv_mdelay((uint32_t)vals->value); */
		/* }else{ */
		/* printf("{0x%04x, 0x%02x}\n", vals->reg_num, vals->value); */
		if(vals->reg_num == 0x023e){
			printf("do not stream on here\n");
			vals++;
			continue;
		}
		ret = gc2083_write(vinum,vals->reg_num, vals->value );
		if(ret != 0){
			return -1;
		}
		/* } */
		vals++;
	}
#endif
	return 0;
}

static int gc2083_attr_set(struct tx_isp_sensor_win_setting *wise)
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
    printf("default boot = %d , intreface = %d \n",default_boot, vi_interface);
	switch(default_boot){
	case 0:
		wsize = &gc2083_win_sizes[0];
		gc2083_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		gc2083_attr.again.value = 65536;
		gc2083_attr.again.max = 456839;
		gc2083_attr.again.min = 0;
		gc2083_attr.again.apply_delay = 2;

		gc2083_attr.integration_time.value = 0x5b8;
		gc2083_attr.integration_time.max = 1240 - 8;
		gc2083_attr.integration_time.min = 2;
		gc2083_attr.integration_time.apply_delay = 2;

		gc2083_attr.total_width = 1344;
		gc2083_attr.total_height = 1240;

		gc2083_attr.expo_fs = TX_SENSOR_EXPO_FRAME_DONE;

#ifdef SENSOR_HCG
		gc2083_attr.hcg.base_gain = ;
		gc2083_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		gc2083_attr.again_short.value = ;
		gc2083_attr.again_short.max = ;
		gc2083_attr.again_short.min = ;
		gc2083_attr.again_short.apply_delay = ;

		gc2083_attr.integration_time_short.value = ;
		gc2083_attr.integration_time_short.max = ;
		gc2083_attr.integration_time_short.min = ;
		gc2083_attr.integration_time_short.apply_delay = ;

		gc2083_attr.wdr_cache = wdr_line * gc2083_attr.total_width;

#ifdef SENSOR_HCG
		gc2083_attr.hcg_short.base_gain = ;
		gc2083_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(gc2083_attr.mipi)), (void *)(&gc2083_mipi_linear), sizeof(gc2083_attr.mipi));
		break;
	case 1:
		wsize = &gc2083_win_sizes[1];
		gc2083_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		gc2083_attr.again.value = 65536;
		gc2083_attr.again.max = 456839;
		gc2083_attr.again.min = 0;
		gc2083_attr.again.apply_delay = 2;

		gc2083_attr.integration_time.value = 0x5b8;
		gc2083_attr.integration_time.max = 1240 - 8;
		gc2083_attr.integration_time.min = 2;
		gc2083_attr.integration_time.apply_delay = 2;

		gc2083_attr.total_width = 1344;
		gc2083_attr.total_height = 1240;

		gc2083_attr.expo_fs = TX_SENSOR_EXPO_FRAME_DONE;

#ifdef SENSOR_HCG
		gc2083_attr.hcg.base_gain = ;
		gc2083_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		gc2083_attr.again_short.value = ;
		gc2083_attr.again_short.max = ;
		gc2083_attr.again_short.min = ;
		gc2083_attr.again_short.apply_delay = ;

		gc2083_attr.integration_time_short.value = ;
		gc2083_attr.integration_time_short.max = ;
		gc2083_attr.integration_time_short.min = ;
		gc2083_attr.integration_time_short.apply_delay = ;

		gc2083_attr.wdr_cache = wdr_line * gc2083_attr.total_width;

#ifdef SENSOR_HCG
		gc2083_attr.hcg_short.base_gain = ;
		gc2083_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(gc2083_attr.mipi)), (void *)(&gc2083_mipi_linear), sizeof(gc2083_attr.mipi));
		break;
	default:
		printf("Have no this Setting Source!!!\n");
	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		gc2083_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		gc2083_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		gc2083_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		gc2083_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		gc2083_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

	gc2083_attr_set(wsize);
	return 0;
}

int gc2083_set_integration_time(int value)
{
	int ret = 0;
	int it = value;
	/* it = 180; */
	/* printf("gc2083_set_integration_time %d\n", value); */
	ret =  gc2083_write(g_vinum, 0x0d04, it & 0xff);
	ret += gc2083_write(g_vinum, 0x0d03, it >> 8);
	if (ret < 0) {
		printf("gc2083_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

int gc2083_set_analog_gain(int value)
{
	int ret = 0;
	struct again_lut *val_lut = gc2083_again_lut;
	int again = value;
	/* again = 0; */
	/* printf("gc2083_set_analog_gain %d\n", again); */
	ret += gc2083_write(g_vinum, 0xd0, val_lut[again].again_pga);
	ret += gc2083_write(g_vinum, 0x31d, 0x2e);
	ret += gc2083_write(g_vinum, 0xdc1, val_lut[again].again_shift);
	ret += gc2083_write(g_vinum, 0x31d, 0x28);
	ret += gc2083_write(g_vinum, 0xb8, val_lut[again].col_gain0);
	ret += gc2083_write(g_vinum, 0xb9, val_lut[again].col_gain1);
	/*set blc*/
	ret += gc2083_write(g_vinum, 0x0155, val_lut[again].exp_rate_darkc);
	ret += gc2083_write(g_vinum, 0x0410, val_lut[again].darks_g1);
	ret += gc2083_write(g_vinum, 0x0411, val_lut[again].darks_r1);
	ret += gc2083_write(g_vinum, 0x0412, val_lut[again].darks_b1);
	ret += gc2083_write(g_vinum, 0x0413, val_lut[again].darks_g2);
	ret += gc2083_write(g_vinum, 0x0414, val_lut[again].darkn_g1);
	ret += gc2083_write(g_vinum, 0x0415, val_lut[again].darkn_r1);
	ret += gc2083_write(g_vinum, 0x0416, val_lut[again].darkn_b1);
	ret += gc2083_write(g_vinum, 0x0417, val_lut[again].darkn_g2);
	if (ret < 0) {
		printf("gc2083_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

static int gc2083_set_fps(int fps)
{
	int ret = 0;
	printf("====>%s enter\n", __func__);
	return ret;
}

void gc2083_stream_on()
{
	printf("sensor 0 stream on\n");
	gc2083_write(g_vinum, 0x023e, 0x99);
	return;
}

void gc2083_stream_off()
{
	printf("sensor 0 stream off\n");
	gc2083_write(g_vinum, 0x023e, 0x00);
	return;
}

void gc2083_to_large()
{
	/* gc2083_write_array(g_vinum, gc2083_init_regs_2880_1620_30fps_mipi); */
	return;
}

void gc2083_set_deboot()
{
	g_default_boot = 4;
	sensor_attr_check(g_default_boot, 0);
	return;
}

static int gc2083_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
#ifdef SENSOR_MIR_FLIP
	struct tx_isp_video_in *video = g_ispcore->vin[vinum];
	int ret = ISP_SUCCESS;
	unsigned int mbus_code = wsize->mbus_code;
	unsigned char val = 0;

	par->drop_frame = 2;
	par->reset = 0;

	/* 2'b01:mirror,2'b10:filp */
	ret = gc2083_read(vinum, 0x0d15, &val);
	switch (par->hvflip) {
		case TX_ISP_SENSOR_HVFLIP_NOMAL:
			val &= 0xFC;
			break;
		case TX_ISP_SENSOR_HVFLIP_HFLIP:
			val = ((val & 0xFD) | 0x01);
			break;
		case TX_ISP_SENSOR_HVFLIP_VFLIP:
			val = ((val & 0xFE) | 0x02);
			break;
		case TX_ISP_SENSOR_HVFLIP_HVFLIP:
			val |= 0x03;
			break;
	}
	ret += gc2083_write(vinum, 0x0d15, val);
	ret += gc2083_write(vinum, 0x0015, val);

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
	printf("gc2083 init default boot:%d fps:0x%x(%dfps)\n", g_default_boot, gc2083_win_sizes[g_default_boot].fps, (gc2083_win_sizes[g_default_boot].fps>>16)/(gc2083_win_sizes[g_default_boot].fps&0xffff));

	gc2083_attr.dgain.max = 4096;
	gc2083_attr.dgain.min = 1024;

	gc2083_attr.sensor_ctrl.set_integration_time = gc2083_set_integration_time;
	gc2083_attr.sensor_ctrl.set_analog_gain = gc2083_set_analog_gain;
	gc2083_attr.sensor_ctrl.set_fps = gc2083_set_fps;

	sensor_attr_check(default_boot, vi_interface);

	sensor_common->set_intt_common = gc2083_set_integration_time;
	sensor_common->set_again_common = gc2083_set_analog_gain;
	sensor_common->array_func = gc2083_write_array;
	sensor_common->small_to_large_common = gc2083_to_large;
	sensor_common->set_deboot_common = gc2083_set_deboot;
	sensor_common->sensor_stream_on = gc2083_stream_on;
	sensor_common->sensor_stream_off = gc2083_stream_off;
	sensor_common->set_hvflip_common = gc2083_set_hvflip;

	return &videoin;
}
