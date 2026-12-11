/*
 * imx362.c
 *
 * Copyright (C) 2024 Ingenic Semiconductor Co., Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * @Settings:
 * sboot        resolution      fps       interface     mode    raw     max_fps		dvdd
 *  0           3840*2160       30        mipi_2lane    linear  10        30
 *  1           1920*1080       60        mipi_2lane    linear  10        60
 *  2           3840*2160       30        mipi_4lane    linear  10        30
 *  3           2560*1440       30        mipi_4lane    linear  10        30
 * 
 * @I2C addr:0x30, 0x32
 *
 * @FSync:none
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

#define SENSOR_VERSION "H20260116a"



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
/* #define SENSOR_HCG */
// #define SENSOR_HCG_SHORT

#define SENSOR_CHIP_ID_H (0x03)
#define SENSOR_CHIP_ID_L (0x63)
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MCLK 24000000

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

struct tx_isp_sensor_attribute imx362_attr;

/*
 * The part of driver maybe modify about different sensor and different board.
 */
#ifdef SENSOR_AGAIN_TABLE
struct again_lut {
	unsigned int value;
	unsigned int gain;
};

struct again_lut imx362_again_lut[] = {
	{0, 1024},
    {1, 1026},
    {2, 1028},
    {3, 1030},
    {4, 1032},
    {5, 1034},
    {6, 1036},
    {7, 1038},
    {8, 1040},
    {9, 1042},
    {10, 1044},
    {11, 1046},
    {12, 1049},
    {13, 1051},
    {14, 1053},
    {15, 1055},
    {16, 1057},
    {17, 1059},
    {18, 1061},
    {19, 1063},
    {20, 1066},
    {21, 1068},
    {22, 1070},
    {23, 1072},
    {24, 1074},
    {25, 1077},
    {26, 1079},
    {27, 1081},
    {28, 1083},
    {29, 1085},
    {30, 1088},
    {31, 1090},
    {32, 1092},
    {33, 1095},
    {34, 1097},
    {35, 1099},
    {36, 1101},
    {37, 1104},
    {38, 1106},
    {39, 1108},
    {40, 1111},
    {41, 1113},
    {42, 1116},
    {43, 1118},
    {44, 1120},
    {45, 1123},
    {46, 1125},
    {47, 1128},
    {48, 1130},
    {49, 1132},
    {50, 1135},
    {51, 1137},
    {52, 1140},
    {53, 1142},
    {54, 1145},
    {55, 1147},
    {56, 1150},
    {57, 1152},
    {58, 1155},
    {59, 1157},
    {60, 1160},
    {61, 1162},
    {62, 1165},
    {63, 1168},
    {64, 1170},
    {65, 1173},
    {66, 1176},
    {67, 1178},
    {68, 1181},
    {69, 1183},
    {70, 1186},
    {71, 1189},
    {72, 1192},
    {73, 1194},
    {74, 1197},
    {75, 1200},
    {76, 1202},
    {77, 1205},
    {78, 1208},
    {79, 1211},
    {80, 1214},
    {81, 1216},
    {82, 1219},
    {83, 1222},
    {84, 1225},
    {85, 1228},
    {86, 1231},
    {87, 1234},
    {88, 1237},
    {89, 1239},
    {90, 1242},
    {91, 1245},
    {92, 1248},
    {93, 1251},
    {94, 1254},
    {95, 1257},
    {96, 1260},
    {97, 1263},
    {98, 1266},
    {99, 1269},
    {100, 1273},
    {101, 1276},
    {102, 1279},
    {103, 1282},
    {104, 1285},
    {105, 1288},
    {106, 1291},
    {107, 1295},
    {108, 1298},
    {109, 1301},
    {110, 1304},
    {111, 1307},
    {112, 1311},
    {113, 1314},
    {114, 1317},
    {115, 1321},
    {116, 1324},
    {117, 1327},
    {118, 1331},
    {119, 1334},
    {120, 1337},
    {121, 1341},
    {122, 1344},
    {123, 1348},
    {124, 1351},
    {125, 1355},
    {126, 1358},
    {127, 1362},
    {128, 1365},
    {129, 1369},
    {130, 1372},
    {131, 1376},
    {132, 1380},
    {133, 1383},
    {134, 1387},
    {135, 1391},
    {136, 1394},
    {137, 1398},
    {138, 1402},
    {139, 1406},
    {140, 1409},
    {141, 1413},
    {142, 1417},
    {143, 1421},
    {144, 1425},
    {145, 1429},
    {146, 1432},
    {147, 1436},
    {148, 1440},
    {149, 1444},
    {150, 1448},
    {151, 1452},
    {152, 1456},
    {153, 1460},
    {154, 1464},
    {155, 1469},
    {156, 1473},
    {157, 1477},
    {158, 1481},
    {159, 1485},
    {160, 1489},
    {161, 1494},
    {162, 1498},
    {163, 1502},
    {164, 1507},
    {165, 1511},
    {166, 1515},
    {167, 1520},
    {168, 1524},
    {169, 1529},
    {170, 1533},
    {171, 1537},
    {172, 1542},
    {173, 1547},
    {174, 1551},
    {175, 1556},
    {176, 1560},
    {177, 1565},
    {178, 1570},
    {179, 1574},
    {180, 1579},
    {181, 1584},
    {182, 1589},
    {183, 1594},
    {184, 1598},
    {185, 1603},
    {186, 1608},
    {187, 1613},
    {188, 1618},
    {189, 1623},
    {190, 1628},
    {191, 1633},
    {192, 1638},
    {193, 1644},
    {194, 1649},
    {195, 1654},
    {196, 1659},
    {197, 1664},
    {198, 1670},
    {199, 1675},
    {200, 1680},
    {201, 1686},
    {202, 1691},
    {203, 1697},
    {204, 1702},
    {205, 1708},
    {206, 1713},
    {207, 1719},
    {208, 1725},
    {209, 1730},
    {210, 1736},
    {211, 1742},
    {212, 1748},
    {213, 1753},
    {214, 1759},
    {215, 1765},
    {216, 1771},
    {217, 1777},
    {218, 1783},
    {219, 1789},
    {220, 1796},
    {221, 1802},
    {222, 1808},
    {223, 1814},
    {224, 1820},
    {225, 1827},
    {226, 1833},
    {227, 1840},
    {228, 1846},
    {229, 1853},
    {230, 1859},
    {231, 1866},
    {232, 1872},
    {233, 1879},
    {234, 1886},
    {235, 1893},
    {236, 1900},
    {237, 1907},
    {238, 1913},
    {239, 1920},
    {240, 1928},
    {241, 1935},
    {242, 1942},
    {243, 1949},
    {244, 1956},
    {245, 1964},
    {246, 1971},
    {247, 1978},
    {248, 1986},
    {249, 1993},
    {250, 2001},
    {251, 2009},
    {252, 2016},
    {253, 2024},
    {254, 2032},
    {255, 2040},
    {256, 2048},
    {257, 2056},
    {258, 2064},
    {259, 2072},
    {260, 2081},
    {261, 2089},
    {262, 2097},
    {263, 2106},
    {264, 2114},
    {265, 2123},
    {266, 2131},
    {267, 2140},
    {268, 2149},
    {269, 2158},
    {270, 2166},
    {271, 2175},
    {272, 2185},
    {273, 2194},
    {274, 2203},
    {275, 2212},
    {276, 2222},
    {277, 2231},
    {278, 2241},
    {279, 2250},
    {280, 2260},
    {281, 2270},
    {282, 2280},
    {283, 2289},
    {284, 2300},
    {285, 2310},
    {286, 2320},
    {287, 2330},
    {288, 2341},
    {289, 2351},
    {290, 2362},
    {291, 2372},
    {292, 2383},
    {293, 2394},
    {294, 2405},
    {295, 2416},
    {296, 2427},
    {297, 2439},
    {298, 2450},
    {299, 2461},
    {300, 2473},
    {301, 2485},
    {302, 2497},
    {303, 2509},
    {304, 2521},
    {305, 2533},
    {306, 2545},
    {307, 2558},
    {308, 2570},
    {309, 2583},
    {310, 2595},
    {311, 2608},
    {312, 2621},
    {313, 2635},
    {314, 2648},
    {315, 2661},
    {316, 2675},
    {317, 2689},
    {318, 2703},
    {319, 2717},
    {320, 2731},
    {321, 2745},
    {322, 2759},
    {323, 2774},
    {324, 2789},
    {325, 2804},
    {326, 2819},
    {327, 2834},
    {328, 2849},
    {329, 2865},
    {330, 2881},
    {331, 2897},
    {332, 2913},
    {333, 2929},
    {334, 2945},
    {335, 2962},
    {336, 2979},
    {337, 2996},
    {338, 3013},
    {339, 3031},
    {340, 3048},
    {341, 3066},
    {342, 3084},
    {343, 3102},
    {344, 3121},
    {345, 3139},
    {346, 3158},
    {347, 3178},
    {348, 3197},
    {349, 3216},
    {350, 3236},
    {351, 3256},
    {352, 3277},
    {353, 3297},
    {354, 3318},
    {355, 3339},
    {356, 3361},
    {357, 3383},
    {358, 3404},
    {359, 3427},
    {360, 3449},
    {361, 3472},
    {362, 3495},
    {363, 3519},
    {364, 3542},
    {365, 3567},
    {366, 3591},
    {367, 3616},
    {368, 3641},
    {369, 3666},
    {370, 3692},
    {371, 3718},
    {372, 3745},
    {373, 3772},
    {374, 3799},
    {375, 3827},
    {376, 3855},
    {377, 3884},
    {378, 3913},
    {379, 3942},
    {380, 3972},
    {381, 4002},
    {382, 4033},
    {383, 4064},
    {384, 4096},
    {385, 4128},
    {386, 4161},
    {387, 4194},
    {388, 4228},
    {389, 4262},
    {390, 4297},
    {391, 4333},
    {392, 4369},
    {393, 4406},
    {394, 4443},
    {395, 4481},
    {396, 4520},
    {397, 4559},
    {398, 4599},
    {399, 4640},
    {400, 4681},
    {401, 4723},
    {402, 4766},
    {403, 4810},
    {404, 4855},
    {405, 4900},
    {406, 4946},
    {407, 4993},
    {408, 5041},
    {409, 5090},
    {410, 5140},
    {411, 5191},
    {412, 5243},
    {413, 5296},
    {414, 5350},
    {415, 5405},
    {416, 5461},
    {417, 5519},
    {418, 5578},
    {419, 5638},
    {420, 5699},
    {421, 5761},
    {422, 5825},
    {423, 5891},
    {424, 5958},
    {425, 6026},
    {426, 6096},
    {427, 6168},
    {428, 6242},
    {429, 6317},
    {430, 6394},
    {431, 6473},
    {432, 6554},
    {433, 6637},
    {434, 6722},
    {435, 6809},
    {436, 6899},
    {437, 6990},
    {438, 7085},
    {439, 7182},
    {440, 7282},
    {441, 7384},
    {442, 7490},
    {443, 7598},
    {444, 7710},
    {445, 7825},
    {446, 7944},
    {447, 8066},
    {448, 8192},
    {449, 8322},
    {450, 8456},
    {451, 8595},
    {452, 8738},
    {453, 8886},
    {454, 9039},
    {455, 9198},
    {456, 9362},
    {457, 9533},
    {458, 9709},
    {459, 9892},
    {460, 10082},
    {461, 10280},
    {462, 10486},
    {463, 10700},
    {464, 10923},
    {465, 11155},
    {466, 11398},
    {467, 11651},
    {468, 11916},
    {469, 12193},
    {470, 12483},
    {471, 12787},
    {472, 13107},
    {473, 13443},
    {474, 13797},
    {475, 14170},
    {476, 14564},
    {477, 14980},
    {478, 15420},
    {479, 15888},
    {480, 16384},
};
#endif /* SENSOR_AGAIN_TABLE */

