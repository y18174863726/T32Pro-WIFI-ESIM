#include "riscv.h"
#include "sensor_common.h"
#include "riscv_sensor.h"
#include "tx-isp-common.h"

//#define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_OUTPUT_MIN_FPS 1

//#define SENSOR_I2C_REG_8BIT   /**< 选择Sensor寄存器地址位宽(8bit/16bit) */
#define SENSOR_AGAIN_TABLE    /**< 选择Sensor AGain匹配方式(AGain表/非AGain表) */

static uint32_t g_default_boot = 0;
static uint32_t g_vinum = 0;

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
 * the part of driver maybe modify about different sensor and different board.
 */
struct again_lut {
	unsigned int value;
	unsigned int gain;
};

struct again_lut sc3336p_again_lut[] = {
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

struct tx_isp_sensor_attribute sc3336p_attr;
unsigned int sc3336p_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = sc3336p_again_lut;
	while (lut->gain <= sc3336p_attr.again.max) {
		if (isp_gain == 0) {
			*sensor_again = lut[0].value;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == sc3336p_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->value;
				return lut->gain;
			}
		}

		lut++;
	}

	return isp_gain;
}

unsigned int sc3336p_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus sc3336p_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 495,
	.lans = 2,
	.image_twidth = 2304,
	.image_theight = 1296,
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

struct tx_isp_dvp_bus sc3336p_dvp = {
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

struct tx_isp_sensor_attribute sc3336p_attr = {
	.name = "sc3336p",
	.chip_id = 0xcd2e,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x30,
	.sensor_ctrl.alloc_again = sc3336p_alloc_again,
	.sensor_ctrl.alloc_dgain = sc3336p_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = sc3336p_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
	.attr = &sc3336p_attr,
};

static struct tx_isp_sensor_win_setting sc3336p_win_sizes[] = {
	{
		.width          = 2304,
		.height         = 1296,
		.fps            = 30 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		.regs           = NULL,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &sc3336p_win_sizes[0];

static struct regval_list sc3336p_stream_on_mipi[] = {
	//{0x0100,0x01},
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list sc3336p_stream_off_mipi[] = {
	//{0x0100,0x00},
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

//不修改
static int sc3336p_write_array(unsigned int vinum, void *regval_list)
{
	uint32_t ret=0;
	/* uint32_t i = 1; */
	struct regval_list *vals = (struct regval_list *)regval_list;
#ifdef SENSOR_I2C_REG_8BIT
	while((uint8_t)vals->reg_num != SENSOR_REG_END)
	{
		if((uint8_t)vals->reg_num == SENSOR_REG_DELAY){
			printf("gc2063 send reg_delay:%d\n",vals->value);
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
			printf("send reg_delay:%d\n",vals->value);
			riscv_mdelay((uint32_t)vals->value);
		}else if(vals->reg_num == 0x0100){
			printf("do not stream on here\n");
			vals++;
			continue;
		}else{
			/* printf("send regnum[%d]:0x%x regval:0x%x\n",i++,vals->reg_num,vals->value); */
			ret = actual_sensor_write(g_vinum, vals->reg_num, vals->value );
			if(ret != 0){
				return -1;
			}
		}
		vals++;
	}
#endif
	/* unsigned char val = 0; */
	/* val = actual_sensor_read(0, index, 0x3021); */
	/* printf("----------zrt step:0x%x ----------------\n", val); */
	return 0;
}

static int sc3336p_attr_set(struct tx_isp_sensor_win_setting *wise)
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
		wsize = &sc3336p_win_sizes[0];
		sc3336p_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		sc3336p_attr.again.value = 65536;
		sc3336p_attr.again.max = 49035;
		sc3336p_attr.again.min = 1024;
		sc3336p_attr.again.apply_delay = 2;

		sc3336p_attr.integration_time.value = 0xb60;
		sc3336p_attr.integration_time.max = 1320 - 8;
		sc3336p_attr.integration_time.min = 2;
		sc3336p_attr.integration_time.apply_delay = 2;

		sc3336p_attr.total_width = 1250;
		sc3336p_attr.total_height = 1320;

		sc3336p_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		sc3336p_attr.hcg.base_gain = ;
		sc3336p_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		sc3336p_attr.again_short.value = ;
		sc3336p_attr.again_short.max = ;
		sc3336p_attr.again_short.min = ;
		sc3336p_attr.again_short.apply_delay = ;

		sc3336p_attr.integration_time_short.value = ;
		sc3336p_attr.integration_time_short.max = ;
		sc3336p_attr.integration_time_short.min = ;
		sc3336p_attr.integration_time_short.apply_delay = ;

		sc3336p_attr.wdr_cache = wdr_line * sc3336p_attr.total_width;

#ifdef SENSOR_HCG
		sc3336p_attr.hcg_short.base_gain = ;
		sc3336p_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(sc3336p_attr.mipi)), (void *)(&sc3336p_mipi_linear), sizeof(sc3336p_attr.mipi));
		break;
	default:
		printf("Have no this Setting Source!!!\n");

	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		sc3336p_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc3336p_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		sc3336p_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc3336p_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		sc3336p_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

