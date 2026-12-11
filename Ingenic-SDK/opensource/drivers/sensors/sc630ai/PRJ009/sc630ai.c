/*
 * sc630ai.c
 *
 * T32 Pro SC630AI sensor driver.
 *
 * @Settings:
 * sboot        resolution      fps       interface     mode    raw     max_fps    dvdd
 *  0           2560*2560       30        mipi_2lane    linear  10        30         1.5V
 *  1           2560*2560       30        mipi_4lane    pg-hdr  12        30         1.3V
 *
 * @I2C addr: SlaveID=0x6c in ini, Linux 7-bit addr 0x36
 * @MCLK: 24MHz
 * @MIPI boot0: 1152Mbps, 2lane; boot1: 1404Mbps, 4lane RAW12
 * @FSync: demo interface only
 *
 */
#define DEBUG

#include <linux/init.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/i2c.h>
#include <linux/delay.h>
#include <linux/gpio.h>
#include <linux/clk.h>
#include <linux/proc_fs.h>
#include <soc/gpio.h>

#include <lib_base_sensor.h>

#define TX_SENSOR_RST_GPIO_HIGH 1
#define TX_SENSOR_RST_GPIO_LOW 0

#define TVERSION "V20260921a"
#define SENSOR_VERSION "H20260921a"


/* mode: 0表示不同步,不区分主从 1表示主机模式, 2表示从机模式, 3表示中继模式 */
static int sensor_mode = 0;
#ifndef CONFIG_ZERATUL
module_param_named(mode, sensor_mode, int, 0644);
MODULE_PARM_DESC(mode, "sensor global mode parameter");
#endif

// #define SENSOR_TEST

// #define SENSOR_I2C_REG_8BIT   /**< 选择Sensor寄存器地址位宽(8bit/16bit) */
#define SENSOR_AGAIN_TABLE /**< 选择Sensor AGain匹配方式(AGain表/非AGain表) */
// #define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_EXPO
#define SENSOR_MIR_FLIP /**< 镜像翻转功能开关 */
// #define SENSOR_HCG
// #define SENSOR_HCG_SHORT

#define SENSOR_CHIP_ID_H (0x00) /* unknown; ini identifies the sensor via FlagReg */
#define SENSOR_CHIP_ID_L (0x00) /* unknown; ini identifies the sensor via FlagReg */
#define SENSOR_FLAG_REG 0x3e00
#define SENSOR_FLAG_MASK 0xff
#define SENSOR_FLAG_DATA 0x00
#define SENSOR_FLAG1_REG 0x36ff
#define SENSOR_FLAG1_MASK 0xff
#define SENSOR_FLAG1_DATA 0x00
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MCLK 24000000
#define SENSOR_MAX_FPS_LINEAR 30
#define SENSOR_HTS_LINEAR 690 /* 0x320c/0x320d = 0x02b2; ini PCLK HTS comment is 2944 */
#define SENSOR_VTS_LINEAR 2608 /* 0x320e/0x320f = 0x0a30 */
#define SENSOR_SCLK_LINEAR (SENSOR_HTS_LINEAR * SENSOR_VTS_LINEAR * SENSOR_MAX_FPS_LINEAR)
#define SENSOR_MAX_FPS_HDR 30
#define SENSOR_HTS_HDR 690 /* 0x320c/0x320d = 0x02b2; ini PCLK HTS comment is 5980 */
#define SENSOR_VTS_HDR 5218 /* 0x320e/0x320f = 0x1462; PG/HDR combine register timing */
#define SENSOR_SCLK_HDR (SENSOR_HTS_HDR * SENSOR_VTS_HDR * SENSOR_MAX_FPS_HDR)
#define SENSOR_FLAG_BOOT1_REG 0x36ff
#define SENSOR_FLAG_BOOT1_MASK 0xff
#define SENSOR_FLAG_BOOT1_DATA 0x00

#ifdef CONFIG_ZERATUL
#define ZRT_SENSOR_WITHOUT_INIT
static uint8_t zrt_sensor = 0;
#endif

#ifdef SENSOR_WDR_2_FRAME
static int wdr_line = xxx;
#endif

#ifndef SENSOR_I2C_REG_8BIT
#define SENSOR_I2C_REG_16BIT
#endif /* SENSOR_I2C_REG_8BIT */
#ifdef SENSOR_I2C_REG_8BIT
#define SENSOR_REG_END 0xff
#define SENSOR_REG_DELAY 0xfe
#endif /* SENSOR_I2C_REG_8BIT */
#ifdef SENSOR_I2C_REG_16BIT
#define SENSOR_REG_END 0xffff
#define SENSOR_REG_DELAY 0xfffe
#endif /* SENSOR_I2C_REG_16BIT */

struct regval_list {
#ifdef SENSOR_I2C_REG_8BIT
	uint8_t reg_num;
#endif /* SENSOR_I2C_REG_8BIT */
#ifdef SENSOR_I2C_REG_16BIT
	uint16_t reg_num;
#endif /* SENSOR_I2C_REG_16BIT */
	uint8_t value;
};

struct tx_isp_sensor_attribute sc630ai_attr;

/*
 * The part of driver maybe modify about different sensor and different board.
 */
#ifdef SENSOR_AGAIN_TABLE
struct again_lut {
	unsigned int value;
	unsigned int gain;
};