unsigned int imx362_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
	/* Analog gain table */
	struct again_lut *lut = imx362_again_lut;
	while (lut->gain <= imx362_attr.again.max) {
		if (isp_gain == 0) {
			*sensor_again = lut[0].value;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == imx362_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->value;
				return lut->gain;
			}
		}

		lut++;
	}

#else
	/* Non analog gain table */
	...;
#endif /* SENSOR_AGAIN_TABLE */
#endif /* SENSOR_TEST */

	return isp_gain;
}

#ifdef SENSOR_WDR_2_FRAME
unsigned int imx362_alloc_again_short(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
	/* Analog gain table */
	struct again_lut *lut = imx362_again_lut;
	while (lut->gain <= imx362_attr.again_short.max) {
		if (isp_gain == 0) {
			*sensor_again = 0;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == imx362_attr.again_short.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->value;
				return lut->gain;
			}
		}

		lut++;
	}

	...;
#else
	/* Non analog gain table */

	...;
#endif /* SENSOR_AGAIN_TABLE */
#endif /* SENSOR_TEST */

	return isp_gain;
}
#endif /* SENSOR_WDR_2_FRAME */

unsigned int imx362_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

#ifdef SENSOR_HCG
unsigned int imx362_alloc_hcg(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg)
{

	return isp_gain;
}
#endif /* SENSOR_HCG */

#ifdef SENSOR_HCG_SHORT
unsigned int imx362_alloc_hcg_short(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg)
{

	return isp_gain;
}
#endif /* SENSOR_HCG_SHORT */