	sc3336p_attr_set(wsize);
	return 0;
}

int sc3336p_set_integration_time(int value)
{
	int ret = 0;

	/* printf("sc3336p_set_integration_time:%d 0x3e00=0x%x 0x3e01=0x%x 0x3e02=0x%x\n", value, */
	/* (unsigned char)((value >> 12) & 0xf), (unsigned char)((value >> 4) & 0xff), (unsigned char)((value & 0xf) << 4)); */
	ret += actual_sensor_write(g_vinum,0x3e00, (unsigned char)((value >> 12) & 0xf));
	ret += actual_sensor_write(g_vinum,0x3e01, (unsigned char)((value >> 4) & 0xff));
	ret += actual_sensor_write(g_vinum,0x3e02, (unsigned char)((value & 0xf) << 4));
	if (ret < 0) {
		printf("sc3336p_write error  %d\n" ,__LINE__ );
		return ret;
	}

	/* int i3e00 = actual_sensor_read(g_vinum, 0x3e00); */
	/* int i3e01 = actual_sensor_read(g_vinum, 0x3e01); */
	/* int i3e02 = actual_sensor_read(g_vinum, 0x3e02); */
	/* printf("sc3336p_set_integration_time %d read 3e00:0x%x 3e01:0x%x 3e02:0x%x \n", value, i3e00, i3e01, i3e02); */
	return 0;
}

int sc3336p_set_analog_gain(int value)
{
	int ret = ISP_SUCCESS;

	/* printf("sc3336p_set_analog_gain:0x%x 0x3e07=0x%x 0x3e09=0x%x\n", value, (unsigned char)((value >> 8) & 0xff), (unsigned char)(value & 0xff)); */
	ret += actual_sensor_write(g_vinum,0x3e09, (unsigned char)((value >> 8) & 0xff));
	ret += actual_sensor_write(g_vinum,0x3e07, (unsigned char)(value & 0xff));

	/* int i3e07 = actual_sensor_read(g_vinum, 0x3e09); */
	/* int i3e09 = actual_sensor_read(g_vinum, 0x3e07); */
	/* printf("sc3336p_set_analog_gain 0x%x read 3e07:0x%x 3e09:0x%x\n", value, i3e07, i3e09); */
	return ret;
}

static int sc3336p_set_fps(int fps)
{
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
		sclk = 2800 * 1500 * 30;  /**< HTS * VTS * FPS */
		max_fps = 30;
		break;
	case 1:
		sclk = 2837 * 740 * 60;  /**< HTS * VTS * FPS */
		max_fps = 60;
		break;
	case 2:
		sclk = 2837 * 740 * 60;  /**< HTS * VTS * FPS */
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

	val = 0;
	val = actual_sensor_read(g_vinum, 0x320c);
	hts = val << 8;
	val = actual_sensor_read(g_vinum, 0x320d);
	hts |= val;
	if (0 != ret) {
		printf("err: sc3336p read err\n");
		return ret;
	}

	vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

	actual_sensor_write(g_vinum, 0x320f, (unsigned char) (vts & 0xff));
	actual_sensor_write(g_vinum, 0x320e, (unsigned char) (vts >> 8));
	if (0 != ret) {
		printf("err: sc3336p_write err\n");
		return ret;
	}

	videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
	/* Linear mode */
	sc3336p_attr.total_height = vts;
	sc3336p_attr.integration_time.max = vts - 4;
#else
	/* WDR mode */
	sc3336p_attr.total_height = vts;
	sc3336p_attr.integration_time.max = vts - xx;
	sc3336p_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

	return ret;
}

void sc3336p_stream_on()
{
	printf("sensor 0 stream on\n");
	actual_sensor_write(g_vinum, 0x0100, 0x01);
	return;
}

void sc3336p_stream_off()
{
	printf("sensor 0 stream off\n");
	actual_sensor_write(g_vinum, 0x0100, 0x00);
	return;
}

void sc3336p_to_large()
{
	//sc3336p_write_array(g_vinum, sc3336p_init_regs_2560_1440_30fps_mipi_fast);
	return;
}

void sc3336p_set_deboot()
{
	g_default_boot = 3;
	sensor_attr_check(g_default_boot, 0);
	return;
}

static int sc3336p_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor0(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("sc3336p init default boot:%d %d\n", g_default_boot, default_boot);
	sc3336p_attr.dgain.min = 1024;
	sc3336p_attr.dgain.max = 4096;

	sc3336p_attr.sensor_ctrl.set_integration_time = sc3336p_set_integration_time;
	sc3336p_attr.sensor_ctrl.set_analog_gain = sc3336p_set_analog_gain;
	sc3336p_attr.sensor_ctrl.set_fps = sc3336p_set_fps;

	sensor_attr_check(g_default_boot, vi_interface);
	//cbus type mipi clk相关参数
	/* sensor_attr_set(); */
	//copy sensor参数和函数指针
	/* sensor_param_set(); */

	sensor_common->set_intt_common = sc3336p_set_integration_time;
	sensor_common->set_again_common = sc3336p_set_analog_gain;
	sensor_common->array_func = sc3336p_write_array;
	sensor_common->small_to_large_common = sc3336p_to_large;
	sensor_common->set_deboot_common = sc3336p_set_deboot;
	sensor_common->sensor_stream_on = sc3336p_stream_on;
	sensor_common->sensor_stream_off = sc3336p_stream_off;
	sensor_common->set_hvflip_common = sc3336p_set_hvflip;

	return &videoin;
}
