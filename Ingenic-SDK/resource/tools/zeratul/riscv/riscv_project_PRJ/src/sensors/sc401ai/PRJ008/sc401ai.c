#include "riscv.h"
#include "sensor_common.h"
#include "riscv_sensor.h"
#include "tx-isp-common.h"
#include "tx-isp-core.h"

#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MIR_FLIP /**< 镜像翻转功能开关 */
static uint32_t g_default_boot = 2;
static uint32_t g_vinum = 0;

//#define SENSOR_I2C_REG_8BIT   /**< 选择Sensor寄存器地址位宽(8bit/16bit) */
#define SENSOR_AGAIN_TABLE    /**< 选择Sensor AGain匹配方式(AGain表/非AGain表) */
//#define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */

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
    unsigned int value;
    unsigned int gain;
};

struct again_lut sc401ai_again_lut[] = {
    {0x340, 0},
    {0x341, 1500},
    {0x342, 2886},
    {0x343, 4342},
    {0x344, 5776},
    {0x345, 7101},
    {0x346, 8494},
    {0x347, 9781},
    {0x348, 11136},
    {0x349, 12471},
    {0x34a, 13706},
    {0x34b, 15005},
    {0x34c, 16287},
    {0x34d, 17474},
    {0x34e, 18723},
    {0x34f, 19879},
    {0x350, 21097},
    {0x351, 22300},
    {0x352, 23413},
    {0x353, 24587},
    {0x354, 25746},
    {0x355, 26820},
    {0x356, 27952},
    {0x357, 29002},
    {0x358, 30108},
    {0x359, 31202},
    {0x35a, 32216},
    {0x35b, 33286},
    {0x35c, 34344},
    {0x35d, 35325},
    {0x2340, 36361},
    {0x2341, 37829},
    {0x2342, 39276},
    {0x2343, 40700},
    {0x2344, 42104},
    {0x2345, 43487},
    {0x2346, 44850},
    {0x2347, 46193},
    {0x2348, 47518},
    {0x2349, 48825},
    {0x234a, 50113},
    {0x234b, 51330},
    {0x234c, 52585},
    {0x234d, 53824},
    {0x234e, 55046},
    {0x234f, 56253},
    {0x2350, 57445},
    {0x2351, 58622},
    {0x2352, 59785},
    {0x2353, 60933},
    {0x2354, 62068},
    {0x2355, 63189},
    {0x2356, 64297},
    {0x2357, 65393},
    {0x2358, 66475},
    {0x2359, 67546},
    {0x235a, 68604},
    {0x235b, 69651},
    {0x235c, 70686},
    {0x235d, 71710},
    {0x235e, 72723},
    {0x235f, 73726},
    {0x2360, 74718},
    {0x2361, 75657},
    {0x2362, 76629},
    {0x2363, 77591},
    {0x2364, 78543},
    {0x2365, 79486},
    {0x2366, 80419},
    {0x2367, 81344},
    {0x2368, 82259},
    {0x2369, 83166},
    {0x236a, 84064},
    {0x236b, 84953},
    {0x236c, 85835},
    {0x236d, 86708},
    {0x236e, 87573},
    {0x236f, 88430},
    {0x2370, 89280},
    {0x2371, 90122},
    {0x2372, 90956},
    {0x2373, 91784},
    {0x2374, 92604},
    {0x2375, 93417},
    {0x2376, 94188},
    {0x2377, 94988},
    {0x2378, 95781},
    {0x2379, 96567},
    {0x237a, 97347},
    {0x237b, 98120},
    {0x237c, 98888},
    {0x237d, 99649},
    {0x237e, 100404},
    {0x237f, 101153},
    {0x2740, 101896},
    {0x2741, 103364},
    {0x2742, 104811},
    {0x2743, 106235},
    {0x2744, 107639},
    {0x2745, 109022},
    {0x2746, 110355},
    {0x2747, 111699},
    {0x2748, 113024},
    {0x2749, 114331},
    {0x274a, 115620},
    {0x274b, 116892},
    {0x274c, 118147},
    {0x274d, 119385},
    {0x274e, 120608},
    {0x274f, 121814},
    {0x2750, 123006},
    {0x2751, 124157},
    {0x2752, 125320},
    {0x2753, 126468},
    {0x2754, 127603},
    {0x2755, 128724},
    {0x2756, 129832},
    {0x2757, 130928},
    {0x2758, 132010},
    {0x2759, 133081},
    {0x275a, 134139},
    {0x275b, 135163},
    {0x275c, 136199},
    {0x275d, 137223},
    {0x275e, 138236},
    {0x275f, 139239},
    {0x2760, 140231},
    {0x2761, 141213},
    {0x2762, 142185},
    {0x2763, 143146},
    {0x2764, 144098},
    {0x2765, 145041},
    {0x2766, 145954},
    {0x2767, 146879},
    {0x2768, 147794},
    {0x2769, 148701},
    {0x276a, 149599},
    {0x276b, 150488},
    {0x276c, 151370},
    {0x276d, 152243},
    {0x276e, 153108},
    {0x276f, 153965},
    {0x2770, 154815},
    {0x2771, 155639},
    {0x2772, 156473},
    {0x2773, 157301},
    {0x2774, 158121},
    {0x2775, 158934},
    {0x2776, 159741},
    {0x2777, 160540},
    {0x2778, 161333},
    {0x2779, 162119},
    {0x277a, 162899},
    {0x277b, 163655},
    {0x277c, 164423},
    {0x277d, 165184},
    {0x277e, 165939},
    {0x277f, 166688},
    {0x2f40, 167431},
    {0x2f41, 168899},
    {0x2f42, 170346},
    {0x2f43, 171755},
    {0x2f44, 173159},
    {0x2f45, 174542},
    {0x2f46, 175905},
    {0x2f47, 177249},
    {0x2f48, 178574},
    {0x2f49, 179866},
    {0x2f4a, 181155},
    {0x2f4b, 182427},
    {0x2f4c, 183682},
    {0x2f4d, 184920},
    {0x2f4e, 186129},
    {0x2f4f, 187336},
    {0x2f50, 188528},
    {0x2f51, 189705},
    {0x2f52, 190867},
    {0x2f53, 192003},
    {0x2f54, 193138},
    {0x2f55, 194259},
    {0x2f56, 195367},
    {0x2f57, 196463},
    {0x2f58, 197545},
    {0x2f59, 198604},
    {0x2f5a, 199663},
    {0x2f5b, 200710},
    {0x2f5c, 201745},
    {0x2f5d, 202769},
    {0x2f5e, 203771},
    {0x2f5f, 204774},
    {0x2f60, 205766},
    {0x2f61, 206748},
    {0x2f62, 207720},
    {0x2f63, 208671},
    {0x2f64, 209623},
    {0x2f65, 210566},
    {0x2f66, 211499},
    {0x2f67, 212424},
    {0x2f68, 213339},
    {0x2f69, 214236},
    {0x2f6a, 215134},
    {0x2f6b, 216023},
    {0x2f6c, 216905},
    {0x2f6d, 217778},
    {0x2f6e, 218633},
    {0x2f6f, 219491},
    {0x2f70, 220341},
    {0x2f71, 221183},
    {0x2f72, 222017},
    {0x2f73, 222836},
    {0x2f74, 223656},
    {0x2f75, 224469},
    {0x2f76, 225276},
    {0x2f77, 226075},
    {0x2f78, 226868},
    {0x2f79, 227646},
    {0x2f7a, 228425},
    {0x2f7b, 229199},
    {0x2f7c, 229966},
    {0x2f7d, 230727},
    {0x2f7e, 231474},
    {0x2f7f, 232223},
    {0x3f40, 232966},
    {0x3f41, 234434},
    {0x3f42, 235873},
    {0x3f43, 237298},
    {0x3f44, 238701},
    {0x3f45, 240077},
    {0x3f46, 241440},
    {0x3f47, 242777},
    {0x3f48, 244102},
    {0x3f49, 245408},
    {0x3f4a, 246690},
    {0x3f4b, 247962},
    {0x3f4c, 249217},
    {0x3f4d, 250449},
    {0x3f4e, 251671},
    {0x3f4f, 252871},
    {0x3f50, 254063},
    {0x3f51, 255240},
    {0x3f52, 256396},
    {0x3f53, 257545},
    {0x3f54, 258679},
    {0x3f55, 259794},
    {0x3f56, 260902},
    {0x3f57, 261992},
    {0x3f58, 263074},
    {0x3f59, 264145},
    {0x3f5a, 265198},
    {0x3f5b, 266245},
    {0x3f5c, 267280},
    {0x3f5d, 268299},
    {0x3f5e, 269312},
    {0x3f5f, 270309},
    {0x3f60, 271301},
    {0x3f61, 272283},
    {0x3f62, 273249},
    {0x3f63, 274211},
    {0x3f64, 275163},
    {0x3f65, 276101},
    {0x3f66, 277034},
    {0x3f67, 277954},
    {0x3f68, 278869},
    {0x3f69, 279775},
    {0x3f6a, 280669},
    {0x3f6b, 281558},
    {0x3f6c, 282440},
    {0x3f6d, 283308},
    {0x3f6e, 284173},
    {0x3f6f, 285026},
    {0x3f70, 285876},
    {0x3f71, 286718},
    {0x3f72, 287548},
    {0x3f73, 288375},
    {0x3f74, 289196},
    {0x3f75, 290004},
    {0x3f76, 290811},
    {0x3f77, 291606},
    {0x3f78, 292399},
    {0x3f79, 293185},
    {0x3f7a, 293960},
    {0x3f7b, 294734},
    {0x3f7c, 295501},
    {0x3f7d, 296258},
    {0x3f7e, 297013},
    {0x3f7f, 297758},
};
#endif /* SENSOR_AGAIN_TABLE */