struct tx_isp_mipi_bus imx362_mipi_4K_30fps = {
	.mode = SENSOR_MIPI_SONY_MODE,
	.clk = 1480,
	.lans = 2,
	.image_twidth = 3840,
	.image_theight = 2160,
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

struct tx_isp_mipi_bus imx362_mipi_4K_30fps_4lane = {
	.mode = SENSOR_MIPI_SONY_MODE,
	.clk = 720,
	.lans = 4,
	.image_twidth = 3840,
	.image_theight = 2160,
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

struct tx_isp_mipi_bus imx362_mipi_1080P_60fps = {
	.mode = SENSOR_MIPI_SONY_MODE,
	.clk = 798,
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

struct tx_isp_mipi_bus imx362_mipi_2k_30fps = {
	.mode = SENSOR_MIPI_SONY_MODE,
	.clk = 720,
	.lans = 4,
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

struct tx_isp_dvp_bus imx362_dvp = {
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

struct tx_isp_sensor_attribute imx362_attr = {
	.name = "imx362",
	.chip_id = 0x0362,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x1a,
	.sensor_ctrl.alloc_again = imx362_alloc_again,
	.sensor_ctrl.alloc_dgain = imx362_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = imx362_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct regval_list imx362_init_regs_3840_2160_30fps_mipi[] = {
	{0x0136,0x18},
	{0x0137,0x00},
	{0x31A3,0x00},
	{0x45BF,0x00},
	{0x5812,0x04},
	{0x5813,0x04},
	{0x58D0,0x08},
	{0x5F20,0x01},
	{0x5FF0,0x00},
	{0x5FF1,0xFE},
	{0x5FF2,0x00},
	{0x5FF3,0x52},
	{0x720A,0x24},
	{0x720B,0x89},
	{0x720C,0x85},
	{0x720D,0xA1},
	{0x720E,0x6E},
	{0x729C,0x59},
	{0x72E8,0x96},
	{0x72E9,0x59},
	{0x72EA,0x65},
	{0x72FB,0x2C},
	{0x737E,0x02},
	{0x737F,0x30},
	{0x7380,0x28},
	{0x7381,0x00},
	{0x7383,0x02},
	{0x7384,0x00},
	{0x7385,0x00},
	{0x74CC,0x00},
	{0x74CD,0x55},
	{0x74D2,0x00},
	{0x74D3,0x52},
	{0x74DA,0x00},
	{0x74DB,0xFE},
	{0x793D,0x00},
	{0x9333,0x03},
	{0x9334,0x04},
	{0x9335,0x05},
	{0x9346,0x96},
	{0x934A,0x8C},
	{0x9352,0xAA},
	{0xB0B6,0x05},
	{0xB0B7,0x05},
	{0xB0B9,0x05},
	{0xBC88,0x06},
	{0xBC89,0xD8},
	{0x30F2,0x01},
	{0x0101,0x00},
	{0x0112,0x0A},
	{0x0113,0x0A},
	{0x0114,0x01},
	{0x0220,0x00},
	{0x0221,0x11},
	{0x0340,0x08}, // VTS
	{0x0341,0xD4},
	{0x0342,0x15}, // HTS
	{0x0343,0xA8},
	{0x0381,0x01},
	{0x0383,0x01},
	{0x0385,0x01},
	{0x0387,0x01},
	{0x0900,0x00},
	{0x0901,0x11},
	{0x30F4,0x02},
	{0x30F5,0xBC},
	{0x30F6,0x01},
	{0x30F7,0xB8},
	{0x31A0,0x02},
	{0x31A5,0x00},
	{0x31A6,0x00},
	{0x560F,0xC8},
	{0x0344,0x00},
	{0x0345,0x60},
	{0x0346,0x01},
	{0x0347,0xb0},
	{0x0348,0x0F},
	{0x0349,0x5F},
	{0x034A,0x0A},
	{0x034B,0x1F},
	{0x034C,0x0F},
	{0x034D,0x00},
	{0x034E,0x08},
	{0x034F,0x70},
	{0x0408,0x00},
	{0x0409,0x00},
	{0x040A,0x00},
	{0x040B,0x00},
	{0x040C,0x0F},
	{0x040D,0x00},
	{0x040E,0x08},
	{0x040F,0x70},
	{0x0301,0x03},
	{0x0303,0x02},
	{0x0305,0x04},
	{0x0306,0x00},
	{0x0307,0x5E},
	{0x0309,0x0A},
	{0x030B,0x01},
	{0x030D,0x04},
	{0x030E,0x00},
	{0x030F,0xE6},
	{0x0310,0x01},
	{0x0202,0x08},	//COARSE_INTEG_TIME
	{0x0203,0x00},
	{0x0224,0x01},	//ST_COARSE_INTEG_TIME
	{0x0225,0xF4},
	{0x0204,0x00},	//ANA_GAIN_GLOBAL
	{0x0205,0x00},
	{0x0216,0x00},
	{0x0217,0x00},
	{0x020E,0x01},	//DIG_GAIN_GLOBAL
	{0x020F,0x00},
	{0x0226,0x00},
	{0x0227,0x00},
	/* {0x0100, 0x01}, */
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};


static struct regval_list imx362_init_regs_3840_2160_30fps_mipi_4lane[] = {
	{0x0136,0x18},
	{0x0137,0x00},
	{0x31A3,0x00},
	{0x45BF,0x00},
	{0x5812,0x04},
	{0x5813,0x04},
	{0x58D0,0x08},
	{0x5F20,0x01},
	{0x5FF0,0x00},
	{0x5FF1,0xFE},
	{0x5FF2,0x00},
	{0x5FF3,0x52},
	{0x720A,0x24},
	{0x720B,0x89},
	{0x720C,0x85},
	{0x720D,0xA1},
	{0x720E,0x6E},
	{0x729C,0x59},
	{0x72E8,0x96},
	{0x72E9,0x59},
	{0x72EA,0x65},
	{0x72FB,0x2C},
	{0x737E,0x02},
	{0x737F,0x30},
	{0x7380,0x28},
	{0x7381,0x00},
	{0x7383,0x02},
	{0x7384,0x00},
	{0x7385,0x00},
	{0x74CC,0x00},
	{0x74CD,0x55},
	{0x74D2,0x00},
	{0x74D3,0x52},
	{0x74DA,0x00},
	{0x74DB,0xFE},
	{0x793D,0x00},
	{0x9333,0x03},
	{0x9334,0x04},
	{0x9335,0x05},
	{0x9346,0x96},
	{0x934A,0x8C},
	{0x9352,0xAA},
	{0xB0B6,0x05},
	{0xB0B7,0x05},
	{0xB0B9,0x05},
	{0xBC88,0x06},
	{0xBC89,0xD8},
	{0x30F2,0x01},
	{0x0101,0x00},
	{0x0112,0x0A},
	{0x0113,0x0A},
	{0x0114,0x03},
	{0x0220,0x00},
	{0x0221,0x11},
	{0x0340,0x08}, //VTS
	{0x0341,0xD4},
	{0x0342,0x15}, //HTS
	{0x0343,0xA8},
	{0x0381,0x01},
	{0x0383,0x01},
	{0x0385,0x01},
	{0x0387,0x01},
	{0x0900,0x00},
	{0x0901,0x11},
	{0x30F4,0x02},
	{0x30F5,0xBC},
	{0x30F6,0x01},
	{0x30F7,0xB8},
	{0x31A0,0x02},
	{0x31A5,0x00},
	{0x31A6,0x00},
	{0x560F,0xC8},
	{0x0344,0x00},
	{0x0345,0x60},
	{0x0346,0x01},
	{0x0347,0xb0},
	{0x0348,0x0F},
	{0x0349,0x5F},
	{0x034A,0x0A},
	{0x034B,0x1F},
	{0x034C,0x0F},
	{0x034D,0x00},
	{0x034E,0x08},
	{0x034F,0x70},
	{0x0408,0x00},
	{0x0409,0x00},
	{0x040A,0x00},
	{0x040B,0x00},
	{0x040C,0x0F},
	{0x040D,0x00},
	{0x040E,0x08},
	{0x040F,0x70},
	{0x0301,0x03},
	{0x0303,0x02},
	{0x0305,0x04},
	{0x0306,0x00},
	{0x0307,0x5E},
	{0x0309,0x0A},
	{0x030B,0x01},
	{0x030D,0x04},
	{0x030E,0x00},
	{0x030F,0x78},
	{0x0310,0x01},
	{0x0202,0x08},	//COARSE_INTEG_TIME
	{0x0203,0x00},
	{0x0224,0x01},	//ST_COARSE_INTEG_TIME
	{0x0225,0xF4},
	{0x0204,0x00},	//ANA_GAIN_GLOBAL
	{0x0205,0x00},
	{0x0216,0x00},
	{0x0217,0x00},
	{0x020E,0x01},	//DIG_GAIN_GLOBAL
	{0x020F,0x00},
	{0x0226,0x00},
	{0x0227,0x00},
	/* {0x0100, 0x01}, */
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};


static struct regval_list imx362_init_regs_1920_1080_60fps_mipi[] = {
	{0x0136,0x18},
	{0x0137,0x00},
	{0x31A3,0x00},
	{0x45BF,0x00},
	{0x5812,0x04},
	{0x5813,0x04},
	{0x58D0,0x08},
	{0x5F20,0x01},
	{0x5FF0,0x00},
	{0x5FF1,0xFE},
	{0x5FF2,0x00},
	{0x5FF3,0x52},
	{0x720A,0x24},
	{0x720B,0x89},
	{0x720C,0x85},
	{0x720D,0xA1},
	{0x720E,0x6E},
	{0x729C,0x59},
	{0x72E8,0x96},
	{0x72E9,0x59},
	{0x72EA,0x65},
	{0x72FB,0x2C},
	{0x737E,0x02},
	{0x737F,0x30},
	{0x7380,0x28},
	{0x7381,0x00},
	{0x7383,0x02},
	{0x7384,0x00},
	{0x7385,0x00},
	{0x74CC,0x00},
	{0x74CD,0x55},
	{0x74D2,0x00},
	{0x74D3,0x52},
	{0x74DA,0x00},
	{0x74DB,0xFE},
	{0x793D,0x00},
	{0x9333,0x03},
	{0x9334,0x04},
	{0x9335,0x05},
	{0x9346,0x96},
	{0x934A,0x8C},
	{0x9352,0xAA},
	{0xB0B6,0x05},
	{0xB0B7,0x05},
	{0xB0B9,0x05},
	{0xBC88,0x06},
	{0xBC89,0xD8},
	{0x30F2,0x01},
	{0x0101,0x00},
	{0x0112,0x0A},
	{0x0113,0x0A},
	{0x0114,0x01},
	{0x0220,0x00},
	{0x0221,0x11},
	{0x0340,0x04}, // vts = 0x4cc = 1228
	{0x0341,0xCC},
	{0x0342,0x0A}, // hts = 0xaf0 = 2800
	{0x0343,0xF0},
	{0x0381,0x01},
	{0x0383,0x01},
	{0x0385,0x01},
	{0x0387,0x01},
	{0x0900,0x01},
	{0x0901,0x22},
	{0x30F4,0x01},
	{0x30F5,0xCC},
	{0x30F6,0x01},
	{0x30F7,0xEA},
	{0x31A0,0x02},
	{0x31A5,0x00},
	{0x31A6,0x00},
	{0x560F,0xC8},
	{0x0344,0x00},
	{0x0345,0x60},
	{0x0346,0x01},
	{0x0347,0xb0},
	{0x0348,0x0F},
	{0x0349,0x5F},
	{0x034A,0x0A},
	{0x034B,0x1F},
	{0x034C,0x07},
	{0x034D,0x80},
	{0x034E,0x04},
	{0x034F,0x38},
	{0x0408,0x00},
	{0x0409,0x00},
	{0x040A,0x00},
	{0x040B,0x00},
	{0x040C,0x07},
	{0x040D,0x80},
	{0x040E,0x04},
	{0x040F,0x38},
	{0x0301,0x05},
	{0x0303,0x02},
	{0x0305,0x04},
	{0x0306,0x00},
	{0x0307,0x56},
	{0x0309,0x0A},
	{0x030B,0x02},
	{0x030D,0x04},
	{0x030E,0x01},
	{0x030F,0x0A},
	{0x0310,0x01},
	/* {0x0100, 0x01}, */
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

static struct regval_list imx362_init_regs_2560_1440_30fps_mipi[] = {
	{0x0136,0x18},
	{0x0137,0x00},
	{0x31A3,0x00},
	{0x45BF,0x00},
	{0x5812,0x04},
	{0x5813,0x04},
	{0x58D0,0x08},
	{0x5F20,0x01},
	{0x5FF0,0x00},
	{0x5FF1,0xFE},
	{0x5FF2,0x00},
	{0x5FF3,0x52},
	{0x720A,0x24},
	{0x720B,0x89},
	{0x720C,0x85},
	{0x720D,0xA1},
	{0x720E,0x6E},
	{0x729C,0x59},
	{0x72E8,0x96},
	{0x72E9,0x59},
	{0x72EA,0x65},
	{0x72FB,0x2C},
	{0x737E,0x02},
	{0x737F,0x30},
	{0x7380,0x28},
	{0x7381,0x00},
	{0x7383,0x02},
	{0x7384,0x00},
	{0x7385,0x00},
	{0x74CC,0x00},
	{0x74CD,0x55},
	{0x74D2,0x00},
	{0x74D3,0x52},
	{0x74DA,0x00},
	{0x74DB,0xFE},
	{0x793D,0x00},
	{0x9333,0x03},
	{0x9334,0x04},
	{0x9335,0x05},
	{0x9346,0x96},
	{0x934A,0x8C},
	{0x9352,0xAA},
	{0xB0B6,0x05},
	{0xB0B7,0x05},
	{0xB0B9,0x05},
	{0xBC88,0x06},
	{0xBC89,0xD8},
	{0x30F2,0x01},
	{0x0101,0x00},
	{0x0112,0x0A},
	{0x0113,0x0A},
	{0x0114,0x03},
	{0x0220,0x00},
	{0x0221,0x11},
	{0x0340,0x06},
	{0x0341,0x32},
	{0x0342,0x15},
	{0x0343,0xA8},
	{0x0381,0x01},
	{0x0383,0x01},
	{0x0385,0x01},
	{0x0387,0x01},
	{0x0900,0x00},
	{0x0901,0x11},
	{0x30F4,0x02},
	{0x30F5,0xBC},
	{0x30F6,0x01},
	{0x30F7,0xB8},
	{0x31A0,0x02},
	{0x31A5,0x00},
	{0x31A6,0x00},
	{0x560F,0xC8},
	{0x0344,0x02},
	{0x0345,0xE0},
	{0x0346,0x03},
	{0x0347,0x18},
	{0x0348,0x0C},
	{0x0349,0xDF},
	{0x034A,0x08},
	{0x034B,0xB7},
	{0x034C,0x0A},
	{0x034D,0x00},
	{0x034E,0x05},
	{0x034F,0xA0},
	{0x0408,0x00},
	{0x0409,0x00},
	{0x040A,0x00},
	{0x040B,0x00},
	{0x040C,0x0A},
	{0x040D,0x00},
	{0x040E,0x05},
	{0x040F,0xA0},
	{0x0301,0x03},
	{0x0303,0x02},
	{0x0305,0x04},
	{0x0306,0x00},
	{0x0307,0x42},
	{0x0309,0x0A},
	{0x030B,0x01},
	{0x030D,0x04},
	{0x030E,0x00},
	{0x030F,0x78},
	{0x0310,0x01},
	{0x4041,0x00},
	{0x0202,0x05},
	{0x0203,0xD0},
	{0x0224,0x01},
	{0x0225,0xF4},
	{0x0204,0x00},
	{0x0205,0x00},
	{0x0216,0x00},
	{0x0217,0x00},
	{0x020E,0x01},
	{0x020F,0x00},
	{0x0226,0x00},
	{0x0227,0x00},
	/* {0x0100, 0x01}, */
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

/*
 * the order of the imx362_win_sizes is [full_resolution, preview_resolution].
 */
static struct tx_isp_sensor_win_setting imx362_win_sizes[] = {
	{
		.width = 3840,
		.height = 2160,
		.fps = 30 << 16 | 1,
		.mbus_code = TISP_VI_FMT_SRGGB10_1X10,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs = imx362_init_regs_3840_2160_30fps_mipi,
	},
	{
		.width = 1920,
		.height = 1080,
		.fps = 60 << 16 | 1,
		.mbus_code = TISP_VI_FMT_SRGGB10_1X10,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs = imx362_init_regs_1920_1080_60fps_mipi,
	},
	{
		.width = 3840,
		.height = 2160,
		.fps = 30 << 16 | 1,
		.mbus_code = TISP_VI_FMT_SRGGB10_1X10,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs = imx362_init_regs_3840_2160_30fps_mipi_4lane,
	},
	{
		.width = 2560,
		.height = 1440,
		.fps = 30 << 16 | 1,
		.mbus_code = TISP_VI_FMT_SRGGB10_1X10,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs = imx362_init_regs_2560_1440_30fps_mipi,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &imx362_win_sizes[0];

/*
 * the part of driver was fixed.
 */

static struct regval_list imx362_stream_on_mipi[] = {
	{0x0100, 0x01},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

static struct regval_list imx362_stream_off_mipi[] = {
	{0x0100, 0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

#ifdef SENSOR_I2C_REG_8BIT
int imx362_read(struct tx_isp_subdev *sd, unsigned char reg,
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

int imx362_write(struct tx_isp_subdev *sd, unsigned char reg,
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
static int imx362_read_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	unsigned char val;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = imx362_read(sd, vals->reg_num, &val);
			/* printk("{0x%x, 0x%x}\n", vals->reg_num, val); */
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif

static int imx362_write_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = imx362_write(sd, vals->reg_num, vals->value);
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif /* SENSOR_I2C_REG_8BIT */

#ifdef SENSOR_I2C_REG_16BIT

int imx362_read(struct tx_isp_subdev *sd, uint16_t reg,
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

int imx362_write(struct tx_isp_subdev *sd, uint16_t reg,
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
static int imx362_read_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	unsigned char val;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = imx362_read(sd, vals->reg_num, &val);
			if (ret < 0)
				return ret;
		}
		vals++;
	}
	return 0;
}
#endif

static int imx362_write_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = imx362_write(sd, vals->reg_num, vals->value);
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif /* SENSOR_I2C_REG_16BIT */

static const char *imx362_get_divisible_clk_name(struct device *dev, int mclk)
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

static int imx362_clk_set(struct tx_isp_subdev *sd, struct clk *sclka, int mclk)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	const char *parent_name = NULL;
	struct clk *parent = NULL;
	unsigned long rate;
	int ret = ISP_SUCCESS;

	rate = clk_get_rate(sensor->mclk);
	if (((rate / 1000) % (mclk / 1000)) != 0) {
		parent_name = imx362_get_divisible_clk_name(&client->dev, mclk);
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

static int imx362_attr_set(struct tx_isp_subdev *sd, struct tx_isp_sensor_win_setting *wise)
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

	//
	return ret;
}

static int imx362_setting_select(struct tx_isp_subdev *sd, int deboot)
{
	int ret = ISP_SUCCESS;

	switch (deboot) {
		case 0:
			wsize = &imx362_win_sizes[0];
			imx362_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

			imx362_attr.again.value = 1024;
			imx362_attr.again.max = 16384;
			imx362_attr.again.min = 1024;
			imx362_attr.again.apply_delay = 2;
			imx362_attr.dgain.value = 1024;
			imx362_attr.dgain.max = 1024;
			imx362_attr.dgain.min = 1024;

			imx362_attr.integration_time.value = 0x424;
			imx362_attr.integration_time.max = 2260 - 16;
			imx362_attr.integration_time.min = 1;
			imx362_attr.integration_time.apply_delay = 2;

			imx362_attr.total_width = 5544;
			imx362_attr.total_height = 2260;

			imx362_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
			imx362_attr.hcg.base_gain = ;
			imx362_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
			imx362_attr.again_short.value = ;
			imx362_attr.again_short.max = ;
			imx362_attr.again_short.min = ;
			imx362_attr.again_short.apply_delay = ;

			imx362_attr.integration_time_short.value = ;
			imx362_attr.integration_time_short.max = ;
			imx362_attr.integration_time_short.min = ;
			imx362_attr.integration_time_short.apply_delay = ;

			imx362_attr.wdr_cache = wdr_line * imx362_attr.total_width;

#ifdef SENSOR_HCG
			imx362_attr.hcg_short.base_gain = ;
			imx362_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

			memcpy((void *)(&(imx362_attr.mipi)), (void *)(&imx362_mipi_4K_30fps), sizeof(imx362_attr.mipi));
			break;
		case 1:
			wsize = &imx362_win_sizes[1];
			imx362_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

			imx362_attr.again.value = 1024;
			imx362_attr.again.max = 16384;
			imx362_attr.again.min = 1024;
			imx362_attr.again.apply_delay = 2;
			imx362_attr.dgain.value = 1024;
			imx362_attr.dgain.max = 1024;
			imx362_attr.dgain.min = 1024;

			imx362_attr.integration_time.value = 0x424;
			imx362_attr.integration_time.max = 1228 - 32;
			imx362_attr.integration_time.min = 1;
			imx362_attr.integration_time.apply_delay = 2;

			imx362_attr.total_width = 2800;
			imx362_attr.total_height = 1228;

			imx362_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
			imx362_attr.hcg.base_gain = ;
			imx362_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
			imx362_attr.again_short.value = ;
			imx362_attr.again_short.max = ;
			imx362_attr.again_short.min = ;
			imx362_attr.again_short.apply_delay = ;

			imx362_attr.integration_time_short.value = ;
			imx362_attr.integration_time_short.max = ;
			imx362_attr.integration_time_short.min = ;
			imx362_attr.integration_time_short.apply_delay = ;

			imx362_attr.wdr_cache = wdr_line * imx362_attr.total_width;

#ifdef SENSOR_HCG
			imx362_attr.hcg_short.base_gain = ;
			imx362_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

			memcpy((void *)(&(imx362_attr.mipi)), (void *)(&imx362_mipi_1080P_60fps), sizeof(imx362_attr.mipi));
			break;
		case 2:
			wsize = &imx362_win_sizes[2];
			imx362_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

			imx362_attr.again.value = 1024;
			imx362_attr.again.max = 16384;
			imx362_attr.again.min = 1024;
			imx362_attr.again.apply_delay = 2;
			imx362_attr.dgain.value = 1024;
			imx362_attr.dgain.max = 1024;
			imx362_attr.dgain.min = 1024;

			imx362_attr.integration_time.value = 0x424;
			imx362_attr.integration_time.max = 2260 - 16;
			imx362_attr.integration_time.min = 1;
			imx362_attr.integration_time.apply_delay = 2;

			imx362_attr.total_width = 5544;
			imx362_attr.total_height = 2260;

			imx362_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
			imx362_attr.hcg.base_gain = ;
			imx362_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
			imx362_attr.again_short.value = ;
			imx362_attr.again_short.max = ;
			imx362_attr.again_short.min = ;
			imx362_attr.again_short.apply_delay = ;

			imx362_attr.integration_time_short.value = ;
			imx362_attr.integration_time_short.max = ;
			imx362_attr.integration_time_short.min = ;
			imx362_attr.integration_time_short.apply_delay = ;

			imx362_attr.wdr_cache = wdr_line * imx362_attr.total_width;

#ifdef SENSOR_HCG
			imx362_attr.hcg_short.base_gain = ;
			imx362_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

			memcpy((void *)(&(imx362_attr.mipi)), (void *)(&imx362_mipi_4K_30fps_4lane), sizeof(imx362_attr.mipi));
			break;
		case 3:
			wsize = &imx362_win_sizes[3];
			imx362_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

			imx362_attr.again.value = 1024;
			imx362_attr.again.max = 16384;
			imx362_attr.again.min = 1024;
			imx362_attr.again.apply_delay = 2;
			imx362_attr.dgain.value = 1024;
			imx362_attr.dgain.max = 1024;
			imx362_attr.dgain.min = 1024;

			imx362_attr.integration_time.value = 800;
			imx362_attr.integration_time.max = 1586 - 16;
			imx362_attr.integration_time.min = 1;
			imx362_attr.integration_time.apply_delay = 2;

			imx362_attr.total_width = 5544;
			imx362_attr.total_height = 1586;

			imx362_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
			imx362_attr.hcg.base_gain = ;
			imx362_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
			imx362_attr.again_short.value = ;
			imx362_attr.again_short.max = ;
			imx362_attr.again_short.min = ;
			imx362_attr.again_short.apply_delay = ;

			imx362_attr.integration_time_short.value = ;
			imx362_attr.integration_time_short.max = ;
			imx362_attr.integration_time_short.min = ;
			imx362_attr.integration_time_short.apply_delay = ;

			imx362_attr.wdr_cache = wdr_line * imx362_attr.total_width;

#ifdef SENSOR_HCG
			imx362_attr.hcg_short.base_gain = ;
			imx362_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

			memcpy((void *)(&(imx362_attr.mipi)), (void *)(&imx362_mipi_2k_30fps), sizeof(imx362_attr.mipi));
			break;
		default:
			ISP_ERROR("Have no this Setting Source!!!\n");
			break;
	}

	return ret;
}

static int imx362_attr_check(struct tx_isp_subdev *sd)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	struct clk *sclka;
	int ret = ISP_SUCCESS;

	imx362_setting_select(sd, info->default_boot);

	switch (info->video_interface) {
		case TISP_SENSOR_VI_MIPI_CSI0:
			imx362_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
			imx362_attr.mipi.index = 0;
			break;
		case TISP_SENSOR_VI_MIPI_CSI1:
			imx362_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
			imx362_attr.mipi.index = 1;
			break;
		case TISP_SENSOR_VI_DVP:
			imx362_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
			break;
		default:
			ISP_ERROR("Have no this interface!!!\n");
	}

	if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
		switch (info->mclk) {
			case TISP_SENSOR_MCLK0:
			case TISP_SENSOR_MCLK1:
			case TISP_SENSOR_MCLK2:
				sclka = devm_clk_get(&client->dev, SEN_MCLK);
				sensor->mclk = devm_clk_get(&client->dev, SEN_BCLK);
				set_sensor_mclk_function(0);
				break;
			default:
				ISP_ERROR("Have no this MCLK Source!!!\n");
		}

		if (IS_ERR(sensor->mclk)) {
			ISP_ERROR("Cannot get sensor input clock cgu_cim\n");
			goto err_get_mclk;
		}

		ret = imx362_clk_set(sd, sclka, SENSOR_MCLK);
		if (ret) {
			ISP_ERROR("MCLK configuration failed!!!\n");
		}
	}

	sensor->video.mbus.code = wsize->mbus_code;
	sensor->video.fps.value = wsize->fps;
	sensor->video.fps.max = wsize->fps;
	sensor->video.fps.apply_delay = 1;
	imx362_attr_set(sd, wsize);
	sensor->priv = wsize;

	return 0;

err_get_mclk:
	return -1;
}

static int imx362_detect(struct tx_isp_subdev *sd, unsigned int *ident)
{
	unsigned char v;
	int ret;

	ret = imx362_read(sd, 0x0016, &v);
	pr_debug("-----%s: %d ret = %d, v = 0x%02x\n", __func__, __LINE__, ret, v);
	if (ret < 0)
		return ret;
	if (v != SENSOR_CHIP_ID_H)
		return -ENODEV;
	*ident = v;

	ret = imx362_read(sd, 0x0017, &v);
	pr_debug("-----%s: %d ret = %d, v = 0x%02x\n", __func__, __LINE__, ret, v);
	if (ret < 0)
		return ret;
	if (v != SENSOR_CHIP_ID_L)
		return -ENODEV;
	*ident = (*ident << 8) | v;

	return 0;
}

static int imx362_g_chip_ident(struct tx_isp_subdev *sd,
							   struct tx_isp_chip_ident *chip)
{
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	unsigned int ident = 0;
	int ret = ISP_SUCCESS;

	imx362_attr_check(sd);
	if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
		if (info->rst_gpio != -1) {
			ret = private_gpio_request(info->rst_gpio, "imx362_reset");
			if (!ret) {
				#if defined(CONFIG_PLATFORM_PRJ009_ATLAS) || defined(CONFIG_DT_ATLAS_PRJ009) || defined(CONFIG_DT_PRJ009_ATLAS)
				private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_HIGH);
				private_msleep(10);
				private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_LOW);
				private_msleep(10);
				#else
				private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_LOW);
				private_msleep(10);
				private_gpio_direction_output(info->rst_gpio, TX_SENSOR_RST_GPIO_HIGH);
				private_msleep(10);
				#endif
			} else {
				ISP_ERROR("gpio requrest fail %d\n", info->rst_gpio);
			}
		}
		if (info->pwdn_gpio != -1) {
			ret = private_gpio_request(info->pwdn_gpio, "imx362_pwdn");
			if (!ret) {
				private_gpio_direction_output(info->pwdn_gpio, 1);
				private_msleep(10);
				private_gpio_direction_output(info->pwdn_gpio, 0);
				private_msleep(10);
			} else {
				ISP_ERROR("gpio requrest fail %d\n", info->pwdn_gpio);
			}
		}
		ret = imx362_detect(sd, &ident);
		if (ret) {
			ISP_ERROR("chip found @ 0x%x (%s) is not an imx362 chip.\n",
					  client->addr, client->adapter->name);
			return ret;
		}
	}