struct again_lut sc630ai_again_lut[] = {
	{0x0040, 1024},
	{0x0041, 1040},
	{0x0042, 1056},
	{0x0043, 1072},
	{0x0044, 1089},
	{0x0045, 1104},
	{0x0046, 1120},
	{0x0047, 1136},
	{0x0048, 1152},
	{0x0049, 1168},
	{0x004a, 1184},
	{0x004b, 1200},
	{0x004c, 1217},
	{0x004d, 1232},
	{0x004e, 1248},
	{0x004f, 1264},
	{0x0050, 1280},
	{0x0051, 1296},
	{0x0052, 1312},
	{0x0053, 1328},
	{0x0054, 1345},
	{0x0055, 1360},
	{0x0056, 1376},
	{0x0057, 1392},
	{0x0058, 1408},
	{0x0059, 1424},
	{0x005a, 1440},
	{0x005b, 1456},
	{0x005c, 1473},
	{0x005d, 1488},
	{0x005e, 1504},
	{0x005f, 1520},
	{0x0060, 1536},
	{0x0061, 1552},
	{0x0062, 1568},
	{0x0063, 1584},
	{0x0064, 1601},
	{0x0065, 1616},
	{0x0066, 1632},
	{0x0067, 1648},
	{0x0068, 1664},
	{0x0069, 1680},
	{0x006a, 1696},
	{0x006b, 1712},
	{0x006c, 1729},
	{0x006d, 1744},
	{0x006e, 1760},
	{0x006f, 1776},
	{0x0070, 1792},
	{0x0071, 1808},
	{0x0072, 1824},
	{0x0073, 1840},
	{0x0074, 1857},
	{0x0075, 1872},
	{0x0076, 1888},
	{0x0077, 1904},
	{0x0078, 1920},
	{0x0079, 1936},
	{0x007a, 1952},
	{0x007b, 1968},
	{0x007c, 1985},
	{0x007d, 2000},
	{0x007e, 2016},
	{0x007f, 2032},
	{0x0140, 2048},
	{0x0141, 2080},
	{0x0142, 2113},
	{0x0143, 2144},
	{0x0144, 2176},
	{0x0145, 2208},
	{0x0146, 2241},
	{0x0147, 2272},
	{0x0148, 2304},
	{0x0149, 2336},
	{0x014a, 2369},
	{0x014b, 2400},
	{0x014c, 2432},
	{0x014d, 2464},
	{0x014e, 2497},
	{0x014f, 2528},
	{0x0150, 2560},
	{0x0151, 2592},
	{0x0152, 2625},
	{0x0153, 2656},
	{0x0154, 2688},
	{0x0155, 2720},
	{0x0156, 2753},
	{0x0157, 2784},
	{0x0158, 2816},
	{0x0159, 2848},
	{0x015a, 2881},
	{0x015b, 2912},
	{0x015c, 2944},
	{0x015d, 2976},
	{0x015e, 3009},
	{0x015f, 3040},
	{0x0160, 3072},
	{0x0161, 3104},
	{0x0162, 3137},
	{0x0163, 3168},
	{0x0164, 3200},
	{0x0165, 3232},
	{0x0166, 3265},
	{0x0167, 3296},
	{0x0168, 3328},
	{0x0169, 3360},
	{0x016a, 3393},
	{0x016b, 3424},
	{0x016c, 3456},
	{0x016d, 3488},
	{0x016e, 3521},
	{0x016f, 3552},
	{0x0170, 3584},
	{0x0171, 3616},
	{0x0172, 3649},
	{0x0173, 3680},
	{0x0174, 3712},
	{0x0175, 3744},
	{0x0176, 3777},
	{0x0177, 3808},
	{0x0178, 3840},
	{0x0179, 3872},
	{0x017a, 3905},
	{0x017b, 3936},
	{0x017c, 3968},
	{0x017d, 4000},
	{0x017e, 4033},
	{0x017f, 4064},
	{0x0340, 4096},
	{0x0341, 4161},
	{0x0342, 4224},
	{0x0343, 4289},
	{0x0344, 4352},
	{0x0345, 4417},
	{0x0346, 4480},
	{0x0347, 4545},
	{0x0348, 4608},
	{0x0349, 4673},
	{0x034a, 4736},
	{0x034b, 4801},
	{0x034c, 4864},
	{0x034d, 4929},
	{0x034e, 4992},
	{0x034f, 5057},
	{0x0350, 5120},
	{0x0351, 5185},
	{0x0352, 5248},
	{0x0353, 5313},
	{0x0354, 5376},
	{0x0355, 5441},
	{0x0356, 5504},
	{0x0357, 5569},
	{0x8040, 5642},
	{0x8041, 5730},
	{0x8042, 5818},
	{0x8043, 5906},
	{0x8044, 5994},
	{0x8045, 6083},
	{0x8046, 6172},
	{0x8047, 6260},
	{0x8048, 6348},
	{0x8049, 6436},
	{0x804a, 6524},
	{0x804b, 6612},
	{0x804c, 6700},
	{0x804d, 6788},
	{0x804e, 6876},
	{0x804f, 6964},
	{0x8050, 7053},
	{0x8051, 7141},
	{0x8052, 7229},
	{0x8053, 7318},
	{0x8054, 7406},
	{0x8055, 7494},
	{0x8056, 7582},
	{0x8057, 7670},
	{0x8058, 7758},
	{0x8059, 7846},
	{0x805a, 7934},
	{0x805b, 8023},
	{0x805c, 8111},
	{0x805d, 8199},
	{0x805e, 8287},
	{0x805f, 8375},
	{0x8060, 8463},
	{0x8061, 8551},
	{0x8062, 8639},
	{0x8063, 8728},
	{0x8064, 8816},
	{0x8065, 8904},
	{0x8066, 8993},
	{0x8067, 9081},
	{0x8068, 9169},
	{0x8069, 9257},
	{0x806a, 9345},
	{0x806b, 9433},
	{0x806c, 9521},
	{0x806d, 9609},
	{0x806e, 9697},
	{0x806f, 9785},
	{0x8070, 9874},
	{0x8071, 9962},
	{0x8072, 10051},
	{0x8073, 10139},
	{0x8074, 10227},
	{0x8075, 10315},
	{0x8076, 10403},
	{0x8077, 10491},
	{0x8078, 10579},
	{0x8079, 10667},
	{0x807a, 10755},
	{0x807b, 10844},
	{0x807c, 10932},
	{0x807d, 11020},
	{0x807e, 11108},
	{0x807f, 11196},
	{0x8140, 11284},
	{0x8141, 11461},
	{0x8142, 11637},
	{0x8143, 11814},
	{0x8144, 11990},
	{0x8145, 12166},
	{0x8146, 12342},
	{0x8147, 12518},
	{0x8148, 12696},
	{0x8149, 12872},
	{0x814a, 13048},
	{0x814b, 13224},
	{0x814c, 13400},
	{0x814d, 13576},
	{0x814e, 13753},
	{0x814f, 13929},
	{0x8150, 14106},
	{0x8151, 14282},
	{0x8152, 14458},
	{0x8153, 14635},
	{0x8154, 14811},
	{0x8155, 14987},
	{0x8156, 15163},
	{0x8157, 15340},
	{0x8158, 15517},
	{0x8159, 15693},
	{0x815a, 15869},
	{0x815b, 16045},
	{0x815c, 16221},
	{0x815d, 16397},
	{0x815e, 16574},
	{0x815f, 16751},
	{0x8160, 16927},
	{0x8161, 17103},
	{0x8162, 17279},
	{0x8163, 17456},
	{0x8164, 17632},
	{0x8165, 17808},
	{0x8166, 17985},
	{0x8167, 18161},
	{0x8168, 18338},
	{0x8169, 18514},
	{0x816a, 18690},
	{0x816b, 18866},
	{0x816c, 19042},
	{0x816d, 19218},
	{0x816e, 19396},
	{0x816f, 19572},
	{0x8170, 19748},
	{0x8171, 19924},
	{0x8172, 20100},
	{0x8173, 20277},
	{0x8174, 20453},
	{0x8175, 20630},
	{0x8176, 20806},
	{0x8177, 20982},
	{0x8178, 21159},
	{0x8179, 21335},
	{0x817a, 21511},
	{0x817b, 21687},
	{0x817c, 21863},
	{0x817d, 22040},
	{0x817e, 22217},
	{0x817f, 22393},
	{0x8340, 22569},
	{0x8341, 22921},
	{0x8342, 23274},
	{0x8343, 23627},
	{0x8344, 23980},
	{0x8345, 24332},
	{0x8346, 24685},
	{0x8347, 25038},
	{0x8348, 25390},
	{0x8349, 25742},
	{0x834a, 26096},
	{0x834b, 26448},
	{0x834c, 26801},
	{0x834d, 27153},
	{0x834e, 27506},
	{0x834f, 27859},
	{0x8350, 28211},
	{0x8351, 28563},
	{0x8352, 28917},
	{0x8353, 29269},
	{0x8354, 29622},
	{0x8355, 29975},
	{0x8356, 30327},
	{0x8357, 30680},
	{0x8358, 31032},
	{0x8359, 31385},
	{0x835a, 31738},
	{0x835b, 32090},
	{0x835c, 32443},
	{0x835d, 32796},
	{0x835e, 33148},
	{0x835f, 33501},
	{0x8360, 33853},
	{0x8361, 34206},
	{0x8362, 34559},
	{0x8363, 34911},
	{0x8364, 35265},
	{0x8365, 35617},
	{0x8366, 35969},
	{0x8367, 36322},
	{0x8368, 36675},
	{0x8369, 37027},
	{0x836a, 37380},
	{0x836b, 37732},
	{0x836c, 38086},
	{0x836d, 38438},
	{0x836e, 38790},
	{0x836f, 39143},
	{0x8370, 39496},
	{0x8371, 39848},
	{0x8372, 40201},
	{0x8373, 40553},
	{0x8374, 40907},
	{0x8375, 41259},
	{0x8376, 41611},
	{0x8377, 41965},
	{0x8378, 42317},
	{0x8379, 42669},
	{0x837a, 43022},
	{0x837b, 43375},
	{0x837c, 43728},
	{0x837d, 44080},
	{0x837e, 44432},
	{0x837f, 44786},
	{0x8740, 45138},
	{0x8741, 45843},
	{0x8742, 46549},
	{0x8743, 47254},
	{0x8744, 47959},
	{0x8745, 48665},
	{0x8746, 49370},
	{0x8747, 50075},
	{0x8748, 50780},
	{0x8749, 51486},
	{0x874a, 52191},
	{0x874b, 52896},
	{0x874c, 53601},
	{0x874d, 54307},
	{0x874e, 55012},
	{0x874f, 55717},
	{0x8750, 56422},
	{0x8751, 57128},
	{0x8752, 57833},
	{0x8753, 58538},
	{0x8754, 59244},
	{0x8755, 59949},
	{0x8756, 60655},
	{0x8757, 61359},
	{0x8758, 62065},
	{0x8759, 62770},
	{0x875a, 63476},
	{0x875b, 64180},
	{0x875c, 64886},
	{0x875d, 65591},
	{0x875e, 66297},
	{0x875f, 67001},
	{0x8760, 67707},
	{0x8761, 68412},
	{0x8762, 69118},
	{0x8763, 69822},
	{0x8764, 70528},
	{0x8765, 71234},
	{0x8766, 71939},
	{0x8767, 72644},
	{0x8768, 73349},
	{0x8769, 74055},
	{0x876a, 74760},
	{0x876b, 75465},
	{0x876c, 76170},
	{0x876d, 76876},
	{0x876e, 77581},
	{0x876f, 78286},
	{0x8770, 78991},
	{0x8771, 79697},
	{0x8772, 80402},
	{0x8773, 81107},
	{0x8774, 81812},
	{0x8775, 82518},
	{0x8776, 83224},
	{0x8777, 83928},
	{0x8778, 84634},
	{0x8779, 85339},
	{0x877a, 86045},
	{0x877b, 86749},
	{0x877c, 87455},
	{0x877d, 88160},
	{0x877e, 88866},
	{0x877f, 89570},
};
#endif /* SENSOR_AGAIN_TABLE */

unsigned int sc630ai_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
	/* Analog gain table */
	struct again_lut *lut = sc630ai_again_lut;
	while (lut->gain <= sc630ai_attr.again.max) {
		if (isp_gain == 0) {
			*sensor_again = lut[0].value;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == sc630ai_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->value;
				return lut->gain;
			}
		}

		lut++;
	}

#else
	/* Non analog gain table */
#endif /* SENSOR_AGAIN_TABLE */
#endif /* SENSOR_TEST */

	return isp_gain;
}

#ifdef SENSOR_WDR_2_FRAME
unsigned int sc630ai_alloc_again_short(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
	/* Analog gain table */
	struct again_lut *lut = sc630ai_again_lut;
	while (lut->gain <= sc630ai_attr.again_short.max) {
		if (isp_gain == 0) {
			*sensor_again = 0;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == sc630ai_attr.again_short.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->value;
				return lut->gain;
			}
		}

		lut++;
	}

