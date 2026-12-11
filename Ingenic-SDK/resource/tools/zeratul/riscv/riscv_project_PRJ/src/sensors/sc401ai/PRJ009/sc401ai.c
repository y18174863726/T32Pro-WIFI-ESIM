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
    {0x340, 1024},
    {0x341, 1040},
    {0x342, 1056},
    {0x343, 1072},
    {0x344, 1089},
    {0x345, 1104},
    {0x346, 1120},
    {0x347, 1136},
    {0x348, 1152},
    {0x349, 1168},
    {0x34a, 1184},
    {0x34b, 1200},
    {0x34c, 1216},
    {0x34d, 1232},
    {0x34e, 1248},
    {0x34f, 1264},
    {0x350, 1280},
    {0x351, 1296},
    {0x352, 1312},
    {0x353, 1328},
    {0x354, 1344},
    {0x355, 1360},
    {0x356, 1376},
    {0x357, 1392},
    {0x358, 1408},
    {0x359, 1424},
    {0x35a, 1440},
    {0x35b, 1456},
    {0x35c, 1472},
    {0x35d, 1488},
    {0x2340, 1504},
    {0x2341, 1528},
    {0x2342, 1551},
    {0x2343, 1575},
    {0x2344, 1598},
    {0x2345, 1622},
    {0x2346, 1646},
    {0x2347, 1669},
    {0x2348, 1693},
    {0x2349, 1716},
    {0x234a, 1740},
    {0x234b, 1762},
    {0x234c, 1786},
    {0x234d, 1809},
    {0x234e, 1833},
    {0x234f, 1856},
    {0x2350, 1880},
    {0x2351, 1904},
    {0x2352, 1927},
    {0x2353, 1951},
    {0x2354, 1974},
    {0x2355, 1998},
    {0x2356, 2021},
    {0x2357, 2045},
    {0x2358, 2068},
    {0x2359, 2092},
    {0x235a, 2116},
    {0x235b, 2139},
    {0x235c, 2163},
    {0x235d, 2186},
    {0x235e, 2210},
    {0x235f, 2233},
    {0x2360, 2257},
    {0x2361, 2279},
    {0x2362, 2303},
    {0x2363, 2326},
    {0x2364, 2350},
    {0x2365, 2374},
    {0x2366, 2397},
    {0x2367, 2421},
    {0x2368, 2444},
    {0x2369, 2468},
    {0x236a, 2491},
    {0x236b, 2515},
    {0x236c, 2538},
    {0x236d, 2562},
    {0x236e, 2586},
    {0x236f, 2609},
    {0x2370, 2633},
    {0x2371, 2656},
    {0x2372, 2680},
    {0x2373, 2703},
    {0x2374, 2727},
    {0x2375, 2750},
    {0x2376, 2773},
    {0x2377, 2796},
    {0x2378, 2820},
    {0x2379, 2844},
    {0x237a, 2867},
    {0x237b, 2891},
    {0x237c, 2914},
    {0x237d, 2938},
    {0x237e, 2961},
    {0x237f, 2985},
    {0x2740, 3008},
    {0x2741, 3056},
    {0x2742, 3103},
    {0x2743, 3150},
    {0x2744, 3197},
    {0x2745, 3244},
    {0x2746, 3290},
    {0x2747, 3337},
    {0x2748, 3384},
    {0x2749, 3431},
    {0x274a, 3478},
    {0x274b, 3526},
    {0x274c, 3573},
    {0x274d, 3620},
    {0x274e, 3667},
    {0x274f, 3714},
    {0x2750, 3761},
    {0x2751, 3807},
    {0x2752, 3854},
    {0x2753, 3901},
    {0x2754, 3948},
    {0x2755, 3996},
    {0x2756, 4043},
    {0x2757, 4090},
    {0x2758, 4137},
    {0x2759, 4184},
    {0x275a, 4231},
    {0x275b, 4277},
    {0x275c, 4324},
    {0x275d, 4371},
    {0x275e, 4418},
    {0x275f, 4466},
    {0x2760, 4513},
    {0x2761, 4560},
    {0x2762, 4607},
    {0x2763, 4654},
    {0x2764, 4701},
    {0x2765, 4748},
    {0x2766, 4794},
    {0x2767, 4841},
    {0x2768, 4888},
    {0x2769, 4936},
    {0x276a, 4983},
    {0x276b, 5030},
    {0x276c, 5077},
    {0x276d, 5124},
    {0x276e, 5171},
    {0x276f, 5218},
    {0x2770, 5265},
    {0x2771, 5311},
    {0x2772, 5358},
    {0x2773, 5406},
    {0x2774, 5453},
    {0x2775, 5500},
    {0x2776, 5547},
    {0x2777, 5594},
    {0x2778, 5641},
    {0x2779, 5688},
    {0x277a, 5735},
    {0x277b, 5781},
    {0x277c, 5828},
    {0x277d, 5876},
    {0x277e, 5923},
    {0x277f, 5970},
    {0x2f40, 6017},
    {0x2f41, 6111},
    {0x2f42, 6205},
    {0x2f43, 6298},
    {0x2f44, 6393},
    {0x2f45, 6487},
    {0x2f46, 6581},
    {0x2f47, 6675},
    {0x2f48, 6769},
    {0x2f49, 6863},
    {0x2f4a, 6957},
    {0x2f4b, 7051},
    {0x2f4c, 7145},
    {0x2f4d, 7239},
    {0x2f4e, 7333},
    {0x2f4f, 7427},
    {0x2f50, 7521},
    {0x2f51, 7615},
    {0x2f52, 7709},
    {0x2f53, 7803},
    {0x2f54, 7897},
    {0x2f55, 7991},
    {0x2f56, 8085},
    {0x2f57, 8179},
    {0x2f58, 8274},
    {0x2f59, 8367},
    {0x2f5a, 8461},
    {0x2f5b, 8555},
    {0x2f5c, 8649},
    {0x2f5d, 8744},
    {0x2f5e, 8837},
    {0x2f5f, 8931},
    {0x2f60, 9025},
    {0x2f61, 9119},
    {0x2f62, 9214},
    {0x2f63, 9307},
    {0x2f64, 9401},
    {0x2f65, 9495},
    {0x2f66, 9589},
    {0x2f67, 9684},
    {0x2f68, 9778},
    {0x2f69, 9871},
    {0x2f6a, 9965},
    {0x2f6b, 10059},
    {0x2f6c, 10154},
    {0x2f6d, 10248},
    {0x2f6e, 10341},
    {0x2f6f, 10435},
    {0x2f70, 10529},
    {0x2f71, 10624},
    {0x2f72, 10718},
    {0x2f73, 10811},
    {0x2f74, 10905},
    {0x2f75, 10999},
    {0x2f76, 11094},
    {0x2f77, 11188},
    {0x2f78, 11282},
    {0x2f79, 11375},
    {0x2f7a, 11469},
    {0x2f7b, 11564},
    {0x2f7c, 11658},
    {0x2f7d, 11752},
    {0x2f7e, 11845},
    {0x2f7f, 11939},
    {0x3f40, 12034},
    {0x3f41, 12222},
    {0x3f42, 12409},
    {0x3f43, 12598},
    {0x3f44, 12786},
    {0x3f45, 12974},
    {0x3f46, 13162},
    {0x3f47, 13349},
    {0x3f48, 13538},
    {0x3f49, 13726},
    {0x3f4a, 13913},
    {0x3f4b, 14102},
    {0x3f4c, 14290},
    {0x3f4d, 14478},
    {0x3f4e, 14666},
    {0x3f4f, 14853},
    {0x3f50, 15042},
    {0x3f51, 15230},
    {0x3f52, 15418},
    {0x3f53, 15606},
    {0x3f54, 15794},
    {0x3f55, 15982},
    {0x3f56, 16170},
    {0x3f57, 16358},
    {0x3f58, 16546},
    {0x3f59, 16734},
    {0x3f5a, 16922},
    {0x3f5b, 17110},
    {0x3f5c, 17299},
    {0x3f5d, 17486},
    {0x3f5e, 17674},
    {0x3f5f, 17862},
    {0x3f60, 18050},
    {0x3f61, 18239},
    {0x3f62, 18426},
    {0x3f63, 18614},
    {0x3f64, 18803},
    {0x3f65, 18990},
    {0x3f66, 19179},
    {0x3f67, 19366},
    {0x3f68, 19554},
    {0x3f69, 19743},
    {0x3f6a, 19930},
    {0x3f6b, 20118},
    {0x3f6c, 20307},
    {0x3f6d, 20494},
    {0x3f6e, 20683},
    {0x3f6f, 20870},
    {0x3f70, 21059},
    {0x3f71, 21247},
    {0x3f72, 21434},
    {0x3f73, 21623},
    {0x3f74, 21811},
    {0x3f75, 21998},
    {0x3f76, 22187},
    {0x3f77, 22374},
    {0x3f78, 22563},
    {0x3f79, 22751},
    {0x3f7a, 22938},
    {0x3f7b, 23127},
    {0x3f7c, 23315},
    {0x3f7d, 23503},
    {0x3f7e, 23691},
    {0x3f7f, 23879},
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
		sc401ai_attr.again.max = 23879;
		sc401ai_attr.again.min = 1024;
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