	ISP_WARNING("===================================================\n");
	ISP_WARNING("Template version is %s\n", TVERSION);
	ISP_WARNING("Sensor driver version is %s\n", SENSOR_VERSION);
	ISP_WARNING("Sensor name is %s\n", imx362_attr.name);
	ISP_WARNING("Sensor chip found @ 0x%02x (%s)\n", client->addr, client->adapter->name);
	ISP_WARNING("Sensor video interface is %d\n", info->video_interface);
	ISP_WARNING("Sensor default boot is [%d-->%dx%d@(%d/%d)fps]\n",
				info->default_boot, wsize->width, wsize->height, wsize->fps >> 16, wsize->fps & 0xffff);
	ISP_WARNING("===================================================\n");

	if (chip) {
		memcpy(chip->name, "imx362", sizeof("imx362"));
		chip->ident = ident;
		chip->revision = SENSOR_VERSION;
	}

	if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
		ret = imx362_write_array(sd, wsize->regs);
		if (ret)
			return ret;
		sensor->video.state = TX_ISP_MODULE_INFO_INIT;
	}

	return 0;
}

static int __maybe_unused imx362_reset(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	return 0;
}

static int __maybe_unused imx362_init(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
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
		ret = imx362_attr_set(sd, wsize);
		sensor->video.state = TX_ISP_MODULE_INFO_DEINIT;
	}

