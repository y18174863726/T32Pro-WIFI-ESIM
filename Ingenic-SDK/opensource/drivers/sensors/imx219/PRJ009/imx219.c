/*
 * imx219.c
 *
 * Copyright (C) 2024 Ingenic Semiconductor Co., Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * @Settings:
 * sboot        resolution      fps       interface     mode      raw     max_fps		dvdd
 *   0          3280*2160       25        mipi_4lane    linear    10      25
 *   1          1920*1080       30        mipi_4lane    linear    10      30
 *   2          1280*720        30        mipi_4lane    linear    10      30
 *   3          1600*1200       30        mipi_4lane    linear    10      30
 * @I2C addr: 0x1a
 *
 * @FSync: None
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


#define TVERSION "V20241105a"
#define SENSOR_VERSION  "H20250612a"

/* mode: 0表示不同步,不区分主从 1表示主机模式, 2表示从机模式, 3表示中继模式 */
static int sensor_mode = 0;
#ifndef CONFIG_ZERATUL
module_param_named(mode, sensor_mode, int, 0644);
MODULE_PARM_DESC(mode, "sensor global mode parameter");
#endif

//#define SENSOR_TEST

//#define SENSOR_I2C_REG_8BIT   /**< 选择Sensor寄存器地址位宽(8bit/16bit) */
#define SENSOR_AGAIN_TABLE    /**< 选择Sensor AGain匹配方式(AGain表/非AGain表) */
// #define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_EXPO
#define SENSOR_MIR_FLIP         /**< 镜像翻转功能开关 */
/* #define SENSOR_HCG */
#define SENSOR_HCG_SHORT

#define SENSOR_CHIP_ID_H    (0x02)
#define SENSOR_CHIP_ID_L    (0x19)
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MCLK_18M 24000000//18000000
#define SENSOR_MCLK_24M 24000000
// #define AGAIN_MAX_DB 0x64
// #define DGAIN_MAX_DB 0x64
// #define LOG2_GAIN_SHIFT 16

static int reset_gpio = GPIO_PA(15);

#ifdef CONFIG_ZERATUL
#define ZRT_SENSOR_WITHOUT_INIT
static uint8_t zrt_sensor = 0;
#endif

#ifdef SENSOR_WDR_2_FRAME
static int wdr_line = 1850;
#endif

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

struct regval_list {
#ifdef SENSOR_I2C_REG_8BIT
    uint8_t reg_num;
#endif /* SENSOR_I2C_REG_8BIT */
#ifdef SENSOR_I2C_REG_16BIT
    uint16_t reg_num;
#endif /* SENSOR_I2C_REG_16BIT */
    uint8_t value;
};

struct tx_isp_sensor_attribute imx219_attr;

/*
 * The part of driver maybe modify about different sensor and different board.
 */
#ifdef SENSOR_AGAIN_TABLE
struct again_lut {
    unsigned int value;
    unsigned int gain;
};

#if 1
struct again_lut imx219_again_lut[] = {
        {0,1024},
        {1,1024},
        {2,1034},
        {3,1034},
        {4,1044},
        {5,1044},
        {6,1044},
        {7,1055},
        {8,1055},
        {9,1065},
        {10,1065},
        {11,1065},
        {12,1075},
        {13,1075},
        {14,1075},
        {15,1086},
        {16,1096},
        {17,1096},
        {18,1096},
        {19,1106},
        {20,1106},
        {21,1116},
        {22,1116},
        {23,1127},
        {24,1127},
        {25,1137},
        {26,1137},
        {27,1147},
        {28,1147},
        {29,1157},
        {30,1157},
        {31,1167},
        {32,1167},
        {33,1167},
        {34,1178},
        {35,1188},
        {36,1188},
        {37,1198},
        {38,1198},
        {39,1209},
        {40,1209},
        {41,1218},
        {42,1229},
        {43,1229},
        {44,1239},
        {45,1239},
        {46,1249},
        {47,1249},
        {48,1260},
        {49,1260},
        {50,1270},
        {51,1270},
        {52,1280},
        {53,1290},
        {54,1301},
        {55,1301},
        {56,1311},
        {57,1321},
        {58,1321},
        {59,1331},
        {60,1331},
        {61,1342},
        {62,1352},
        {63,1352},
        {64,1362},
        {65,1372},
        {66,1372},
        {67,1383},
        {68,1393},
        {69,1403},
        {70,1413},
        {71,1413},
        {72,1423},
        {73,1424},
        {74,1444},
        {75,1444},
        {76,1454},
        {77,1464},
        {78,1475},
        {79,1485},
        {80,1485},
        {81,1495},
        {82,1505},
        {83,1516},
        {84,1526},
        {85,1536},
        {86,1536},
        {87,1546},
        {88,1557},
        {89,1567},
        {90,1577},
        {91,1587},
        {92,1598},
        {93,1608},
        {94,1618},
        {95,1628},
        {96,1639},
        {97,1649},
        {98,1659},
        {99,1669},
        {100,1679},
        {101,1690},
        {102,1700},
        {103,1710},
        {104,1720},
        {105,1740},
        {106,1741},
        {107,1751},
        {108,1772},
        {109,1782},
        {110,1792},
        {111,1802},
        {112,1823},
        {113,1833},
        {114,1843},
        {115,1854},
        {116,1874},
        {117,1884},
        {118,1894},
        {119,1915},
        {120,1925},
        {121,1935},
        {122,1956},
        {123,1966},
        {124,1987},
        {125,1997},
        {126,2017},
        {127,2028},
        {128,2048},
        {129,2069},
        {130,2079},
        {131,2099},
        {132,2109},
        {133,2130},
        {134,2150},
        {135,2161},
        {136,2181},
        {137,2202},
        {138,2222},
        {139,2243},
        {140,2253},
        {141,2273},
        {142,2294},
        {143,2314},
        {144,2345},
        {145,2355},
        {146,2376},
        {147,2407},
        {148,2427},
        {149,2447},
        {150,2468},
        {151,2499},
        {152,2519},
        {153,2540},
        {154,2570},
        {155,2590},
        {156,2622},
        {157,2642},
        {158,2673},
        {159,2703},
        {160,2724},
        {161,2755},
        {162,2785},
        {163,2815},
        {164,2847},
        {165,2877},
        {166,2908},
        {167,2949},
        {168,2980},
        {169,3011},
        {170,3052},
        {171,3082},
        {172,3123},
        {173,3154},
        {174,3195},
        {175,3236},
        {176,3277},
        {177,3318},
        {178,3359},
        {179,3400},
        {180,3451},
        {181,3492},
        {182,3543},
        {183,3584},
        {184,3634},
        {185,3697},
        {186,3748},
        {187,3799},
        {188,3850},
        {189,3912},
        {190,3973},
        {191,4035},
        {192,4096},
        {193,4157},
        {194,4229},
        {195,4300},
        {196,4372},
        {197,4444},
        {198,4516},
        {199,4598},
        {200,4680},
        {201,4762},
        {202,4854},
        {203,4946},
        {204,5038},
        {205,5140},
        {206,5243},
        {207,5345},
        {208,5458},
        {209,5581},
        {210,5694},
        {211,5827},
        {212,5960},
        {213,6093},
        {214,6236},
        {215,6390},
        {216,6554},
        {217,6717},
        {218,6892},
        {219,7086},
        {220,7281},
        {221,7485},
        {222,7711},
        {223,7936},
        {224,8192},
        {225,8458},
        {226,8735},
        {227,9032},
        {228,9359},
        {229,9708},
        {230,10076},
        {231,10486},
        {232,10916},
};
#else
struct again_lut imx219_again_lut[] = {
	{0,0},
	{1,327},
	{2,762},
	{3,1089},
	{4,1524},
	{5,1850},
	{6,2286},
	{7,2612},
	{8,3048},
	{9,3374},
	{10,3810},
	{11,4136},
	{12,4572},
	{13,4898},
	{14,5334},
	{15,5660},
	{16,6096},
	{17,6531},
	{18,6858},
	{19,7293},
	{20,7729},
	{21,8055},
	{22,8491},
	{23,8926},
	{24,9361},
	{25,9688},
	{26,10123},
	{27,10559},
	{28,10994},
	{29,11321},
	{30,11756},
	{31,12192},
	{32,12627},
	{33,13062},
	{34,13498},
	{35,13933},
	{36,14369},
	{37,14804},
	{38,15239},
	{39,15675},
	{40,16110},
	{41,16546},
	{42,16981},
	{43,17416},
	{44,17852},
	{45,18287},
	{46,18723},
	{47,19158},
	{48,19594},
	{49,20138},
	{50,20573},
	{51,21009},
	{52,21444},
	{53,21879},
	{54,22424},
	{55,22859},
	{56,23295},
	{57,23839},
	{58,24274},
	{59,24818},
	{60,25254},
	{61,25689},
	{62,26234},
	{63,26669},
	{64,27213},
	{65,27649},
	{66,28193},
	{67,28737},
	{68,29173},
	{69,29717},
	{70,30152},
	{71,30697},
	{72,31241},
	{73,31785},
	{74,32220},
	{75,32765},
	{76,33309},
	{77,33853},
	{78,34398},
	{79,34942},
	{80,35377},
	{81,35921},
	{82,36466},
	{83,37010},
	{84,37554},
	{85,38099},
	{86,38752},
	{87,39296},
	{88,39840},
	{89,40384},
	{90,40929},
	{91,41582},
	{92,42126},
	{93,42670},
	{94,43215},
	{95,43868},
	{96,44412},
	{97,45065},
	{98,45609},
	{99,46262},
	{100,46807},
	{101,47460},
	{102,48004},
	{103,48657},
	{104,49310},
	{105,49963},
	{106,50508},
	{107,51161},
	{108,51814},
	{109,52467},
	{110,53120},
	{111,53773},
	{112,54426},
	{113,55080},
	{114,55733},
	{115,56386},
	{116,57039},
	{117,57692},
	{118,58454},
	{119,59107},
	{120,59760},
	{121,60522},
	{122,61175},
	{123,61937},
	{124,62590},
	{125,63352},
	{126,64114},
	{127,64767},
	{128,65529},
	{129,66291},
	{130,67053},
	{131,67815},
	{132,68577},
	{133,69339},
	{134,70101},
	{135,70863},
	{136,71625},
	{137,72387},
	{138,73258},
	{139,74020},
	{140,74891},
	{141,75653},
	{142,76524},
	{143,77286},
	{144,78156},
	{145,79027},
	{146,79898},
	{147,80769},
	{148,81640},
	{149,82511},
	{150,83381},
	{151,84252},
	{152,85123},
	{153,86103},
	{154,86973},
	{155,87953},
	{156,88824},
	{157,89804},
	{158,90783},
	{159,91763},
	{160,92743},
	{161,93722},
	{162,94702},
	{163,95791},
	{164,96770},
	{165,97750},
	{166,98838},
	{167,99927},
	{168,101016},
	{169,101995},
	{170,103084},
	{171,104281},
	{172,105370},
	{173,106458},
	{174,107656},
	{175,108853},
	{176,109941},
	{177,111139},
	{178,112336},
	{179,113534},
	{180,114840},
	{181,116037},
	{182,117343},
	{183,118650},
	{184,119956},
	{185,121262},
	{186,122568},
	{187,123983},
	{188,125290},
	{189,126705},
	{190,128120},
	{191,129644},
	{192,131059},
	{193,132583},
	{194,134107},
	{195,135631},
	{196,137155},
	{197,138787},
	{198,140420},
	{199,142053},
	{200,143686},
	{201,145428},
	{202,147169},
	{203,148911},
	{204,150652},
	{205,152503},
	{206,154462},
	{207,156313},
	{208,158272},
	{209,160232},
	{210,162300},
	{211,164368},
	{212,166545},
	{213,168722},
	{214,170899},
	{215,173185},
	{216,175471},
	{217,177866},
	{218,180369},
	{219,182873},
	{220,185485},
	{221,188098},
	{222,190928},
	{223,193649},
	{224,196588},
	{225,199636},
	{226,202684},
	{227,205950},
	{228,209215},
	{229,212699},
	{230,216291},
	{231,219992},
	{232,223802},
};
#endif
#endif /* SENSOR_AGAIN_TABLE */

