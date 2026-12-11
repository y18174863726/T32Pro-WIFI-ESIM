/*
 * imx586.c
 *
 * Copyright (C) 2024 Ingenic Semiconductor Co., Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * @Settings:
 * sboot        resolution      fps       interface     mode    raw     max_fps		dvdd
 *  0           4000*3000       25        mipi_2lane    linear  10        25
 *  1           1920*1080       25        mipi_2lane    linear  10        25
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

#define SENSOR_CHIP_ID_H (0x05)
#define SENSOR_CHIP_ID_L (0x86)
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

struct tx_isp_sensor_attribute imx586_attr;

/*
 * The part of driver maybe modify about different sensor and different board.
 */
#ifdef SENSOR_AGAIN_TABLE
struct again_lut {
	unsigned int value;
	unsigned int gain;
};

struct again_lut imx586_again_lut[] = {
	{0, 1024},
	{1, 1025},
	{2, 1026},
	{3, 1027},
	{4, 1028},
	{5, 1029},
	{6, 1030},
	{7, 1031},
	{8, 1032},
	{9, 1033},
	{10, 1034},
	{11, 1035},
	{12, 1036},
	{13, 1037},
	{14, 1038},
	{15, 1039},
	{16, 1040},
	{17, 1041},
	{18, 1042},
	{19, 1043},
	{20, 1044},
	{21, 1045},
	{22, 1046},
	{23, 1048},
	{24, 1049},
	{25, 1050},
	{26, 1051},
	{27, 1052},
	{28, 1053},
	{29, 1054},
	{30, 1055},
	{31, 1056},
	{32, 1057},
	{33, 1058},
	{34, 1059},
	{35, 1060},
	{36, 1061},
	{37, 1062},
	{38, 1063},
	{39, 1065},
	{40, 1066},
	{41, 1067},
	{42, 1068},
	{43, 1069},
	{44, 1070},
	{45, 1071},
	{46, 1072},
	{47, 1073},
	{48, 1074},
	{49, 1075},
	{50, 1077},
	{51, 1078},
	{52, 1079},
	{53, 1080},
	{54, 1081},
	{55, 1082},
	{56, 1083},
	{57, 1084},
	{58, 1085},
	{59, 1087},
	{60, 1088},
	{61, 1089},
	{62, 1090},
	{63, 1091},
	{64, 1092},
	{65, 1093},
	{66, 1095},
	{67, 1096},
	{68, 1097},
	{69, 1098},
	{70, 1099},
	{71, 1100},
	{72, 1101},
	{73, 1103},
	{74, 1104},
	{75, 1105},
	{76, 1106},
	{77, 1107},
	{78, 1108},
	{79, 1110},
	{80, 1111},
	{81, 1112},
	{82, 1113},
	{83, 1114},
	{84, 1116},
	{85, 1117},
	{86, 1118},
	{87, 1119},
	{88, 1120},
	{89, 1121},
	{90, 1123},
	{91, 1124},
	{92, 1125},
	{93, 1126},
	{94, 1128},
	{95, 1129},
	{96, 1130},
	{97, 1131},
	{98, 1132},
	{99, 1134},
	{100, 1135},
	{101, 1136},
	{102, 1137},
	{103, 1139},
	{104, 1140},
	{105, 1141},
	{106, 1142},
	{107, 1143},
	{108, 1145},
	{109, 1146},
	{110, 1147},
	{111, 1148},
	{112, 1150},
	{113, 1151},
	{114, 1152},
	{115, 1154},
	{116, 1155},
	{117, 1156},
	{118, 1157},
	{119, 1159},
	{120, 1160},
	{121, 1161},
	{122, 1162},
	{123, 1164},
	{124, 1165},
	{125, 1166},
	{126, 1168},
	{127, 1169},
	{128, 1170},
	{129, 1172},
	{130, 1173},
	{131, 1174},
	{132, 1176},
	{133, 1177},
	{134, 1178},
	{135, 1180},
	{136, 1181},
	{137, 1182},
	{138, 1183},
	{139, 1185},
	{140, 1186},
	{141, 1188},
	{142, 1189},
	{143, 1190},
	{144, 1192},
	{145, 1193},
	{146, 1194},
	{147, 1196},
	{148, 1197},
	{149, 1198},
	{150, 1200},
	{151, 1201},
	{152, 1202},
	{153, 1204},
	{154, 1205},
	{155, 1207},
	{156, 1208},
	{157, 1209},
	{158, 1211},
	{159, 1212},
	{160, 1214},
	{161, 1215},
	{162, 1216},
	{163, 1218},
	{164, 1219},
	{165, 1221},
	{166, 1222},
	{167, 1224},
	{168, 1225},
	{169, 1226},
	{170, 1228},
	{171, 1229},
	{172, 1231},
	{173, 1232},
	{174, 1234},
	{175, 1235},
	{176, 1237},
	{177, 1238},
	{178, 1239},
	{179, 1241},
	{180, 1242},
	{181, 1244},
	{182, 1245},
	{183, 1247},
	{184, 1248},
	{185, 1250},
	{186, 1251},
	{187, 1253},
	{188, 1254},
	{189, 1256},
	{190, 1257},
	{191, 1259},
	{192, 1260},
	{193, 1262},
	{194, 1263},
	{195, 1265},
	{196, 1266},
	{197, 1268},
	{198, 1269},
	{199, 1271},
	{200, 1273},
	{201, 1274},
	{202, 1276},
	{203, 1277},
	{204, 1279},
	{205, 1280},
	{206, 1282},
	{207, 1283},
	{208, 1285},
	{209, 1287},
	{210, 1288},
	{211, 1290},
	{212, 1291},
	{213, 1293},
	{214, 1295},
	{215, 1296},
	{216, 1298},
	{217, 1299},
	{218, 1301},
	{219, 1303},
	{220, 1304},
	{221, 1306},
	{222, 1307},
	{223, 1309},
	{224, 1311},
	{225, 1312},
	{226, 1314},
	{227, 1316},
	{228, 1317},
	{229, 1319},
	{230, 1321},
	{231, 1322},
	{232, 1324},
	{233, 1326},
	{234, 1327},
	{235, 1329},
	{236, 1331},
	{237, 1332},
	{238, 1334},
	{239, 1336},
	{240, 1337},
	{241, 1339},
	{242, 1341},
	{243, 1343},
	{244, 1344},
	{245, 1346},
	{246, 1348},
	{247, 1350},
	{248, 1351},
	{249, 1353},
	{250, 1355},
	{251, 1356},
	{252, 1358},
	{253, 1360},
	{254, 1362},
	{255, 1364},
	{256, 1365},
	{257, 1367},
	{258, 1369},
	{259, 1371},
	{260, 1372},
	{261, 1374},
	{262, 1376},
	{263, 1378},
	{264, 1380},
	{265, 1382},
	{266, 1383},
	{267, 1385},
	{268, 1387},
	{269, 1389},
	{270, 1391},
	{271, 1393},
	{272, 1394},
	{273, 1396},
	{274, 1398},
	{275, 1400},
	{276, 1402},
	{277, 1404},
	{278, 1406},
	{279, 1407},
	{280, 1409},
	{281, 1411},
	{282, 1413},
	{283, 1415},
	{284, 1417},
	{285, 1419},
	{286, 1421},
	{287, 1423},
	{288, 1425},
	{289, 1427},
	{290, 1429},
	{291, 1431},
	{292, 1432},
	{293, 1434},
	{294, 1436},
	{295, 1438},
	{296, 1440},
	{297, 1442},
	{298, 1444},
	{299, 1446},
	{300, 1448},
	{301, 1450},
	{302, 1452},
	{303, 1454},
	{304, 1456},
	{305, 1458},
	{306, 1460},
	{307, 1462},
	{308, 1464},
	{309, 1467},
	{310, 1469},
	{311, 1471},
	{312, 1473},
	{313, 1475},
	{314, 1477},
	{315, 1479},
	{316, 1481},
	{317, 1483},
	{318, 1485},
	{319, 1487},
	{320, 1489},
	{321, 1492},
	{322, 1494},
	{323, 1496},
	{324, 1498},
	{325, 1500},
	{326, 1502},
	{327, 1504},
	{328, 1507},
	{329, 1509},
	{330, 1511},
	{331, 1513},
	{332, 1515},
	{333, 1517},
	{334, 1520},
	{335, 1522},
	{336, 1524},
	{337, 1526},
	{338, 1529},
	{339, 1531},
	{340, 1533},
	{341, 1535},
	{342, 1537},
	{343, 1540},
	{344, 1542},
	{345, 1544},
	{346, 1547},
	{347, 1549},
	{348, 1551},
	{349, 1553},
	{350, 1556},
	{351, 1558},
	{352, 1560},
	{353, 1563},
	{354, 1565},
	{355, 1567},
	{356, 1570},
	{357, 1572},
	{358, 1574},
	{359, 1577},
	{360, 1579},
	{361, 1582},
	{362, 1584},
	{363, 1586},
	{364, 1589},
	{365, 1591},
	{366, 1594},
	{367, 1596},
	{368, 1598},
	{369, 1601},
	{370, 1603},
	{371, 1606},
	{372, 1608},
	{373, 1611},
	{374, 1613},
	{375, 1616},
	{376, 1618},
	{377, 1621},
	{378, 1623},
	{379, 1626},
	{380, 1628},
	{381, 1631},
	{382, 1633},
	{383, 1636},
	{384, 1638},
	{385, 1641},
	{386, 1644},
	{387, 1646},
	{388, 1649},
	{389, 1651},
	{390, 1654},
	{391, 1657},
	{392, 1659},
	{393, 1662},
	{394, 1664},
	{395, 1667},
	{396, 1670},
	{397, 1672},
	{398, 1675},
	{399, 1678},
	{400, 1680},
	{401, 1683},
	{402, 1686},
	{403, 1689},
	{404, 1691},
	{405, 1694},
	{406, 1697},
	{407, 1699},
	{408, 1702},
	{409, 1705},
	{410, 1708},
	{411, 1711},
	{412, 1713},
	{413, 1716},
	{414, 1719},
	{415, 1722},
	{416, 1725},
	{417, 1727},
	{418, 1730},
	{419, 1733},
	{420, 1736},
	{421, 1739},
	{422, 1742},
	{423, 1745},
	{424, 1748},
	{425, 1751},
	{426, 1753},
	{427, 1756},
	{428, 1759},
	{429, 1762},
	{430, 1765},
	{431, 1768},
	{432, 1771},
	{433, 1774},
	{434, 1777},
	{435, 1780},
	{436, 1783},
	{437, 1786},
	{438, 1789},
	{439, 1792},
	{440, 1796},
	{441, 1799},
	{442, 1802},
	{443, 1805},
	{444, 1808},
	{445, 1811},
	{446, 1814},
	{447, 1817},
	{448, 1820},
	{449, 1824},
	{450, 1827},
	{451, 1830},
	{452, 1833},
	{453, 1836},
	{454, 1840},
	{455, 1843},
	{456, 1846},
	{457, 1849},
	{458, 1853},
	{459, 1856},
	{460, 1859},
	{461, 1862},
	{462, 1866},
	{463, 1869},
	{464, 1872},
	{465, 1876},
	{466, 1879},
	{467, 1883},
	{468, 1886},
	{469, 1889},
	{470, 1893},
	{471, 1896},
	{472, 1900},
	{473, 1903},
	{474, 1907},
	{475, 1910},
	{476, 1913},
	{477, 1917},
	{478, 1920},
	{479, 1924},
	{480, 1928},
	{481, 1931},
	{482, 1935},
	{483, 1938},
	{484, 1942},
	{485, 1945},
	{486, 1949},
	{487, 1953},
	{488, 1956},
	{489, 1960},
	{490, 1964},
	{491, 1967},
	{492, 1971},
	{493, 1975},
	{494, 1978},
	{495, 1982},
	{496, 1986},
	{497, 1990},
	{498, 1993},
	{499, 1997},
	{500, 2001},
	{501, 2005},
	{502, 2009},
	{503, 2013},
	{504, 2016},
	{505, 2020},
	{506, 2024},
	{507, 2028},
	{508, 2032},
	{509, 2036},
	{510, 2040},
	{511, 2044},
	{512, 2048},
	{513, 2052},
	{514, 2056},
	{515, 2060},
	{516, 2064},
	{517, 2068},
	{518, 2072},
	{519, 2076},
	{520, 2081},
	{521, 2085},
	{522, 2089},
	{523, 2093},
	{524, 2097},
	{525, 2101},
	{526, 2106},
	{527, 2110},
	{528, 2114},
	{529, 2118},
	{530, 2123},
	{531, 2127},
	{532, 2131},
	{533, 2136},
	{534, 2140},
	{535, 2144},
	{536, 2149},
	{537, 2153},
	{538, 2158},
	{539, 2162},
	{540, 2166},
	{541, 2171},
	{542, 2175},
	{543, 2180},
	{544, 2185},
	{545, 2189},
	{546, 2194},
	{547, 2198},
	{548, 2203},
	{549, 2208},
	{550, 2212},
	{551, 2217},
	{552, 2222},
	{553, 2226},
	{554, 2231},
	{555, 2236},
	{556, 2241},
	{557, 2245},
	{558, 2250},
	{559, 2255},
	{560, 2260},
	{561, 2265},
	{562, 2270},
	{563, 2275},
	{564, 2280},
	{565, 2284},
	{566, 2289},
	{567, 2294},
	{568, 2300},
	{569, 2305},
	{570, 2310},
	{571, 2315},
	{572, 2320},
	{573, 2325},
	{574, 2330},
	{575, 2335},
	{576, 2341},
	{577, 2346},
	{578, 2351},
	{579, 2356},
	{580, 2362},
	{581, 2367},
	{582, 2372},
	{583, 2378},
	{584, 2383},
	{585, 2389},
	{586, 2394},
	{587, 2399},
	{588, 2405},
	{589, 2411},
	{590, 2416},
	{591, 2422},
	{592, 2427},
	{593, 2433},
	{594, 2439},
	{595, 2444},
	{596, 2450},
	{597, 2456},
	{598, 2461},
	{599, 2467},
	{600, 2473},
	{601, 2479},
	{602, 2485},
	{603, 2491},
	{604, 2497},
	{605, 2503},
	{606, 2509},
	{607, 2515},
	{608, 2521},
	{609, 2527},
	{610, 2533},
	{611, 2539},
	{612, 2545},
	{613, 2551},
	{614, 2558},
	{615, 2564},
	{616, 2570},
	{617, 2576},
	{618, 2583},
	{619, 2589},
	{620, 2595},
	{621, 2602},
	{622, 2608},
	{623, 2615},
	{624, 2621},
	{625, 2628},
	{626, 2635},
	{627, 2641},
	{628, 2648},
	{629, 2655},
	{630, 2661},
	{631, 2668},
	{632, 2675},
	{633, 2682},
	{634, 2689},
	{635, 2696},
	{636, 2703},
	{637, 2709},
	{638, 2717},
	{639, 2724},
	{640, 2731},
	{641, 2738},
	{642, 2745},
	{643, 2752},
	{644, 2759},
	{645, 2767},
	{646, 2774},
	{647, 2781},
	{648, 2789},
	{649, 2796},
	{650, 2804},
	{651, 2811},
	{652, 2819},
	{653, 2826},
	{654, 2834},
	{655, 2842},
	{656, 2849},
	{657, 2857},
	{658, 2865},
	{659, 2873},
	{660, 2881},
	{661, 2889},
	{662, 2897},
	{663, 2905},
	{664, 2913},
	{665, 2921},
	{666, 2929},
	{667, 2937},
	{668, 2945},
	{669, 2954},
	{670, 2962},
	{671, 2970},
	{672, 2979},
	{673, 2987},
	{674, 2996},
	{675, 3005},
	{676, 3013},
	{677, 3022},
	{678, 3031},
	{679, 3039},
	{680, 3048},
	{681, 3057},
	{682, 3066},
	{683, 3075},
	{684, 3084},
	{685, 3093},
	{686, 3102},
	{687, 3111},
	{688, 3121},
	{689, 3130},
	{690, 3139},
	{691, 3149},
	{692, 3158},
	{693, 3168},
	{694, 3178},
	{695, 3187},
	{696, 3197},
	{697, 3207},
	{698, 3216},
	{699, 3226},
	{700, 3236},
	{701, 3246},
	{702, 3256},
	{703, 3267},
	{704, 3277},
	{705, 3287},
	{706, 3297},
	{707, 3308},
	{708, 3318},
	{709, 3329},
	{710, 3339},
	{711, 3350},
	{712, 3361},
	{713, 3372},
	{714, 3383},
	{715, 3393},
	{716, 3404},
	{717, 3416},
	{718, 3427},
	{719, 3438},
	{720, 3449},
	{721, 3461},
	{722, 3472},
	{723, 3484},
	{724, 3495},
	{725, 3507},
	{726, 3519},
	{727, 3531},
	{728, 3542},
	{729, 3554},
	{730, 3567},
	{731, 3579},
	{732, 3591},
	{733, 3603},
	{734, 3616},
	{735, 3628},
	{736, 3641},
	{737, 3654},
	{738, 3666},
	{739, 3679},
	{740, 3692},
	{741, 3705},
	{742, 3718},
	{743, 3732},
	{744, 3745},
	{745, 3758},
	{746, 3772},
	{747, 3785},
	{748, 3799},
	{749, 3813},
	{750, 3827},
	{751, 3841},
	{752, 3855},
	{753, 3869},
	{754, 3884},
	{755, 3898},
	{756, 3913},
	{757, 3927},
	{758, 3942},
	{759, 3957},
	{760, 3972},
	{761, 3987},
	{762, 4002},
	{763, 4018},
	{764, 4033},
	{765, 4049},
	{766, 4064},
	{767, 4080},
	{768, 4096},
	{769, 4112},
	{770, 4128},
	{771, 4145},
	{772, 4161},
	{773, 4178},
	{774, 4194},
	{775, 4211},
	{776, 4228},
	{777, 4245},
	{778, 4262},
	{779, 4280},
	{780, 4297},
	{781, 4315},
	{782, 4333},
	{783, 4351},
	{784, 4369},
	{785, 4387},
	{786, 4406},
	{787, 4424},
	{788, 4443},
	{789, 4462},
	{790, 4481},
	{791, 4500},
	{792, 4520},
	{793, 4539},
	{794, 4559},
	{795, 4579},
	{796, 4599},
	{797, 4619},
	{798, 4640},
	{799, 4660},
	{800, 4681},
	{801, 4702},
	{802, 4723},
	{803, 4745},
	{804, 4766},
	{805, 4788},
	{806, 4810},
	{807, 4832},
	{808, 4855},
	{809, 4877},
	{810, 4900},
	{811, 4923},
	{812, 4946},
	{813, 4970},
	{814, 4993},
	{815, 5017},
	{816, 5041},
	{817, 5066},
	{818, 5090},
	{819, 5115},
	{820, 5140},
	{821, 5165},
	{822, 5191},
	{823, 5217},
	{824, 5243},
	{825, 5269},
	{826, 5296},
	{827, 5323},
	{828, 5350},
	{829, 5377},
	{830, 5405},
	{831, 5433},
	{832, 5461},
	{833, 5490},
	{834, 5519},
	{835, 5548},
	{836, 5578},
	{837, 5607},
	{838, 5638},
	{839, 5668},
	{840, 5699},
	{841, 5730},
	{842, 5761},
	{843, 5793},
	{844, 5825},
	{845, 5858},
	{846, 5891},
	{847, 5924},
	{848, 5958},
	{849, 5992},
	{850, 6026},
	{851, 6061},
	{852, 6096},
	{853, 6132},
	{854, 6168},
	{855, 6205},
	{856, 6242},
	{857, 6279},
	{858, 6317},
	{859, 6355},
	{860, 6394},
	{861, 6433},
	{862, 6473},
	{863, 6513},
	{864, 6554},
	{865, 6595},
	{866, 6637},
	{867, 6679},
	{868, 6722},
	{869, 6765},
	{870, 6809},
	{871, 6853},
	{872, 6899},
	{873, 6944},
	{874, 6990},
	{875, 7037},
	{876, 7085},
	{877, 7133},
	{878, 7182},
	{879, 7232},
	{880, 7282},
	{881, 7333},
	{882, 7384},
	{883, 7437},
	{884, 7490},
	{885, 7544},
	{886, 7598},
	{887, 7654},
	{888, 7710},
	{889, 7767},
	{890, 7825},
	{891, 7884},
	{892, 7944},
	{893, 8004},
	{894, 8066},
	{895, 8128},
	{896, 8192},
	{897, 8257},
	{898, 8322},
	{899, 8389},
	{900, 8456},
	{901, 8525},
	{902, 8595},
	{903, 8666},
	{904, 8738},
	{905, 8812},
	{906, 8886},
	{907, 8962},
	{908, 9039},
	{909, 9118},
	{910, 9198},
	{911, 9279},
	{912, 9362},
	{913, 9447},
	{914, 9533},
	{915, 9620},
	{916, 9709},
	{917, 9800},
	{918, 9892},
	{919, 9986},
	{920, 10082},
	{921, 10180},
	{922, 10280},
	{923, 10382},
	{924, 10486},
	{925, 10592},
	{926, 10669},
	{927, 10810},
	{928, 10923},
	{929, 11038},
	{930, 11155},
	{931, 11275},
	{932, 11398},
	{933, 11523},
	{934, 11651},
	{935, 11782},
	{936, 11916},
	{937, 12053},
	{938, 12193},
	{939, 12336},
	{940, 12483},
	{941, 12633},
	{942, 12787},
	{943, 12945},
	{944, 13107},
	{945, 13273},
	{946, 13443},
	{947, 13618},
	{948, 13797},
	{949, 13981},
	{950, 14170},
	{951, 14364},
	{952, 14564},
	{953, 14769},
	{954, 14980},
	{955, 15197},
	{956, 15420},
	{957, 15650},
	{958, 15888},
	{959, 16132},
	{960, 16384},
	{961, 16644},
	{962, 16913},
	{963, 17190},
	{964, 17476},
	{965, 17772},
	{966, 18079},
	{967, 18396},
	{968, 18725},
	{969, 19065},
	{970, 19418},
	{971, 19784},
	{972, 20165},
	{973, 20560},
	{974, 20971},
	{975, 21399},
	{976, 21845},
	{977, 22310},
	{978, 22795},
	{979, 23302},
	{980, 23831},
	{981, 24385},
	{982, 24966},
	{983, 25575},
	{984, 26214},
	{985, 26887},
	{986, 27594},
	{987, 28340},
	{988, 29127},
	{989, 29959},
	{990, 30840},
	{991, 31775},
	{992, 32768},

};
#endif /* SENSOR_AGAIN_TABLE */

