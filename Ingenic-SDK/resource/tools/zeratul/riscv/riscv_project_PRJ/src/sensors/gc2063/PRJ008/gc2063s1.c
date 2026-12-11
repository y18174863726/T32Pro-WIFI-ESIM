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

#define SENSOR_I2C_REG_8BIT   /**< 选择Sensor寄存器地址位宽(8bit/16bit) */
#define SENSOR_AGAIN_TABLE    /**< 选择Sensor AGain匹配方式(AGain表/非AGain表) */

#ifndef SENSOR_I2C_REG_8BIT
#define SENSOR_I2C_REG_16BIT
#endif /* SENSOR_I2C_REG_8BIT */
#ifdef SENSOR_I2C_REG_8BIT
#define SENSOR_REG_END    0xffff
#define SENSOR_REG_DELAY  0xfffe
#endif /* SENSOR_I2C_REG_8BIT */
#ifdef SENSOR_I2C_REG_16BIT
#define SENSOR_REG_END    0xffff
#define SENSOR_REG_DELAY  0xfffe
#endif /* SENSOR_I2C_REG_16BIT */

struct again_lut {
	int index;
	unsigned int regb4;
	unsigned int regb3;
	unsigned int regb8;
	unsigned int regb9;
	unsigned int gain;
};

struct again_lut gc2063s1_again_lut[] = {
	//inx, 0xb4 0xb3 0xb8 0xb9 gain
	{0x00, 0x0, 0x00, 0x01, 0x00, 0},       //1.000000
	{0x01, 0x0, 0x10, 0x01, 0x0c, 13726},   //1.156250
	{0x02, 0x0, 0x20, 0x01, 0x1b, 31177},   //1.390625
	{0x03, 0x0, 0x30, 0x01, 0x2c, 44067},   //1.593750
	{0x04, 0x0, 0x40, 0x01, 0x3f, 64793},   //1.984375
	{0x05, 0x0, 0x50, 0x02, 0x16, 78621},   //2.296875
	{0x06, 0x0, 0x60, 0x02, 0x35, 96180},   //2.765625
	{0x07, 0x0, 0x70, 0x03, 0x16, 109138},  //3.171875
	{0x08, 0x0, 0x80, 0x04, 0x02, 132537},  //4.062500
	{0x09, 0x0, 0x90, 0x04, 0x31, 146067},  //4.687500
	{0x0a, 0x0, 0xa0, 0x05, 0x32, 163567},  //5.640625
	{0x0b, 0x0, 0xb0, 0x06, 0x35, 176747},  //6.484375
	{0x0c, 0x0, 0xc0, 0x08, 0x04, 195118},  //7.875000
	{0x0d, 0x0, 0x5a, 0x09, 0x19, 208560},  //9.078125
	{0x0e, 0x0, 0x83, 0x0b, 0x0f, 229103},  //11.281250
	{0x0f, 0x0, 0x93, 0x0d, 0x12, 242511},  //13.000000
	{0x10, 0x0, 0x84, 0x10, 0x00, 262419},  //16.046875
	{0x11, 0x0, 0x94, 0x12, 0x3a, 275710},  //18.468750
	{0x12, 0x1, 0x2c, 0x1a, 0x02, 292252},  //22.000000
	{0x13, 0x1, 0x3c, 0x1b, 0x20, 305571},  //25.328125
	{0x14, 0x0, 0x8c, 0x20, 0x0f, 324962},  //31.093750
	{0x15, 0x0, 0x9c, 0x26, 0x07, 338280},  //35.796875
	{0x16, 0x2, 0x64, 0x36, 0x21, 358923},  //44.531250
	{0x17, 0x2, 0x74, 0x37, 0x3a, 372267},  //51.281250
	{0x18, 0x0, 0xc6, 0x3d, 0x02, 392101},  //63.250000
	{0x19, 0x0, 0xdc, 0x3f, 0x3f, 415415},  //80.937500
	{0x1a, 0x2, 0x85, 0x3f, 0x3f, 421082},  //85.937500
	{0x1b, 0x2, 0x95, 0x3f, 0x3f, 440360},  //105.375000
	{0x1c, 0x0, 0xce, 0x3f, 0x3f, 444864},  //110.515625
};

struct tx_isp_sensor_attribute gc2063s1_attr;

unsigned int gc2063s1_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = gc2063s1_again_lut;

	while(lut->gain <= gc2063s1_attr.again.max) {
		if(isp_gain == 0) {
			*sensor_again = lut[0].index;
			return lut[0].gain;
		} else if(isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->index;
			return (lut - 1)->gain;
		} else {
			if((lut->gain == gc2063s1_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->index;
				return lut->gain;
			}
		}

		lut++;
	}

	return isp_gain;
}