#else
	/* Non analog gain table */

#endif /* SENSOR_AGAIN_TABLE */
#endif /* SENSOR_TEST */

	return isp_gain;
}
#endif /* SENSOR_WDR_2_FRAME */

unsigned int sc630ai_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

#ifdef SENSOR_HCG
unsigned int sc630ai_alloc_hcg(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg)
{

	return isp_gain;
}
#endif /* SENSOR_HCG */

#ifdef SENSOR_HCG_SHORT
unsigned int sc630ai_alloc_hcg_short(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg)
{

	return isp_gain;
}
#endif /* SENSOR_HCG_SHORT */

struct tx_isp_mipi_bus sc630ai_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 1152,
	.lans = 2,
	.image_twidth = 2560,
	.image_theight = 2560,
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

struct tx_isp_mipi_bus sc630ai_mipi_hdr = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 1404,
	.lans = 4,
	.image_twidth = 2560,
	.image_theight = 2560,
	.mipi_sc.sensor_csi_fmt = TX_SENSOR_RAW12,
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
	.mipi_sc.data_type_value = RAW12,
	.mipi_sc.del_start = 0,
	.mipi_sc.sensor_frame_mode = TX_SENSOR_DEFAULT_FRAME_MODE,
	.mipi_sc.sensor_fid_mode = 0,
	.mipi_sc.sensor_mode = TX_SENSOR_DEFAULT_MODE,
};