unsigned int imx219_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
    /* Analog gain table */
    struct again_lut *lut = imx219_again_lut;
    while (lut->gain <= imx219_attr.again.max) {
        if (isp_gain == 0) {
            *sensor_again = lut[0].value;
            return 0;
        } else if (isp_gain < lut->gain) {
            *sensor_again = (lut - 1)->value;
            return (lut - 1)->gain;
        } else {
            if ((lut->gain == imx219_attr.again.max) && (isp_gain >= lut->gain)) {
                *sensor_again = lut->value;
                return lut->gain;
            }
        }

        lut++;
    }

#else
    /* Non analog gain table */
    uint16_t again=(isp_gain*20)>>LOG2_GAIN_SHIFT;
    // Limit Max gain
    if(again>AGAIN_MAX_DB+DGAIN_MAX_DB) again=AGAIN_MAX_DB+DGAIN_MAX_DB;

    /* p_ctx->again=again; */
    *sensor_again=again;
    isp_gain= (((int32_t)again)<<LOG2_GAIN_SHIFT)/20;

    return isp_gain;
#endif  /* SENSOR_AGAIN_TABLE */
#endif /* SENSOR_TEST */

    return isp_gain;
}

#ifdef SENSOR_WDR_2_FRAME
unsigned int imx219_alloc_again_short(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
    /* Analog gain table */
    struct again_lut *lut = imx219_again_lut;
    while(lut->gain <= imx219_attr.again_short.max) {
        if(isp_gain == 0) {
            *sensor_again = 0;
            return 0;
        }
        else if(isp_gain < lut->gain) {
            *sensor_again = (lut - 1)->value;
            return (lut - 1)->gain;
        }
        else{
            if((lut->gain == imx219_attr.again_short.max) && (isp_gain >= lut->gain)) {
                *sensor_again = lut->value;
                return lut->gain;
            }
        }

        lut++;
    }

    ...;
#else
    /* Non analog gain table */
    uint16_t again=(isp_gain*20)>>LOG2_GAIN_SHIFT;
    // Limit Max gain
    if(again>AGAIN_MAX_DB+DGAIN_MAX_DB) again=AGAIN_MAX_DB+DGAIN_MAX_DB;

    /* p_ctx->again=again; */
    *sensor_again=again;
    isp_gain= (((int32_t)again)<<LOG2_GAIN_SHIFT)/20;

    return isp_gain;
#endif /* SENSOR_AGAIN_TABLE */
#endif /* SENSOR_TEST */

    return isp_gain;
}
#endif /* SENSOR_WDR_2_FRAME */

unsigned int imx219_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
    return 0;
}

#ifdef SENSOR_HCG
unsigned int imx219_alloc_hcg(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg)
{

    return isp_gain;
}
#endif /* SENSOR_HCG */

#ifdef SENSOR_HCG_SHORT
unsigned int imx219_alloc_hcg_short(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg)
{

    return isp_gain;
}
#endif /* SENSOR_HCG_SHORT */

struct tx_isp_mipi_bus imx219_mipi_linear = {
    .mode = SENSOR_MIPI_SONY_MODE,
    .clk = 560,//800,
    .lans = 4,
    .image_twidth = 3280,
    .image_theight = 2464,
    .mipi_sc.sensor_csi_fmt = TX_SENSOR_RAW10,
    .mipi_sc.hcrop_diff_en = 0,
    .mipi_sc.mipi_vcomp_en = 0,
    .mipi_sc.mipi_hcomp_en = 0,
    .mipi_sc.mipi_crop_start0x = 0,
    .mipi_sc.mipi_crop_start0y = 152,
    .mipi_sc.mipi_crop_start1x = 0,
    .mipi_sc.mipi_crop_start1y = 0,
    .mipi_sc.mipi_crop_start2x = 0,
    .mipi_sc.mipi_crop_start2y = 0,
    .mipi_sc.mipi_crop_start3x = 0,
    .mipi_sc.mipi_crop_start3y = 0,
    .mipi_sc.line_sync_mode = 0,
    .mipi_sc.work_start_flag = 0,
    .mipi_sc.data_type_en = 1,
    .mipi_sc.data_type_value = RAW10,
    .mipi_sc.del_start = 0,
    .mipi_sc.sensor_frame_mode = TX_SENSOR_DEFAULT_FRAME_MODE,
    .mipi_sc.sensor_fid_mode = 0,
    .mipi_sc.sensor_mode = TX_SENSOR_DEFAULT_MODE,
};