unsigned int gc2063s1_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus gc2063s1_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 594,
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

struct tx_isp_dvp_bus gc2063s1_dvp = {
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

struct tx_isp_sensor_attribute gc2063s1_attr = {
	.name = "gc2063s1",
	.chip_id = 0x2053,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x37,
	.sensor_ctrl.alloc_again = gc2063s1_alloc_again,
	.sensor_ctrl.alloc_dgain = gc2063s1_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = gc2063_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};


static struct tx_isp_video_in videoin = {
	.attr = &gc2063s1_attr,
};

/*
 * the order of the gc2063s1_win_sizes is [full_resolution, preview_resolution].
 */
static struct tx_isp_sensor_win_setting gc2063s1_win_sizes[] = {
	{
		.width          = 1920,
		.height         = 1080,
		.fps            = 15 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SRGGB10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		/* .regs           = gc2063s1_init_regs_1920_1080_30fps_mipi, */
		.regs           = NULL,
	},
	{
		.width          = 1920,
		.height         = 1080,
		.fps            = 15 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SRGGB10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		/* .regs           = gc2063s1_init_regs_1920_1080_15fps_mipi, */
		.regs           = NULL,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &gc2063s1_win_sizes[0];

static struct regval_list gc2063s1_stream_on_mipi[] = {
	{0xfe, 0x00},
	{0x3e, 0x91},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

static struct regval_list gc2063s1_stream_off_mipi[] = {
	{0xfe,0x00},
	{0x3e,0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

//不修改
static int gc2063s1_write_array(unsigned int vinum, void *regval_list)
{
	uint32_t ret=0;
	/* uint32_t i = 1; */
	struct regval_list *vals = (struct regval_list *)regval_list;
#ifdef SENSOR_I2C_REG_8BIT
	while((uint16_t)vals->reg_num != SENSOR_REG_END)
	{
		/* if((uint8_t)vals->reg_num == SENSOR_REG_DELAY){ */
		/* 	printf("gc2063s1 send reg_delay:%d\n",vals->value); */
		/* 	riscv_mdelay((uint32_t)vals->value); */
		/* }else{ */
		/* printf("{0x%04x, 0x%02x}\n", vals->reg_num, vals->value); */
		ret = actual_sensor_write(vinum, vals->reg_num, vals->value);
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
		//printf("send regnum[%d]:0x%x regval:0x%x\n",i++,vals->reg_num,vals->value);
		ret = actual_sensor_write(g_vinum,vals->reg_num, vals->value );
		if(ret != 0){
			return -1;
		}
		/* } */
		vals++;
	}
#endif
	return 0;
}

static int gc2063s1_attr_set(struct tx_isp_sensor_win_setting *wise)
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
	switch(default_boot){
	case 0:
		wsize = &gc2063s1_win_sizes[0];
		gc2063s1_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		gc2063s1_attr.again.value = 65536;
		gc2063s1_attr.again.max = 444864;
		gc2063s1_attr.again.min = 0;
		gc2063s1_attr.again.apply_delay = 2;

		gc2063s1_attr.integration_time.value = 0x460;
		gc2063s1_attr.integration_time.max = 1125 - 1;
		gc2063s1_attr.integration_time.min = 1;
		gc2063s1_attr.integration_time.apply_delay = 2;

		gc2063s1_attr.total_width = 1100;
		gc2063s1_attr.total_height = 1125;

		gc2063s1_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		gc2063s1_attr.hcg.base_gain = ;
		gc2063s1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		gc2063s1_attr.again_short.value = ;
		gc2063s1_attr.again_short.max = ;
		gc2063s1_attr.again_short.min = ;
		gc2063s1_attr.again_short.apply_delay = ;

		gc2063s1_attr.integration_time_short.value = ;
		gc2063s1_attr.integration_time_short.max = ;
		gc2063s1_attr.integration_time_short.min = ;
		gc2063s1_attr.integration_time_short.apply_delay = ;

		gc2063s1_attr.wdr_cache = wdr_line * gc2063s1_attr.total_width;

#ifdef SENSOR_HCG
		gc2063s1_attr.hcg_short.base_gain = ;
		gc2063s1_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(gc2063s1_attr.mipi)), (void *)(&gc2063s1_mipi_linear), sizeof(gc2063s1_attr.mipi));
		break;
	case 1:
		wsize = &gc2063s1_win_sizes[1];
		gc2063s1_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		gc2063s1_attr.again.value = 65536;
		gc2063s1_attr.again.max = 444864;
		gc2063s1_attr.again.min = 0;
		gc2063s1_attr.again.apply_delay = 2;

		gc2063s1_attr.integration_time.value = 0x460;
		gc2063s1_attr.integration_time.max = 1125 - 1;
		gc2063s1_attr.integration_time.min = 1;
		gc2063s1_attr.integration_time.apply_delay = 2;

		gc2063s1_attr.total_width = 1100;
		gc2063s1_attr.total_height = 1125;

		gc2063s1_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		gc2063s1_attr.hcg.base_gain = ;
		gc2063s1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		gc2063s1_attr.again_short.value = ;
		gc2063s1_attr.again_short.max = ;
		gc2063s1_attr.again_short.min = ;
		gc2063s1_attr.again_short.apply_delay = ;

		gc2063s1_attr.integration_time_short.value = ;
		gc2063s1_attr.integration_time_short.max = ;
		gc2063s1_attr.integration_time_short.min = ;
		gc2063s1_attr.integration_time_short.apply_delay = ;

		gc2063s1_attr.wdr_cache = wdr_line * gc2063s1_attr.total_width;

#ifdef SENSOR_HCG
		gc2063s1_attr.hcg_short.base_gain = ;
		gc2063s1_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(gc2063s1_attr.mipi)), (void *)(&gc2063s1_mipi_linear), sizeof(gc2063s1_attr.mipi));
		gc2063s1_attr.mipi.clk = 297;
		break;
	default:
		printf("Have no this Setting Source!!!\n");
	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		gc2063s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		gc2063s1_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		gc2063s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		gc2063s1_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		gc2063s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

	gc2063s1_attr_set(wsize);
	return 0;
}

int gc2063s1_set_integration_time(int value)
{
	int ret = 0;

	ret =  actual_sensor_write(g_vinum,0xfe, 0x00);
	ret += actual_sensor_write(g_vinum,0x04, value&0xff);
	ret += actual_sensor_write(g_vinum,0x03, (value&0x3f00)>>8);
	if (ret < 0) {
		printf("gc2063s1_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

int gc2063s1_set_analog_gain(int value)
{
	int ret = 0;
	struct again_lut *val_lut = gc2063s1_again_lut;

	ret =  actual_sensor_write(g_vinum,0xfe, 0x00);
	ret += actual_sensor_write(g_vinum,0xb4, val_lut[value].regb4);
	ret += actual_sensor_write(g_vinum,0xb3, val_lut[value].regb3);
	ret += actual_sensor_write(g_vinum,0xb8, val_lut[value].regb8);
	ret += actual_sensor_write(g_vinum,0xb9, val_lut[value].regb9);
	if (ret < 0) {
		printf("gc2063s1_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

static int gc2063s1_set_fps(int fps)
{
	int ret = 0;
	printf("====>%s enter\n", __func__);
	return ret;
}

void gc2063s1_stream_on()
{
	printf("sensor1 stream on\n");
	gc2063s1_write_array(g_vinum, gc2063s1_stream_on_mipi);
	return;
}

void gc2063s1_stream_off()
{
	printf("sensor1 stream off\n");
	gc2063s1_write_array(g_vinum, gc2063s1_stream_off_mipi);
	return;
}

void gc2063s1_to_large()
{
	/* gc2063s1_write_array(g_vinum, gc2063s1_init_regs_2880_1620_30fps_mipi); */
	return;
}

void gc2063s1_set_deboot()
{
	g_default_boot = 4;
	sensor_attr_check(g_default_boot, 0);
	return;
}

static int gc2063s1_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor1(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("gc2063s1 init default boot:%d %dx%d fps:0x%x(%dfps)\n", g_default_boot, gc2063s1_win_sizes[g_default_boot].width, gc2063s1_win_sizes[g_default_boot].height,
		   gc2063s1_win_sizes[g_default_boot].fps, (gc2063s1_win_sizes[g_default_boot].fps>>16)/(gc2063s1_win_sizes[g_default_boot].fps&0xffff));

	gc2063s1_attr.dgain.max = 4096;
	gc2063s1_attr.dgain.min = 1024;

	gc2063s1_attr.sensor_ctrl.set_integration_time = gc2063s1_set_integration_time;
	gc2063s1_attr.sensor_ctrl.set_analog_gain = gc2063s1_set_analog_gain;
	gc2063s1_attr.sensor_ctrl.set_fps = gc2063s1_set_fps;

	sensor_attr_check(default_boot, vi_interface);

	sensor_common->set_intt_common = gc2063s1_set_integration_time;
	sensor_common->set_again_common = gc2063s1_set_analog_gain;
	sensor_common->array_func = gc2063s1_write_array;
	sensor_common->small_to_large_common = gc2063s1_to_large;
	sensor_common->set_deboot_common = gc2063s1_set_deboot;
	sensor_common->sensor_stream_on = gc2063s1_stream_on;
	sensor_common->sensor_stream_off = gc2063s1_stream_off;
	sensor_common->set_hvflip_common = gc2063s1_set_hvflip;

	return &videoin;
}
