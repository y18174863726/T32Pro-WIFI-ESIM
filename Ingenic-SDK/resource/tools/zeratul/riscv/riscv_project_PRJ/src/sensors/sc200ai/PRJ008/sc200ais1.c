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
	{0x35e, 36361},
	{0x35f, 37321},
	{0x360, 38335},
	{0x361, 39338},
	{0x362, 40269},
	{0x363, 41252},
	{0x364, 42225},
	{0x365, 43128},
	{0x366, 44082},
	{0x367, 44967},
	{0x368, 45903},
	{0x369, 46829},
	{0x36a, 47689},
	{0x36b, 48599},
	{0x36c, 49499},
	{0x36d, 50336},
	{0x36e, 51220},
	{0x36f, 52041},
	{0x370, 52910},
	{0x371, 53770},
	{0x372, 54570},
	{0x373, 55415},
	{0x374, 56253},
	{0x375, 57032},
	{0x376, 57856},
	{0x377, 58622},
	{0x378, 59433},
	{0x379, 60236},
	{0x37a, 60983},
	{0x37b, 61773},
	{0x37c, 62557},
	{0x37d, 63286},
	{0x37e, 64058},
	{0x37f, 64775},
	{0x740, 65535},
	{0x741, 66989},
	{0x742, 68467},
	{0x743, 69877},
	{0x744, 71266},
	{0x745, 72636},
	{0x746, 74029},
	{0x747, 75359},
	{0x748, 76671},
	{0x749, 77964},
	{0x74a, 79281},
	{0x74b, 80540},
	{0x74c, 81782},
	{0x74d, 83009},
	{0x74e, 84258},
	{0x74f, 85452},
	{0x750, 86632},
	{0x751, 87797},
	{0x752, 88985},
	{0x753, 90122},
	{0x754, 91245},
	{0x755, 92355},
	{0x756, 93487},
	{0x757, 94571},
	{0x758, 95643},
	{0x759, 96703},
	{0x75a, 97785},
	{0x75b, 98821},
	{0x75c, 99846},
	{0x75d, 100860},
	{0x75e, 101896},
	{0x75f, 102888},
	{0x760, 103870},
	{0x761, 104842},
	{0x762, 105835},
	{0x763, 106787},
	{0x764, 107730},
	{0x765, 108663},
	{0x766, 109617},
	{0x767, 110532},
	{0x768, 111438},
	{0x769, 112335},
	{0x76a, 113253},
	{0x76b, 114134},
	{0x76c, 115006},
	{0x2340, 115704},
	{0x2341, 117166},
	{0x2342, 118606},
	{0x2343, 120025},
	{0x2344, 121449},
	{0x2345, 122826},
	{0x2346, 124183},
	{0x2347, 125521},
	{0x2348, 126840},
	{0x2349, 128141},
	{0x234a, 129424},
	{0x234b, 130691},
	{0x234c, 131963},
	{0x234d, 133196},
	{0x234e, 134413},
	{0x234f, 135615},
	{0x2350, 136801},
	{0x2351, 137973},
	{0x2352, 139131},
	{0x2353, 140274},
	{0x2354, 141425},
	{0x2355, 142541},
	{0x2356, 143644},
	{0x2357, 144735},
	{0x2358, 145813},
	{0x2359, 146879},
	{0x235a, 147932},
	{0x235b, 148975},
	{0x235c, 150025},
	{0x235d, 151045},
	{0x235e, 152054},
	{0x235f, 153052},
	{0x2360, 154039},
	{0x2361, 155017},
	{0x2362, 155984},
	{0x2363, 156942},
	{0x2364, 157908},
	{0x2365, 158846},
	{0x2366, 159776},
	{0x2367, 160696},
	{0x2368, 161607},
	{0x2369, 162510},
	{0x236a, 163404},
	{0x236b, 164290},
	{0x236c, 165184},
	{0x236d, 166053},
	{0x236e, 166914},
	{0x236f, 167768},
	{0x2370, 168614},
	{0x2371, 169452},
	{0x2372, 170283},
	{0x2373, 171107},
	{0x2374, 171939},
	{0x2375, 172749},
	{0x2376, 173552},
	{0x2377, 174348},
	{0x2378, 175137},
	{0x2379, 175920},
	{0x237a, 176696},
	{0x237b, 177466},
	{0x237c, 178244},
	{0x237d, 179002},
	{0x237e, 179753},
	{0x237f, 180499},
	{0x2740, 181239},
	{0x2741, 182701},
	{0x2742, 184155},
	{0x2743, 185573},
	{0x2744, 186971},
	{0x2745, 188348},
	{0x2746, 189718},
	{0x2747, 191056},
	{0x2748, 192375},
	{0x2749, 193676},
	{0x274a, 194971},
	{0x274b, 196237},
	{0x274c, 197487},
	{0x274d, 198720},
	{0x274e, 199948},
	{0x274f, 201150},
	{0x2750, 202336},
	{0x2751, 203508},
	{0x2752, 204676},
	{0x2753, 205820},
	{0x2754, 206949},
	{0x2755, 208066},
	{0x2756, 209179},
	{0x2757, 210270},
	{0x2758, 211348},
	{0x2759, 212414},
	{0x275a, 213477},
	{0x275b, 214520},
	{0x275c, 215550},
	{0x275d, 216570},
	{0x275e, 217589},
	{0x275f, 218549},
	{0x2760, 219574},
	{0x2761, 220497},
	{0x2762, 221501},
	{0x2763, 222405},
	{0x2764, 223389},
	{0x2765, 224364},
	{0x2766, 225241},
	{0x2767, 226196},
	{0x2768, 227142},
	{0x2769, 227994},
	{0x276a, 228922},
	{0x276b, 229758},
	{0x276c, 230669},
	{0x276d, 231572},
	{0x276e, 232385},
	{0x276f, 233271},
	{0x2770, 234149},
	{0x2771, 234940},
	{0x2772, 235803},
	{0x2773, 236580},
	{0x2774, 237428},
	{0x2775, 238269},
	{0x2776, 239026},
	{0x2777, 239853},
	{0x2778, 240672},
	{0x2779, 241411},
	{0x277a, 242216},
	{0x277b, 242943},
	{0x277c, 243736},
	{0x277d, 244523},
	{0x277e, 245232},
	{0x277f, 246006},
	{0x2f40, 246774},
	{0x2f41, 248223},
	{0x2f42, 249649},
	{0x2f43, 251055},
	{0x2f44, 252506},
	{0x2f45, 253870},
	{0x2f46, 255215},
	{0x2f47, 256540},
	{0x2f48, 257910},
	{0x2f49, 259199},
	{0x2f4a, 260470},
	{0x2f4b, 261725},
	{0x2f4c, 263022},
	{0x2f4d, 264243},
	{0x2f4e, 265449},
	{0x2f4f, 266640},
	{0x2f50, 267871},
	{0x2f51, 269032},
	{0x2f52, 270179},
	{0x2f53, 271312},
	{0x2f54, 272484},
	{0x2f55, 273590},
	{0x2f56, 274683},
	{0x2f57, 275764},
	{0x2f58, 276883},
	{0x2f59, 277939},
	{0x2f5a, 278983},
	{0x2f5b, 280015},
	{0x2f5c, 281085},
	{0x2f5d, 282096},
	{0x2f5e, 283095},
	{0x2f5f, 284084},
	{0x2f60, 285109},
	{0x2f61, 286078},
	{0x2f62, 287036},
	{0x2f63, 287985},
	{0x2f64, 288969},
	{0x2f65, 289899},
	{0x2f66, 290819},
	{0x2f67, 291731},
	{0x2f68, 292677},
	{0x2f69, 293571},
	{0x2f6a, 294457},
	{0x2f6b, 295335},
	{0x2f6c, 296245},
	{0x2f6d, 297107},
	{0x2f6e, 297960},
	{0x2f6f, 298806},
	{0x2f70, 299684},
	{0x2f71, 300514},
	{0x2f72, 301338},
	{0x2f73, 302154},
	{0x2f74, 303002},
	{0x2f75, 303804},
	{0x2f76, 304599},
	{0x2f77, 305388},
	{0x2f78, 306207},
	{0x2f79, 306982},
	{0x2f7a, 307751},
	{0x2f7b, 308514},
	{0x2f7c, 309307},
	{0x2f7d, 310058},
	{0x2f7e, 310802},
	{0x2f7f, 311541},
	{0x3f40, 312309},
	{0x3f41, 313758},
	{0x3f42, 315218},
	{0x3f43, 316623},
	{0x3f44, 318041},
	{0x3f45, 319405},
	{0x3f46, 320781},
	{0x3f47, 322107},
	{0x3f48, 323445},
	{0x3f49, 324734},
	{0x3f4a, 326035},
	{0x3f4b, 327290},
	{0x3f4c, 328557},
	{0x3f4d, 329778},
	{0x3f4e, 331013},
	{0x3f4f, 332203},
	{0x3f50, 333406},
	{0x3f51, 334567},
	{0x3f52, 335741},
	{0x3f53, 336874},
	{0x3f54, 338019},
	{0x3f55, 339125},
	{0x3f56, 340244},
	{0x3f57, 341324},
	{0x3f58, 342418},
	{0x3f59, 343474},
	{0x3f5a, 344542},
	{0x3f5b, 345575},
	{0x3f5c, 346620},
	{0x3f5d, 347631},
	{0x3f5e, 348654},
	{0x3f5f, 349643},
	{0x3f60, 350644},
	{0x3f61, 351613},
	{0x3f62, 352594},
	{0x3f63, 353542},
	{0x3f64, 354504},
	{0x3f65, 355445},
	{0x3f66, 356376},
	{0x3f67, 357299},
	{0x3f68, 358212},
	{0x3f69, 359117},
	{0x3f6a, 360013},
	{0x3f6b, 360901},
	{0x3f6c, 361780},
	{0x3f6d, 362652},
	{0x3f6e, 363515},
	{0x3f6f, 364371},
	{0x3f70, 365219},
	{0x3f71, 366059},
	{0x3f72, 366892},
	{0x3f73, 367718},
	{0x3f74, 368537},
	{0x3f75, 369348},
	{0x3f76, 370153},
	{0x3f77, 370951},
	{0x3f78, 371742},
	{0x3f79, 372527},
	{0x3f7a, 373305},
	{0x3f7b, 374077},
	{0x3f7c, 374842},
	{0x3f7d, 375601},
	{0x3f7e, 376355},
	{0x3f7f, 377102},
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
		sc200ais1_attr.again.max = 377102;
		sc200ais1_attr.again.min = 0;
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
		sc200ais1_attr.again.max = 377102;
		sc200ais1_attr.again.min = 0;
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