struct tx_isp_mipi_bus imx219_mipi_linear_1080p = {
    .mode = SENSOR_MIPI_SONY_MODE,
    .clk = 608,
    .lans = 4,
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
    .mipi_sc.data_type_en = 1,
    .mipi_sc.data_type_value = RAW10,
    .mipi_sc.del_start = 0,
    .mipi_sc.sensor_frame_mode = TX_SENSOR_DEFAULT_FRAME_MODE,
    .mipi_sc.sensor_fid_mode = 0,
    .mipi_sc.sensor_mode = TX_SENSOR_DEFAULT_MODE,
};

struct tx_isp_mipi_bus imx219_mipi_linear_720p = {
    .mode = SENSOR_MIPI_SONY_MODE,
    .clk = 608,
    .lans = 4,
    .image_twidth = 1280,
    .image_theight = 720,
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
    .mipi_sc.data_type_en = 1,
    .mipi_sc.data_type_value = RAW10,
    .mipi_sc.del_start = 0,
    .mipi_sc.sensor_frame_mode = TX_SENSOR_DEFAULT_FRAME_MODE,
    .mipi_sc.sensor_fid_mode = 0,
    .mipi_sc.sensor_mode = TX_SENSOR_DEFAULT_MODE,
};

struct tx_isp_mipi_bus imx219_mipi_linear_1200p = {
    .mode = SENSOR_MIPI_SONY_MODE,
    .clk = 608,//608,
    .lans = 2,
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
    .mipi_sc.data_type_en = 1,
    .mipi_sc.data_type_value = RAW10,
    .mipi_sc.del_start = 0,
    .mipi_sc.sensor_frame_mode = TX_SENSOR_DEFAULT_FRAME_MODE,
    .mipi_sc.sensor_fid_mode = 0,
    .mipi_sc.sensor_mode = TX_SENSOR_DEFAULT_MODE,
};

struct tx_isp_dvp_bus imx219_dvp = {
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

struct tx_isp_sensor_attribute imx219_attr = {
    .name = "imx219",
    .chip_id = 0x0219,
    .cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
    .cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
    .cbus_device = 0x10,
    .sensor_ctrl.alloc_again = imx219_alloc_again,
    .sensor_ctrl.alloc_dgain = imx219_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
    .sensor_ctrl.alloc_again_short = imx219_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

