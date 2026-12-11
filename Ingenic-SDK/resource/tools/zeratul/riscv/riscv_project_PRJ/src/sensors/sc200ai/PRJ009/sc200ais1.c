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

/*
 * the part of driver maybe modify about different sensor and different board.
 */
struct again_lut {
	unsigned int value;
	unsigned int gain;
};

struct again_lut sc200ais1_again_lut[] = {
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
	{0x35e, 1504},
	{0x35f, 1520},
	{0x360, 1536},
	{0x361, 1552},
	{0x362, 1568},
	{0x363, 1584},
	{0x364, 1600},
	{0x365, 1616},
	{0x366, 1632},
	{0x367, 1648},
	{0x368, 1664},
	{0x369, 1680},
	{0x36a, 1696},
	{0x36b, 1712},
	{0x36c, 1728},
	{0x36d, 1744},
	{0x36e, 1760},
	{0x36f, 1776},
	{0x370, 1792},
	{0x371, 1808},
	{0x372, 1824},
	{0x373, 1840},
	{0x374, 1856},
	{0x375, 1872},
	{0x376, 1888},
	{0x377, 1904},
	{0x378, 1920},
	{0x379, 1936},
	{0x37a, 1952},
	{0x37b, 1968},
	{0x37c, 1984},
	{0x37d, 2000},
	{0x37e, 2016},
	{0x37f, 2032},
	{0x740, 2048},
	{0x741, 2080},
	{0x742, 2112},
	{0x743, 2144},
	{0x744, 2176},
	{0x745, 2208},
	{0x746, 2240},
	{0x747, 2272},
	{0x748, 2304},
	{0x749, 2336},
	{0x74a, 2368},
	{0x74b, 2400},
	{0x74c, 2432},
	{0x74d, 2464},
	{0x74e, 2496},
	{0x74f, 2528},
	{0x750, 2560},
	{0x751, 2592},
	{0x752, 2624},
	{0x753, 2656},
	{0x754, 2688},
	{0x755, 2720},
	{0x756, 2752},
	{0x757, 2784},
	{0x758, 2816},
	{0x759, 2848},
	{0x75a, 2880},
	{0x75b, 2912},
	{0x75c, 2944},
	{0x75d, 2976},
	{0x75e, 3008},
	{0x75f, 3040},
	{0x760, 3072},
	{0x761, 3104},
	{0x762, 3136},
	{0x763, 3168},
	{0x764, 3200},
	{0x765, 3232},
	{0x766, 3264},
	{0x767, 3296},
	{0x768, 3328},
	{0x769, 3360},
	{0x76a, 3392},
	{0x76b, 3424},
	{0x76c, 3456},
	{0x2340, 3482},
	{0x2341, 3536},
	{0x2342, 3590},
	{0x2343, 3644},
	{0x2344, 3700},
	{0x2345, 3754},
	{0x2346, 3808},
	{0x2347, 3862},
	{0x2348, 3917},
	{0x2349, 3971},
	{0x234a, 4025},
	{0x234b, 4080},
	{0x234c, 4135},
	{0x234d, 4189},
	{0x234e, 4243},
	{0x234f, 4298},
	{0x2350, 4352},
	{0x2351, 4406},
	{0x2352, 4460},
	{0x2353, 4515},
	{0x2354, 4570},
	{0x2355, 4624},
	{0x2356, 4679},
	{0x2357, 4733},
	{0x2358, 4787},
	{0x2359, 4841},
	{0x235a, 4896},
	{0x235b, 4950},
	{0x235c, 5005},
	{0x235d, 5059},
	{0x235e, 5114},
	{0x235f, 5168},
	{0x2360, 5222},
	{0x2361, 5277},
	{0x2362, 5331},
	{0x2363, 5385},
	{0x2364, 5440},
	{0x2365, 5495},
	{0x2366, 5549},
	{0x2367, 5603},
	{0x2368, 5657},
	{0x2369, 5712},
	{0x236a, 5766},
	{0x236b, 5820},
	{0x236c, 5876},
	{0x236d, 5930},
	{0x236e, 5984},
	{0x236f, 6038},
	{0x2370, 6093},
	{0x2371, 6147},
	{0x2372, 6201},
	{0x2373, 6255},
	{0x2374, 6311},
	{0x2375, 6365},
	{0x2376, 6419},
	{0x2377, 6474},
	{0x2378, 6528},
	{0x2379, 6582},
	{0x237a, 6636},
	{0x237b, 6691},
	{0x237c, 6746},
	{0x237d, 6800},
	{0x237e, 6854},
	{0x237f, 6909},
	{0x2740, 6963},
	{0x2741, 7071},
	{0x2742, 7181},
	{0x2743, 7290},
	{0x2744, 7398},
	{0x2745, 7507},
	{0x2746, 7616},
	{0x2747, 7725},
	{0x2748, 7833},
	{0x2749, 7942},
	{0x274a, 8051},
	{0x274b, 8160},
	{0x274c, 8269},
	{0x274d, 8377},
	{0x274e, 8487},
	{0x274f, 8595},
	{0x2750, 8704},
	{0x2751, 8812},
	{0x2752, 8922},
	{0x2753, 9030},
	{0x2754, 9139},
	{0x2755, 9247},
	{0x2756, 9357},
	{0x2757, 9466},
	{0x2758, 9574},
	{0x2759, 9683},
	{0x275a, 9792},
	{0x275b, 9901},
	{0x275c, 10009},
	{0x275d, 10118},
	{0x275e, 10227},
	{0x275f, 10332},
	{0x2760, 10444},
	{0x2761, 10547},
	{0x2762, 10659},
	{0x2763, 10762},
	{0x2764, 10874},
	{0x2765, 10987},
	{0x2766, 11089},
	{0x2767, 11202},
	{0x2768, 11315},
	{0x2769, 11417},
	{0x276a, 11530},
	{0x276b, 11632},
	{0x276c, 11745},
	{0x276d, 11857},
	{0x276e, 11960},
	{0x276f, 12072},
	{0x2770, 12185},
	{0x2771, 12287},
	{0x2772, 12400},
	{0x2773, 12502},
	{0x2774, 12615},
	{0x2775, 12728},
	{0x2776, 12830},
	{0x2777, 12943},
	{0x2778, 13055},
	{0x2779, 13158},
	{0x277a, 13270},
	{0x277b, 13373},
	{0x277c, 13485},
	{0x277d, 13598},
	{0x277e, 13701},
	{0x277f, 13813},
	{0x2f40, 13926},
	{0x2f41, 14141},
	{0x2f42, 14356},
	{0x2f43, 14571},
	{0x2f44, 14796},
	{0x2f45, 15011},
	{0x2f46, 15226},
	{0x2f47, 15441},
	{0x2f48, 15666},
	{0x2f49, 15882},
	{0x2f4a, 16096},
	{0x2f4b, 16312},
	{0x2f4c, 16537},
	{0x2f4d, 16752},
	{0x2f4e, 16967},
	{0x2f4f, 17182},
	{0x2f50, 17407},
	{0x2f51, 17622},
	{0x2f52, 17837},
	{0x2f53, 18052},
	{0x2f54, 18277},
	{0x2f55, 18492},
	{0x2f56, 18708},
	{0x2f57, 18923},
	{0x2f58, 19148},
	{0x2f59, 19363},
	{0x2f5a, 19578},
	{0x2f5b, 19793},
	{0x2f5c, 20018},
	{0x2f5d, 20233},
	{0x2f5e, 20448},
	{0x2f5f, 20663},
	{0x2f60, 20888},
	{0x2f61, 21104},
	{0x2f62, 21319},
	{0x2f63, 21534},
	{0x2f64, 21759},
	{0x2f65, 21974},
	{0x2f66, 22189},
	{0x2f67, 22404},
	{0x2f68, 22629},
	{0x2f69, 22844},
	{0x2f6a, 23059},
	{0x2f6b, 23274},
	{0x2f6c, 23499},
	{0x2f6d, 23715},
	{0x2f6e, 23930},
	{0x2f6f, 24145},
	{0x2f70, 24370},
	{0x2f71, 24585},
	{0x2f72, 24800},
	{0x2f73, 25015},
	{0x2f74, 25240},
	{0x2f75, 25455},
	{0x2f76, 25670},
	{0x2f77, 25885},
	{0x2f78, 26111},
	{0x2f79, 26326},
	{0x2f7a, 26540},
	{0x2f7b, 26756},
	{0x2f7c, 26981},
	{0x2f7d, 27196},
	{0x2f7e, 27411},
	{0x2f7f, 27626},
	{0x3f40, 27851},
	{0x3f41, 28281},
	{0x3f42, 28722},
	{0x3f43, 29152},
	{0x3f44, 29592},
	{0x3f45, 30022},
	{0x3f46, 30462},
	{0x3f47, 30892},
	{0x3f48, 31333},
	{0x3f49, 31763},
	{0x3f4a, 32203},
	{0x3f4b, 32633},
	{0x3f4c, 33073},
	{0x3f4d, 33503},
	{0x3f4e, 33944},
	{0x3f4f, 34374},
	{0x3f50, 34814},
	{0x3f51, 35244},
	{0x3f52, 35684},
	{0x3f53, 36114},
	{0x3f54, 36554},
	{0x3f55, 36985},
	{0x3f56, 37425},
	{0x3f57, 37855},
	{0x3f58, 38295},
	{0x3f59, 38726},
	{0x3f5a, 39165},
	{0x3f5b, 39596},
	{0x3f5c, 40036},
	{0x3f5d, 40466},
	{0x3f5e, 40906},
	{0x3f5f, 41337},
	{0x3f60, 41776},
	{0x3f61, 42207},
	{0x3f62, 42647},
	{0x3f63, 43077},
	{0x3f64, 43517},
	{0x3f65, 43953},
	{0x3f66, 44388},
	{0x3f67, 44823},
	{0x3f68, 45258},
	{0x3f69, 45693},
	{0x3f6a, 46128},
	{0x3f6b, 46564},
	{0x3f6c, 46998},
	{0x3f6d, 47434},
	{0x3f6e, 47869},
	{0x3f6f, 48304},
	{0x3f70, 48739},
	{0x3f71, 49174},
	{0x3f72, 49609},
	{0x3f73, 50045},
	{0x3f74, 50480},
	{0x3f75, 50915},
	{0x3f76, 51350},
	{0x3f77, 51786},
	{0x3f78, 52221},
	{0x3f79, 52656},
	{0x3f7a, 53091},
	{0x3f7b, 53526},
	{0x3f7c, 53961},
	{0x3f7d, 54396},
	{0x3f7e, 54832},
	{0x3f7f, 55267},
};