struct tx_isp_dvp_bus sc630ai_dvp = {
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

struct tx_isp_sensor_attribute sc630ai_attr = {
	.name = "sc630ai",
	.chip_id = 0x0000,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x36,
	.sensor_ctrl.alloc_again = sc630ai_alloc_again,
	.sensor_ctrl.alloc_dgain = sc630ai_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = sc630ai_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct regval_list sc630ai_init_regs_2560_2560_30fps_mipi[] = {
	{0x0103, 0x01},
	{0x0100, 0x00},
	{0x36e9, 0x80},
	{0x37f9, 0x80},
	{0x2340, 0xfc},
	{0x2341, 0xcc},
	{0x2345, 0x06},
	{0x2346, 0xcc},
	{0x2374, 0xa0},
	{0x2375, 0xe0},
	{0x3018, 0x3a},
	{0x3019, 0x0c},
	{0x301f, 0x2f},
	{0x320c, 0x02},
	{0x320d, 0xb2},
	{0x320e, 0x0a},
	{0x320f, 0x30},
	{0x3253, 0x20},
	{0x325f, 0x30},
	{0x3280, 0x07},
	{0x3301, 0x06},
	{0x3304, 0x30},
	{0x3305, 0x00},
	{0x3306, 0x80},
	{0x3309, 0x50},
	{0x330a, 0x00},
	{0x330b, 0xd0},
	{0x331e, 0x21},
	{0x331f, 0x41},
	{0x3333, 0x10},
	{0x3334, 0x40},
	{0x3338, 0x40},
	{0x3364, 0x5e},
	{0x336d, 0x23},
	{0x3390, 0x20},
	{0x3391, 0x60},
	{0x3392, 0x60},
	{0x3393, 0x06},
	{0x3394, 0x06},
	{0x3395, 0x06},
	{0x3396, 0xa0},
	{0x3397, 0xe0},
	{0x3398, 0xe0},
	{0x3399, 0x0a},
	{0x339a, 0x0a},
	{0x339b, 0x24},
	{0x339c, 0x24},
	{0x33ae, 0x20},
	{0x33af, 0x41},
	{0x33b2, 0x60},
	{0x33b3, 0x20},
	{0x33f8, 0x00},
	{0x33f9, 0x90},
	{0x33fa, 0x00},
	{0x33fb, 0x90},
	{0x33fc, 0xa0},
	{0x33fd, 0xe0},
	{0x349f, 0x03},
	{0x34a6, 0xa0},
	{0x34a7, 0xe0},
	{0x34a8, 0x14},
	{0x34a9, 0x14},
	{0x34aa, 0x00},
	{0x34ab, 0xe0},
	{0x34ac, 0x00},
	{0x34ad, 0xe0},
	{0x34f8, 0xe0},
	{0x34f9, 0x14},
	{0x3630, 0x77},
	{0x3633, 0x43},
	{0x3636, 0x80},
	{0x3637, 0x55},
	{0x363a, 0x06},
	{0x363c, 0xc1},
	{0x363d, 0x41},
	{0x363f, 0x07},
	{0x3648, 0xb9},
	{0x364d, 0x3a},
	{0x3670, 0x48},
	{0x3690, 0x43},
	{0x3691, 0x44},
	{0x3692, 0x54},
	{0x369c, 0x80},
	{0x369d, 0xe8},
	{0x36b1, 0x98},
	{0x36b2, 0x01},
	{0x36d0, 0x20},
	{0x36d1, 0x20},
	{0x36d2, 0x60},
	{0x36d3, 0x80},
	{0x36d4, 0xa0},
	{0x36d5, 0xe0},
	{0x36d6, 0xe8},
	{0x36d7, 0x01},
	{0x36d8, 0x04},
	{0x36d9, 0x09},
	{0x36da, 0x05},
	{0x36db, 0x0b},
	{0x36dc, 0x14},
	{0x36dd, 0x29},
	{0x36e0, 0x10},
	{0x36e1, 0x14},
	{0x36e2, 0x18},
	{0x36e3, 0xa0},
	{0x36e4, 0xe0},
	{0x36ea, 0x09},
	{0x36eb, 0x0d},
	{0x36ec, 0x8b},
	{0x36ed, 0xd8},
	{0x370f, 0x21},
	{0x3722, 0x40},
	{0x3725, 0xa4},
	{0x3728, 0x80},
	{0x3771, 0x90},
	{0x3772, 0x96},
	{0x3773, 0x96},
	{0x377a, 0x80},
	{0x377b, 0xa0},
	{0x37b0, 0x9f},
	{0x37b1, 0x9f},
	{0x37b2, 0x9f},
	{0x37b3, 0x80},
	{0x37b4, 0xa0},
	{0x37fa, 0x09},
	{0x37fb, 0x31},
	{0x37fc, 0x00},
	{0x37fd, 0x18},
	{0x3903, 0x40},
	{0x3905, 0x8d},
	{0x3907, 0x01},
	{0x3908, 0x11},
	{0x391f, 0x64},
	{0x3933, 0x80},
	{0x3934, 0x12},
	{0x3937, 0x68},
	{0x3939, 0x00},
	{0x393a, 0x00},
	{0x3e01, 0xa2},
	{0x3e02, 0xa0},
	{0x3e25, 0x80},
	{0x3e26, 0x7f},
	{0x3f09, 0x28},
	{0x4424, 0x02},
	{0x4503, 0x10},
	{0x450d, 0x20},
	{0x4837, 0x1b},
	{0x5007, 0x80},
	{0x5799, 0x46},
	{0x57d9, 0x46},
	{0x5ae0, 0xfe},
	{0x5ae1, 0x40},
	{0x5ae2, 0x38},
	{0x5ae3, 0x30},
	{0x5ae4, 0x0c},
	{0x5ae5, 0x38},
	{0x5ae6, 0x30},
	{0x5ae7, 0x28},
	{0x5ae8, 0x3f},
	{0x5ae9, 0x34},
	{0x5aea, 0x2c},
	{0x5aeb, 0x3f},
	{0x5aec, 0x34},
	{0x5aed, 0x2c},
	{0x5aee, 0xfe},
	{0x5aef, 0x40},
	{0x5af4, 0x38},
	{0x5af5, 0x30},
	{0x5af6, 0x28},
	{0x5af7, 0x38},
	{0x5af8, 0x30},
	{0x5af9, 0x28},
	{0x5afa, 0x3f},
	{0x5afb, 0x34},
	{0x5afc, 0x2c},
	{0x5afd, 0x3f},
	{0x5afe, 0x34},
	{0x5aff, 0x2c},
	{0x36e9, 0x44},
	{0x37f9, 0x20},
	{0x0100, 0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

static struct regval_list sc630ai_init_regs_2560_2560_30fps_hdr_mipi[] = {
	{0x0103, 0x01},
	{0x0100, 0x00},
	{0x36e9, 0x80},
	{0x37f9, 0x80},
	{0x2304, 0x50},
	{0x2306, 0x40},
	{0x2308, 0x18},
	{0x2309, 0x60},
	{0x230b, 0x88},
	{0x2312, 0xb0},
	{0x2315, 0x4c},
	{0x231e, 0x41},
	{0x231f, 0x51},
	{0x2335, 0x2c},
	{0x2337, 0x30},
	{0x233d, 0x12},
	{0x233f, 0x10},
	{0x2370, 0x30},
	{0x2371, 0x18},
	{0x301f, 0x87},
	{0x3031, 0x0c},
	{0x3037, 0x60},
	{0x3208, 0x0a},
	{0x3209, 0x00},
	{0x320a, 0x0a},
	{0x320b, 0x00},
	{0x320c, 0x02},
	{0x320d, 0xb2},
	{0x320e, 0x14},
	{0x320f, 0x62},
	{0x3251, 0x90},
	{0x3281, 0x80},
	{0x3301, 0x16},
	{0x3302, 0x10},
	{0x3303, 0x10},
	{0x3304, 0x50},
	{0x3306, 0x28},
	{0x3307, 0x03},
	{0x3308, 0x18},
	{0x3309, 0x60},
	{0x330b, 0x50},
	{0x330d, 0x0c},
	{0x330e, 0x04},
	{0x330f, 0x03},
	{0x3314, 0x01},
	{0x3317, 0x03},
	{0x331e, 0x41},
	{0x331f, 0x51},
	{0x3333, 0x10},
	{0x3338, 0x10},
	{0x3356, 0x08},
	{0x3362, 0x22},
	{0x3399, 0x28},
	{0x33ad, 0x2c},
	{0x33af, 0x14},
	{0x33b2, 0x30},
	{0x33b3, 0x14},
	{0x33c0, 0x12},
	{0x33c8, 0x03},
	{0x33c9, 0xf8},
	{0x33ca, 0x00},
	{0x33cb, 0x05},
	{0x3630, 0x78},
	{0x3633, 0x88},
	{0x3636, 0x80},
	{0x3637, 0x38},
	{0x363a, 0x00},
	{0x363c, 0xc1},
	{0x363d, 0x41},
	{0x363f, 0x09},
	{0x3648, 0xb9},
	{0x364d, 0x58},
	{0x36b1, 0x4c},
	{0x36b2, 0xd8},
	{0x36b3, 0x01},
	{0x36d0, 0x80},
	{0x36ea, 0x0d},
	{0x36eb, 0x0d},
	{0x36ec, 0x8b},
	{0x36ed, 0xb8},
	{0x3722, 0x97},
	{0x3725, 0xa4},
	{0x3728, 0x90},
	{0x3729, 0x13},
	{0x37fa, 0x09},
	{0x37fb, 0x31},
	{0x37fc, 0x00},
	{0x37fd, 0x18},
	{0x3903, 0x41},
	{0x3907, 0x00},
	{0x3908, 0x48},
	{0x391d, 0x04},
	{0x391f, 0x44},
	{0x3926, 0x60},
	{0x3933, 0x80},
	{0x3934, 0x15},
	{0x3935, 0x01},
	{0x3936, 0x3a},
	{0x3937, 0x61},
	{0x3938, 0x67},
	{0x3939, 0x00},
	{0x393a, 0x00},
	{0x3963, 0x08},
	{0x397b, 0x10},
	{0x3993, 0x20},
	{0x39dd, 0x21},
	{0x39de, 0x64},
	{0x3e00, 0x00},
	{0x3e01, 0xa2},
	{0x3e02, 0xd0},
	{0x3e25, 0x00},
	{0x3e26, 0x7f},
	{0x3e82, 0x00},
	{0x3e83, 0x40},
	{0x3f09, 0x28},
	{0x4402, 0x03},
	{0x4403, 0x0b},
	{0x4404, 0x21},
	{0x4405, 0x2b},
	{0x440c, 0x36},
	{0x440d, 0x36},
	{0x440e, 0x29},
	{0x440f, 0x44},
	{0x4424, 0x01},
	{0x4503, 0x10},
	{0x450d, 0x20},
	{0x4520, 0x10},
	{0x4522, 0xa0},
	{0x4837, 0x16},
	{0x4853, 0xf8},
	{0x5000, 0x00},
	{0x5003, 0x08},
	{0x5006, 0x06},
	{0x5007, 0x80},
	{0x5799, 0x00},
	{0x57d9, 0x00},
	{0x5ae0, 0xfe},
	{0x5ae1, 0x40},
	{0x5ae2, 0x38},
	{0x5ae3, 0x30},
	{0x5ae4, 0x0c},
	{0x5ae5, 0x38},
	{0x5ae6, 0x30},
	{0x5ae7, 0x28},
	{0x5ae8, 0x3f},
	{0x5ae9, 0x34},
	{0x5aea, 0x2c},
	{0x5aeb, 0x3f},
	{0x5aec, 0x34},
	{0x5aed, 0x2c},
	{0x5aee, 0xfe},
	{0x5aef, 0x40},
	{0x5af4, 0x38},
	{0x5af5, 0x30},
	{0x5af6, 0x28},
	{0x5af7, 0x38},
	{0x5af8, 0x30},
	{0x5af9, 0x28},
	{0x5afa, 0x3f},
	{0x5afb, 0x34},
	{0x5afc, 0x2c},
	{0x5afd, 0x3f},
	{0x5afe, 0x34},
	{0x5aff, 0x2c},
	{0x5b80, 0x88},
	{0x5b83, 0x01},
	{0x5b84, 0x64},
	{0x5b8a, 0x00},
	{0x36e9, 0x53},
	{0x37f9, 0x24},
	{0x0100, 0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

/*
 * the order of the sc630ai_win_sizes is [full_resolution, preview_resolution].
 */
static struct tx_isp_sensor_win_setting sc630ai_win_sizes[] = {
	{
		.width = 2560,
		.height = 2560,
		.fps = 30 << 16 | 1,
		.mbus_code = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs = sc630ai_init_regs_2560_2560_30fps_mipi,
	},
	{
		.width = 2560,
		.height = 2560,
		.fps = 30 << 16 | 1,
		.mbus_code = TISP_VI_FMT_SBGGR12_1X12,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs = sc630ai_init_regs_2560_2560_30fps_hdr_mipi,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &sc630ai_win_sizes[0];

/*
 * the part of driver was fixed.
 */

static struct regval_list sc630ai_stream_on_mipi[] = {
	{0x0100, 0x01},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

static struct regval_list sc630ai_stream_off_mipi[] = {
	{0x0100, 0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

#ifdef SENSOR_I2C_REG_8BIT
int sc630ai_read(struct tx_isp_subdev *sd, unsigned char reg,
				  unsigned char *value)
{
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	struct i2c_msg msg[2] = {
		[0] = {
			.addr = client->addr,
			.flags = 0,
			.len = 1,
			.buf = &reg,
		},
		[1] = {
			.addr = client->addr,
			.flags = I2C_M_RD,
			.len = 1,
			.buf = value,
		}};
	int ret;
	ret = private_i2c_transfer(client->adapter, msg, 2);
	if (ret > 0)
		ret = 0;

	return ret;
}

int sc630ai_write(struct tx_isp_subdev *sd, unsigned char reg,
				   unsigned char value)
{
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	unsigned char buf[2] = {reg, value};
	struct i2c_msg msg = {
		.addr = client->addr,
		.flags = 0,
		.len = 2,
		.buf = buf,
	};
	int ret;
	ret = private_i2c_transfer(client->adapter, &msg, 1);
	if (ret > 0)
		ret = 0;

	return ret;
}

#if 0
static int sc630ai_read_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	unsigned char val;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = sc630ai_read(sd, vals->reg_num, &val);
			/* printk("{0x%x, 0x%x}\n", vals->reg_num, val); */
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif

static int sc630ai_write_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = sc630ai_write(sd, vals->reg_num, vals->value);
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif /* SENSOR_I2C_REG_8BIT */

#ifdef SENSOR_I2C_REG_16BIT

int sc630ai_read(struct tx_isp_subdev *sd, uint16_t reg,
				  unsigned char *value)
{
	int ret;
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	uint8_t buf[2] = {(reg >> 8) & 0xff, reg & 0xff};
	struct i2c_msg msg[2] = {
		[0] = {
			.addr = client->addr,
			.flags = 0,
			.len = 2,
			.buf = buf,
		},
		[1] = {
			.addr = client->addr,
			.flags = I2C_M_RD,
			.len = 1,
			.buf = value,
		}};

	ret = private_i2c_transfer(client->adapter, msg, 2);
	if (ret > 0)
		ret = 0;

	return ret;
}

int sc630ai_write(struct tx_isp_subdev *sd, uint16_t reg,
				   unsigned char value)
{
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	uint8_t buf[3] = {(reg >> 8) & 0xff, reg & 0xff, value};
	struct i2c_msg msg = {
		.addr = client->addr,
		.flags = 0,
		.len = 3,
		.buf = buf,
	};
	int ret;
	ret = private_i2c_transfer(client->adapter, &msg, 1);
	if (ret > 0)
		ret = 0;

	return ret;
}

#if 0
static int sc630ai_read_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	unsigned char val;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = sc630ai_read(sd, vals->reg_num, &val);
			if (ret < 0)
				return ret;
		}
		vals++;
	}
	return 0;
}
#endif

static int sc630ai_write_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = sc630ai_write(sd, vals->reg_num, vals->value);
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif /* SENSOR_I2C_REG_16BIT */

static const char *sc630ai_get_divisible_clk_name(struct device *dev, int mclk)
{
	const char *clk_names[] = {"sclka", "mpll", "vpll"};
	struct clk *clk;
	unsigned long rate;
	int i;

	for (i = 0; i < sizeof(clk_names) / sizeof(clk_names[0]); i++) {
		clk = devm_clk_get(dev, clk_names[i]);
		if (IS_ERR(clk))
			continue;

		rate = clk_get_rate(clk);
		if (((rate / 1000) % (mclk / 1000)) == 0)
			return clk_names[i];
	}

	return NULL;
}

static int sc630ai_clk_set(struct tx_isp_subdev *sd, struct clk *sclka, int mclk)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	const char *parent_name = NULL;
	struct clk *parent = NULL;
	unsigned long rate;
	int ret = ISP_SUCCESS;

	rate = clk_get_rate(sensor->mclk);
	if (((rate / 1000) % (mclk / 1000)) != 0) {
		parent_name = sc630ai_get_divisible_clk_name(&client->dev, mclk);
		if (parent_name) {
			parent = devm_clk_get(&client->dev, parent_name);
			if (IS_ERR(parent)) {
				ret = -1;
				goto error;
			}

			ret = clk_set_parent(sclka, parent);
			if (ret)
				goto error;
		} else {
			parent = devm_clk_get(&client->dev, SEN_TCLK);
			if (IS_ERR(parent)) {
				pr_err("get sclka failed\n");
				ret = -1;
				goto error;
			}

			ret = clk_set_parent(sclka, parent);
			if (ret)
				goto error;

			switch (mclk) {
			case 24000000:
			case 27000000:
				clk_set_rate(parent, 1080000000);
				break;
			case 37125000:
				clk_set_rate(parent, 891000000);
				break;
			default:
				ret = -1;
				goto error;
			}
		}
	} else {
		if ((mclk != 24000000) && (mclk != 27000000) && (mclk != 37125000)) {
			ret = -1;
			goto error;
		}
	}

#ifndef ZRT_SENSOR_WITHOUT_INIT
	clk_set_rate(sensor->mclk, mclk);
	clk_prepare_enable(sensor->mclk);
#endif /* ZRT_SENSOR_WITHOUT_INIT */


error:
	return ret;
}

static int sc630ai_attr_set(struct tx_isp_subdev *sd, struct tx_isp_sensor_win_setting *wise)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	int ret = ISP_SUCCESS;

	sensor->video.vi_max_width = wsize->width;
	sensor->video.vi_max_height = wsize->height;

	sensor->video.mbus.width = wsize->width;
	sensor->video.mbus.height = wsize->height;
	sensor->video.mbus.field = TISP_FIELD_NONE;
	sensor->video.mbus.colorspace = wsize->colorspace;

	sensor->video.fps.min = SENSOR_OUTPUT_MIN_FPS << 16 | 1;

#ifdef SENSOR_WDR_2_FRAME
	sensor->video.wdr = 1;
#else
	sensor->video.wdr = 0;
#endif

	return ret;
}

static unsigned int sc630ai_calc_max_integration_time(unsigned int vts, int default_boot)
{
	if (default_boot == 1){
		if (vts > 16)
			return (vts >> 1) - 6;
	}
	return vts - 6;
}

static int sc630ai_setting_select(struct tx_isp_subdev *sd, int deboot)
{
	int ret = ISP_SUCCESS;

	switch (deboot) {
		case 0:
			wsize = &sc630ai_win_sizes[0];
			sc630ai_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
			sc630ai_attr.again.value = 1024;
			sc630ai_attr.again.max = 89570;
			sc630ai_attr.again.min = 1024;
			sc630ai_attr.again.apply_delay = 2;
			sc630ai_attr.dgain.value = 1024;
			sc630ai_attr.dgain.max = 1024;
			sc630ai_attr.dgain.min = 1024;
			sc630ai_attr.integration_time.value = 0x0a2;
			sc630ai_attr.integration_time.max =
				sc630ai_calc_max_integration_time(SENSOR_VTS_LINEAR, 0);
			sc630ai_attr.integration_time.min = 2;
			sc630ai_attr.integration_time.apply_delay = 2;
			sc630ai_attr.total_width = SENSOR_HTS_LINEAR;
			sc630ai_attr.total_height = SENSOR_VTS_LINEAR;
			sc630ai_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;
			memcpy((void *)(&(sc630ai_attr.mipi)), (void *)(&sc630ai_mipi_linear), sizeof(sc630ai_attr.mipi));
			break;
		case 1:
			wsize = &sc630ai_win_sizes[1];
			sc630ai_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
			sc630ai_attr.again.value = 1024;
			sc630ai_attr.again.max = 16221;
			sc630ai_attr.again.min = 1024;
			sc630ai_attr.again.apply_delay = 2;
			sc630ai_attr.dgain.value = 1024;
			sc630ai_attr.dgain.max = 1024;
			sc630ai_attr.dgain.min = 1024;
			sc630ai_attr.integration_time.value = 0x0a2;
			sc630ai_attr.integration_time.max =
				sc630ai_calc_max_integration_time(SENSOR_VTS_HDR, 1);
			sc630ai_attr.integration_time.min = 2;
			sc630ai_attr.integration_time.apply_delay = 2;
			sc630ai_attr.total_width = SENSOR_HTS_HDR;
			sc630ai_attr.total_height = SENSOR_VTS_HDR;
			sc630ai_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;
			memcpy((void *)(&(sc630ai_attr.mipi)), (void *)(&sc630ai_mipi_hdr), sizeof(sc630ai_attr.mipi));
			break;
		default:
			ISP_ERROR("Have no this Setting Source!!!\n");
			break;
	}

	return ret;
}

static int sc630ai_attr_check(struct tx_isp_subdev *sd)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	struct clk *sclka;
	int ret = ISP_SUCCESS;

	sc630ai_setting_select(sd, info->default_boot);

	switch (info->video_interface) {
		case TISP_SENSOR_VI_MIPI_CSI0:
			sc630ai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
			sc630ai_attr.mipi.index = 0;
			break;
		case TISP_SENSOR_VI_MIPI_CSI1:
			sc630ai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
			sc630ai_attr.mipi.index = 1;
			break;
		case TISP_SENSOR_VI_DVP:
			sc630ai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
			break;
		default:
			ISP_ERROR("Have no this interface!!!\n");
	}

	if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
		switch (info->mclk) {
			case TISP_SENSOR_MCLK0:
				sclka = devm_clk_get(&client->dev, SEN_MCLK);
				sensor->mclk = devm_clk_get(&client->dev, SEN_BCLK);
				set_sensor_mclk_function(0);
				break;
			case TISP_SENSOR_MCLK1:
				sclka = devm_clk_get(&client->dev, SEN_MCLK);
				sensor->mclk = devm_clk_get(&client->dev, SEN_BCLK);
				set_sensor_mclk_function(1);
				break;
			default:
				ISP_ERROR("Have no this MCLK Source!!!\n");
		}

		if (IS_ERR(sensor->mclk)) {
			ISP_ERROR("Cannot get sensor input clock cgu_cim\n");
			goto err_get_mclk;
		}

		ret = sc630ai_clk_set(sd, sclka, SENSOR_MCLK);
		if (ret) {
			ISP_ERROR("MCLK configuration failed!!!\n");
		}
	}

	sensor->video.attr->fsync_attr.call_times = 1;
	sensor->video.mbus.code = wsize->mbus_code;
	sensor->video.fps.value = wsize->fps;
	sensor->video.fps.max = wsize->fps;
	sensor->video.fps.apply_delay = 1;
	sc630ai_attr_set(sd, wsize);
	sensor->priv = wsize;

	return 0;

err_get_mclk:
	return -1;
}

static int sc630ai_detect(struct tx_isp_subdev *sd, unsigned int *ident)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	unsigned char flag0 = 0;
	unsigned char flag1 = 0;
	unsigned char high = 0;
	unsigned char low = 0;
	int ret;

	if (info->default_boot == 1) {
		ret = sc630ai_read(sd, SENSOR_FLAG_BOOT1_REG, &flag0);
		pr_debug("-----%s: %d ret = %d, boot1 flag = 0x%02x\n", __func__, __LINE__, ret, flag0);
		if (ret < 0)
			return ret;
		if ((flag0 & SENSOR_FLAG_BOOT1_MASK) != SENSOR_FLAG_BOOT1_DATA)
			return -ENODEV;
	} else {
		ret = sc630ai_read(sd, SENSOR_FLAG_REG, &flag0);
		pr_debug("-----%s: %d ret = %d, flag0 = 0x%02x\n", __func__, __LINE__, ret, flag0);
		if (ret < 0)
			return ret;
		if ((flag0 & SENSOR_FLAG_MASK) != SENSOR_FLAG_DATA)
			return -ENODEV;

		ret = sc630ai_read(sd, SENSOR_FLAG1_REG, &flag1);
		pr_debug("-----%s: %d ret = %d, flag1 = 0x%02x\n", __func__, __LINE__, ret, flag1);
		if (ret < 0)
			return ret;
		if ((flag1 & SENSOR_FLAG1_MASK) != SENSOR_FLAG1_DATA)
			return -ENODEV;
	}

	ret = sc630ai_read(sd, 0x3107, &high);
	if (ret < 0)
		high = 0;
	ret = sc630ai_read(sd, 0x3108, &low);
	if (ret < 0)
		low = 0;

	*ident = (high << 8) | low;
	pr_debug("-----%s: %d chip id = 0x%04x\n", __func__, __LINE__, *ident);
	if ((high != SENSOR_CHIP_ID_H) || (low != SENSOR_CHIP_ID_L)) {
		ISP_WARNING("sc630ai flags matched but chip id is 0x%04x; keeping ini-based detect.\n", *ident);
	}

	return 0;
}

static int sc630ai_g_chip_ident(struct tx_isp_subdev *sd,
								 struct tx_isp_chip_ident *chip)
{
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	unsigned int ident = 0;
	int ret = ISP_SUCCESS;

	sc630ai_attr_check(sd);
#ifndef ZRT_SENSOR_WITHOUT_INIT
	if (info->rst_gpio != -1) {
		ret = private_gpio_request(info->rst_gpio, "sc630ai_reset");
		if (!ret) {
			#if defined(CONFIG_PLATFORM_PRJ009_ATLAS) || defined(CONFIG_DT_ATLAS_PRJ009) || defined(CONFIG_DT_PRJ009_ATLAS)
			private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_LOW);
			private_msleep(5);
			private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_HIGH);
			private_msleep(5);
			private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_LOW);
			private_msleep(5);
			#else
			private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_HIGH);
			private_msleep(5);
			private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_LOW);
			private_msleep(5);
			private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_HIGH);
			private_msleep(5);
			#endif
		} else {
			ISP_ERROR("gpio requrest fail %d\n", info->rst_gpio);
		}
	}
	if (info->pwdn_gpio != -1) {
		ret = private_gpio_request(info->pwdn_gpio, "sc630ai_pwdn");
		if (!ret) {
			private_gpio_direction_output(info->pwdn_gpio, 0);
			private_msleep(5);
			private_gpio_direction_output(info->pwdn_gpio, 1);
			private_msleep(5);
		} else {
			ISP_ERROR("gpio requrest fail %d\n", info->pwdn_gpio);
		}
	}