    .dgain = {0},
    .dgain_short = {0},
};

static struct regval_list imx219_init_regs_3280_2464_30fps_mipi[] = {
	{0x30eb,0x05},
	{0x30eb,0x0c},
	{0x300a,0xff},
	{0x300b,0xff},
	{0x30eb,0x05},
	{0x30eb,0x09},
	{0x0114,0x03},
	{0x0128,0x00},
	{0x012a,0x18},
	{0x012b,0x00},
	{0x0160,0x09},
	{0x0161,0xC1},
	{0x0162,0x0d},
	{0x0163,0x78},
	{0x0164,0x00},
	{0x0165,0x00},
	{0x0166,0x0c},
	{0x0167,0xcf},
	{0x0168,0x00},
	{0x0169,0x00},
	{0x016a,0x09},
	{0x016b,0x9f},
	{0x016c,0x0c},
	{0x016d,0xd0},
	{0x016e,0x09},
	{0x016f,0xa0},
	{0x0170,0x01},
	{0x0171,0x01},
	{0x0174,0x00},
	{0x0175,0x00},
	{0x018c,0x0a},
	{0x018d,0x0a},
	{0x0301,0x05},
	{0x0303,0x01},
	{0x0304,0x03},
	{0x0305,0x03},
	{0x0306,0x00},
	//{0x0307,0x57},
	{0x0307,0x43},
	{0x0309,0x0a},
	{0x030B,0x01},
	{0x030c,0x00},
	//{0x030d,0x5a},
	{0x030d,0x46},
	{0x455e,0x00},
	{0x471e,0x4b},
	{0x4767,0x0f},
	{0x4750,0x14},
	{0x4540,0x00},
	{0x47b4,0x14},
	{0x4713,0x30},
	{0x478b,0x10},
	{0x478f,0x10},
	{0x4793,0x10},
	{0x4797,0x0e},
	{0x479b,0x0e},
	{0x5040,0x00},
	//{0x0100,0x01},
	{SENSOR_REG_DELAY, 0x01},
    {SENSOR_REG_END, 0x00},/* END MARKER */
};

static struct regval_list imx219_init_regs_1920_1080_30fps_mipi[] = {
	{0x30EB, 0x05},
	{0x30EB, 0x0C},
	{0x300A, 0xFF},
	{0x300B, 0xFF},
	{0x30EB, 0x05},
	{0x30EB, 0x09},
	{0x0114, 0x03},
	{0x0128, 0x00},
	{0x012A, 0x18},
	{0x012B, 0x00},
	{0x0160, 0x09},
	{0x0161, 0x2F},
	{0x0162, 0x0D},
	{0x0163, 0x78},
	{0x0164, 0x02},
	{0x0165, 0xA8},
	{0x0166, 0x0A},
	{0x0167, 0x27},
	{0x0168, 0x02},
	{0x0169, 0xB4},
	{0x016A, 0x06},
	{0x016B, 0xEB},
	{0x016C, 0x07},
	{0x016D, 0x80},
	{0x016E, 0x04},
	{0x016F, 0x38},
	{0x0170, 0x01},
	{0x0171, 0x01},
	{0x0174, 0x00},
	{0x0175, 0x00},
	{0x018C, 0x0A},
	{0x018D, 0x0A},
	{0x0301, 0x05},
	{0x0303, 0x01},
	{0x0304, 0x03},
	{0x0305, 0x03},
	{0x0306, 0x00},
	{0x0307, 0x4C},
	{0x0309, 0x0A},
	{0x030B, 0x01},
	{0x030C, 0x00},
	{0x030D, 0x4C},
	{0x455E, 0x00},
	{0x471E, 0x4B},
	{0x4767, 0x0F},
	{0x4750, 0x14},
	{0x4540, 0x00},
	{0x47B4, 0x14},
	{0x4713, 0x30},
	{0x478B, 0x10},
	{0x478F, 0x10},
	{0x4793, 0x10},
	{0x4797, 0x0E},
	{0x479B, 0x0E},
	//{0x0100, 0x01}, //stream on
	{SENSOR_REG_DELAY, 0x01},
    {SENSOR_REG_END, 0x00},/* END MARKER */
};

static struct regval_list imx219_init_regs_1280_720_30fps_mipi[] = {
	{0x30EB, 0x05},
	{0x30EB, 0x0C},
	{0x300A, 0xFF},
	{0x300B, 0xFF},
	{0x30EB, 0x05},
	{0x30EB, 0x09},
	{0x0114, 0x03},
	{0x0128, 0x00},
	{0x012A, 0x18},
	{0x012B, 0x00},
	{0x0160, 0x05},
	{0x0161, 0x32},
	{0x0162, 0x0D},
	{0x0163, 0x78},
	{0x0164, 0x01},
	{0x0165, 0x68},
	{0x0166, 0x0B},
	{0x0167, 0x67},
	{0x0168, 0x02},
	{0x0169, 0x00},
	{0x016A, 0x07},
	{0x016B, 0x9F},
	{0x016C, 0x05},
	{0x016D, 0x00},
	{0x016E, 0x02},
	{0x016F, 0xD0},
	{0x0170, 0x01},
	{0x0171, 0x01},
	{0x0174, 0x01},
	{0x0175, 0x01},
	{0x018C, 0x0A},
	{0x018D, 0x0A},
	{0x0301, 0x05},
	{0x0303, 0x01},
	{0x0304, 0x03},
	{0x0305, 0x03},
	{0x0306, 0x00},
	{0x0307, 0x2B},
	{0x0309, 0x0A},
	{0x030B, 0x01},
	{0x030C, 0x00},
	{0x030D, 0x4C},
	{0x455E, 0x00},
	{0x471E, 0x4B},
	{0x4767, 0x0F},
	{0x4750, 0x14},
	{0x4540, 0x00},
	{0x47B4, 0x14},
	{0x4713, 0x30},
	{0x478B, 0x10},
	{0x478F, 0x10},
	{0x4793, 0x10},
	{0x4797, 0x0E},
	{0x479B, 0x0E},
	//{0x0100, 0x01}, //stream on
	{SENSOR_REG_DELAY, 0x01},
    	{SENSOR_REG_END, 0x00},/* END MARKER */
};

static struct regval_list imx219_init_regs_1600_1200_30fps_mipi[] = {
        {0x30EB, 0x05},
        {0x30EB, 0x0C},
        {0x300A, 0xFF},
        {0x300B, 0xFF},
        {0x30EB, 0x05},
        {0x30EB, 0x09},
        {0x0114, 0x01},
        {0x0128, 0x00},
        {0x012A, 0x18},
        {0x012B, 0x00},
	{0x0160, 0x09},
        {0x0161, 0x32},
        {0x0162, 0x0D},
        {0x0163, 0x78},
        {0x0164, 0x00},
        {0x0165, 0x28},
	{0x0166, 0x0C},
        {0x0167, 0xA7},
        {0x0168, 0x20},
        {0x0169, 0x00},
        {0x016A, 0x09},
        {0x016B, 0x7F},
	{0x016C, 0x06},
        {0x016D, 0x40},
        {0x016E, 0x04},
        {0x016F, 0xB0},
        {0x0170, 0x01},
        {0x0171, 0x01},
        {0x0174, 0x01},
        {0x0175, 0x01},
        {0x018C, 0x0A},
        {0x018D, 0x0A},
        {0x0301, 0x05},
        {0x0303, 0x01},
        {0x0304, 0x03},
        {0x0305, 0x03},
        {0x0306, 0x00},
	{0x0307, 0x4C},
        {0x0309, 0x0A},
        {0x030B, 0x01},
        {0x030C, 0x00},
	{0x030D, 0x4C},
        {0x455E, 0x00},
        {0x471E, 0x4B},
        {0x4767, 0x0F},
        {0x4750, 0x14},
        {0x4540, 0x00},
        {0x47B4, 0x14},
        {0x4713, 0x30},
        {0x478B, 0x10},
        {0x478F, 0x10},
        {0x4793, 0x10},
        {0x4797, 0x0E},
        {0x479B, 0x0E},
        //{0x0100, 0x01}, //stream on
        {SENSOR_REG_DELAY, 0x01},
        {SENSOR_REG_END, 0x00},/* END MARKER */
};


/*
 * the order of the imx219_win_sizes is [full_resolution, preview_resolution].
 */
/*
 * H20261116: 数组结构对齐 PRJ007 参考驱动(干净的 4 项, 无 #if 1 包裹、
 * 无冗余条目)。此前源码用 #if 1 插入 1080p/720p 并在尾部残留一个重复的
 * 720p 条目, 曾导致 setting_select 各 case 的 win_sizes 索引错位
 * (44fps/模式错载问题的温床)。
 * 索引与 setting_select/set_fps 各 case 一一对应:
 *   [0]=3280x2160@25(4lane) [1]=1920x1080@30(4lane)
 *   [2]=1280x720@30(4lane)  [3]=1600x1200@30(2lane, 板级默认)
 */
static struct tx_isp_sensor_win_setting imx219_win_sizes[] = {
    /* 3280*2160@25fps [0] */
    {
        .width          = 3280,
        .height         = 2160,
        .fps            = 25 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SRGGB10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        .regs           = imx219_init_regs_3280_2464_30fps_mipi,
    },
    /* 1920*1080@30fps [1] */
    {
        .width          = 1920,
        .height         = 1080,
        .fps            = 30 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SRGGB10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        .regs           = imx219_init_regs_1920_1080_30fps_mipi,
    },
    /* 1280*720@30fps [2] */
    {
        .width          = 1280,
        .height         = 720,
        .fps            = 30 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SRGGB10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        .regs           = imx219_init_regs_1280_720_30fps_mipi,
    },
    /* 1600*1200@30fps [3] (板级默认, 2 lane) */
    {
	.width          = 1600,
        .height         = 1200,
        .fps            = 30 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SRGGB10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        .regs           = imx219_init_regs_1600_1200_30fps_mipi,
    }
};

static struct tx_isp_sensor_win_setting *wsize = &imx219_win_sizes[0];

/*
 * the part of driver was fixed.
 */

static struct regval_list imx219_stream_on_mipi[] = {
    // {0x3000, 0x00},
    {0x0100, 0x01},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list imx219_stream_off_mipi[] = {
    // {0x3000, 0x01},
    {0x0100, 0x00},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

#ifdef SENSOR_I2C_REG_8BIT
int imx219_read(struct tx_isp_subdev *sd, unsigned char reg,
                  unsigned char *value)
{
    struct i2c_client *client = tx_isp_get_subdevdata(sd);
    struct i2c_msg msg[2] = {
        [0] = {
            .addr	= client->addr,
            .flags	= 0,
            .len	= 1,
            .buf	= &reg,
        },
        [1] = {
            .addr	= client->addr,
            .flags	= I2C_M_RD,
            .len	= 1,
            .buf	= value,
        }
    };
    int ret;
    ret = private_i2c_transfer(client->adapter, msg, 2);
    if (ret > 0)
        ret = 0;

    return ret;
}

int imx219_write(struct tx_isp_subdev *sd, unsigned char reg,
                   unsigned char value)
{
    struct i2c_client *client = tx_isp_get_subdevdata(sd);
    unsigned char buf[2] = {reg, value};
    struct i2c_msg msg = {
        .addr	= client->addr,
        .flags	= 0,
        .len	= 2,
        .buf	= buf,
    };
    int ret;
    ret = private_i2c_transfer(client->adapter, &msg, 1);
    if (ret > 0)
        ret = 0;

    return ret;
}

#if 0
static int imx219_read_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
    int ret;
    unsigned char val;
    while (vals->reg_num != SENSOR_REG_END) {
        if (vals->reg_num == SENSOR_REG_DELAY) {
            private_msleep(vals->value);
        } else {
            ret = imx219_read(sd, vals->reg_num, &val);
            /* printk("{0x%x, 0x%x}\n", vals->reg_num, val); */
            if (ret < 0)
                return ret;
        }
        vals++;
    }

    return 0;
}
#endif

static int imx219_write_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
    int ret;
    while (vals->reg_num != SENSOR_REG_END) {
        if (vals->reg_num == SENSOR_REG_DELAY) {
            private_msleep(vals->value);
        } else {
            ret = imx219_write(sd, vals->reg_num, vals->value);
            if (ret < 0)
                return ret;
        }
        vals++;
    }

    return 0;
}
#endif  /* SENSOR_I2C_REG_8BIT */

#ifdef SENSOR_I2C_REG_16BIT

int imx219_read(struct tx_isp_subdev *sd, uint16_t reg,
                  unsigned char *value) {
    int ret;
    struct i2c_client *client = tx_isp_get_subdevdata(sd);
    uint8_t buf[2] = {(reg >> 8) & 0xff, reg & 0xff};
    struct i2c_msg msg[2] = {
        [0] = {
            .addr   = client->addr,
            .flags  = 0,
            .len    = 2,
            .buf    = buf,
        },
        [1] = {
            .addr   = client->addr,
            .flags  = I2C_M_RD,
            .len    = 1,
            .buf    = value,
        }
    };

    ret = private_i2c_transfer(client->adapter, msg, 2);
    if (ret > 0)
        ret = 0;

    return ret;
}

int imx219_write(struct tx_isp_subdev *sd, uint16_t reg,
                   unsigned char value)
{
    struct i2c_client *client = tx_isp_get_subdevdata(sd);
    uint8_t buf[3] = {(reg >> 8) & 0xff, reg & 0xff, value};
    struct i2c_msg msg = {
        .addr   = client->addr,
        .flags  = 0,
        .len    = 3,
        .buf    = buf,
    };
    int ret;
    ret = private_i2c_transfer(client->adapter, &msg, 1);
    if (ret > 0)
        ret = 0;

    return ret;
}

#if 0
static int imx219_read_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
    int ret;
    unsigned char val;
    while (vals->reg_num != SENSOR_REG_END) {
        if (vals->reg_num == SENSOR_REG_DELAY) {
            private_msleep(vals->value);
        } else {
            ret = imx219_read(sd, vals->reg_num, &val);
            if (ret < 0)
                return ret;
        }
        vals++;
    }
    return 0;
}
#endif