struct tx_isp_sensor_attribute sc200ais1_attr;
unsigned int sc200ais1_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = sc200ais1_again_lut;
	while (lut->gain <= sc200ais1_attr.again.max) {
		if (isp_gain == 0) {
			*sensor_again = lut[0].value;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == sc200ais1_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->value;
				return lut->gain;
			}
		}

		lut++;
	}

	return isp_gain;
}

unsigned int sc200ais1_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}


struct tx_isp_mipi_bus sc200ais1_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 300,
	.lans = 1,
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

int sc200ais1_set_integration_time(int value);
int sc200ais1_set_analog_gain(int value);
struct tx_isp_sensor_attribute sc200ais1_attr = {
	.name = "sc200ais1",
	.chip_id = 0xcd2e,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x30,
	.sensor_ctrl.alloc_again = sc200ais1_alloc_again,
	.sensor_ctrl.alloc_dgain = sc200ais1_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = sc200ais1_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
	.attr = &sc200ais1_attr,
};

int sc200ais1_set_integration_time(int value)
{
	int ret = 0;

	value = (value << 1) - 1;
	ret += actual_sensor_write(g_vinum,0x3e00, (unsigned char)((value >> 12) & 0xf));
	ret += actual_sensor_write(g_vinum,0x3e01, (unsigned char)((value >> 4) & 0xff));
	ret += actual_sensor_write(g_vinum,0x3e02, (unsigned char)((value & 0xf) << 4));
	if (ret < 0) {
		printf("sc200ais1_write error  %d\n" ,__LINE__ );
		return ret;
	}

	/* printf("sc200ais1_set_integration_time %d\n", value); */
	return 0;
}

