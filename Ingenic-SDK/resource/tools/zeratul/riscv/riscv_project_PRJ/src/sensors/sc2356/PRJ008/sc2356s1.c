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

/*
 * The part of driver maybe modify about different sensor and different board.
 */
#ifdef SENSOR_AGAIN_TABLE
struct again_lut {
	unsigned int value;
	unsigned int gain;
};

struct again_lut sc2356s1_again_lut[] = {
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
#endif /* SENSOR_AGAIN_TABLE */


struct tx_isp_sensor_attribute sc2356s1_attr;
unsigned int sc2356s1_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = sc2356s1_again_lut;
	while (lut->gain <= sc2356s1_attr.again.max) {
		if (isp_gain == 0) {
			*sensor_again = lut[0].value;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == sc2356s1_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->value;
				return lut->gain;
			}
		}

		lut++;
	}

	return isp_gain;
}

unsigned int sc2356s1_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus sc2356s1_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 720,
	.lans = 1,
	.image_twidth = 1600,
	.image_theight = 1200,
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

struct tx_isp_dvp_bus sc2356s1_dvp = {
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

struct tx_isp_sensor_attribute sc2356s1_attr = {
	.name = "sc2356s1",
	.chip_id = 0xeb52,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x10,
	.sensor_ctrl.alloc_again = sc2356s1_alloc_again,
	.sensor_ctrl.alloc_dgain = sc2356s1_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = sc2356s1_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
	.attr = &sc2356s1_attr,
};

static struct tx_isp_sensor_win_setting sc2356s1_win_sizes[] = {
	/* xxxx*xxxx [0] */
	{
		.width          = 1600,
		.height         = 1200,
		.fps            = 15 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		.regs           = NULL,
	},
	{
		.width          = 1600,
		.height         = 1200,
		.fps            = 30 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		.regs           = NULL,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &sc2356s1_win_sizes[0];

static struct regval_list sc2356s1_stream_on_mipi[] = {
	{0x0100, 0x01},
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list sc2356s1_stream_off_mipi[] = {
	{0x0100, 0x00},
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

//不修改
static int sc2356s1_write_array(unsigned int vinum, void *reglist)
{
	uint32_t ret=0;
	struct regval_list *vals = (struct regval_list *)reglist;
#ifdef SENSOR_I2C_REG_8BIT
	while((uint8_t)vals->reg_num != SENSOR_REG_END)
	{
		if((uint8_t)vals->reg_num == SENSOR_REG_DELAY){
			printf("sc2356s1 send reg_delay:%d\n",vals->value);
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
			printf("sc2356s1 send reg_delay:%d\n",vals->value);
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

static int sc2356s1_attr_set(struct tx_isp_sensor_win_setting *wise)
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
	//int sensor_gpio_func = DVP_PA_LOW_10BIT;
	switch(default_boot){
	case 0:
		wsize = &sc2356s1_win_sizes[0];
		sc2356s1_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		sc2356s1_attr.again.value = 128;
		sc2356s1_attr.again.max = 326198;
		sc2356s1_attr.again.min = 0;
		sc2356s1_attr.again.apply_delay = 2;

		sc2356s1_attr.integration_time.value = 1244;
		sc2356s1_attr.integration_time.max = 2500 - 6;
		sc2356s1_attr.integration_time.min = 1;
		sc2356s1_attr.integration_time.apply_delay = 2;

		sc2356s1_attr.total_width = 1920;
		sc2356s1_attr.total_height = 2500;

		sc2356s1_attr.expo_fs = 1;

#ifdef SENSOR_HCG
		sc2356s1_attr.hcg.base_gain = ;
		sc2356s1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		sc2356s1_attr.again_short.value = ;
		sc2356s1_attr.again_short.max = ;
		sc2356s1_attr.again_short.min = ;
		sc2356s1_attr.again_short.apply_delay = ;

		sc2356s1_attr.integration_time_short.value = ;
		sc2356s1_attr.integration_time_short.max = ;
		sc2356s1_attr.integration_time_short.min = ;
		sc2356s1_attr.integration_time_short.apply_delay = ;

		sc2356s1_attr.wdr_cache = wdr_line * sc2356s1_attr.total_width;

#ifdef SENSOR_HCG
		sc2356s1_attr.hcg_short.base_gain = ;
		sc2356s1_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(sc2356s1_attr.mipi)), (void *)(&sc2356s1_mipi_linear), sizeof(sc2356s1_attr.mipi));
		break;
	case 1:
		wsize = &sc2356s1_win_sizes[1];
		sc2356s1_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		sc2356s1_attr.again.value = 128;
		sc2356s1_attr.again.max = 326198;
		sc2356s1_attr.again.min = 0;
		sc2356s1_attr.again.apply_delay = 2;

		sc2356s1_attr.integration_time.value = 1244;
		sc2356s1_attr.integration_time.max = 1250 - 6;
		sc2356s1_attr.integration_time.min = 1;
		sc2356s1_attr.integration_time.apply_delay = 2;

		sc2356s1_attr.total_width = 1920;
		sc2356s1_attr.total_height = 1250;

		sc2356s1_attr.expo_fs = 1;

#ifdef SENSOR_HCG
		sc2356s1_attr.hcg.base_gain = ;
		sc2356s1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		sc2356s1_attr.again_short.value = ;
		sc2356s1_attr.again_short.max = ;
		sc2356s1_attr.again_short.min = ;
		sc2356s1_attr.again_short.apply_delay = ;

		sc2356s1_attr.integration_time_short.value = ;
		sc2356s1_attr.integration_time_short.max = ;
		sc2356s1_attr.integration_time_short.min = ;
		sc2356s1_attr.integration_time_short.apply_delay = ;

		sc2356s1_attr.wdr_cache = wdr_line * sc2356s1_attr.total_width;

#ifdef SENSOR_HCG
		sc2356s1_attr.hcg_short.base_gain = ;
		sc2356s1_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(sc2356s1_attr.mipi)), (void *)(&sc2356s1_mipi_linear), sizeof(sc2356s1_attr.mipi));
		break;

	default:
		printf("Have no this Setting Source!!!\n");

	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		sc2356s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc2356s1_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		sc2356s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc2356s1_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		sc2356s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

	sc2356s1_attr_set(wsize);
	return 0;
}

int sc2356s1_set_integration_time(int value)
{
	int ret = 0;
	int it = value;
	ret += actual_sensor_write(g_vinum,0x3e00, (unsigned char)((it >> 12) & 0x0f));
	ret += actual_sensor_write(g_vinum,0x3e01, (unsigned char)((it >> 4) & 0xff));
	ret += actual_sensor_write(g_vinum,0x3e02, (unsigned char)((it & 0xf) << 4));
	if (ret < 0) {
		printf("sc2356s1_write error  %d\n" ,__LINE__ );
		return ret;
	}
	/* printf("sc2356s1_set_integration_time %d 3500:0x%x 3501:0x%x 3502:0x%x\n", it, */
	/* 	   (unsigned char)((it >> 12) & 0x0f), (unsigned char)((it >> 4) & 0xff), (unsigned char)(it & 0x0f) << 4); */
	return 0;
}

int sc2356s1_set_analog_gain(int value)
{
	int ret = 0;
	ret += actual_sensor_write(g_vinum,0x3e09, (unsigned char)((value >> 8) & 0xff));
	ret += actual_sensor_write(g_vinum,0x3e07, (unsigned char)(value & 0xff));

	//int i3e08 = actual_sensor_read(g_vinum, 0x3e08);
	//int i3e09 = actual_sensor_read(g_vinum, 0x3e09);
	/* printf("sc2356s1_set_analog_gain 0x%x 350a:0x%x 350b:0x%x\n", value, (unsigned char)((value >> 8) & 0x03), (unsigned char)(value & 0xff)); */
	return ret;
}

static int sc2356s1_set_fps(int fps)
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
		printf("err: sc2356s1 read err\n");
		return ret;
	}

	vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

	actual_sensor_write(g_vinum, 0x380f, (unsigned char) (vts & 0xff));
	actual_sensor_write(g_vinum, 0x380e, (unsigned char) (vts >> 8));
	if (0 != ret) {
		printf("err: sc2356s1_write err\n");
		return ret;
	}

	videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
	/* Linear mode */
	sc2356s1_attr.total_height = vts;
	sc2356s1_attr.integration_time.max = vts - 4;
#else
	/* WDR mode */
	sc2356s1_attr.total_height = vts;
	sc2356s1_attr.integration_time.max = vts - xx;
	sc2356s1_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

	return ret;
}

void sc2356s1_stream_on()
{
	sc2356s1_write_array(g_vinum, sc2356s1_stream_on_mipi);
	return;
}

void sc2356s1_stream_off()
{
	sc2356s1_write_array(g_vinum, sc2356s1_stream_off_mipi);
	return;
}

static struct regval_list sc2356s1_init_regs_1280_720_30fps_mipi_slave[] = {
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

void sc2356s1_to_large()
{
	/* sc2356s1_write_array(g_vinum, sc2356s1_init_regs_1280_720_30fps_mipi); */
	sc2356s1_write_array(g_vinum, sc2356s1_init_regs_1280_720_30fps_mipi_slave);
	return;
}

void sc2356s1_set_deboot(int deboot)
{
	g_default_boot = deboot;
	sensor_attr_check(g_default_boot, 1);
	return;
}

static int sc2356s1_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor1(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("sc2356s1 init default boot:%d fps:0x%x(%dfps)\n", g_default_boot, sc2356s1_win_sizes[g_default_boot].fps, (sc2356s1_win_sizes[g_default_boot].fps>>16)/(sc2356s1_win_sizes[g_default_boot].fps&0xffff));
	sc2356s1_attr.dgain.min = 1024;
	sc2356s1_attr.dgain.max = 8192;

	sc2356s1_attr.sensor_ctrl.set_integration_time = sc2356s1_set_integration_time;
	sc2356s1_attr.sensor_ctrl.set_analog_gain = sc2356s1_set_analog_gain;
	sc2356s1_attr.sensor_ctrl.set_fps = sc2356s1_set_fps;
	sensor_common->small_to_large_common = sc2356s1_to_large;
	sensor_common->set_deboot_common = sc2356s1_set_deboot;

	sensor_attr_check(g_default_boot, vi_interface);
	sensor_common->set_intt_common = sc2356s1_set_integration_time;
	sensor_common->set_again_common = sc2356s1_set_analog_gain;
	sensor_common->array_func = sc2356s1_write_array;
	sensor_common->small_to_large_common = sc2356s1_to_large;
	sensor_common->set_deboot_common = sc2356s1_set_deboot;
	sensor_common->sensor_stream_on = sc2356s1_stream_on;
	sensor_common->sensor_stream_off = sc2356s1_stream_off;
	sensor_common->set_hvflip_common = sc2356s1_set_hvflip;

	return &videoin;
}