static int imx219_write_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
    int ret;
    while (vals->reg_num != SENSOR_REG_END) {
        if (vals->reg_num == SENSOR_REG_DELAY) {
            private_msleep(vals->value);
        } else {
            ret = imx219_write(sd, vals->reg_num, vals->value);
            if (ret < 0)
                return ret;
        }
        vals++;
    }

    return 0;
}
#endif  /* SENSOR_I2C_REG_16BIT */

static const char *imx219_get_divisible_clk_name(struct device *dev, int mclk)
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

static int imx219_clk_set(struct tx_isp_subdev *sd, struct clk *sclka, int mclk)
{
    struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
    struct i2c_client *client = tx_isp_get_subdevdata(sd);
    unsigned long rate;
    const char *parent_name = NULL;
    struct clk *parent = NULL;
    int ret = ISP_SUCCESS;
   
    rate = clk_get_rate(sensor->mclk);
    if(((rate / 1000) % (mclk / 1000)) != 0) {
	 parent_name = imx219_get_divisible_clk_name(&client->dev, mclk);
	if (parent_name) {
		parent = devm_clk_get(&client->dev, parent_name);
		if (IS_ERR(parent)) {
			ret = -1;
			goto error;
		}
		ret = clk_set_parent(sclka, parent);
                if (ret)
			goto error;
		} 
	        else 
		{
			parent = devm_clk_get(&client->dev, SEN_TCLK);
			if (IS_ERR(parent)) {
				pr_err("get sclka failed\n");
				ret = -1;
				goto error;
			}

			ret = clk_set_parent(sclka, parent);
			if (ret)
				goto error;
                	switch(mclk) {
                	    case 24000000:
			    case 27000000:
		            case 18000000:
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
            	}
	       	else {
                	if ((mclk != 24000000) && (mclk != 27000000) && (mclk != 37125000) && (mclk != 18000000)) {
                    		ret = -1;
                    		goto error;
                	}
            
        
    }
  
    //#ifndef ZRT_SENSOR_WITHOUT_INIT
    printk("\nimx219_clk_set:mclk=%d\n",mclk);
    clk_set_rate(sensor->mclk, mclk);
    clk_prepare_enable(sensor->mclk);
    //#endif

error:
    printk("[%s , %d]---ret = %d\n", __func__, __LINE__, ret);
    return ret;
}

static int imx219_attr_set(struct tx_isp_subdev *sd, struct tx_isp_sensor_win_setting *wise)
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

static int imx219_setting_select(struct tx_isp_subdev *sd, int deboot)
{
    int ret = ISP_SUCCESS;

    switch (deboot) {
    case 0:
        wsize = &imx219_win_sizes[0];
        imx219_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        imx219_attr.again.value = 1024;
        imx219_attr.again.max = 10916;
        imx219_attr.again.min = 1024;
        imx219_attr.again.apply_delay = 2;

        imx219_attr.integration_time.value = 1374;
        imx219_attr.integration_time.max = 0x09c1 - 4;
        imx219_attr.integration_time.min = 4;
        imx219_attr.integration_time.apply_delay = 2;

        imx219_attr.total_width = 0x0d78;
        imx219_attr.total_height = 0x09c1;

        imx219_attr.expo_fs = 1;

#ifdef SENSOR_HCG
        imx219_attr.hcg.base_gain = ;
        imx219_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

        memcpy((void *)(&(imx219_attr.mipi)), (void *)(&imx219_mipi_linear), sizeof(imx219_attr.mipi));
        break;
    case 1:
	/* H20261116: 对齐 5 项 win_sizes 数组([1]=1920x1080, VTS 0x092F)。
	 * 历史上数组只有 3 项时 [1] 是 1600x1200, 本 case 沿用 1200p 的
	 * total_height/MIPI; 数组插入 1080p/720p 后索引后移, 配置随之纠正。
	 * 注意: 1080p 表是 4 lane, 2 lane 走线的板子未验证此模式。 */
	wsize = &imx219_win_sizes[1];
        imx219_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        imx219_attr.again.value = 1024;
        imx219_attr.again.max = 10916;
        imx219_attr.again.min = 1024;
        imx219_attr.again.apply_delay = 2;

        imx219_attr.integration_time.value = 1374;
        imx219_attr.integration_time.max = 0x092F - 4;
        imx219_attr.integration_time.min = 4;
        imx219_attr.integration_time.apply_delay = 2;

        imx219_attr.total_width = 0x0d78;
        imx219_attr.total_height = 0x092F;

        imx219_attr.expo_fs = 1;

#ifdef SENSOR_HCG
        imx219_attr.hcg.base_gain = ;
        imx219_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

        memcpy((void *)(&(imx219_attr.mipi)), (void *)(&imx219_mipi_linear_1080p), sizeof(imx219_attr.mipi));

	break;
    /* H20261116: case 2/3 拆分, 各自指向 5 项数组的对应条目。
     * 此前(1113 修复)两个 case 复用 win_sizes[1] 是因为当时部署的 ko 数组
     * 只有 3 项([1]=1600x1200); 源码数组补全 1080p/720p 后 [1] 变成
     * 1920x1080, 不拆分会把 boot=3(录像模式)错加载成 1080p wsize。 */
    case 2:
	wsize = &imx219_win_sizes[2];
        imx219_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        imx219_attr.again.value = 1024;
        imx219_attr.again.max = 10916;
        imx219_attr.again.min = 1024;
        imx219_attr.again.apply_delay = 2;

        imx219_attr.integration_time.value = 1374;
        imx219_attr.integration_time.max = 0x0532 - 4;
        imx219_attr.integration_time.min = 4;
        imx219_attr.integration_time.apply_delay = 2;

        imx219_attr.total_width = 0x0d78;
        imx219_attr.total_height = 0x0532;

        imx219_attr.expo_fs = 1;

        memcpy((void *)(&(imx219_attr.mipi)), (void *)(&imx219_mipi_linear_720p), sizeof(imx219_attr.mipi));

	break;
    case 3:
	/* 板级默认模式: 1600x1200@30, 2 lane, hler 录像/fast-start 均用此档 */
	wsize = &imx219_win_sizes[3];
        imx219_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        imx219_attr.again.value = 1024;
        imx219_attr.again.max = 10916;
        imx219_attr.again.min = 1024;
        imx219_attr.again.apply_delay = 2;

        imx219_attr.integration_time.value = 1374;
        imx219_attr.integration_time.max = 0x0932 - 4;
        imx219_attr.integration_time.min = 4;
        imx219_attr.integration_time.apply_delay = 2;

        imx219_attr.total_width = 0x0d78;
        imx219_attr.total_height = 0x0932;

        imx219_attr.expo_fs = 1;

        memcpy((void *)(&(imx219_attr.mipi)), (void *)(&imx219_mipi_linear_1200p), sizeof(imx219_attr.mipi));

	break;
    default:
        ISP_ERROR("Have no this Setting Source!!!\n");
        break;
    }

    return ret;
}

static int imx219_attr_check(struct tx_isp_subdev *sd)
{
    struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
    struct tx_isp_sensor_register_info *info = &sensor->info;
    struct i2c_client *client = tx_isp_get_subdevdata(sd);
    struct clk *sclka;
    int ret = ISP_SUCCESS;

    imx219_setting_select(sd, info->default_boot);

    switch (info->video_interface) {
    case TISP_SENSOR_VI_MIPI_CSI0:
        imx219_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
        imx219_attr.mipi.index = 0;
        break;
    case TISP_SENSOR_VI_MIPI_CSI1:
        imx219_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
        imx219_attr.mipi.index = 1;
        break;
    case TISP_SENSOR_VI_DVP:
        imx219_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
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
        //case TISP_SENSOR_MCLK2:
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

	switch (info->default_boot)
	{
	case 0:
	    ret = imx219_clk_set(sd, sclka, SENSOR_MCLK_18M);
		break;
	case 1:
	    ret = imx219_clk_set(sd, sclka, SENSOR_MCLK_24M);
		break;
	case 2:
	case 3:
	    ret = imx219_clk_set(sd, sclka, SENSOR_MCLK_24M);
		break;
	default:
	    ret = -1;
	    printk("Mclk set erorr\n");
		break;
	}
    }

    sensor->video.mbus.code = wsize->mbus_code;
    sensor->video.fps.value = wsize->fps;
    sensor->video.fps.max = wsize->fps;
    sensor->video.fps.apply_delay = 1;
    imx219_attr_set(sd, wsize);
    sensor->priv = wsize;

    return 0;

err_get_mclk:
    return -1;
}

static int imx219_detect(struct tx_isp_subdev *sd, unsigned int *ident)
{
    unsigned char v;
    int ret;

    ret = imx219_read(sd, 0x0000, &v);
    pr_debug("-----%s: %d ret = %d, v = 0x%02x\n", __func__, __LINE__, ret, v);
    if (ret < 0)
        return ret;
    if (v != SENSOR_CHIP_ID_H)
        return -ENODEV;
    *ident = v;

    ret = imx219_read(sd, 0x0001, &v);
    pr_debug("-----%s: %d ret = %d, v = 0x%02x\n", __func__, __LINE__, ret, v);
    if (ret < 0)
        return ret;
    if (v != SENSOR_CHIP_ID_L)
        return -ENODEV;
    *ident = (*ident << 8) | v;

    return 0;
}

static int imx219_g_chip_ident(struct tx_isp_subdev *sd,
                                 struct tx_isp_chip_ident *chip)
{
    struct i2c_client *client = tx_isp_get_subdevdata(sd);
    struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
    struct tx_isp_sensor_register_info *info = &sensor->info;
    unsigned int ident = 0;
    int ret = ISP_SUCCESS;

    imx219_attr_check(sd);
    if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
        if (reset_gpio != -1) {
            /* PRJ009 修复(1113): re-probe 时 private_gpio_request 返回 -EBUSY
             * (GPIO 已被本驱动首次 probe 持有且不释放), 旧代码走 else 分支
             * 跳过硬复位 → 传感器从 standby(GPIO低)拉高后未经过规范的
             * 复位时序(高→10ms→低→20ms→高→10ms) → 内部状态不干净 →
             * 曝光控制异常 → 第一次录像暗(sample-Encoder-jpeg 反初始化
             * 后的首次起录)。GPIO 是模块级资源, direction_output 可直接
             * 使用已持有的引脚, 无需重新 request */
            ret = private_gpio_request(reset_gpio, "imx219_reset");
            if (ret) {
                pr_info("%s: gpio %d already owned by this driver, proceed reset\n",
                        __func__, reset_gpio);
            }
            /* 无论 request 成败: 始终执行硬复位序列 */
            pr_debug("-----%s: %d rst_gpio = %d,\n", __func__, __LINE__, reset_gpio);
            private_gpio_direction_output(reset_gpio, 1);
            private_msleep(10);
            private_gpio_direction_output(reset_gpio, 0);
            private_msleep(20);
            private_gpio_direction_output(reset_gpio, 1);
            private_msleep(10);
        }

    if (info->pwdn_gpio != -1) {
        ret = private_gpio_request(info->pwdn_gpio, "imx219_pwdn");
        if (!ret) {
            private_gpio_direction_output(info->pwdn_gpio, 1);
            private_msleep(10);
            private_gpio_direction_output(info->pwdn_gpio, 0);
            private_msleep(10);
        } else {
            ISP_ERROR("gpio requrest fail %d\n", info->pwdn_gpio);
        }
    }
    ret = imx219_detect(sd, &ident);
    if (ret) {
        ISP_ERROR("chip found @ 0x%x (%s) is not an imx219 chip.\n",
                  client->addr, client->adapter->name);
        return ret;
    }
    }

    ISP_WARNING("===================================================\n");
    ISP_WARNING("Template version is %s\n", TVERSION);
    ISP_WARNING("Sensor driver version is %s\n", SENSOR_VERSION);
    ISP_WARNING("Sensor name is %s\n", imx219_attr.name);
    ISP_WARNING("Sensor chip found @ 0x%02x (%s)\n", client->addr, client->adapter->name);
    ISP_WARNING("Sensor video interface is %d\n", info->video_interface);
    ISP_WARNING("Sensor default boot is [%d-->%dx%d@(%d/%d)fps]\n",
                info->default_boot, wsize->width, wsize->height, wsize->fps >> 16, wsize->fps&0xffff);
    ISP_WARNING("===================================================\n");

    if (chip) {
        memcpy(chip->name, "imx219", sizeof("imx219"));
        chip->ident = ident;
        chip->revision = SENSOR_VERSION;
    }

    if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
		ret = imx219_write_array(sd, wsize->regs);
		if (ret)
			return ret;
		sensor->video.state = TX_ISP_MODULE_INFO_INIT;
    }

    return 0;
}