int sc200ais1_set_analog_gain(int value)
{
	int ret = ISP_SUCCESS;

	ret += actual_sensor_write(g_vinum,0x3e08, (unsigned char)((value >> 8) & 0xff));
	ret += actual_sensor_write(g_vinum,0x3e09, (unsigned char)(value & 0xff));

	/* printf("sc200ais1_set_analog_gain %d\n", value); */
	return ret;
}

static struct tx_isp_sensor_win_setting sc200ais1_win_sizes[] = {
	{
		.width          = 1920,
		.height         = 1080,
		/* .fps            = 30 << 16 | 1, */
		.fps            = 15 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		.regs           = NULL,
	},
	{
		.width          = 1920,
		.height         = 1080,
		.fps            = 60 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		.regs           = NULL,
	},

};

static struct tx_isp_sensor_win_setting *wsize = &sc200ais1_win_sizes[0];

#define SENSOR_REG_DELAY    0xfffe
#define SENSOR_REG_END      0xffff
//不修改
static int sc200ais1_write_array(unsigned int vinum, struct regval_list *vals)
{
	uint32_t ret=0;
	uint32_t i = 1;
	while(vals->reg_num != SENSOR_REG_END)
	{
		if(vals->reg_num == SENSOR_REG_DELAY){
			printf("send reg_delay:%d\n",vals->value);
			riscv_mdelay((uint32_t)vals->value);
		}else{
			/* printf("send regnum[%d]:0x%x regval:0x%x\n",i++,vals->reg_num,vals->value); */ 
			ret = actual_sensor_write(g_vinum, vals->reg_num, vals->value );
			if(ret != 0){
				return -1;
			}
		}
		vals++;
	}
	return 0;
}