	return ret;
}

static int imx362_g_register(struct tx_isp_subdev *sd, struct tx_isp_dbg_register *reg)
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
	ret = imx362_read(sd, reg->reg & 0xffff, &val);
	reg->val = val;
	reg->size = 2;

	return ret;
}

static int imx362_s_register(struct tx_isp_subdev *sd, const struct tx_isp_dbg_register *reg)
{
	int len = 0;

	len = strlen(sd->chip.name);
	if (len && strncmp(sd->chip.name, reg->name, len)) {
		return -EINVAL;
	}
	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;
	imx362_write(sd, reg->reg & 0xffff, reg->val & 0xff);

	return 0;
}

static int imx362_s_stream(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	int ret = ISP_SUCCESS;

	if (init->enable) {
		if (sensor->video.state == TX_ISP_MODULE_INFO_INIT) {
			ret = imx362_write_array(sd, imx362_stream_on_mipi);
			sensor->video.state = TX_ISP_MODULE_INFO_BUSY;
			pr_debug("imx362 stream on\n");
		}

	} else {
		if (sensor->video.state > TX_ISP_MODULE_INFO_SLAKE) {
			ret = imx362_write_array(sd, imx362_stream_off_mipi);
			sensor->video.state = TX_ISP_MODULE_INFO_INIT;
			pr_debug("imx362 stream off\n");
		}
	}

	return ret;
}

#ifndef SENSOR_TEST
#ifdef SENSOR_EXPO
static int imx362_set_expo(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;
	int it = value & 0xffff;
	int again = (value & 0xffff0000) >> 16;

	ret = imx362_write(sd, 0x0104, 0x01);
	ret = imx362_write(sd, 0x0350, 0x00);

	ret = imx362_write(sd, 0x0203, (unsigned char)(it & 0xff));
	ret += imx362_write(sd, 0x0202, (unsigned char)((it >> 8) & 0xff));

	ret += imx362_write(sd, 0x0205, (unsigned char)(again & 0xff));
	ret += imx362_write(sd, 0x0204, (unsigned char)(((again >> 8) & 0xff)));

	ret = imx362_write(sd, 0x0104, 0x00);

	return ret;
}
#else
static int imx362_set_integration_time(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;
	unsigned short shs = 0;
	unsigned short vmax = 0;
	int it = (value & 0xffff);
	int again = (value & 0xffff0000) >> 16;

	vmax = imx362_attr.total_height;
	shs = it;

	ret = imx362_write(sd, 0x0104, 0x01);
	ret = imx362_write(sd, 0x0350, 0x01);
	ret = imx362_write(sd, 0x0203, (unsigned char)(shs & 0xff));
	ret += imx362_write(sd, 0x0202, (unsigned char)((shs >> 8) & 0xff));

	ret = imx362_write(sd, 0x0104, 0x00);

	return ret;
}

static int imx362_set_analog_gain(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;
	int again = (value & 0xffff0000) >> 16;

	ret = imx362_write(sd, 0x0104, 0x01);
	ret += imx362_write(sd, 0x0205, (unsigned char)(value & 0xff));
	ret += imx362_write(sd, 0x0204, (unsigned char)(((value >> 8) & 0xff)));
	ret = imx362_write(sd, 0x0104, 0x00);

	return ret;
}
#endif /* SENSOR_EXPO */

static int imx362_set_digital_gain(struct tx_isp_subdev *sd, int value)
{
	return 0;
}

static int imx362_get_black_pedestal(struct tx_isp_subdev *sd, int value)
{
	return 0;
}

static int imx362_set_mode(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	if (wsize) {
		ret = imx362_attr_set(sd, wsize);
	}

	return ret;
}

static int imx362_set_fps(struct tx_isp_subdev *sd, int fps)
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
		sclk = 5544 * 2260 * 30;
		max_fps = 30;
		break;
	case 1:
		sclk = 2800 * 1228 * 60;
		max_fps = 60;
		break;
	case 2:
		sclk = 5544 * 2260 * 30;
		max_fps = 30;
		break;
	case 3: //2k 30fps
		sclk = 5544 * 1586 * 30;
		max_fps = 30;
		break;
		default:
			ret = -1;
			ISP_ERROR("Now we do not support this framerate!!!\n");
	}