unsigned int imx586_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
	/* Analog gain table */
	struct again_lut *lut = imx586_again_lut;
	while (lut->gain <= imx586_attr.again.max) {
		if (isp_gain == 0) {
			*sensor_again = lut[0].value;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == imx586_attr.again.max) && (isp_gain >= lut->gain)) {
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
unsigned int imx586_alloc_again_short(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
	/* Analog gain table */
	struct again_lut *lut = imx586_again_lut;
	while (lut->gain <= imx586_attr.again_short.max) {
		if (isp_gain == 0) {
			*sensor_again = 0;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == imx586_attr.again_short.max) && (isp_gain >= lut->gain)) {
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

unsigned int imx586_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

#ifdef SENSOR_HCG
unsigned int imx586_alloc_hcg(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg)
{

	return isp_gain;
}
#endif /* SENSOR_HCG */

#ifdef SENSOR_HCG_SHORT
unsigned int imx586_alloc_hcg_short(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg)
{

	return isp_gain;
}
#endif /* SENSOR_HCG_SHORT */

struct tx_isp_mipi_bus imx586_mipi_linear = {
	.mode = SENSOR_MIPI_SONY_MODE,
	.clk = 800,
	.lans = 4,
	.image_twidth = 4000,
	.image_theight = 3000,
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

struct tx_isp_dvp_bus imx586_dvp = {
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

struct tx_isp_sensor_attribute imx586_attr = {
	.name = "imx586",
	.chip_id = 0x0586,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x1a,
	.sensor_ctrl.alloc_again = imx586_alloc_again,
	.sensor_ctrl.alloc_dgain = imx586_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = imx586_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct regval_list imx586_init_regs_3840_2160_30fps_mipi[] = {
	{0x0136, 0x18},
	{0x0137, 0x00},
	{0x3C7E, 0x01},
	{0x3C7F, 0x03},
	{0x0111, 0x02},
	{0x3702, 0x1F},
	{0x3706, 0x17},
	{0x3707, 0x6F},
	{0x3C00, 0x10},
	{0x3C01, 0x10},
	{0x3C02, 0x10},
	{0x3C03, 0x10},
	{0x3C04, 0x10},
	{0x3C05, 0x01},
	{0x3C06, 0x00},
	{0x3C07, 0x00},
	{0x3C08, 0x03},
	{0x3C09, 0xFF},
	{0x3C0A, 0x01},
	{0x3C0B, 0x00},
	{0x3C0C, 0x00},
	{0x3C0D, 0x03},
	{0x3C0E, 0xFF},
	{0x3C0F, 0x20},
	{0x4D14, 0xA6},
	{0x4D29, 0xB0},
	{0x4D45, 0x56},
	{0x4D49, 0x00},
	{0x4D53, 0xCF},
	{0x4D55, 0x00},
	{0x4D5C, 0xA6},
	{0x4D71, 0xB0},
	{0x4D8D, 0x86},
	{0x4D91, 0x00},
	{0x4D99, 0x3C},
	{0x4D9B, 0x17},
	{0x4D9D, 0x00},
	{0x4DA4, 0xA6},
	{0x4DB9, 0xB0},
	{0x4DD5, 0x7A},
	{0x4DD9, 0x00},
	{0x4DE3, 0xED},
	{0x4DE5, 0x00},
	{0x4DEC, 0xA6},
	{0x4E01, 0xB0},
	{0x4E1D, 0x4A},
	{0x4E2B, 0x69},
	{0x4E2D, 0x00},
	{0x4E34, 0xA6},
	{0x4E49, 0xB0},
	{0x4E65, 0x49},
	{0x4E69, 0x00},
	{0x4E73, 0x7C},
	{0x4E75, 0x00},
	{0x4E81, 0x0D},
	{0x4E87, 0x82},
	{0x4E95, 0xBF},
	{0x4E97, 0x00},
	{0x5715, 0x09},
	{0x5717, 0x93},
	{0x5729, 0x93},
	{0x572B, 0x0A},
	{0x572D, 0x0C},
	{0x572F, 0x93},
	{0x57BF, 0x5C},
	{0x5855, 0xA0},
	{0x5863, 0x9E},
	{0x586F, 0xA4},
	{0x5C49, 0x59},
	{0x5C4A, 0x01},
	{0x5C4B, 0x9C},
	{0x5D0A, 0x01},
	{0x5D0B, 0x93},
	{0x5D28, 0x01},
	{0x5D29, 0x93},
	{0x5D4A, 0x01},
	{0x5D4B, 0x93},
	{0x5D68, 0x01},
	{0x5D69, 0x93},
	{0x646F, 0x1E},
	{0x6607, 0x1E},
	{0x6630, 0x1E},
	{0x6659, 0x1E},
	{0x6682, 0x1E},
	{0x66AB, 0x1E},
	{0x66D4, 0x1E},
	{0x66FD, 0x1E},
	{0x6726, 0x1E},
	{0x674F, 0x1E},
	{0x6778, 0x1E},
	{0x6C1C, 0x00},
	{0x6C1D, 0x01},
	{0x6C1E, 0x03},
	{0x6C1F, 0x04},
	{0x6C60, 0x95},
	{0x6C61, 0x3B},
	{0x6C66, 0x01},
	{0x6C67, 0x85},
	{0x6C68, 0x52},
	{0x6C6E, 0x99},
	{0x6C6F, 0x14},
	{0x6C76, 0x75},
	{0x6C77, 0x79},
	{0x6C7D, 0x95},
	{0x6C7E, 0x8B},
	{0x6C83, 0x01},
	{0x6C84, 0x45},
	{0x6C85, 0x62},
	{0x6C8B, 0x89},
	{0x6C8C, 0x19},
	{0x6C92, 0x1C},
	{0x6C94, 0xB9},
	{0x6C99, 0x05},
	{0x6C9A, 0x89},
	{0x6C9B, 0x4B},
	{0x6CA1, 0xE5},
	{0x6CA2, 0x56},
	{0x6CA8, 0x81},
	{0x6CA9, 0x15},
	{0x6CAF, 0x22},
	{0x6CB0, 0xA5},
	{0x6CB1, 0xF9},
	{0x6CB6, 0x05},
	{0x6CB7, 0x09},
	{0x6CB8, 0x4B},
	{0x6CBD, 0x01},
	{0x6CBE, 0x4A},
	{0x6CBF, 0x56},
	{0x6CC5, 0x82},
	{0x6CC6, 0x96},
	{0x6CCC, 0x22},
	{0x6CCD, 0x75},
	{0x6CCE, 0xF9},
	{0x6CD3, 0x05},
	{0x6CD4, 0x89},
	{0x6CD5, 0x3B},
	{0x6CDB, 0xE5},
	{0x6CDC, 0x52},
	{0x6CE2, 0x81},
	{0x6CE3, 0x15},
	{0x6CE9, 0x22},
	{0x6CEA, 0xA5},
	{0x6CEB, 0x79},
	{0x6CF0, 0x05},
	{0x6CF1, 0x09},
	{0x6CF2, 0x4B},
	{0x6CF7, 0x01},
	{0x6CF8, 0x6A},
	{0x6CF9, 0x52},
	{0x6F29, 0x07},
	{0x6F2A, 0x08},
	{0x7103, 0x92},
	{0x7104, 0x95},
	{0x710A, 0x22},
	{0x710B, 0x75},
	{0x710C, 0xB9},
	{0x7111, 0x05},
	{0x7112, 0x89},
	{0x7113, 0x0B},
	{0x7119, 0xE5},
	{0x711A, 0x46},
	{0x7120, 0x61},
	{0x7121, 0x11},
	{0x7127, 0x28},
	{0x7128, 0x64},
	{0x7129, 0xB9},
	{0x712E, 0x04},
	{0x712F, 0x89},
	{0x7130, 0x0B},
	{0x7135, 0x01},
	{0x7136, 0x65},
	{0x7137, 0x46},
	{0x713D, 0xA1},
	{0x713E, 0x12},
	{0x7144, 0x28},
	{0x7145, 0x64},
	{0x7146, 0xB9},
	{0x714B, 0x05},
	{0x714C, 0x89},
	{0x714D, 0x2B},
	{0x7153, 0xE5},
	{0x7154, 0x4E},
	{0x715A, 0x61},
	{0x715B, 0x14},
	{0x7161, 0x1C},
	{0x7162, 0xA5},
	{0x7163, 0x79},
	{0x7168, 0x07},
	{0x7169, 0x09},
	{0x716A, 0x3B},
	{0x716F, 0x01},
	{0x7170, 0xA5},
	{0x7171, 0x52},
	{0x7177, 0x72},
	{0x7178, 0x14},
	{0x717E, 0x1C},
	{0x7180, 0x79},
	{0x71C4, 0xE4},
	{0x71C9, 0xC9},
	{0x71CD, 0x9D},
	{0x71D0, 0xC9},
	{0x71D4, 0x9D},
	{0x71D7, 0xC9},
	{0x71D9, 0xE2},
	{0x71DA, 0x75},
	{0x9004, 0x10},
	{0x9200, 0xF4},
	{0x9201, 0xA7},
	{0x9202, 0xF4},
	{0x9203, 0xAA},
	{0x9204, 0xF4},
	{0x9205, 0xAD},
	{0x9206, 0xF4},
	{0x9207, 0xB0},
	{0x9208, 0xF4},
	{0x9209, 0xB3},
	{0x920A, 0xB7},
	{0x920B, 0x34},
	{0x920C, 0xB7},
	{0x920D, 0x36},
	{0x920E, 0xB7},
	{0x920F, 0x37},
	{0x9210, 0xB7},
	{0x9211, 0x38},
	{0x9212, 0xB7},
	{0x9213, 0x39},
	{0x9214, 0xB7},
	{0x9215, 0x3A},
	{0x9216, 0xB7},
	{0x9217, 0x3C},
	{0x9218, 0xB7},
	{0x9219, 0x3D},
	{0x921A, 0xB7},
	{0x921B, 0x3E},
	{0x921C, 0xB7},
	{0x921D, 0x3F},
	{0x921E, 0x77},
	{0x921F, 0x77},
	{0x9385, 0x3C},
	{0x9387, 0x3C},
	{0x9389, 0x3C},
	{0x938B, 0x26},
	{0x938D, 0x26},
	{0x938F, 0x3C},
	{0x9391, 0x3C},
	{0x9393, 0x32},
	{0x9395, 0x26},
	{0x9397, 0x26},
	{0x9399, 0x78},
	{0x939B, 0x78},
	{0x939D, 0x5A},
	{0x939F, 0x26},
	{0x93A1, 0x26},
	{0x93A3, 0x8C},
	{0x93A5, 0x8C},
	{0x93A7, 0x78},
	{0x93A9, 0x26},
	{0x93AB, 0x26},
	{0x93AD, 0x78},
	{0x93AF, 0x78},
	{0x93B1, 0x5A},
	{0x93B3, 0x26},
	{0x93B5, 0x26},
	{0x93B7, 0x50},
	{0x93B9, 0x50},
	{0x93BB, 0x50},
	{0x93BD, 0x26},
	{0x93BF, 0x26},
	{0x93C1, 0x78},
	{0x93C3, 0x78},
	{0x93C5, 0x5A},
	{0x93C7, 0x26},
	{0x93C9, 0x26},
	{0x93CB, 0x8C},
	{0x93CD, 0x8C},
	{0x93CF, 0x78},
	{0x93D1, 0x26},
	{0x93D3, 0x26},
	{0x93D5, 0x78},
	{0x93D7, 0x78},
	{0x93D9, 0x5A},
	{0x93DB, 0x26},
	{0x93DD, 0x26},
	{0x93DF, 0x50},
	{0x93E1, 0x50},
	{0x93E3, 0x50},
	{0x93E5, 0x26},
	{0x93E7, 0x26},
	{0x9810, 0x14},
	{0x9814, 0x14},
	{0x99B2, 0x20},
	{0x99B3, 0x0F},
	{0x99B4, 0x0F},
	{0x99B5, 0x0F},
	{0x99B6, 0x0F},
	{0x99E4, 0x0F},
	{0x99E5, 0x0F},
	{0x99E6, 0x0F},
	{0x99E7, 0x0F},
	{0x99E8, 0x0F},
	{0x99E9, 0x0F},
	{0x99EA, 0x0F},
	{0x99EB, 0x0F},
	{0x99EC, 0x0F},
	{0x99ED, 0x0F},
	{0xBC76, 0x0E},
	{0xBC77, 0x98},
	{0xBC79, 0xA0},
	{0xBC7B, 0xB8},
	{0xBC7C, 0x10},
	{0xBC7D, 0xA0},
	{0xBC7F, 0x30},
	{0xC61D, 0x00},
	{0xC625, 0x00},
	{0xC638, 0x03},
	{0xC63B, 0x01},
	{0x0112, 0x0A},
	{0x0113, 0x0A},
	{0x0114, 0x03},
	{0x0342, 0x1E}, // hts = 0x1ec0@25fps = 7872
	{0x0343, 0xC0}, //
	{0x0340, 0x0B}, // vts = 0xbf4@25fps = 3060
	{0x0341, 0xF4}, //
	{0x0344, 0x00},
	{0x0345, 0x00},
	{0x0346, 0x00},
	{0x0347, 0x00},
	{0x0348, 0x1F},
	{0x0349, 0x3F},
	{0x034A, 0x17},
	{0x034B, 0x6F},
	{0x0220, 0x22},
	{0x0222, 0x01},
	{0x0900, 0x01},
	{0x0901, 0x22},
	{0x0902, 0x08},
	{0x3140, 0x00},
	{0x3246, 0x81},
	{0x3247, 0x81},
	{0x3F15, 0x00},
	{0x0401, 0x00},
	{0x0404, 0x00},
	{0x0405, 0x10},
	{0x0408, 0x00},
	{0x0409, 0x00},
	{0x040A, 0x00},
	{0x040B, 0x00},
	{0x040C, 0x0F},
	{0x040D, 0xA0},
	{0x040E, 0x0B},
	{0x040F, 0xB8},
	{0x034C, 0x0F},
	{0x034D, 0xA0},
	{0x034E, 0x0B},
	{0x034F, 0xB8},
	{0x0301, 0x05},
	{0x0303, 0x04},
	{0x0305, 0x04},
	{0x0306, 0x00},
	{0x0307, 0xF9},
	{0x030B, 0x02},
	{0x030D, 0x06},
	{0x030E, 0x01},
	{0x030F, 0x90},
	{0x0310, 0x01},
	{0x3620, 0x00},
	{0x3621, 0x00},
	{0x3F0C, 0x01},
	{0x3F14, 0x00},
	{0x3F80, 0x00},
	{0x3F81, 0x00},
	{0x3FFC, 0x00},
	{0x3FFD, 0x00},
	{0x0202, 0x0B},
	{0x0203, 0xC4},
	{0x0224, 0x01},
	{0x0225, 0xF4},
	{0x3FE0, 0x01},
	{0x3FE1, 0xF4},
	{0x0204, 0x00},
	{0x0205, 0x00},
	{0x0216, 0x00},
	{0x0217, 0x70},
	{0x0218, 0x01},
	{0x0219, 0x00},
	{0x020E, 0x01},
	{0x020F, 0x00},
	{0x0210, 0x01},
	{0x0211, 0x00},
	{0x0212, 0x01},
	{0x0213, 0x00},
	{0x0214, 0x01},
	{0x0215, 0x00},
	{0x3FE2, 0x00},
	{0x3FE3, 0x00},
	{0x3FE4, 0x01},
	{0x3FE5, 0x00},
	{0x3E20, 0x01},
	{0x3E37, 0x01},
	{0xBCF1, 0x00},
	/* {0x0100, 0x01}, */
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

/*
 * the order of the imx586_win_sizes is [full_resolution, preview_resolution].
 */
static struct tx_isp_sensor_win_setting imx586_win_sizes[] = {
	{
		.width = 4000,
		.height = 3000,
		.fps = 30 << 16 | 1,
		.mbus_code = TISP_VI_FMT_SRGGB10_1X10,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs = imx586_init_regs_3840_2160_30fps_mipi,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &imx586_win_sizes[0];

/*
 * the part of driver was fixed.
 */

static struct regval_list imx586_stream_on_mipi[] = {
	{0x0100, 0x01},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

static struct regval_list imx586_stream_off_mipi[] = {
	{0x0100, 0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

#ifdef SENSOR_I2C_REG_8BIT
int imx586_read(struct tx_isp_subdev *sd, unsigned char reg,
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

int imx586_write(struct tx_isp_subdev *sd, unsigned char reg,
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
static int imx586_read_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	unsigned char val;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = imx586_read(sd, vals->reg_num, &val);
			/* printk("{0x%x, 0x%x}\n", vals->reg_num, val); */
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif

static int imx586_write_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = imx586_write(sd, vals->reg_num, vals->value);
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif /* SENSOR_I2C_REG_8BIT */

#ifdef SENSOR_I2C_REG_16BIT

int imx586_read(struct tx_isp_subdev *sd, uint16_t reg,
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

int imx586_write(struct tx_isp_subdev *sd, uint16_t reg,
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
static int imx586_read_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	unsigned char val;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = imx586_read(sd, vals->reg_num, &val);
			if (ret < 0)
				return ret;
		}
		vals++;
	}
	return 0;
}
#endif

static int imx586_write_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	while (vals->reg_num != SENSOR_REG_END) {
		if (vals->reg_num == SENSOR_REG_DELAY) {
			private_msleep(vals->value);
		} else {
			ret = imx586_write(sd, vals->reg_num, vals->value);
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif /* SENSOR_I2C_REG_16BIT */

static const char *imx586_get_divisible_clk_name(struct device *dev, int mclk)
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

static int imx586_clk_set(struct tx_isp_subdev *sd, struct clk *sclka, int mclk)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	const char *parent_name = NULL;
	struct clk *parent = NULL;
	unsigned long rate;
	int ret = ISP_SUCCESS;

	rate = clk_get_rate(sensor->mclk);
	if (((rate / 1000) % (mclk / 1000)) != 0) {
		parent_name = imx586_get_divisible_clk_name(&client->dev, mclk);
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

static int imx586_attr_set(struct tx_isp_subdev *sd, struct tx_isp_sensor_win_setting *wise)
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

static int imx586_setting_select(struct tx_isp_subdev *sd, int deboot)
{
	int ret = ISP_SUCCESS;

	switch (deboot) {
		case 0:
			wsize = &imx586_win_sizes[0];
			imx586_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

			imx586_attr.again.value = 1024;
			imx586_attr.again.max = 32768;
			imx586_attr.again.min = 1024;
			imx586_attr.again.apply_delay = 2;
			imx586_attr.dgain.value = 1024;
			imx586_attr.dgain.max = 1024;
			imx586_attr.dgain.min = 1024;

			imx586_attr.integration_time.value = 0xbc4;
			imx586_attr.integration_time.max = 3060 - 48;
			imx586_attr.integration_time.min = 2;
			imx586_attr.integration_time.apply_delay = 2;

			imx586_attr.total_width = 7872;
			imx586_attr.total_height = 3060;

			imx586_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
			imx586_attr.hcg.base_gain = ;
			imx586_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
			imx586_attr.again_short.value = ;
			imx586_attr.again_short.max = ;
			imx586_attr.again_short.min = ;
			imx586_attr.again_short.apply_delay = ;

			imx586_attr.integration_time_short.value = ;
			imx586_attr.integration_time_short.max = ;
			imx586_attr.integration_time_short.min = ;
			imx586_attr.integration_time_short.apply_delay = ;

			imx586_attr.wdr_cache = wdr_line * imx586_attr.total_width;

#ifdef SENSOR_HCG
			imx586_attr.hcg_short.base_gain = ;
			imx586_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

			memcpy((void *)(&(imx586_attr.mipi)), (void *)(&imx586_mipi_linear), sizeof(imx586_attr.mipi));
			break;
		default:
			ISP_ERROR("Have no this Setting Source!!!\n");
			break;
	}

	return ret;
}

static int imx586_attr_check(struct tx_isp_subdev *sd)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	struct clk *sclka;
	int ret = ISP_SUCCESS;

	imx586_setting_select(sd, info->default_boot);

	switch (info->video_interface) {
		case TISP_SENSOR_VI_MIPI_CSI0:
			imx586_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
			imx586_attr.mipi.index = 0;
			break;
		case TISP_SENSOR_VI_MIPI_CSI1:
			imx586_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
			imx586_attr.mipi.index = 1;
			break;
		case TISP_SENSOR_VI_DVP:
			imx586_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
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

		ret = imx586_clk_set(sd, sclka, SENSOR_MCLK);
		if (ret) {
			ISP_ERROR("MCLK configuration failed!!!\n");
		}
	}

	sensor->video.mbus.code = wsize->mbus_code;
	sensor->video.fps.value = wsize->fps;
	sensor->video.fps.max = wsize->fps;
	sensor->video.fps.apply_delay = 1;
	imx586_attr_set(sd, wsize);
	sensor->priv = wsize;

	return 0;

err_get_mclk:
	return -1;
}

static int imx586_detect(struct tx_isp_subdev *sd, unsigned int *ident)
{
	unsigned char v;
	int ret;

	ret = imx586_read(sd, 0x0016, &v);
	pr_debug("-----%s: %d ret = %d, v = 0x%02x\n", __func__, __LINE__, ret, v);
	if (ret < 0)
		return ret;
	if (v != SENSOR_CHIP_ID_H)
		return -ENODEV;
	*ident = v;

	ret = imx586_read(sd, 0x0017, &v);
	pr_debug("-----%s: %d ret = %d, v = 0x%02x\n", __func__, __LINE__, ret, v);
	if (ret < 0)
		return ret;
	if (v != SENSOR_CHIP_ID_L)
		return -ENODEV;
	*ident = (*ident << 8) | v;

	return 0;
}

static int imx586_g_chip_ident(struct tx_isp_subdev *sd,
							   struct tx_isp_chip_ident *chip)
{
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	unsigned int ident = 0;
	int ret = ISP_SUCCESS;

	imx586_attr_check(sd);
	if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
		if (info->rst_gpio != -1) {
			ret = private_gpio_request(info->rst_gpio, "imx586_reset");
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
			ret = private_gpio_request(info->pwdn_gpio, "imx586_pwdn");
			if (!ret) {
				private_gpio_direction_output(info->pwdn_gpio, 0);
				private_msleep(5);
				private_gpio_direction_output(info->pwdn_gpio, 1);
				private_msleep(5);
			} else {
				ISP_ERROR("gpio requrest fail %d\n", info->pwdn_gpio);
			}
		}
		ret = imx586_detect(sd, &ident);
		if (ret) {
			ISP_ERROR("chip found @ 0x%x (%s) is not an imx586 chip.\n",
					  client->addr, client->adapter->name);
			return ret;
		}
	}

	ISP_WARNING("===================================================\n");
	ISP_WARNING("Template version is %s\n", TVERSION);
	ISP_WARNING("Sensor driver version is %s\n", SENSOR_VERSION);
	ISP_WARNING("Sensor name is %s\n", imx586_attr.name);
	ISP_WARNING("Sensor chip found @ 0x%02x (%s)\n", client->addr, client->adapter->name);
	ISP_WARNING("Sensor video interface is %d\n", info->video_interface);
	ISP_WARNING("Sensor default boot is [%d-->%dx%d@(%d/%d)fps]\n",
				info->default_boot, wsize->width, wsize->height, wsize->fps >> 16, wsize->fps & 0xffff);
	ISP_WARNING("===================================================\n");

	if (chip) {
		memcpy(chip->name, "imx586", sizeof("imx586"));
		chip->ident = ident;
		chip->revision = SENSOR_VERSION;
	}

	if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
		ret = imx586_write_array(sd, wsize->regs);
		if (ret)
			return ret;
		sensor->video.state = TX_ISP_MODULE_INFO_INIT;
	}

	return 0;
}

static int __maybe_unused imx586_reset(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	return 0;
}

static int __maybe_unused imx586_init(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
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
		ret = imx586_attr_set(sd, wsize);
		sensor->video.state = TX_ISP_MODULE_INFO_DEINIT;
	}

	return ret;
}

static int imx586_g_register(struct tx_isp_subdev *sd, struct tx_isp_dbg_register *reg)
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
	ret = imx586_read(sd, reg->reg & 0xffff, &val);
	reg->val = val;
	reg->size = 2;

	return ret;
}

static int imx586_s_register(struct tx_isp_subdev *sd, const struct tx_isp_dbg_register *reg)
{
	int len = 0;

	len = strlen(sd->chip.name);
	if (len && strncmp(sd->chip.name, reg->name, len)) {
		return -EINVAL;
	}
	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;
	imx586_write(sd, reg->reg & 0xffff, reg->val & 0xff);

	return 0;
}

static int imx586_s_stream(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	int ret = ISP_SUCCESS;

	if (init->enable) {
		if (sensor->video.state == TX_ISP_MODULE_INFO_INIT) {
			ret = imx586_write_array(sd, imx586_stream_on_mipi);
			sensor->video.state = TX_ISP_MODULE_INFO_BUSY;
			pr_debug("imx586 stream on\n");
		}

	} else {
		if (sensor->video.state > TX_ISP_MODULE_INFO_SLAKE) {
			ret = imx586_write_array(sd, imx586_stream_off_mipi);
			sensor->video.state = TX_ISP_MODULE_INFO_INIT;
			pr_debug("imx586 stream off\n");
		}
	}

	return ret;
}

#ifndef SENSOR_TEST
#ifdef SENSOR_EXPO
static int imx586_set_expo(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;
	int it = value & 0xffff;
	int again = (value & 0xffff0000) >> 16;

	ret = imx586_write(sd, 0x0104, 0x01);
	ret = imx586_write(sd, 0x0350, 0x00);

	ret = imx586_write(sd, 0x0203, (unsigned char)(it & 0xff));
	ret += imx586_write(sd, 0x0202, (unsigned char)((it >> 8) & 0xff));

	ret += imx586_write(sd, 0x0205, (unsigned char)(again & 0xff));
	ret += imx586_write(sd, 0x0204, (unsigned char)(((again >> 8) & 0xff)));

	ret = imx586_write(sd, 0x0104, 0x00);

	return ret;
}
#else
static int imx586_set_integration_time(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;
	unsigned short shs = 0;
	unsigned short vmax = 0;
	int it = (value & 0xffff);
	int again = (value & 0xffff0000) >> 16;

	vmax = imx586_attr.total_height;
	shs = it;

	ret = imx586_write(sd, 0x0104, 0x01);
	ret = imx586_write(sd, 0x0350, 0x01);
	ret = imx586_write(sd, 0x0203, (unsigned char)(shs & 0xff));
	ret += imx586_write(sd, 0x0202, (unsigned char)((shs >> 8) & 0xff));

	ret = imx586_write(sd, 0x0104, 0x00);

	return ret;
}

static int imx586_set_analog_gain(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;
	int again = (value & 0xffff0000) >> 16;

	ret = imx586_write(sd, 0x0104, 0x01);
	ret += imx586_write(sd, 0x0205, (unsigned char)(value & 0xff));
	ret += imx586_write(sd, 0x0204, (unsigned char)(((value >> 8) & 0xff)));
	ret = imx586_write(sd, 0x0104, 0x00);

	return ret;
}
#endif /* SENSOR_EXPO */

static int imx586_set_digital_gain(struct tx_isp_subdev *sd, int value)
{
	return 0;
}

static int imx586_get_black_pedestal(struct tx_isp_subdev *sd, int value)
{
	return 0;
}

static int imx586_set_mode(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	if (wsize) {
		ret = imx586_attr_set(sd, wsize);
	}

	return ret;
}

static int imx586_set_fps(struct tx_isp_subdev *sd, int fps)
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
			sclk = 7872 * 3060 * 25; /**< HTS * VTS * FPS */
			max_fps = 25;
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
	ret += imx586_read(sd, 0x0342, &val);
	hts = val << 8;
	val = 0;
	ret += imx586_read(sd, 0x0343, &val);
	hts |= val;
	if (0 != ret) {
		ISP_ERROR("err: imx586 read err\n");
		return ret;
	}

	vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

	imx586_write(sd, 0x0340, (unsigned char)(vts >> 8));
	imx586_write(sd, 0x0341, (unsigned char)(vts & 0xff));

	if (0 != ret) {
		ISP_ERROR("err: imx586_write err\n");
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

static int imx586_set_hvflip(struct tx_isp_subdev *sd, void *arg)
{
#ifdef SENSOR_MIR_FLIP
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
	struct tx_isp_hvflip_par *par = (struct tx_isp_hvflip_par *)arg;
	int ret = ISP_SUCCESS;
	unsigned int mbus_code = wsize->mbus_code;
	unsigned char val = 0;

	par->drop_frame = 0;
	par->reset = 0;

	imx586_write(sd, 0x0100, 0x00);

	switch (par->hvflip) {
		case TX_ISP_SENSOR_HVFLIP_NOMAL:
			val = 0x00;
			mbus_code = TISP_VI_FMT_SRGGB10_1X10;
			break;
		case TX_ISP_SENSOR_HVFLIP_HFLIP:
			val = 0x01;
			mbus_code = TISP_VI_FMT_SRGGB10_1X10;
			break;
		case TX_ISP_SENSOR_HVFLIP_VFLIP:
			val = 0x02;
			mbus_code = TISP_VI_FMT_SRGGB10_1X10;
			break;
		case TX_ISP_SENSOR_HVFLIP_HVFLIP:
			val = 0x03;
			mbus_code = TISP_VI_FMT_SRGGB10_1X10;
			break;
	}
	ret = imx586_write(sd, 0x0101, val);

	/* Sensor翻转时要确认Bayer阵列是否跟着变化；本Sensor寄存器翻转不改变Bayer格式。 */
	sensor->video.hvflip_mode = par->hvflip;
	if (ret == ISP_SUCCESS) {
		sensor->video.mbus.code = mbus_code;
		sensor->video.mbus_change = 0;
	}

	imx586_write(sd, 0x0100, 0x01);

	return ret;
#else
	return -1;
#endif /* SENSOR_MIR_FLIP */
}

#ifdef SENSOR_WDR_2_FRAME
#ifdef SENSOR_EXPO
static int imx586_set_expo_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}
#else
static int imx586_set_analog_gain_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}

static int imx586_set_integration_time_short(struct tx_isp_subdev *sd, int value)
{
	int ret = ISP_SUCCESS;

	...;

	return ret;
}
#endif /* SENSOR_EXPO */

static int imx586_set_wdr_stop(struct tx_isp_subdev *sd, void *arg)
{
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	struct tx_isp_wdr_par *par = (struct tx_isp_wdr_par *)arg;
	int ret = ISP_SUCCESS;

	ret = imx586_write_array(sd, imx586_stream_off_mipi);
	if (par->wdr_en == 1) {
		if (par->boot == -1) {
			info->default_boot = 1;
		}
		imx586_setting_select(sd, 1);
		imx586_attr_set(sd, wsize);
	} else if (par->wdr_en == 0) {
		if (par->boot == -1) {
			info->default_boot = 0;
		}
		imx586_setting_select(sd, 0);
		imx586_attr_set(sd, wsize);
	} else {
		ISP_ERROR("Can not support this data type!!!");
		return -1;
	}

	return 0;
}

static int imx586_set_wdr(struct tx_isp_subdev *sd, void *arg)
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

	ret = imx586_write_array(sd, wsize->regs);
	ret = imx586_write_array(sd, imx586_stream_on_mipi);

	return 0;
}
#endif /* SENSOR_WDR_2_FRAME */

static int imx586_subdev_sensor_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
{
	long ret = 0;
	struct tx_isp_cmd_argdata *sensor_val = arg;

	switch (cmd) {
#ifdef SENSOR_EXPO
		case TX_ISP_IOCTL_SENSOR_EXPO:
			if (arg)
				ret = imx586_set_expo(sd, sensor_val->value);
			break;
#else
		case TX_ISP_IOCTL_SENSOR_INT_TIME:
			if (arg)
				ret = imx586_set_integration_time(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_AGAIN:
			if (arg)
				ret = imx586_set_analog_gain(sd, sensor_val->value);
			break;
#endif /* SENSOR_EXPO */
		case TX_ISP_IOCTL_SENSOR_DGAIN:
			if (arg)
				ret = imx586_set_digital_gain(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_BLACK_LEVEL:
			if (arg)
				ret = imx586_get_black_pedestal(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_RESIZE:
			if (arg)
				ret = imx586_set_mode(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_PREPARE_CHANGE:
			if (arg)
				ret = imx586_write_array(sd, imx586_stream_off_mipi);
			break;
		case TX_ISP_IOCTL_SENSOR_FINISH_CHANGE:
			if (arg)
				ret = imx586_write_array(sd, imx586_stream_on_mipi);
			break;
		case TX_ISP_IOCTL_SENSOR_FPS:
			if (arg)
				ret = imx586_set_fps(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_HVFLIP:
			if (arg)
				ret = imx586_set_hvflip(sd, (void *)sensor_val->value);
			break;
#ifdef SENSOR_WDR_2_FRAME
#ifdef SENSOR_EXPO
		case TX_ISP_IOCTL_SENSOR_EXPO_SHORT:
			if (arg)
				ret = imx586_set_expo_short(sd, sensor_val->value);
			break;
#else
		case TX_ISP_IOCTL_SENSOR_INT_TIME_SHORT:
			if (arg)
				ret = imx586_set_integration_time_short(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_AGAIN_SHORT:
			if (arg)
				ret = imx586_set_analog_gain_short(sd, sensor_val->value);
			break;
#endif /* SENSOR_EXPO */
		case TX_ISP_IOCTL_SENSOR_WDR:
			if (arg)
				ret = imx586_set_wdr(sd, (void *)sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_WDR_STOP:
			if (arg)
				ret = imx586_set_wdr_stop(sd, (void *)sensor_val->value);
			break;
#endif /* SENSOR_WDR_2_FRAME */
		default:
			break;
	}

	return ret;
}

static int imx586_subdev_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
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
				ret = imx586_g_chip_ident(sd, (struct tx_isp_chip_ident *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_G_REGISTER:
			if (arg)
				ret = imx586_g_register(sd, (struct tx_isp_dbg_register *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_S_REGISTER:
			if (arg)
				ret = imx586_s_register(sd, (const struct tx_isp_dbg_register *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_STREAM:
			if (arg)
				ret = imx586_s_stream(sd, (struct tx_isp_cmd_argdata *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_RELEASE:
			sd_to_sensor_device(sd)->video.state = TX_ISP_MODULE_INFO_DEINIT;
			break;
		default:
			ret = imx586_subdev_sensor_ioctl(sd, cmd, arg);
			break;
	}
	return ret;
}
#endif /* SENSOR_TEST */

static int imx586_probe(struct i2c_client *client,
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
	sensor->video.attr = &imx586_attr;
	sensor->video.state = TX_ISP_MODULE_INFO_SLAKE;
	sensor->dev = &client->dev;
	sd->ioctl = imx586_subdev_ioctl;
	tx_isp_set_subdevdata(sd, client);
	tx_isp_set_subdev_hostdata(sd, sensor);
	private_i2c_set_clientdata(client, sd);
#ifdef ZRT_SENSOR_WITHOUT_INIT
	if (zrt_sensor == 1) {
		zrt_sensor = 0;
		sensor->video.state = TX_ISP_MODULE_INFO_INIT;
	}
#endif /* ZRT_SENSOR_WITHOUT_INIT */

	pr_debug("probe ok ------->imx586\n");

	return 0;
}

static int imx586_remove(struct i2c_client *client)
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

static const struct i2c_device_id imx586_id[] = {
	{"imx586", 0},
	{}};
#ifndef CONFIG_ZERATUL
MODULE_DEVICE_TABLE(i2c, imx586_id);
#endif /* CONFIG_ZERATUL */

static struct i2c_driver imx586_driver = {
	.driver = {
#ifdef CONFIG_ZERATUL
		.owner = NULL,
#else
		.owner = THIS_MODULE,
#endif /* CONFIG_ZERATUL */
		.name = "imx586",
	},
	.probe = imx586_probe,
	.remove = imx586_remove,
	.id_table = imx586_id,
};

#ifndef CONFIG_ZERATUL
static __init int init_imx586(void)
{
	return private_i2c_add_driver(&imx586_driver);
}

static __exit void exit_imx586(void)
{
	private_i2c_del_driver(&imx586_driver);
}

module_init(init_imx586);
module_exit(exit_imx586);
#endif /* CONFIG_ZERATUL */

#ifdef CONFIG_ZERATUL
static int init_first_imx586(void)
{
	zrt_sensor = 1;
	return private_i2c_add_driver(&imx586_driver);
}

static void exit_first_imx586(void)
{
	private_i2c_del_driver(&imx586_driver);
}

struct tx_isp_sensor_fast_attr sensor0 = {
	.name = "imx586",
	.i2c_addr = 0x1a,
	.width = 4000,
	.height = 3000,
#ifdef SENSOR_WDR_2_FRAME
	.wdr = 1,
#else
	.wdr = 0,
#endif /* SENSOR_WDR_2_FRAME */
	.init_sensor = init_first_imx586,
	.exit_sensor = exit_first_imx586};
#endif /* CONFIG_ZERATUL */

MODULE_DESCRIPTION("A low-level driver for Sony imx586 sensor");
MODULE_LICENSE("GPL");