#endif /* ZRT_SENSOR_WITHOUT_INIT */
	ret = sc630ai_detect(sd, &ident);
	if (ret) {
		ISP_ERROR("chip found @ 0x%x (%s) is not an sc630ai chip.\n",
				  client->addr, client->adapter->name);
		return ret;
	}

	ISP_WARNING("===================================================\n");
	ISP_WARNING("Template version is %s\n", TVERSION);
	ISP_WARNING("Sensor driver version is %s\n", SENSOR_VERSION);
	ISP_WARNING("Sensor name is %s\n", sc630ai_attr.name);
	ISP_WARNING("Sensor chip found @ 0x%02x (%s)\n", client->addr, client->adapter->name);
	ISP_WARNING("Sensor video interface is %d\n", info->video_interface);
	ISP_WARNING("Sensor default boot is [%d-->%dx%d@(%d/%d)fps]\n",
				info->default_boot, wsize->width, wsize->height, wsize->fps >> 16, wsize->fps & 0xffff);
	ISP_WARNING("===================================================\n");

	if (chip) {
		memcpy(chip->name, "sc630ai", sizeof("sc630ai"));
		chip->ident = ident;
		chip->revision = SENSOR_VERSION;
	}

	if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
#ifndef ZRT_SENSOR_WITHOUT_INIT
		ret = sc630ai_write_array(sd, wsize->regs);
		if (ret)
			return ret;