	/* max_fps = wsize->fps; */
	newformat = (((fps >> 16) / (fps & 0xffff)) << 8) + ((((fps >> 16) % (fps & 0xffff)) << 8) / (fps & 0xffff));
	if (newformat > (max_fps << 8) || newformat < (SENSOR_OUTPUT_MIN_FPS << 8)) {
		ISP_ERROR("warn: fps(%d/%d) no in range\n", fps >> 16, fps & 0xffff);
		return -1;
	}

	val = 0;
	ret += imx362_read(sd, 0x0342, &val);
	hts = val << 8;
	val = 0;
	ret += imx362_read(sd, 0x0343, &val);
	hts |= val;
	if (0 != ret) {
		ISP_ERROR("err: imx362 read err\n");
		return ret;
	}

	vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

	imx362_write(sd, 0x0340, (unsigned char)(vts >> 8));
	imx362_write(sd, 0x0341, (unsigned char)(vts & 0xff));

	if (0 != ret) {
		ISP_ERROR("err: imx362_write err\n");
		return ret;
	}

	/* sensor->video.fps = fps; */
	sensor->video.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
	/* Linear mode */
	sensor->video.attr->total_height = vts;
	sensor->video.attr->integration_time.max = vts - 48;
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

	// 	// if (ret) {
	// 	ISP_WARNING("Description Failed to synchronize the attributes of sensor!!!");
	// }