static __maybe_unused int imx219_reset(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
    return 0;
}

static __maybe_unused int imx219_init(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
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
        ret = imx219_attr_set(sd, wsize);
        sensor->video.state = TX_ISP_MODULE_INFO_DEINIT;
    }

    return ret;
}

static int imx219_g_register(struct tx_isp_subdev *sd, struct tx_isp_dbg_register *reg)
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
    ret = imx219_read(sd, reg->reg & 0xffff, &val);
    reg->val = val;
    reg->size = 2;

    return ret;
}

static int imx219_s_register(struct tx_isp_subdev *sd, const struct tx_isp_dbg_register *reg)
{
    int len = 0;

    len = strlen(sd->chip.name);
    if (len && strncmp(sd->chip.name, reg->name, len)) {
        return -EINVAL;
    }
    if (!capable(CAP_SYS_ADMIN))
        return -EPERM;
    imx219_write(sd, reg->reg & 0xffff, reg->val & 0xff);

    return 0;
}

static int imx219_s_stream(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
    struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
    int ret = ISP_SUCCESS;
    
    struct tx_isp_sensor_register_info *info = &sensor->info;

    if (init->enable) {
	    pr_debug("imx219 stream on:sensor->video.state=%d\n",sensor->video.state);
        if (sensor->video.state == TX_ISP_MODULE_INFO_INIT) {
	    private_gpio_direction_output(reset_gpio, 1);
            private_msleep(20);
            ret = imx219_write_array(sd, imx219_stream_on_mipi);
            sensor->video.state = TX_ISP_MODULE_INFO_BUSY;
            pr_debug("imx219 stream on\n");
	    pr_debug("imx219 stream on-------------------------------------------\n");
        }

    } else {
	if (sensor->video.state > TX_ISP_MODULE_INFO_SLAKE) {
            ret = imx219_write_array(sd, imx219_stream_off_mipi);
	    private_gpio_direction_output(reset_gpio, 0);
            private_msleep(15);
            sensor->video.state = TX_ISP_MODULE_INFO_DEINIT;
            pr_debug("imx219 stream off\n");
	}
    }

    return ret;
}

#ifndef SENSOR_TEST
#ifdef SENSOR_EXPO
static int imx219_set_expo(struct tx_isp_subdev *sd, int value)
{
    int ret = ISP_SUCCESS;
    int it = value & 0xffff;
    int again = (value & 0xffff0000) >> 16;
	ret = imx219_write(sd, 0x015a, (unsigned char)((it >> 8) & 0xff));
	ret = imx219_write(sd, 0x015b, (unsigned char)(it  & 0xff));

    ret = imx219_write(sd, 0x0157, (unsigned char)(again & 0xff));

    return ret;
}
static int imx219_set_analog_gain(struct tx_isp_subdev *sd, int value)
{
    int ret = ISP_SUCCESS;
    ret = imx219_write(sd, 0x0157, (unsigned char)(value & 0xff));
    return ret;
}