struct tx_isp_sensor_attribute sc401ai_attr;
unsigned int sc401ai_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = sc401ai_again_lut;
	while (lut->gain <= sc401ai_attr.again.max) {
		if (isp_gain == 0) {
			*sensor_again = lut[0].value;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == sc401ai_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->value;
				return lut->gain;
			}
		}

		lut++;
	}

	return isp_gain;
}

unsigned int sc401ai_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus sc401ai_mipi_linear = {
    .mode = SENSOR_MIPI_OTHER_MODE,
    .clk = 630,
    .lans = 2,
    .image_twidth = 2560,
    .image_theight = 1440,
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

struct tx_isp_dvp_bus sc401ai_dvp = {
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

struct tx_isp_sensor_attribute sc401ai_attr = {
    .name = "sc401ai",
    .chip_id = 0xcd2e,
    .cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
    .cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
    .cbus_device = 0x30,
    .sensor_ctrl.alloc_again = sc401ai_alloc_again,
    .sensor_ctrl.alloc_dgain = sc401ai_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
    .sensor_ctrl.alloc_again_short = sc401ai_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

    .dgain = {0},
    .dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
	.attr = &sc401ai_attr,
};

/*
 * the order of the sc401ai_win_sizes is [full_resolution, preview_resolution].
 */
static struct tx_isp_sensor_win_setting sc401ai_win_sizes[] = {
    {
        .width          = 2560,
        .height         = 1440,
        .fps            = 30 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        .regs           = NULL,
    },
};

static struct tx_isp_sensor_win_setting *wsize = &sc401ai_win_sizes[0];

/*
 * the part of driver was fixed.
 */

static struct regval_list sc401ai_stream_on_mipi[] = {
    {0x0100, 0x01},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list sc401ai_stream_off_mipi[] = {
    {0x0100, 0x00},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};


//不修改
static int sc401ai_write_array(unsigned int vinum, void *regval_list)
{
	uint32_t ret=0;
	struct regval_list *vals = (struct regval_list *)regval_list;
	while(vals->reg_num != SENSOR_REG_END)
	{
		if(vals->reg_num == SENSOR_REG_DELAY){
			/* printf("sc401ai send reg_delay:%d\n",vals->value); */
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
	return 0;
}

static int sc401ai_attr_set(struct tx_isp_sensor_win_setting *wise)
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
		wsize = &sc401ai_win_sizes[0];
		sc401ai_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		sc401ai_attr.again.value = 65536;
		sc401ai_attr.again.max = 297758;
		sc401ai_attr.again.min = 0;
		sc401ai_attr.again.apply_delay = 2;

		sc401ai_attr.integration_time.value = 0xb60;
		sc401ai_attr.integration_time.max = 1500 - 4;
		sc401ai_attr.integration_time.min = 2;
		sc401ai_attr.integration_time.apply_delay = 2;

		sc401ai_attr.total_width = 1400;
		sc401ai_attr.total_height = 1500;

		sc401ai_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		sc401ai_attr.hcg.base_gain = ;
		sc401ai_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		sc401ai_attr.again_short.value = ;
		sc401ai_attr.again_short.max = ;
		sc401ai_attr.again_short.min = ;
		sc401ai_attr.again_short.apply_delay = ;

		sc401ai_attr.integration_time_short.value = ;
		sc401ai_attr.integration_time_short.max = ;
		sc401ai_attr.integration_time_short.min = ;
		sc401ai_attr.integration_time_short.apply_delay = ;

		sc401ai_attr.wdr_cache = wdr_line * sc401ai_attr.total_width;

#ifdef SENSOR_HCG
		sc401ai_attr.hcg_short.base_gain = ;
		sc401ai_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(sc401ai_attr.mipi)), (void *)(&sc401ai_mipi_linear), sizeof(sc401ai_attr.mipi));
		break;
	default:
		printf("Have no this Setting Source!!!\n");

	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		sc401ai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc401ai_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		sc401ai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc401ai_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		sc401ai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

	sc401ai_attr_set(wsize);
	return 0;
}

int sc401ai_set_integration_time(int value)
{
	int ret = 0;
	
    value = value << 1;
	ret += actual_sensor_write(g_vinum,0x3e00, (unsigned char)((value >> 12) & 0xf));
	ret += actual_sensor_write(g_vinum,0x3e01, (unsigned char)((value >> 4) & 0xff));
	ret += actual_sensor_write(g_vinum,0x3e02, (unsigned char)((value & 0xf) << 4));
	if (ret < 0) {
		printf("sc401ai_write error  %d\n" ,__LINE__ );
		return ret;
	}

	//int i3e00 = actual_sensor_read(g_vinum, 0x3e00);
	//int i3e01 = actual_sensor_read(g_vinum, 0x3e01);
	//int i3e02 = actual_sensor_read(g_vinum, 0x3e02);
	//printf("sc401ai_set_integration_time %d read 3e00:0x%x 3e01:0x%x 3e02:0x%x \n", value, i3e00, i3e01, i3e02);
	return 0;
}

int sc401ai_set_analog_gain(int value)
{
	int ret = ISP_SUCCESS;

	ret += actual_sensor_write(g_vinum,0x3e08, (unsigned char)((value >> 8) & 0xff));
	ret += actual_sensor_write(g_vinum,0x3e09, (unsigned char)(value & 0xff));

	//int i3e08 = actual_sensor_read(g_vinum, 0x3e08);
	//int i3e09 = actual_sensor_read(g_vinum, 0x3e09);
	//printf("sc401ai_set_analog_gain 0x%x read 3e08:0x%x 3e09:0x%x\n", value, i3e08, i3e09);
	return ret;
}

static int sc401ai_set_fps(int fps)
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
	val = actual_sensor_read(g_vinum, 0x320c);
	hts = val << 8;
	val = actual_sensor_read(g_vinum, 0x320d);
	hts |= val;
	if (0 != ret) {
		printf("err: sc401ai read err\n");
		return ret;
	}

	vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

	actual_sensor_write(g_vinum, 0x320f, (unsigned char)(vts & 0xff));
	actual_sensor_write(g_vinum, 0x320e, (unsigned char)(vts >> 8));
	if (0 != ret) {
		printf("err: sc401ai_write err\n");
		return ret;
	}

	videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
	/* Linear mode */
	sc401ai_attr.total_height = vts;
	sc401ai_attr.integration_time.max = vts - 8;
#else
	/* WDR mode */
	sc401ai_attr.total_height = vts;
	sc401ai_attr.integration_time.max = vts - xx;
	sc401ai_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

	return ret;
}

void sc401ai_stream_on()
{
	sc401ai_write_array(g_vinum, sc401ai_stream_on_mipi);
	return;
}

void sc401ai_stream_off()
{
	sc401ai_write_array(g_vinum, sc401ai_stream_off_mipi);
	return;
}

#if 0
static struct regval_list sc401ai_init_regs_2304_1296_30fps_24M_mipi[] = {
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
static struct regval_list sc401ai_init_regs_2304_1296_30fps_mipi_master[] = {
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

void sc401ai_to_large()
{
	/* sc401ai_write_array(g_vinum, sc401ai_init_regs_2304_1296_30fps_24M_mipi); */
	sc401ai_write_array(g_vinum, sc401ai_init_regs_2304_1296_30fps_mipi_master);
	return;
}

void sc401ai_set_deboot(int deboot)
{
	g_default_boot = deboot;
	sensor_attr_check(g_default_boot, 0);
	return;
}

static int sc401ai_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor0(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("sc401ai init default boot:%d fps:0x%x(%dfps)\n", g_default_boot, sc401ai_win_sizes[g_default_boot].fps, (sc401ai_win_sizes[g_default_boot].fps>>16)/(sc401ai_win_sizes[g_default_boot].fps&0xffff));
	sc401ai_attr.dgain.min = 1024;
	sc401ai_attr.dgain.max = 8192;

	sc401ai_attr.sensor_ctrl.set_integration_time = sc401ai_set_integration_time;
	sc401ai_attr.sensor_ctrl.set_analog_gain = sc401ai_set_analog_gain;
	sc401ai_attr.sensor_ctrl.set_fps = sc401ai_set_fps;

	sensor_attr_check(g_default_boot, vi_interface);
	//cbus type mipi clk相关参数
	/* sensor_attr_set(); */
	//copy sensor参数和函数指针
	/* sensor_param_set(); */
	sensor_common->set_intt_common = sc401ai_set_integration_time;
	sensor_common->set_again_common = sc401ai_set_analog_gain;
	sensor_common->array_func = sc401ai_write_array;
	sensor_common->small_to_large_common = sc401ai_to_large;
	sensor_common->set_deboot_common = sc401ai_set_deboot;
	sensor_common->sensor_stream_on = sc401ai_stream_on;
	sensor_common->sensor_stream_off = sc401ai_stream_off;
	sensor_common->set_hvflip_common = sc401ai_set_hvflip;

	return &videoin;
}