	return ret;
}

static int imx362_set_hvflip(struct tx_isp_subdev *sd, void *arg)
{
#ifdef SENSOR_MIR_FLIP
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
	struct tx_isp_hvflip_par *par = (struct tx_isp_hvflip_par *)arg;
	int ret = ISP_SUCCESS;
	unsigned int mbus_code = wsize->mbus_code;
	unsigned char val = 0;

	par->drop_frame = 0;
	par->reset = 0;

	imx362_write(sd, 0x0100, 0x00);

	switch (par->hvflip) {
		case TX_ISP_SENSOR_HVFLIP_NOMAL:
			val = 0x00;
			mbus_code = TISP_VI_FMT_SGRBG10_1X10;
			break;
		case TX_ISP_SENSOR_HVFLIP_HFLIP:
			val = 0x01;
			mbus_code = TISP_VI_FMT_SRGGB10_1X10;
			break;
		case TX_ISP_SENSOR_HVFLIP_VFLIP:
			val = 0x02;
			mbus_code = TISP_VI_FMT_SBGGR10_1X10;
			break;
		case TX_ISP_SENSOR_HVFLIP_HVFLIP:
			val = 0x03;
			mbus_code = TISP_VI_FMT_SGBRG10_1X10;
			break;
	}
	ret = imx362_write(sd, 0x0101, val);

	/* Sensor翻转时要确认Bayer阵列是否跟着变化；本Sensor翻转会切Bayer格式。 */
	sensor->video.hvflip_mode = par->hvflip;
	if (ret == ISP_SUCCESS) {
		sensor->video.mbus.code = mbus_code;
		sensor->video.mbus_change = 1;
	}

	imx362_write(sd, 0x0100, 0x01);

	return ret;
#else
	return -1;
#endif /* SENSOR_MIR_FLIP */
}

#ifdef SENSOR_WDR_2_FRAME
#ifdef SENSOR_EXPO
static int imx362_set_expo_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}
#else
static int imx362_set_analog_gain_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}

static int imx362_set_integration_time_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}
#endif /* SENSOR_EXPO */