static int imx219_set_integration_time(struct tx_isp_subdev *sd, int value)
{
        int ret = ISP_SUCCESS;
	int it = value & 0xffff;

	ret = imx219_write(sd, 0x015a, (unsigned char)((it >> 8) & 0xff));
        ret = imx219_write(sd, 0x015b, (unsigned char)(it  & 0xff));
    return ret;

}
#else
static int imx219_set_integration_time(struct tx_isp_subdev *sd, int value)
{
    int ret = ISP_SUCCESS;
    return ret;
}

static int imx219_set_analog_gain(struct tx_isp_subdev *sd, int value)
{
    int ret = ISP_SUCCESS;

    return ret;
}
#endif /* SENSOR_EXPO */

static int imx219_set_digital_gain(struct tx_isp_subdev *sd, int value)
{
    return 0;
}

static int imx219_get_black_pedestal(struct tx_isp_subdev *sd, int value)
{
    return 0;
}

static int imx219_set_mode(struct tx_isp_subdev *sd, int value)
{
    int ret = ISP_SUCCESS;

    if (wsize) {
        ret = imx219_attr_set(sd, wsize);
    }

    return ret;
}

static int imx219_set_fps(struct tx_isp_subdev *sd, int fps)
{
    struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
    struct tx_isp_sensor_register_info *info = &sensor->info;
    unsigned int sclk = 0;
    unsigned int hts = 0;
    unsigned int vts = 0;
    unsigned char val = 0;
    unsigned int newformat = 0; //the format is 24.8
    unsigned int max_fps = 0;
    int ret = ISP_SUCCESS;
    switch (info->default_boot) {
    case 0:
        sclk = 0x0d78 * 0x09c1 * 25;
		max_fps = 25;
        break;
    case 1:
	/* H20261116: case 1 加载 [1]=1920x1080 表(VTS 0x092F), sclk 随表 */
	sclk = 0x0d78 * 0x092F * 30;
	max_fps = 30;
	break;
    /* H20261116: case 2/3 拆分后各自加载 [2]=1280x720(VTS 0x0532) 和
     * [3]=1600x1200(VTS 0x0932) 的表, sclk 常量必须与各自表的 VTS 一致,
     * 否则重蹈 44fps 问题(vts 算错 → 实际帧率偏离设定值)。
     */
    case 2:
	sclk = 0x0d78 * 0x0532 * 30;
	max_fps = 30;
	break;
    case 3:
	sclk = 0x0d78 * 0x0932 * 30;
	max_fps = 30;
        break;
    default:
        ret = -1;
        ISP_ERROR("Now we do not support this framerate!!!\n");
	break;
    }
    //max_fps = wsize->fps;
    newformat = (((fps >> 16) / (fps & 0xffff)) << 8) + ((((fps >> 16) % (fps & 0xffff)) << 8) / (fps & 0xffff));
    if (newformat > (max_fps << 8) || newformat < (SENSOR_OUTPUT_MIN_FPS << 8)) {
        ISP_ERROR("warn: fps(%d/%d) no in range\n", fps >> 16, fps & 0xffff);
        return -1;
    }

    val = 0;
    ret += imx219_read(sd, 0x0162, &val);
    hts = val << 8;
    val = 0;
    ret += imx219_read(sd, 0x0163, &val);
    hts |= val;
    if (0 != ret) {
        ISP_ERROR("err: imx219 read err\n");
        return ret;
    }

    vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

    printk("[%s , %d]---fps = %d,sclk=%d,hts=%d,vts=%d\n", __func__, __LINE__, fps,sclk,hts,vts);

    ret += imx219_write(sd, 0x0160, (unsigned char)((vts & 0xff00) >> 8));
    ret += imx219_write(sd, 0x0161, (unsigned char)(vts & 0xff));


    if (0 != ret) {
        ISP_ERROR("err: imx219_write err\n");
        return ret;
    }

    sensor->video.fps.max = fps;
    sensor->video.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
    /* Linear mode */
    sensor->video.attr->total_height = vts;
    sensor->video.attr->integration_time.max = vts - 4;
#else
    /* WDR mode */
    switch (info->default_boot) {
    case 0:
        sensor->video.attr->total_height = vts;
        sensor->video.attr->integration_time.max = vts - 8;
        break;
    case 1:
	case 2:
    case 3:
        sensor->video.attr->total_height = vts;
        sensor->video.attr->integration_time.max = vts - 8 - 232;
        sensor->video.attr->integration_time_short.max = 232;
        break;
    default:
        ret = -1;
        ISP_ERROR("Now we do not support this framerate!!!\n");
    }
#endif /* SENSOR_WDR_2_FRAME */

    return ret;
}

static int imx219_set_hvflip(struct tx_isp_subdev *sd, void *arg)
{
#ifdef SENSOR_MIR_FLIP
    struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
    struct tx_isp_hvflip_par *par = (struct tx_isp_hvflip_par *)arg;
    int ret = ISP_SUCCESS;
    uint8_t val;

    par->drop_frame = 0;
    par->reset = 0;

    /* 2'b01:mirror,2'b10:filp */
    switch(par->hvflip) {
    case TX_ISP_SENSOR_HVFLIP_NOMAL:
        val = 0x00;
        break;
    case TX_ISP_SENSOR_HVFLIP_HFLIP:
        val = 0x01;
        break;
    case TX_ISP_SENSOR_HVFLIP_VFLIP:
        val = 0x02;
        break;
    case TX_ISP_SENSOR_HVFLIP_HVFLIP:
        val = 0x03;
        break;
    }
    ret = imx219_write(sd, 0x0172, val);

    sensor->video.hvflip_mode = par->hvflip;
    imx219_attr_set(sd, wsize);

    return ret;
#else
    return -1;
#endif /* SENSOR_MIR_FLIP */
}

#ifdef SENSOR_WDR_2_FRAME
#ifdef SENSOR_EXPO
static int imx219_set_expo_short(struct tx_isp_subdev *sd, int value)
{
    int ret = ISP_SUCCESS;

    ...;

    return ret;
}
#else
static int imx219_set_analog_gain_short(struct tx_isp_subdev *sd, int value)
{
    int ret = ISP_SUCCESS;

    ret += imx219_write(sd, 0x3092, (unsigned char)(value & 0xff));
    ret += imx219_write(sd, 0x3093, (unsigned char)((value >> 8) & 0xff));

    return ret;
}

static int imx219_set_integration_time_short(struct tx_isp_subdev *sd, int value)
{
    int ret = ISP_SUCCESS;
    unsigned short shs1 = 0;
    int rhs1 = 473;

    shs1 = rhs1 - (value << 1);
    ret = imx219_write(sd, 0x3054, (unsigned char)(shs1 & 0xff));
    ret += imx219_write(sd, 0x3055, (unsigned char)((shs1 >> 8) & 0xff));
    ret += imx219_write(sd, 0x3056, (unsigned char)((shs1 >> 16) & 0x3));

    return ret;
}
#endif /* SENSOR_EXPO */

static int imx219_set_wdr_stop(struct tx_isp_subdev *sd, void *arg)
{
    struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);
    struct tx_isp_sensor_register_info *info = &sensor->info;
    struct tx_isp_wdr_par *par = (struct tx_isp_wdr_par *)arg;
    int ret = ISP_SUCCESS;

    ret = imx219_write_array(sd, imx219_stream_off_mipi);
    if (par->wdr_en == 1) {
        if (par->boot == -1) {
            info->default_boot = 1;
        }
        imx219_setting_select(sd, 1);
        imx219_attr_set(sd, wsize);
    } else if (par->wdr_en == 0) {
        if (par->boot == -1) {
            info->default_boot = 0;
        }
        imx219_setting_select(sd, 0);
        imx219_attr_set(sd, wsize);
    } else {
        ISP_ERROR("Can not support this data type!!!");
        return -1;
    }

    return 0;
}

static int imx219_set_wdr(struct tx_isp_subdev *sd, void *arg)
{
    struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
    /* struct tx_isp_wdr_par *par = (struct tx_isp_wdr_par *)arg; */
    struct tx_isp_sensor_register_info *info = &sensor->info;
    int ret = ISP_SUCCESS;

    private_gpio_direction_output(info->rst_gpio, 0);
    private_msleep(1);
    private_gpio_direction_output(info->rst_gpio, 1);
    private_msleep(1);

    ret = imx219_write_array(sd, wsize->regs);
    ret = imx219_write_array(sd, imx219_stream_on_mipi);

    return 0;
}
#endif /* SENSOR_WDR_2_FRAME */