#endif /* ZRT_SENSOR_WITHOUT_INIT */
		sensor->video.state = TX_ISP_MODULE_INFO_INIT;
	}

	return 0;
}

static int __maybe_unused sc630ai_reset(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	return 0;
}

static int __maybe_unused sc630ai_init(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	int ret = ISP_SUCCESS;

	if (!init->enable) {
		sensor->video.state = TX_ISP_MODULE_INFO_DEINIT;
		return ISP_SUCCESS;
	} else {
		sensor->video.mbus.code = wsize->mbus_code;
		sensor->video.fps.value = wsize->fps;
		sensor->video.fps.max = wsize->fps;
		sensor->video.fps.apply_delay = 1;
		ret = sc630ai_attr_set(sd, wsize);
		sensor->video.state = TX_ISP_MODULE_INFO_DEINIT;
	}

	return ret;
}

static int sc630ai_g_register(struct tx_isp_subdev *sd, struct tx_isp_dbg_register *reg)
{
	unsigned char val = 0;
	int len = 0;
	int ret = ISP_SUCCESS;

	len = strlen(sd->chip.name);
	if (len && strncmp(sd->chip.name, reg->name, len)) {
		return -EINVAL;
	}
	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;
	ret = sc630ai_read(sd, reg->reg & 0xffff, &val);
	reg->val = val;
	reg->size = 2;

	return ret;
}

static int sc630ai_s_register(struct tx_isp_subdev *sd, const struct tx_isp_dbg_register *reg)
{
	int len = 0;

	len = strlen(sd->chip.name);
	if (len && strncmp(sd->chip.name, reg->name, len)) {
		return -EINVAL;
	}
	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;
	sc630ai_write(sd, reg->reg & 0xffff, reg->val & 0xff);

	return 0;
}

static int sc630ai_s_stream(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	int ret = ISP_SUCCESS;

	if (init->enable) {
		if (sensor->video.state == TX_ISP_MODULE_INFO_INIT) {
			ret = sc630ai_write_array(sd, sc630ai_stream_on_mipi);
			sensor->video.state = TX_ISP_MODULE_INFO_BUSY;
			pr_debug("sc630ai stream on\n");
		}

	} else {
		if (sensor->video.state > TX_ISP_MODULE_INFO_SLAKE) {
			ret = sc630ai_write_array(sd, sc630ai_stream_off_mipi);
			sensor->video.state = TX_ISP_MODULE_INFO_INIT;
			pr_debug("sc630ai stream off\n");
		}
	}

	return ret;
}


static unsigned int sc630ai_again_value_to_gain(unsigned int value)
{
#ifdef SENSOR_AGAIN_TABLE
	int i;
	unsigned int last_gain = sc630ai_again_lut[0].gain;
	int lut_size = sizeof(sc630ai_again_lut) / sizeof(sc630ai_again_lut[0]);

	for (i = 0; i < lut_size; i++) {
		if (value == sc630ai_again_lut[i].value)
			return sc630ai_again_lut[i].gain;
		if (value < sc630ai_again_lut[i].value)
			return last_gain;
		last_gain = sc630ai_again_lut[i].gain;
	}

	return last_gain;
#else
	return value;
#endif /* SENSOR_AGAIN_TABLE */
}

static int sc630ai_set_analog_gain_regs(struct tx_isp_subdev *sd, int value)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	unsigned int gain = sc630ai_again_value_to_gain(value);
	int ret = ISP_SUCCESS;

	/* Common SC630AI analog gain registers. */
	ret += sc630ai_write(sd, 0x3e08, (unsigned char)((value >> 8) & 0xff));
	ret += sc630ai_write(sd, 0x3e09, (unsigned char)(value & 0xff));

	if (info->default_boot != 1)
		return ret;

	ret += sc630ai_write(sd, 0x3e82, (unsigned char)((value >> 8) & 0xff));
	ret += sc630ai_write(sd, 0x3e83, (unsigned char)(value & 0xff));
	ret += sc630ai_write(sd, 0x3e03, 0x0b);

	/* boot1 PG/HDR combine gain tuning from the user ini gain sections. */
	if (gain < 2048) {
		ret += sc630ai_write(sd, 0x363a, 0x04);
		ret += sc630ai_write(sd, 0x3728, 0xaf);
		ret += sc630ai_write(sd, 0x363e, 0x18);
	} else if (gain < 4096) {
		ret += sc630ai_write(sd, 0x363a, 0x09);
		ret += sc630ai_write(sd, 0x3728, 0xaf);
		ret += sc630ai_write(sd, 0x363e, 0x1a);
	} else if (gain < 8192) {
		ret += sc630ai_write(sd, 0x363a, 0x12);
		ret += sc630ai_write(sd, 0x3728, 0xaf);
		ret += sc630ai_write(sd, 0x363e, 0x1a);
	} else {
		ret += sc630ai_write(sd, 0x363a, 0x20);
		ret += sc630ai_write(sd, 0x3728, 0xaf);
		ret += sc630ai_write(sd, 0x363e, 0x1a);
	}

	return ret;
}

#ifndef SENSOR_TEST
#ifdef SENSOR_EXPO
static int sc630ai_set_expo(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;
	int it = value & 0xffff;
	int again = (value & 0xffff0000) >> 16;

	if (it < sc630ai_attr.integration_time.min)
		it = sc630ai_attr.integration_time.min;
	else if (it > sc630ai_attr.integration_time.max)
		it = sc630ai_attr.integration_time.max;

	ret += sc630ai_write(sd, 0x3e00, (unsigned char)((it >> 12) & 0xf));
	ret += sc630ai_write(sd, 0x3e01, (unsigned char)((it >> 4) & 0xff));
	ret += sc630ai_write(sd, 0x3e02, (unsigned char)((it & 0xf) << 4));

	ret += sc630ai_set_analog_gain_regs(sd, again);

	return ret;
}
#else
static int sc630ai_set_integration_time(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	if (value < sc630ai_attr.integration_time.min)
		value = sc630ai_attr.integration_time.min;
	else if (value > sc630ai_attr.integration_time.max)
		value = sc630ai_attr.integration_time.max;

	ret += sc630ai_write(sd, 0x3e00, (unsigned char)((value >> 12) & 0xf));
	ret += sc630ai_write(sd, 0x3e01, (unsigned char)((value >> 4) & 0xff));
	ret += sc630ai_write(sd, 0x3e02, (unsigned char)((value & 0xf) << 4));

	return ret;
}