static int sc200ais1_attr_set(struct tx_isp_sensor_win_setting *wise)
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
	unsigned long rate;
	int ret;

	switch(default_boot){
	case 0:
		wsize = &sc200ais1_win_sizes[0];
		sc200ais1_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		sc200ais1_attr.again.value = 65536;
		sc200ais1_attr.again.max = 55267;
		sc200ais1_attr.again.min = 1024;
		sc200ais1_attr.again.apply_delay = 2;

		sc200ais1_attr.integration_time.value = 0xb60;
		sc200ais1_attr.integration_time.max = 1125 - 4;
		sc200ais1_attr.integration_time.min = 1;
		sc200ais1_attr.integration_time.apply_delay = 2;

		sc200ais1_attr.total_width = 1160;
		sc200ais1_attr.total_height = 1125;

		sc200ais1_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		sc200ais1_attr.hcg.base_gain = ;
		sc200ais1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		sc200ais1_attr.again_short.value = ;
		sc200ais1_attr.again_short.max = ;
		sc200ais1_attr.again_short.min = ;
		sc200ais1_attr.again_short.apply_delay = ;

		sc200ais1_attr.integration_time_short.value = ;
		sc200ais1_attr.integration_time_short.max = ;
		sc200ais1_attr.integration_time_short.min = ;
		sc200ais1_attr.integration_time_short.apply_delay = ;

		sc200ais1_attr.wdr_cache = wdr_line * sc200ais1_attr.total_width;

#ifdef SENSOR_HCG
		sc200ais1_attr.hcg_short.base_gain = ;
		sc200ais1_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(sc200ais1_attr.mipi)), (void *)(&sc200ais1_mipi_linear), sizeof(sc200ais1_attr.mipi));
		break;
	case 1:
		wsize = &sc200ais1_win_sizes[1];
		sc200ais1_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		sc200ais1_attr.again.value = 65536;
		sc200ais1_attr.again.max = 55267;
		sc200ais1_attr.again.min = 1024;
		sc200ais1_attr.again.apply_delay = 2;

		sc200ais1_attr.integration_time.value = 0xb60;
		sc200ais1_attr.integration_time.max = 1200 - 4;
		sc200ais1_attr.integration_time.min = 1;
		sc200ais1_attr.integration_time.apply_delay = 2;

		sc200ais1_attr.total_width = 1100;
		sc200ais1_attr.total_height = 1200;

		sc200ais1_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		sc200ais1_attr.hcg.base_gain = ;
		sc200ais1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		sc200ais1_attr.again_short.value = ;
		sc200ais1_attr.again_short.max = ;
		sc200ais1_attr.again_short.min = ;
		sc200ais1_attr.again_short.apply_delay = ;

		sc200ais1_attr.integration_time_short.value = ;
		sc200ais1_attr.integration_time_short.max = ;
		sc200ais1_attr.integration_time_short.min = ;
		sc200ais1_attr.integration_time_short.apply_delay = ;

		sc200ais1_attr.wdr_cache = wdr_line * sc200ais1_attr.total_width;