static int imx219_subdev_sensor_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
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
            ret = imx219_set_expo(sd, sensor_val->value);
        break;
    case TX_ISP_IOCTL_SENSOR_AGAIN:
	//pr_debug("\nTX_ISP_IOCTL_SENSOR_AGAIN:sensor_val->value=0x%x\n",sensor_val->value);
        if (arg)
            ret = imx219_set_analog_gain(sd, sensor_val->value);
            break;
    case TX_ISP_IOCTL_SENSOR_INT_TIME:
	//pr_debug("\nTX_ISP_IOCTL_SENSOR_INT_TIME:sensor_val->value=0x%x\n",sensor_val->value);
        if (arg)
           ret = imx219_set_integration_time(sd, sensor_val->value);
	break;
#else
    case TX_ISP_IOCTL_SENSOR_INT_TIME:
        if (arg)
            ret = imx219_set_integration_time(sd, sensor_val->value);
        break;
    case TX_ISP_IOCTL_SENSOR_AGAIN:
        if (arg)
            ret = imx219_set_analog_gain(sd, sensor_val->value);
        break;
#endif /* SENSOR_EXPO */
    case TX_ISP_IOCTL_SENSOR_DGAIN:
        if (arg)
            ret = imx219_set_digital_gain(sd, sensor_val->value);
        break;
    case TX_ISP_IOCTL_SENSOR_BLACK_LEVEL:
        if (arg)
            ret = imx219_get_black_pedestal(sd, sensor_val->value);
        break;
    case TX_ISP_IOCTL_SENSOR_RESIZE:
        if (arg)
            ret = imx219_set_mode(sd, sensor_val->value);
        break;
    case TX_ISP_IOCTL_SENSOR_PREPARE_CHANGE:
        if (arg)
            ret = imx219_write_array(sd, imx219_stream_off_mipi);
        break;
    case TX_ISP_IOCTL_SENSOR_FINISH_CHANGE:
        if (arg)
            ret = imx219_write_array(sd, imx219_stream_on_mipi);
        break;
    case TX_ISP_IOCTL_SENSOR_FPS:
        if (arg)
            ret = imx219_set_fps(sd, sensor_val->value);
        break;
    case TX_ISP_IOCTL_SENSOR_HVFLIP:
        if(arg)
            ret = imx219_set_hvflip(sd, (void *)sensor_val->value);
        break;
#ifdef SENSOR_WDR_2_FRAME
#ifdef SENSOR_EXPO
    case TX_ISP_IOCTL_SENSOR_EXPO_SHORT:
        if (arg)
            ret = imx219_set_expo_short(sd, sensor_val->value);
        break;
#else
    case TX_ISP_IOCTL_SENSOR_INT_TIME_SHORT:
        if(arg)
            ret = imx219_set_integration_time_short(sd, sensor_val->value);
        break;
    case TX_ISP_IOCTL_SENSOR_AGAIN_SHORT:
        if(arg)
            ret = imx219_set_analog_gain_short(sd, sensor_val->value);
        break;
#endif /* SENSOR_EXPO */
    case TX_ISP_IOCTL_SENSOR_WDR:
        if(arg)
            ret = imx219_set_wdr(sd, (void *)sensor_val->value);
        break;
    case TX_ISP_IOCTL_SENSOR_WDR_STOP:
        if(arg)
            ret = imx219_set_wdr_stop(sd, (void *)sensor_val->value);
        break;
#endif /* SENSOR_WDR_2_FRAME */
    default:
        break;
    }

    return ret;
}

static int imx219_subdev_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
{
	long ret = 0;

	if (IS_ERR_OR_NULL(sd)) {
		ISP_ERROR("[%d]The pointer is invalid!\n", __LINE__);
		return -EINVAL;
	}

	switch (cmd) {
		case TX_ISP_IOCTL_SENSOR_REGISTER:
			if (arg)
				ret = imx219_g_chip_ident(sd, (struct tx_isp_chip_ident *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_G_REGISTER:
			if (arg)
				ret = imx219_g_register(sd, (struct tx_isp_dbg_register *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_S_REGISTER:
			if (arg)
				ret = imx219_s_register(sd, (const struct tx_isp_dbg_register *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_STREAM:
			if (arg)
				ret = imx219_s_stream(sd, (struct tx_isp_cmd_argdata *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_RELEASE:
			sd_to_sensor_device(sd)->video.state = TX_ISP_MODULE_INFO_DEINIT;
			break;
		default:
			ret = imx219_subdev_sensor_ioctl(sd, cmd, arg);
			break;
	}

	return ret;
}
#endif /* SENSOR_TEST */

static int imx219_probe(struct i2c_client *client,
                          const struct i2c_device_id *id)
{
    struct tx_isp_subdev *sd;
    struct tx_isp_sensor *sensor;

    sensor = (struct tx_isp_sensor *) kzalloc(sizeof(*sensor), GFP_KERNEL);
    if (!sensor) {
        ISP_ERROR("Failed to allocate sensor subdev.\n");
        return -ENOMEM;
    }
    memset(sensor, 0, sizeof(*sensor));
    sd = &sensor->sd;

#ifdef SENSOR_MIR_FLIP
    sensor->video.hvflip_mode = TX_ISP_SENSOR_HVFLIP_NOMAL;
#endif /* SENSOR_MIR_FLIP */
    sensor->video.attr = &imx219_attr;
    sensor->video.state = TX_ISP_MODULE_INFO_SLAKE;
    sensor->dev = &client->dev;
    sd->ioctl = imx219_subdev_ioctl;
    tx_isp_set_subdevdata(sd, client);
    tx_isp_set_subdev_hostdata(sd, sensor);
    private_i2c_set_clientdata(client, sd);
    #ifdef ZRT_SENSOR_WITHOUT_INIT
    if (zrt_sensor == 1) {
	zrt_sensor = 0;
	sensor->video.state = TX_ISP_MODULE_INFO_INIT;//TX_ISP_MODULE_INFO_BUSY;
    }
    #endif /* ZRT_SENSOR_WITHOUT_INIT */
    pr_debug("probe ok ------->imx219\n");

    return 0;
}

static int imx219_remove(struct i2c_client *client)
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

static const struct i2c_device_id imx219_id[] = {
    {"imx219", 0},
    {}
};
#ifndef CONFIG_ZERATUL
MODULE_DEVICE_TABLE(i2c, imx219_id);
#endif  /* CONFIG_ZERATUL */

static struct i2c_driver imx219_driver = {
    .driver = {
#ifdef CONFIG_ZERATUL
        .owner  = NULL,
#else
        .owner  = THIS_MODULE,
#endif  /* CONFIG_ZERATUL */
        .name   = "imx219",
    },
    .probe          = imx219_probe,
    .remove         = imx219_remove,
    .id_table       = imx219_id,
};

#ifndef CONFIG_ZERATUL
static __init int init_imx219(void) {
    return private_i2c_add_driver(&imx219_driver);
}

static __exit void exit_imx219(void) {
    private_i2c_del_driver(&imx219_driver);
}

module_init(init_imx219);
module_exit(exit_imx219);
#endif  /* CONFIG_ZERATUL */

#ifdef CONFIG_ZERATUL
static int init_first_imx219(void) {
    zrt_sensor = 1;
    return private_i2c_add_driver(&imx219_driver);
}

static void exit_first_imx219(void) {
    private_i2c_del_driver(&imx219_driver);
}

struct tx_isp_sensor_fast_attr sensor0 = {
    .name = "imx219",
    .i2c_addr = 0x10,
    .width = 3280,
    .height = 2160,
#ifdef SENSOR_WDR_2_FRAME
    .wdr = 1,
#else
    .wdr = 0,
#endif /* SENSOR_WDR_2_FRAME */
    .init_sensor = init_first_imx219,
    .exit_sensor = exit_first_imx219
};
#endif  /* CONFIG_ZERATUL */

MODULE_DESCRIPTION("A low-level driver for Sony imx219 sensor");
MODULE_LICENSE("GPL");
