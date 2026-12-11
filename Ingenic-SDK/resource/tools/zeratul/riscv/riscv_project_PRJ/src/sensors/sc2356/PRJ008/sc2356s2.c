#include "riscv.h"
#include "sensor_common.h"
#include "riscv_sensor.h"
#include "tx-isp-common.h"
#include "tx-isp-core.h"

//#define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MIR_FLIP /**< 镜像翻转功能开关 */
static uint32_t g_default_boot = 0;
static uint32_t g_vinum = 2;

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
	unsigned int value;
	unsigned int gain;
};

struct again_lut sc2356s2_again_lut[] = {
	//cnt_gain = 160 cnt_reg = 160
	{0x80, 0},
	{0x84, 2886},
	{0x88, 5776},
	{0x8c, 8494},
	{0x90, 11136},
	{0x94, 13706},
	{0x98, 16287},
	{0x9c, 18723},
	{0xa0, 21097},
	{0xa4, 23413},
	{0xa8, 25746},
	{0xac, 27952},
	{0xb0, 30108},
	{0xb4, 32216},
	{0xb8, 34344},
	{0xbc, 36361},
	{0xc0, 38335},
	{0xc4, 40269},
	{0xc8, 42225},
	{0xcc, 44082},
	{0xd0, 45903},
	{0xd4, 47689},
	{0xd8, 49499},
	{0xdc, 51220},
	{0xe0, 52910},
	{0xe4, 54570},
	{0xe8, 56253},
	{0xec, 57856},
	{0xf0, 59433},
	{0xf4, 60983},
	{0xf8, 62557},
	{0xfc, 64058},
	{0x180, 65535},
	{0x184, 68421},
	{0x188, 71311},
	{0x18c, 74029},
	{0x190, 76671},
	{0x194, 79241},
	{0x198, 81822},
	{0x19c, 84258},
	{0x1a0, 86632},
	{0x1a4, 88948},
	{0x1a8, 91281},
	{0x1ac, 93487},
	{0x1b0, 95643},
	{0x1b4, 97751},
	{0x1b8, 99879},
	{0x1bc, 101896},
	{0x1c0, 103870},
	{0x1c4, 105804},
	{0x1c8, 107760},
	{0x1cc, 109617},
	{0x1d0, 111438},
	{0x1d4, 113224},
	{0x1d8, 115034},
	{0x1dc, 116755},
	{0x1e0, 118445},
	{0x1e4, 120105},
	{0x1e8, 121788},
	{0x1ec, 123391},
	{0x1f0, 124968},
	{0x1f4, 126518},
	{0x1f8, 128092},
	{0x1fc, 129593},
	{0x380, 131070},
	{0x384, 133956},
	{0x388, 136846},
	{0x38c, 139564},
	{0x390, 142206},
	{0x394, 144776},
	{0x398, 147357},
	{0x39c, 149793},
	{0x3a0, 152167},
	{0x3a4, 154483},
	{0x3a8, 156816},
	{0x3ac, 159022},
	{0x3b0, 161178},
	{0x3b4, 163286},
	{0x3b8, 165414},
	{0x3bc, 167431},
	{0x3c0, 169405},
	{0x3c4, 171339},
	{0x3c8, 173295},
	{0x3cc, 175152},
	{0x3d0, 176973},
	{0x3d4, 178759},
	{0x3d8, 180569},
	{0x3dc, 182290},
	{0x3e0, 183980},
	{0x3e4, 185640},
	{0x3e8, 187323},
	{0x3ec, 188926},
	{0x3f0, 190503},
	{0x3f4, 192053},
	{0x3f8, 193627},
	{0x3fc, 195128},
	{0x780, 196605},
	{0x784, 199491},
	{0x788, 202381},
	{0x78c, 205099},
	{0x790, 207741},
	{0x794, 210311},
	{0x798, 212892},
	{0x79c, 215328},
	{0x7a0, 217702},
	{0x7a4, 220018},
	{0x7a8, 222351},
	{0x7ac, 224557},
	{0x7b0, 226713},
	{0x7b4, 228821},
	{0x7b8, 230949},
	{0x7bc, 232966},
	{0x7c0, 234940},
	{0x7c4, 236874},
	{0x7c8, 238830},
	{0x7cc, 240687},
	{0x7d0, 242508},
	{0x7d4, 244294},
	{0x7d8, 246104},
	{0x7dc, 247825},
	{0x7e0, 249515},
	{0x7e4, 251175},
	{0x7e8, 252858},
	{0x7ec, 254461},
	{0x7f0, 256038},
	{0x7f4, 257588},
	{0x7f8, 259162},
	{0x7fc, 260663},
	{0xf80, 262140},
	{0xf84, 265026},
	{0xf88, 267916},
	{0xf8c, 270634},
	{0xf90, 273276},
	{0xf94, 275846},
	{0xf98, 278427},
	{0xf9c, 280863},
	{0xfa0, 283237},
	{0xfa4, 285553},
	{0xfa8, 287886},
	{0xfac, 290092},
	{0xfb0, 292248},
	{0xfb4, 294356},
	{0xfb8, 296484},
	{0xfbc, 298501},
	{0xfc0, 300475},
	{0xfc4, 302409},
	{0xfc8, 304365},
	{0xfcc, 306222},
	{0xfd0, 308043},
	{0xfd4, 309829},
	{0xfd8, 311639},
	{0xfdc, 313360},
	{0xfe0, 315050},
	{0xfe4, 316710},
	{0xfe8, 318393},
	{0xfec, 319996},
	{0xff0, 321573},
	{0xff4, 323123},
	{0xff8, 324697},
	{0xffc, 326198},
};