static int imx362_set_wdr_stop(struct tx_isp_subdev *sd, void *arg)
{
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	struct tx_isp_wdr_par *par = (struct tx_isp_wdr_par *)arg;
	int ret = ISP_SUCCESS;

	ret = imx362_write_array(sd, imx362_stream_off_mipi);
	if (par->wdr_en == 1) {
		if (par->boot == -1) {
			info->default_boot = 1;
		}
		imx362_setting_select(sd, 1);
		imx362_attr_set(sd, wsize);
	} else if (par->wdr_en == 0) {
		if (par->boot == -1) {
			info->default_boot = 0;
		}
		imx362_setting_select(sd, 0);
		imx362_attr_set(sd, wsize);
	} else {
		ISP_ERROR("Can not support this data type!!!");
		return -1;
	}

	return 0;
}

static int imx362_set_wdr(struct tx_isp_subdev *sd, void *arg)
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

	ret = imx362_write_array(sd, wsize->regs);
	ret = imx362_write_array(sd, imx362_stream_on_mipi);

	return 0;
}
#endif /* SENSOR_WDR_2_FRAME */

static int imx362_subdev_sensor_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
{
	long ret = 0;
	struct tx_isp_cmd_argdata *sensor_val = arg;

	switch (cmd) {
#ifdef SENSOR_EXPO
		case TX_ISP_IOCTL_SENSOR_EXPO:
			if (arg)
				ret = imx362_set_expo(sd, sensor_val->value);
			break;
#else
		case TX_ISP_IOCTL_SENSOR_INT_TIME:
			if (arg)
				ret = imx362_set_integration_time(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_AGAIN:
			if (arg)
				ret = imx362_set_analog_gain(sd, sensor_val->value);
			break;
#endif /* SENSOR_EXPO */
		case TX_ISP_IOCTL_SENSOR_DGAIN:
			if (arg)
				ret = imx362_set_digital_gain(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_BLACK_LEVEL:
			if (arg)
				ret = imx362_get_black_pedestal(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_RESIZE:
			if (arg)
				ret = imx362_set_mode(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_PREPARE_CHANGE:
			if (arg)
				ret = imx362_write_array(sd, imx362_stream_off_mipi);
			break;
		case TX_ISP_IOCTL_SENSOR_FINISH_CHANGE:
			if (arg)
				ret = imx362_write_array(sd, imx362_stream_on_mipi);
			break;
		case TX_ISP_IOCTL_SENSOR_FPS:
			if (arg)
				ret = imx362_set_fps(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_HVFLIP:
			if (arg)
				ret = imx362_set_hvflip(sd, (void *)sensor_val->value);
			break;
#ifdef SENSOR_WDR_2_FRAME
#ifdef SENSOR_EXPO
		case TX_ISP_IOCTL_SENSOR_EXPO_SHORT:
			if (arg)
				ret = imx362_set_expo_short(sd, sensor_val->value);
			break;
#else
		case TX_ISP_IOCTL_SENSOR_INT_TIME_SHORT:
			if (arg)
				ret = imx362_set_integration_time_short(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_AGAIN_SHORT:
			if (arg)
				ret = imx362_set_analog_gain_short(sd, sensor_val->value);
			break;
#endif /* SENSOR_EXPO */
		case TX_ISP_IOCTL_SENSOR_WDR:
			if (arg)
				ret = imx362_set_wdr(sd, (void *)sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_WDR_STOP:
			if (arg)
				ret = imx362_set_wdr_stop(sd, (void *)sensor_val->value);
			break;
#endif /* SENSOR_WDR_2_FRAME */
		default:
			break;
	}

	return ret;
}

static int imx362_subdev_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
{
	long ret = 0;
	/* struct tx_isp_cmd_argdata *sensor_val = arg; */

	if (IS_ERR_OR_NULL(sd)) {
		ISP_ERROR("[%d]The pointer is invalid!\n", __LINE__);
		return -EINVAL;
	}
	switch (cmd) {
		case TX_ISP_IOCTL_SENSOR_REGISTER:
			if (arg)
				ret = imx362_g_chip_ident(sd, (struct tx_isp_chip_ident *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_G_REGISTER:
			if (arg)
				ret = imx362_g_register(sd, (struct tx_isp_dbg_register *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_S_REGISTER:
			if (arg)
				ret = imx362_s_register(sd, (const struct tx_isp_dbg_register *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_STREAM:
			if (arg)
				ret = imx362_s_stream(sd, (struct tx_isp_cmd_argdata *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_RELEASE:
			sd_to_sensor_device(sd)->video.state = TX_ISP_MODULE_INFO_DEINIT;
			break;
		default:
			ret = imx362_subdev_sensor_ioctl(sd, cmd, arg);
			break;
	}
	return ret;
}
#endif /* SENSOR_TEST */

static int imx362_probe(struct i2c_client *client,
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
	sensor->video.attr = &imx362_attr;
	sensor->video.state = TX_ISP_MODULE_INFO_SLAKE;
	sensor->dev = &client->dev;
	sd->ioctl = imx362_subdev_ioctl;
	tx_isp_set_subdevdata(sd, client);
	tx_isp_set_subdev_hostdata(sd, sensor);
	private_i2c_set_clientdata(client, sd);
#ifdef ZRT_SENSOR_WITHOUT_INIT
	if (zrt_sensor == 1) {
		zrt_sensor = 0;
		sensor->video.state = TX_ISP_MODULE_INFO_INIT;
	}
#endif /* ZRT_SENSOR_WITHOUT_INIT */

	pr_debug("probe ok ------->imx362\n");

	return 0;
}

static int imx362_remove(struct i2c_client *client)
{
	struct tx_isp_subdev *sd = private_i2c_get_clientdata(client);
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;

	if (info->rst_gpio != -1)
		private_gpio_free(info->rst_gpio);
	if (info->pwdn_gpio != -1)
		private_gpio_free(info->pwdn_gpio);

	clk_disable_unprepare(sensor->mclk);
	sd->ioctl = NULL;

	kfree(sensor);

	return 0;
}

static const struct i2c_device_id imx362_id[] = {
	{"imx362", 0},
	{}};
#ifndef CONFIG_ZERATUL
MODULE_DEVICE_TABLE(i2c, imx362_id);
#endif /* CONFIG_ZERATUL */

static struct i2c_driver imx362_driver = {
	.driver = {
#ifdef CONFIG_ZERATUL
		.owner = NULL,
#else
		.owner = THIS_MODULE,
#endif /* CONFIG_ZERATUL */
		.name = "imx362",
	},
	.probe = imx362_probe,
	.remove = imx362_remove,
	.id_table = imx362_id,
};

#ifndef CONFIG_ZERATUL
static __init int init_imx362(void)
{
	return private_i2c_add_driver(&imx362_driver);
}

static __exit void exit_imx362(void)
{
	private_i2c_del_driver(&imx362_driver);
}

module_init(init_imx362);
module_exit(exit_imx362);
#endif /* CONFIG_ZERATUL */

#ifdef CONFIG_ZERATUL
static int init_first_imx362(void)
{
	zrt_sensor = 1;
	return private_i2c_add_driver(&imx362_driver);
}

static void exit_first_imx362(void)
{
	private_i2c_del_driver(&imx362_driver);
}

struct tx_isp_sensor_fast_attr sensor0 = {
	.name = "imx362",
	.i2c_addr = 0x1a,
	.width = 4000,
	.height = 3000,
#ifdef SENSOR_WDR_2_FRAME
	.wdr = 1,
#else
	.wdr = 0,
#endif /* SENSOR_WDR_2_FRAME */
	.init_sensor = init_first_imx362,
	.exit_sensor = exit_first_imx362};
#endif /* CONFIG_ZERATUL */

MODULE_DESCRIPTION("A low-level driver for Sony imx362 sensor");
MODULE_LICENSE("GPL");