#ifdef SENSOR_HCG
		sc200ais1_attr.hcg_short.base_gain = ;
		sc200ais1_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(sc200ais1_attr.mipi)), (void *)(&sc200ais1_mipi_linear), sizeof(sc200ais1_attr.mipi));
		sc200ais1_attr.mipi.clk = 792;
		sc200ais1_attr.mipi.lans = 2;
		break;
	default:
		printf("Have no this Setting Source!!!\n");

	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		sc200ais1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc200ais1_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		sc200ais1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc200ais1_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		sc200ais1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

	sc200ais1_attr_set(wsize);
	return 0;
}

static int sc200ais1_set_fps(int fps)
{
	unsigned int sclk = 0;
	unsigned int hts = 0;
	unsigned int vts = 0;
	unsigned char val = 0;
	unsigned int newformat = 0; //the format is 24.8
	unsigned int max_fps = 0;
	int ret = ISP_SUCCESS;

	switch (g_default_boot) {
	case 0:
		sclk = 1160 * 1125 * 30;  /**< HTS * VTS * FPS */
		max_fps = 30;
		break;
	case 1:
		sclk = 1100 * 1200 * 60;  /**< HTS * VTS * FPS */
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
	val = 0;
	val = actual_sensor_read(g_vinum, 0x320d);
	hts |= val;
	if (0 != ret) {
		printf("err: sc200ais1 read err\n");
		return ret;
	}

	vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

	actual_sensor_write(g_vinum, 0x320f, (unsigned char) (vts & 0xff));
	actual_sensor_write(g_vinum, 0x320e, (unsigned char) (vts >> 8));

	if (0 != ret) {
		printf("err: sc200ais1_write err\n");
		return ret;
	}

	videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
	/* Linear mode */
	sc200ais1_attr.total_height = vts;
	sc200ais1_attr.integration_time.max = vts - 4;
#else
	/* WDR mode */
	sc200ais1_attr.total_height = vts;
	sc200ais1_attr.integration_time.max = vts - xx;
	sc200ais1_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

	return ret;
}

static struct regval_list sc200ais1_stream_on_mipi[] = {
	/* {0x0100,0x01}, */
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list sc200ais1_stream_off_mipi[] = {
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

void sc200ais1_stream_on()
{
	sc200ais1_write_array(g_vinum, sc200ais1_stream_on_mipi);
	return;
}

void sc200ais1_stream_off()
{
	sc200ais1_write_array(g_vinum, sc200ais1_stream_off_mipi);
	return;
}

static struct regval_list sc200ais1_init_regs_2560_1440_30fps_mipi[] = {
	{SENSOR_REG_END, 0x00},/* END MARKER */
};

void sc200ais1_to_large(void)
{
#if 0
	sc200ais1_write_array(g_vinum, sc200ais1_init_regs_2560_1440_30fps_mipi);
#endif
	return;
}

static int sc200ais1_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor1(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("sc200ais1 init default boot:%d\n", g_default_boot);
	sc200ais1_attr.dgain.min = 1024;
	sc200ais1_attr.dgain.max = 4096;

	sc200ais1_attr.sensor_ctrl.set_integration_time = sc200ais1_set_integration_time;
	sc200ais1_attr.sensor_ctrl.set_analog_gain = sc200ais1_set_analog_gain;
	sc200ais1_attr.sensor_ctrl.set_fps = sc200ais1_set_fps;

	sensor_attr_check(g_default_boot, vi_interface);
	//cbus type mipi clk相关参数
	/* sensor_attr_set(); */
	//copy sensor参数和函数指针
	/* sensor_param_set(); */
	sensor_common->set_intt_common = sc200ais1_set_integration_time;
	sensor_common->set_again_common = sc200ais1_set_analog_gain;
	sensor_common->array_func = sc200ais1_write_array;
	sensor_common->small_to_large_common = sc200ais1_to_large;
	sensor_common->sensor_stream_on = sc200ais1_stream_on;
	sensor_common->sensor_stream_off = sc200ais1_stream_off;
	sensor_common->set_hvflip_common = sc200ais1_set_hvflip;
	return &videoin;
}