static int sc630ai_set_analog_gain(struct tx_isp_subdev *sd, int value)
{
	return sc630ai_set_analog_gain_regs(sd, value);
}
#endif /* SENSOR_EXPO */

static int sc630ai_set_digital_gain(struct tx_isp_subdev *sd, int value)
{
	return 0;
}

static int sc630ai_get_black_pedestal(struct tx_isp_subdev *sd, int value)
{
	return 0;
}

static int sc630ai_set_mode(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	if (wsize) {
		ret = sc630ai_attr_set(sd, wsize);
	}

	return ret;
}

static int sc630ai_set_fps(struct tx_isp_subdev *sd, int fps)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	unsigned int sclk = 0;
	unsigned int hts = 0;
	unsigned int vts = 0;
	unsigned char val = 0;
	unsigned int newformat = 0; // the format is 24.8
	unsigned int max_fps = 0;
	int ret = ISP_SUCCESS;

	switch (info->default_boot) {
		case 0:
			sclk = SENSOR_SCLK_LINEAR; /**< HTS * VTS * FPS */
			max_fps = SENSOR_MAX_FPS_LINEAR;
			break;
		case 1:
			sclk = SENSOR_SCLK_HDR; /**< HTS * VTS * FPS */
			max_fps = SENSOR_MAX_FPS_HDR;
			break;
		default:
			ret = -1;
			ISP_ERROR("Now we do not support this framerate!!!\n");
	}

	newformat = (((fps >> 16) / (fps & 0xffff)) << 8) + ((((fps >> 16) % (fps & 0xffff)) << 8) / (fps & 0xffff));
	if (newformat > (max_fps << 8) || newformat < (SENSOR_OUTPUT_MIN_FPS << 8)) {
		ISP_ERROR("warn: fps(%d/%d) no in range\n", fps >> 16, fps & 0xffff);
		return -1;
	}

	val = 0;
	ret += sc630ai_read(sd, 0x320c, &val);
	hts = val << 8;
	val = 0;
	ret += sc630ai_read(sd, 0x320d, &val);
	hts |= val;
	if (0 != ret) {
		ISP_ERROR("err: sc630ai read err\n");
		return ret;
	}

	vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

	sc630ai_write(sd, 0x320f, (unsigned char)(vts & 0xff));
	sc630ai_write(sd, 0x320e, (unsigned char)(vts >> 8));

	if (0 != ret) {
		ISP_ERROR("err: sc630ai_write err\n");
		return ret;
	}

	sensor->video.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
	/* Linear mode */
	sensor->video.attr->total_height = vts;
	sensor->video.attr->integration_time.max =
		sc630ai_calc_max_integration_time(vts, info->default_boot);
#else
	/* WDR mode */
	switch (info->default_boot) {
		case 0:
			sensor->video.attr->total_height = vts;
			sensor->video.attr->integration_time.max = vts - xx;
			break;
		case 1:
			sensor->video.attr->total_height = vts;
			sensor->video.attr->integration_time.max = vts - xx;
			sensor->video.attr->integration_time_short.max = vts - xx;
			break;
		default:
			ret = -1;
			ISP_ERROR("Now we do not support this framerate!!!\n");
	}
#endif /* SENSOR_WDR_2_FRAME */

	return ret;
}

static int sc630ai_set_hvflip(struct tx_isp_subdev *sd, void *arg)
{
#ifdef SENSOR_MIR_FLIP
	struct tx_isp_hvflip_par *par = (struct tx_isp_hvflip_par *)arg;
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
	int ret = ISP_SUCCESS;
	unsigned int mbus_code = wsize->mbus_code;
	unsigned char val = 0;

	par->drop_frame = 0;
	par->reset = 0;

	/* 2'b01:mirror,2'b10:filp */
	ret = sc630ai_read(sd, 0x3221, &val);
	switch (par->hvflip) {
		case TX_ISP_SENSOR_HVFLIP_NOMAL:
			val &= 0x99;
			break;
		case TX_ISP_SENSOR_HVFLIP_HFLIP:
			val = ((val & 0x99) | 0x06);
			break;
		case TX_ISP_SENSOR_HVFLIP_VFLIP:
			val = ((val & 0x99) | 0x60);
			break;
		case TX_ISP_SENSOR_HVFLIP_HVFLIP:
			val |= 0x66;
			break;
	}
	ret += sc630ai_write(sd, 0x3221, val);

	/* Sensor翻转时要确认Bayer阵列是否跟着变化；本Sensor只翻转寄存器，不需要切Bayer格式。 */
	sensor->video.hvflip_mode = par->hvflip;
	if (ret == ISP_SUCCESS) {
		sensor->video.mbus.code = mbus_code;
		sensor->video.mbus_change = 0;
	}

	return ret;
#else
	return -1;
#endif /* SENSOR_MIR_FLIP */
}

#ifdef SENSOR_WDR_2_FRAME
#ifdef SENSOR_EXPO
static int sc630ai_set_expo_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}
#else
static int sc630ai_set_analog_gain_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}

static int sc630ai_set_integration_time_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}
#endif /* SENSOR_EXPO */

static int sc630ai_set_wdr_stop(struct tx_isp_subdev *sd, void *arg)
{
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	struct tx_isp_wdr_par *par = (struct tx_isp_wdr_par *)arg;
	int ret = ISP_SUCCESS;

	ret = sc630ai_write_array(sd, sc630ai_stream_off_mipi);
	if (par->wdr_en == 1) {
		if (par->boot == -1) {
			info->default_boot = 1;
		}
		sc630ai_setting_select(sd, 1);
		sc630ai_attr_set(sd, wsize);
	} else if (par->wdr_en == 0) {
		if (par->boot == -1) {
			info->default_boot = 0;
		}
		sc630ai_setting_select(sd, 0);
		sc630ai_attr_set(sd, wsize);
	} else {
		ISP_ERROR("Can not support this data type!!!");
		return -1;
	}

	return 0;
}

static int sc630ai_set_wdr(struct tx_isp_subdev *sd, void *arg)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_wdr_par *par = (struct tx_isp_wdr_par *)arg;
	struct tx_isp_sensor_register_info *info = &sensor->info;
	int ret = ISP_SUCCESS;

	#if defined(CONFIG_PLATFORM_PRJ009_ATLAS) || defined(CONFIG_DT_ATLAS_PRJ009) || defined(CONFIG_DT_PRJ009_ATLAS)
	private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_HIGH);
	private_msleep(1);
	private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_LOW);
	private_msleep(1);
	#else
	private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_LOW);
	private_msleep(1);
	private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_HIGH);
	private_msleep(1);
	#endif

	ret = sc630ai_write_array(sd, wsize->regs);
	ret = sc630ai_write_array(sd, sc630ai_stream_on_mipi);

	return 0;
}
#endif /* SENSOR_WDR_2_FRAME */

static int sc630ai_pm_s_stream_ctrl(struct tx_isp_subdev *sd, void *arg)
{
	int ret = ISP_SUCCESS;
	IMPISPUserCtl *data = (IMPISPUserCtl *)arg;
	if (data->cmd == TX_SENSOR_PM_RESUME) {
		ret = sc630ai_write_array(sd, sc630ai_stream_on_mipi);
		if (ret != 0) {
			printk("%s streamon failed\n", sc630ai_attr.name);
			return ret;
		}
		printk("%s TX_SENSOR_PM_RESUME\n", sc630ai_attr.name);
	} else if (data->cmd == TX_SENSOR_PM_SUSPEND) {
		ret = sc630ai_write_array(sd, sc630ai_stream_off_mipi);
		if (ret < 0) {
			printk("\n TX_SENSOR_PM_SUSPEND error !!!\n");
			return ret;
		}
		printk("%s TX_SENSOR_PM_SUSPEND.\n", sc630ai_attr.name);
	} else if (data->cmd == TX_SENSOR_PM_PREPARE) {
		printk("%s TX_SENSOR_PM_PREPARE.\n", sc630ai_attr.name);
	} else if (data->cmd == TX_SENSOR_PM_COMPLETE) {
		printk("%s TX_SENSOR_PM_COMPLETE.\n", sc630ai_attr.name);

	} else if (data->cmd == TX_SENSOR_PM_STREAMON) {
		ret = sc630ai_write_array(sd, sc630ai_stream_on_mipi);
		if (ret < 0) {
			printk("\n TX_SENSOR_PM_STREAMON error !!!\n");
			return ret;
		}
		printk("%s TX_SENSOR_PM_STREAMON.\n", sc630ai_attr.name);
	} else if (data->cmd == TX_SENSOR_PM_STREAMOFF) {
		ret = sc630ai_write_array(sd, sc630ai_stream_off_mipi);
		if (ret < 0) {
			printk("\n [%s %d] TX_SENSOR_PM_STREAMOFF error !!!\n", __func__, __LINE__);
			return ret;
		}
		printk("%s TX_SENSOR_PM_STREAMOFF.\n", sc630ai_attr.name);
	} else {
		printk("[%s]Don't Support this function.\n", __func__);
		return -EINVAL;
	}

	return ret;
}

