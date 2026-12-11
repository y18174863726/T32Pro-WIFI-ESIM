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
	{0xb8, 1472},
	{0xbc, 1504},
	{0xc0, 1536},
	{0xc4, 1568},
	{0xc8, 1600},
	{0xcc, 1632},
	{0xd0, 1664},
	{0xd4, 1696},
	{0xd8, 1728},
	{0xdc, 1760},
	{0xe0, 1792},
	{0xe4, 1824},
	{0xe8, 1856},
	{0xec, 1888},
	{0xf0, 1920},
	{0xf4, 1952},
	{0xf8, 1984},
	{0xfc, 2016},
	{0x180, 2048},
	{0x184, 2111},
	{0x188, 2177},
	{0x18c, 2240},
	{0x190, 2304},
	{0x194, 2367},
	{0x198, 2433},
	{0x19c, 2496},
	{0x1a0, 2560},
	{0x1a4, 2623},
	{0x1a8, 2689},
	{0x1ac, 2752},
	{0x1b0, 2816},
	{0x1b4, 2879},
	{0x1b8, 2945},
	{0x1bc, 3008},
	{0x1c0, 3072},
	{0x1c4, 3135},
	{0x1c8, 3201},
	{0x1cc, 3264},
	{0x1d0, 3328},
	{0x1d4, 3391},
	{0x1d8, 3457},
	{0x1dc, 3520},
	{0x1e0, 3584},
	{0x1e4, 3647},
	{0x1e8, 3713},
	{0x1ec, 3776},
	{0x1f0, 3840},
	{0x1f4, 3903},
	{0x1f8, 3969},
	{0x1fc, 4032},
	{0x380, 4096},
	{0x384, 4223},
	{0x388, 4354},
	{0x38c, 4481},
	{0x390, 4608},
	{0x394, 4735},
	{0x398, 4866},
	{0x39c, 4993},
	{0x3a0, 5120},
	{0x3a4, 5247},
	{0x3a8, 5378},
	{0x3ac, 5505},
	{0x3b0, 5632},
	{0x3b4, 5759},
	{0x3b8, 5890},
	{0x3bc, 6017},
	{0x3c0, 6144},
	{0x3c4, 6271},
	{0x3c8, 6402},
	{0x3cc, 6529},
	{0x3d0, 6656},
	{0x3d4, 6783},
	{0x3d8, 6914},
	{0x3dc, 7041},
	{0x3e0, 7168},
	{0x3e4, 7295},
	{0x3e8, 7426},
	{0x3ec, 7553},
	{0x3f0, 7680},
	{0x3f4, 7807},
	{0x3f8, 7938},
	{0x3fc, 8065},
	{0x780, 8192},
	{0x784, 8446},
	{0x788, 8708},
	{0x78c, 8962},
	{0x790, 9216},
	{0x794, 9470},
	{0x798, 9732},
	{0x79c, 9986},
	{0x7a0, 10240},
	{0x7a4, 10493},
	{0x7a8, 10756},
	{0x7ac, 11010},
	{0x7b0, 11263},
	{0x7b4, 11517},
	{0x7b8, 11780},
	{0x7bc, 12034},
	{0x7c0, 12287},
	{0x7c4, 12541},
	{0x7c8, 12804},
	{0x7cc, 13058},
	{0x7d0, 13311},
	{0x7d4, 13565},
	{0x7d8, 13827},
	{0x7dc, 14081},
	{0x7e0, 14335},
	{0x7e4, 14589},
	{0x7e8, 14851},
	{0x7ec, 15105},
	{0x7f0, 15359},
	{0x7f4, 15613},
	{0x7f8, 15875},
	{0x7fc, 16129},
	{0xf80, 16383},
	{0xf84, 16891},
	{0xf88, 17415},
	{0xf8c, 17923},
	{0xf90, 18431},
	{0xf94, 18939},
	{0xf98, 19463},
	{0xf9c, 19971},
	{0xfa0, 20479},
	{0xfa4, 20987},
	{0xfa8, 21511},
	{0xfac, 22019},
	{0xfb0, 22527},
	{0xfb4, 23035},
	{0xfb8, 23559},
	{0xfbc, 24067},
	{0xfc0, 24575},
	{0xfc4, 25083},
	{0xfc8, 25607},
	{0xfcc, 26115},
	{0xfd0, 26623},
	{0xfd4, 27130},
	{0xfd8, 27655},
	{0xfdc, 28163},
	{0xfe0, 28671},
	{0xfe4, 29178},
	{0xfe8, 29702},
	{0xfec, 30210},
	{0xff0, 30718},
	{0xff4, 31226},
	{0xff8, 31750},
	{0xffc, 32258},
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
		sc2356s1_attr.again.max = 32258;
		sc2356s1_attr.again.min = 1024;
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
		sc2356s1_attr.again.max = 32258;
		sc2356s1_attr.again.min = 1024;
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