struct tx_isp_sensor_attribute sc2356s2_attr;

unsigned int sc2356s2_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = sc2356s2_again_lut;

	while(lut->gain <= sc2356s2_attr.again.max) {
		if(isp_gain == 0) {
			*sensor_again = lut[0].value;
			return lut[0].gain;
		} else if(isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if((lut->gain == sc2356s2_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->value;
				return lut->gain;
			}
		}
		lut++;
	}

	return isp_gain;
}

unsigned int sc2356s2_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus sc2356s2_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 720,
	.lans = 1,
	.image_twidth = 1600,
	.image_theight = 1000,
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

struct tx_isp_dvp_bus sc2356s2_dvp = {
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

struct tx_isp_sensor_attribute sc2356s2_attr = {
	.name = "sc2356s2",
	.chip_id = 0xeb52,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x10,
	.sensor_ctrl.alloc_again = sc2356s2_alloc_again,
	.sensor_ctrl.alloc_dgain = sc2356s2_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = sc2356s2_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
	.attr = &sc2356s2_attr,
};

/*
 * the order of the sc2356s2_win_sizes is [full_resolution, preview_resolution].
 */
static struct tx_isp_sensor_win_setting sc2356s2_win_sizes[] = {
	{
		.width          = 1600,
		.height         = 1000,
		.fps            = 15 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
	},
	{
		.width          = 1600,
		.height         = 1200,
		.fps            = 15 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
	},
	{
		.width          = 1600,
		.height         = 1200,
		.fps            = 30 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &sc2356s2_win_sizes[0];

static struct regval_list sc2356s2_stream_on_mipi[] = {
	{0x0100,0x01},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

static struct regval_list sc2356s2_stream_off_mipi[] = {
	{0x0100,0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

//不修改
static int sc2356s2_write_array(unsigned int vinum, void *regval_list)
{
	uint32_t ret=0;
	/* uint32_t i = 1; */
	struct regval_list *vals = (struct regval_list *)regval_list;
#ifdef SENSOR_I2C_REG_8BIT
	while((uint8_t)vals->reg_num != SENSOR_REG_END)
	{
		/* if((uint8_t)vals->reg_num == SENSOR_REG_DELAY){ */
		/* 	printf("sc2356s2 send reg_delay:%d\n",vals->value); */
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
		/* printf("{0x%04x 0x%02x}\n",vals->reg_num,vals->value); */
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

static int sc2356s2_attr_set(struct tx_isp_sensor_win_setting *wise)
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
		wsize = &sc2356s2_win_sizes[0];
		sc2356s2_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		sc2356s2_attr.again.value = 128;
		sc2356s2_attr.again.max = 326198;
		sc2356s2_attr.again.min = 0;
		sc2356s2_attr.again.apply_delay = 2;

		sc2356s2_attr.integration_time.value = 1244;
		sc2356s2_attr.integration_time.max = 2500 - 6;
		sc2356s2_attr.integration_time.min = 1;
		sc2356s2_attr.integration_time.apply_delay = 2;

		sc2356s2_attr.total_width = 1920;
		sc2356s2_attr.total_height = 2500;

		sc2356s2_attr.expo_fs = 1;

#ifdef SENSOR_HCG
		sc2356s2_attr.hcg.base_gain = ;
		sc2356s2_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		sc2356s2_attr.again_short.value = ;
		sc2356s2_attr.again_short.max = ;
		sc2356s2_attr.again_short.min = ;
		sc2356s2_attr.again_short.apply_delay = ;

		sc2356s2_attr.integration_time_short.value = ;
		sc2356s2_attr.integration_time_short.max = ;
		sc2356s2_attr.integration_time_short.min = ;
		sc2356s2_attr.integration_time_short.apply_delay = ;

		sc2356s2_attr.wdr_cache = wdr_line * sc2356s2_attr.total_width;

#ifdef SENSOR_HCG
		sc2356s2_attr.hcg_short.base_gain = ;
		sc2356s2_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(sc2356s2_attr.mipi)), (void *)(&sc2356s2_mipi_linear), sizeof(sc2356s2_attr.mipi));
		break;
	case 1:
		wsize = &sc2356s2_win_sizes[1];
		sc2356s2_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		sc2356s2_attr.again.value = 128;
		sc2356s2_attr.again.max = 326198;
		sc2356s2_attr.again.min = 0;
		sc2356s2_attr.again.apply_delay = 2;

		sc2356s2_attr.integration_time.value = 1244;
		sc2356s2_attr.integration_time.max = 1250 - 6;
		sc2356s2_attr.integration_time.min = 1;
		sc2356s2_attr.integration_time.apply_delay = 2;

		sc2356s2_attr.total_width = 1920;
		sc2356s2_attr.total_height = 1250;

		sc2356s2_attr.expo_fs = 1;

#ifdef SENSOR_HCG
		sc2356s2_attr.hcg.base_gain = ;
		sc2356s2_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		sc2356s2_attr.again_short.value = ;
		sc2356s2_attr.again_short.max = ;
		sc2356s2_attr.again_short.min = ;
		sc2356s2_attr.again_short.apply_delay = ;

		sc2356s2_attr.integration_time_short.value = ;
		sc2356s2_attr.integration_time_short.max = ;
		sc2356s2_attr.integration_time_short.min = ;
		sc2356s2_attr.integration_time_short.apply_delay = ;

		sc2356s2_attr.wdr_cache = wdr_line * sc2356s2_attr.total_width;

#ifdef SENSOR_HCG
		sc2356s2_attr.hcg_short.base_gain = ;
		sc2356s2_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(sc2356s2_attr.mipi)), (void *)(&sc2356s2_mipi_linear), sizeof(sc2356s2_attr.mipi));
		break;
	case 2:
		wsize = &sc2356s2_win_sizes[2];
		sc2356s2_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		sc2356s2_attr.again.value = 128;
		sc2356s2_attr.again.max = 326198;
		sc2356s2_attr.again.min = 0;
		sc2356s2_attr.again.apply_delay = 2;

		sc2356s2_attr.integration_time.value = 1244;
		sc2356s2_attr.integration_time.max = 2500 - 6;
		sc2356s2_attr.integration_time.min = 1;
		sc2356s2_attr.integration_time.apply_delay = 2;

		sc2356s2_attr.total_width = 1920;
		sc2356s2_attr.total_height = 2500;

		sc2356s2_attr.expo_fs = 1;

#ifdef SENSOR_HCG
		sc2356s2_attr.hcg.base_gain = ;
		sc2356s2_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		sc2356s2_attr.again_short.value = ;
		sc2356s2_attr.again_short.max = ;
		sc2356s2_attr.again_short.min = ;
		sc2356s2_attr.again_short.apply_delay = ;

		sc2356s2_attr.integration_time_short.value = ;
		sc2356s2_attr.integration_time_short.max = ;
		sc2356s2_attr.integration_time_short.min = ;
		sc2356s2_attr.integration_time_short.apply_delay = ;

		sc2356s2_attr.wdr_cache = wdr_line * sc2356s2_attr.total_width;

#ifdef SENSOR_HCG
		sc2356s2_attr.hcg_short.base_gain = ;
		sc2356s2_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(sc2356s2_attr.mipi)), (void *)(&sc2356s2_mipi_linear), sizeof(sc2356s2_attr.mipi));
		sc2356s2_attr.mipi.clk = 720;
		sc2356s2_attr.mipi.lans = 1;
		sc2356s2_attr.mipi.image_twidth = 1600;
		sc2356s2_attr.mipi.image_theight = 1000;
		break;
	default:
		printf("Have no this Setting Source!!!\n");
	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		sc2356s2_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc2356s2_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		sc2356s2_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc2356s2_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		sc2356s2_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