static int sc630ai_subdev_sensor_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
{
	long ret = 0;
	struct tx_isp_cmd_argdata *sensor_val = arg;

	if (IS_ERR_OR_NULL(sd)) {
		ISP_ERROR("[%d]The pointer is invalid!\n", __LINE__);
		return -EINVAL;
	}

	switch (cmd) {
#ifdef SENSOR_EXPO
		case TX_ISP_IOCTL_SENSOR_EXPO:
			if (arg)
				ret = sc630ai_set_expo(sd, sensor_val->value);
			break;
#else
		case TX_ISP_IOCTL_SENSOR_INT_TIME:
			if (arg)
				ret = sc630ai_set_integration_time(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_AGAIN:
			if (arg)
				ret = sc630ai_set_analog_gain(sd, sensor_val->value);
			break;
#endif /* SENSOR_EXPO */
		case TX_ISP_IOCTL_SENSOR_DGAIN:
			if (arg)
				ret = sc630ai_set_digital_gain(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_BLACK_LEVEL:
			if (arg)
				ret = sc630ai_get_black_pedestal(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_RESIZE:
			if (arg)
				ret = sc630ai_set_mode(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_PREPARE_CHANGE:
			if (arg)
				ret = sc630ai_write_array(sd, sc630ai_stream_off_mipi);
			break;
		case TX_ISP_IOCTL_SENSOR_FINISH_CHANGE:
			if (arg)
				ret = sc630ai_write_array(sd, sc630ai_stream_on_mipi);
			break;
		case TX_ISP_IOCTL_SENSOR_FPS:
			if (arg)
				ret = sc630ai_set_fps(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_HVFLIP:
			if (arg)
				ret = sc630ai_set_hvflip(sd, (void *)sensor_val->value);
			break;
		case TX_ISP_IOCTL_PM_S_STREAM_CTRL:
			if (arg)
				ret = sc630ai_pm_s_stream_ctrl(sd, arg);
			break;
#ifdef SENSOR_WDR_2_FRAME
#ifdef SENSOR_EXPO
		case TX_ISP_IOCTL_SENSOR_EXPO_SHORT:
			if (arg)
				ret = sc630ai_set_expo_short(sd, sensor_val->value);
			break;
#else
		case TX_ISP_IOCTL_SENSOR_INT_TIME_SHORT:
			if (arg)
				ret = sc630ai_set_integration_time_short(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_AGAIN_SHORT:
			if (arg)
				ret = sc630ai_set_analog_gain_short(sd, sensor_val->value);
			break;
#endif /* SENSOR_EXPO */
		case TX_ISP_IOCTL_SENSOR_WDR:
			if (arg)
				ret = sc630ai_set_wdr(sd, (void *)sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_WDR_STOP:
			if (arg)
				ret = sc630ai_set_wdr_stop(sd, (void *)sensor_val->value);
			break;
#endif /* SENSOR_WDR_2_FRAME */
		default:
			break;
	}

	return ret;
}

static int sc630ai_fsync(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *sync)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;

	if (1 == (sync->enable & 0x1)) {
		if (info->default_boot == 0) {
			if (1 == sensor_mode) {
				printk("sc630ai mode is master !!!\n");
				sc630ai_write(sd, 0x300a, 0x24);
				sc630ai_write(sd, 0x3032, 0xa0);
			}
		}
	}

	return 0;
}

static int sc630ai_subdev_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
{
	long ret = 0;

	if (IS_ERR_OR_NULL(sd)) {
		ISP_ERROR("[%d]The pointer is invalid!\n", __LINE__);
		return -EINVAL;
	}

	switch (cmd) {
		case TX_ISP_IOCTL_SENSOR_REGISTER:
			if (arg)
				ret = sc630ai_g_chip_ident(sd, (struct tx_isp_chip_ident *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_G_REGISTER:
			if (arg)
				ret = sc630ai_g_register(sd, (struct tx_isp_dbg_register *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_S_REGISTER:
			if (arg)
				ret = sc630ai_s_register(sd, (const struct tx_isp_dbg_register *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_STREAM:
			if (arg)
				ret = sc630ai_s_stream(sd, (struct tx_isp_cmd_argdata *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_RELEASE:
			sd_to_sensor_device(sd)->video.state = TX_ISP_MODULE_INFO_DEINIT;
			break;
		case TX_ISP_IOCTL_FRAME_SYNC_MODE:
			if (arg) {
				ret = sc630ai_fsync(sd, (struct tx_isp_cmd_argdata *)arg);
			}
			break;
		default:
			ret = sc630ai_subdev_sensor_ioctl(sd, cmd, arg);
			break;
	}

	return ret;
}
#endif /* SENSOR_TEST */

static int sc630ai_probe(struct i2c_client *client,
						  const struct i2c_device_id *id)
{
	struct tx_isp_subdev *sd;
	struct tx_isp_sensor *sensor;

	sensor = (struct tx_isp_sensor *)kzalloc(sizeof(*sensor), GFP_KERNEL);
	if (!sensor) {
		ISP_ERROR("Failed to allocate sensor subdev.\n");
		return -ENOMEM;
	}
	memset(sensor, 0, sizeof(*sensor));
	sd = &sensor->sd;

#ifdef SENSOR_MIR_FLIP
	sensor->video.hvflip_mode = TX_ISP_SENSOR_HVFLIP_NOMAL;
#endif /* SENSOR_MIR_FLIP */
	sensor->video.attr = &sc630ai_attr;
	sensor->video.state = TX_ISP_MODULE_INFO_SLAKE;
	sensor->dev = &client->dev;
#ifndef SENSOR_TEST
	sd->ioctl = sc630ai_subdev_ioctl;
#endif /* SENSOR_TEST */
	tx_isp_set_subdevdata(sd, client);
	tx_isp_set_subdev_hostdata(sd, sensor);
	private_i2c_set_clientdata(client, sd);
#ifdef ZRT_SENSOR_WITHOUT_INIT
	if (zrt_sensor == 1) {
		zrt_sensor = 0;
		sensor->video.state = TX_ISP_MODULE_INFO_INIT;
	}
#endif /* ZRT_SENSOR_WITHOUT_INIT */

	pr_debug("probe ok ------->sc630ai\n");

	return 0;
}

static int sc630ai_remove(struct i2c_client *client)
{
	struct tx_isp_subdev *sd = private_i2c_get_clientdata(client);
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;

	if (info->rst_gpio != -1)
		private_gpio_free(info->rst_gpio);
	if (info->pwdn_gpio != -1)
		private_gpio_free(info->pwdn_gpio);

	clk_disable_unprepare(sensor->mclk);
#ifndef SENSOR_TEST
	sd->ioctl = NULL;
#endif /* SENSOR_TEST */

	kfree(sensor);

	return 0;
}

static const struct i2c_device_id sc630ai_id[] = {
	{"sc630ai", 0},
	{}};
#ifndef CONFIG_ZERATUL
MODULE_DEVICE_TABLE(i2c, sc630ai_id);
#endif /* CONFIG_ZERATUL */

static struct i2c_driver sc630ai_driver = {
	.driver = {
#ifdef CONFIG_ZERATUL
		.owner = NULL,
#else
		.owner = THIS_MODULE,
#endif /* CONFIG_ZERATUL */
		.name = "sc630ai",
	},
	.probe = sc630ai_probe,
	.remove = sc630ai_remove,
	.id_table = sc630ai_id,
};

#ifndef CONFIG_ZERATUL
static __init int init_sc630ai(void)
{
	return private_i2c_add_driver(&sc630ai_driver);
}

static __exit void exit_sc630ai(void)
{
	private_i2c_del_driver(&sc630ai_driver);
}

module_init(init_sc630ai);
module_exit(exit_sc630ai);
#endif /* CONFIG_ZERATUL */

#ifdef CONFIG_ZERATUL
static int init_first_sc630ai(void)
{
	zrt_sensor = 1;
	return private_i2c_add_driver(&sc630ai_driver);
}

static void exit_first_sc630ai(void)
{
	private_i2c_del_driver(&sc630ai_driver);
}

struct tx_isp_sensor_fast_attr sensor0 = {
	.name = "sc630ai",
	.i2c_addr = 0x36,
	.width = 2560,
	.height = 2560,
#ifdef SENSOR_WDR_2_FRAME
	.wdr = 1,
#else
	.wdr = 0,
#endif /* SENSOR_WDR_2_FRAME */
	.init_sensor = init_first_sc630ai,
	.exit_sensor = exit_first_sc630ai};
#endif /* CONFIG_ZERATUL */

MODULE_DESCRIPTION("A low-level driver for sc630ai sensor");
MODULE_LICENSE("GPL");