	sc2356s2_attr_set(wsize);
	return 0;
}

int sc2356s2_set_integration_time(int value)
{
	int ret = 0;
	int it = value;

	ret += actual_sensor_write(g_vinum, 0x3e00, (unsigned char)((it >> 12) & 0xf));
	ret += actual_sensor_write(g_vinum, 0x3e01, (unsigned char)((it >> 4) & 0xff));
	ret += actual_sensor_write(g_vinum, 0x3e02, (unsigned char)((it & 0xf) << 4));
	if (ret < 0) {
		printf("sc2356s2_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

int sc2356s2_set_analog_gain(int value)
{
	int ret = 0;
	int again = value;

	ret += actual_sensor_write(g_vinum, 0x3e09, (unsigned char)((again >> 8) & 0xff));
	ret += actual_sensor_write(g_vinum, 0x3e07, (unsigned char)(again & 0xff));
	if (ret < 0) {
		printf("sc2356s2_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

static int sc2356s2_set_fps(int fps)
{
	int ret = 0;
	printf("====>%s enter\n", __func__);
	return ret;
}

void sc2356s2_stream_on()
{
	printf("sensor2 stream on\n");
	sc2356s2_write_array(g_vinum, sc2356s2_stream_on_mipi);
	return;
}

void sc2356s2_stream_off()
{
	printf("sensor2 stream off\n");
	sc2356s2_write_array(g_vinum, sc2356s2_stream_off_mipi);
	return;
}

void sc2356s2_to_large()
{
	/* sc2356s2_write_array(g_vinum, sc2356s2_init_regs_2880_1620_30fps_mipi); */
	return;
}

void sc2356s2_set_deboot()
{
	g_default_boot = 4;
	sensor_attr_check(g_default_boot, 0);
	return;
}

static int sc2356s2_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor2(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("sc2356s2 init default boot:%d fps:0x%x(%dfps)\n", g_default_boot, sc2356s2_win_sizes[g_default_boot].fps, (sc2356s2_win_sizes[g_default_boot].fps>>16)/(sc2356s2_win_sizes[g_default_boot].fps&0xffff));

	sc2356s2_attr.dgain.max = 4096;
	sc2356s2_attr.dgain.min = 1024;

	sc2356s2_attr.sensor_ctrl.set_integration_time = sc2356s2_set_integration_time;
	sc2356s2_attr.sensor_ctrl.set_analog_gain = sc2356s2_set_analog_gain;
	sc2356s2_attr.sensor_ctrl.set_fps = sc2356s2_set_fps;

	sensor_attr_check(default_boot, vi_interface);

	sensor_common->set_intt_common = sc2356s2_set_integration_time;
	sensor_common->set_again_common = sc2356s2_set_analog_gain;
	sensor_common->array_func = sc2356s2_write_array;
	sensor_common->small_to_large_common = sc2356s2_to_large;
	sensor_common->set_deboot_common = sc2356s2_set_deboot;
	sensor_common->sensor_stream_on = sc2356s2_stream_on;
	sensor_common->sensor_stream_off = sc2356s2_stream_off;
	sensor_common->set_hvflip_common = sc2356s2_set_hvflip;

	return &videoin;
}
