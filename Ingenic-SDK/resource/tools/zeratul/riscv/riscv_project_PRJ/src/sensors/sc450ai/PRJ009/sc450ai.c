#include "riscv.h"
#include "sensor_common.h"
#include "riscv_sensor.h"
#include "tx-isp-common.h"
#include "tx-isp-core.h"

//#define SENSOR_I2C_REG_8BIT   /**< 选择Sensor寄存器地址位宽(8bit/16bit) */
#define SENSOR_AGAIN_TABLE    /**< 选择Sensor AGain匹配方式(AGain表/非AGain表) */

//#define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MIR_FLIP /**< 镜像翻转功能开关 */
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

struct again_lut sc450ai_again_lut[] = {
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
    {0x35c, 1473},
    {0x35d, 1488},
    {0x35e, 1504},
    {0x35f, 1520},
    {0x360, 1536},
    {0x361, 1552},
    {0x362, 1568},
    {0x363, 1584},
    {0x364, 1601},
    {0x365, 1616},
    {0x366, 1632},
    {0x367, 1648},
    {0x368, 1664},
    {0x369, 1680},
    {0x36a, 1696},
    {0x36b, 1712},
    {0x36c, 1729},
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
    {0x742, 2113},
    {0x743, 2144},
    {0x744, 2176},
    {0x745, 2208},
    {0x746, 2241},
    {0x747, 2272},
    {0x748, 2304},
    {0x749, 2336},
    {0x74a, 2369},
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
    {0x756, 2753},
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
    {0x762, 3137},
    {0x763, 3168},
    {0x764, 3200},
    {0x765, 3232},
    {0x766, 3264},
    {0x767, 3296},
    {0x768, 3328},
    {0x769, 3360},
    {0x76a, 3393},
    {0x76b, 3424},
    {0x76c, 3456},
    {0x76d, 3488},
    {0x76e, 3520},
    {0x76f, 3552},
    {0x770, 3584},
    {0x771, 3616},
    {0x772, 3648},
    {0x773, 3680},
    {0x774, 3712},
    {0x775, 3744},
    {0x776, 3776},
    {0x777, 3808},
    {0x778, 3840},
    {0x779, 3872},
    {0x2340, 3905},
    {0x2341, 3965},
    {0x2342, 4026},
    {0x2343, 4087},
    {0x2344, 4148},
    {0x2345, 4209},
    {0x2346, 4270},
    {0x2347, 4330},
    {0x2348, 4392},
    {0x2349, 4453},
    {0x234a, 4514},
    {0x234b, 4575},
    {0x234c, 4636},
    {0x234d, 4697},
    {0x234e, 4758},
    {0x234f, 4819},
    {0x2350, 4880},
    {0x2351, 4941},
    {0x2352, 5002},
    {0x2353, 5063},
    {0x2354, 5124},
    {0x2355, 5184},
    {0x2356, 5246},
    {0x2357, 5307},
    {0x2358, 5368},
    {0x2359, 5429},
    {0x235a, 5490},
    {0x235b, 5551},
    {0x235c, 5611},
    {0x235d, 5673},
    {0x235e, 5734},
    {0x235f, 5795},
    {0x2360, 5856},
    {0x2361, 5917},
    {0x2362, 5978},
    {0x2363, 6038},
    {0x2364, 6100},
    {0x2365, 6161},
    {0x2366, 6222},
    {0x2367, 6283},
    {0x2368, 6344},
    {0x2369, 6405},
    {0x236a, 6466},
    {0x236b, 6527},
    {0x236c, 6588},
    {0x236d, 6649},
    {0x236e, 6710},
    {0x236f, 6771},
    {0x2370, 6832},
    {0x2371, 6892},
    {0x2372, 6954},
    {0x2373, 7015},
    {0x2374, 7076},
    {0x2375, 7137},
    {0x2376, 7198},
    {0x2377, 7259},
    {0x2378, 7320},
    {0x2379, 7381},
    {0x237a, 7442},
    {0x237b, 7503},
    {0x237c, 7564},
    {0x237d, 7625},
    {0x237e, 7686},
    {0x237f, 7746},
    {0x2740, 7808},
    {0x2741, 7930},
    {0x2742, 8052},
    {0x2743, 8174},
    {0x2744, 8296},
    {0x2745, 8418},
    {0x2746, 8540},
    {0x2747, 8662},
    {0x2748, 8784},
    {0x2749, 8906},
    {0x274a, 9028},
    {0x274b, 9150},
    {0x274c, 9272},
    {0x274d, 9394},
    {0x274e, 9516},
    {0x274f, 9638},
    {0x2750, 9760},
    {0x2751, 9882},
    {0x2752, 10004},
    {0x2753, 10126},
    {0x2754, 10248},
    {0x2755, 10370},
    {0x2756, 10492},
    {0x2757, 10614},
    {0x2758, 10736},
    {0x2759, 10858},
    {0x275a, 10980},
    {0x275b, 11102},
    {0x275c, 11224},
    {0x275d, 11346},
    {0x275e, 11468},
    {0x275f, 11590},
    {0x2760, 11713},
    {0x2761, 11834},
    {0x2762, 11956},
    {0x2763, 12078},
    {0x2764, 12200},
    {0x2765, 12322},
    {0x2766, 12444},
    {0x2767, 12565},
    {0x2768, 12688},
    {0x2769, 12810},
    {0x276a, 12932},
    {0x276b, 13054},
    {0x276c, 13176},
    {0x276d, 13298},
    {0x276e, 13419},
    {0x276f, 13542},
    {0x2770, 13664},
    {0x2771, 13786},
    {0x2772, 13908},
    {0x2773, 14030},
    {0x2774, 14152},
    {0x2775, 14273},
    {0x2776, 14396},
    {0x2777, 14518},
    {0x2778, 14640},
    {0x2779, 14762},
    {0x277a, 14884},
    {0x277b, 15006},
    {0x277c, 15128},
    {0x277d, 15250},
    {0x277e, 15372},
    {0x277f, 15494},
    {0x2f40, 15616},
    {0x2f41, 15860},
    {0x2f42, 16104},
    {0x2f43, 16348},
    {0x2f44, 16592},
    {0x2f45, 16835},
    {0x2f46, 17080},
    {0x2f47, 17324},
    {0x2f48, 17568},
    {0x2f49, 17812},
    {0x2f4a, 18056},
    {0x2f4b, 18300},
    {0x2f4c, 18544},
    {0x2f4d, 18788},
    {0x2f4e, 19032},
    {0x2f4f, 19276},
    {0x2f50, 19520},
    {0x2f51, 19764},
    {0x2f52, 20008},
    {0x2f53, 20251},
    {0x2f54, 20496},
    {0x2f55, 20740},
    {0x2f56, 20984},
    {0x2f57, 21227},
    {0x2f58, 21472},
    {0x2f59, 21716},
    {0x2f5a, 21960},
    {0x2f5b, 22204},
    {0x2f5c, 22448},
    {0x2f5d, 22692},
    {0x2f5e, 22935},
    {0x2f5f, 23180},
    {0x2f60, 23424},
    {0x2f61, 23668},
    {0x2f62, 23912},
    {0x2f63, 24156},
    {0x2f64, 24400},
    {0x2f65, 24643},
    {0x2f66, 24888},
    {0x2f67, 25132},
    {0x2f68, 25376},
    {0x2f69, 25620},
    {0x2f6a, 25864},
    {0x2f6b, 26108},
    {0x2f6c, 26351},
    {0x2f6d, 26596},
    {0x2f6e, 26840},
    {0x2f6f, 27084},
    {0x2f70, 27328},
    {0x2f71, 27572},
    {0x2f72, 27816},
    {0x2f73, 28059},
    {0x2f74, 28304},
    {0x2f75, 28548},
    {0x2f76, 28792},
    {0x2f77, 29036},
    {0x2f78, 29280},
    {0x2f79, 29524},
    {0x2f7a, 29767},
    {0x2f7b, 30012},
    {0x2f7c, 30256},
    {0x2f7d, 30500},
    {0x2f7e, 30743},
    {0x2f7f, 30988},
    {0x3f40, 31232},
    {0x3f41, 31720},
    {0x3f42, 32208},
    {0x3f43, 32696},
    {0x3f44, 33184},
    {0x3f45, 33672},
    {0x3f46, 34159},
    {0x3f47, 34648},
    {0x3f48, 35136},
    {0x3f49, 35624},
    {0x3f4a, 36112},
    {0x3f4b, 36600},
    {0x3f4c, 37088},
    {0x3f4d, 37576},
    {0x3f4e, 38064},
    {0x3f4f, 38551},
    {0x3f50, 39040},
    {0x3f51, 39528},
    {0x3f52, 40016},
    {0x3f53, 40504},
    {0x3f54, 40992},
    {0x3f55, 41480},
    {0x3f56, 41967},
    {0x3f57, 42456},
    {0x3f58, 42944},
    {0x3f59, 43432},
    {0x3f5a, 43920},
    {0x3f5b, 44408},
    {0x3f5c, 44896},
    {0x3f5d, 45383},
    {0x3f5e, 45872},
    {0x3f5f, 46359},
    {0x3f60, 46848},
    {0x3f61, 47336},
    {0x3f62, 47824},
    {0x3f63, 48312},
    {0x3f64, 48800},
    {0x3f65, 49288},
    {0x3f66, 49776},
    {0x3f67, 50264},
    {0x3f68, 50752},
    {0x3f69, 51240},
    {0x3f6a, 51728},
    {0x3f6b, 52216},
    {0x3f6c, 52704},
    {0x3f6d, 53191},
    {0x3f6e, 53680},
    {0x3f6f, 54167},
    {0x3f70, 54656},
    {0x3f71, 55144},
    {0x3f72, 55631},
    {0x3f73, 56120},
    {0x3f74, 56608},
    {0x3f75, 57096},
    {0x3f76, 57584},
    {0x3f77, 58072},
    {0x3f78, 58560},
    {0x3f79, 59048},
    {0x3f7a, 59536},
    {0x3f7b, 60024},
    {0x3f7c, 60512},
    {0x3f7d, 60999},
    {0x3f7e, 61488},
    {0x3f7f, 61975},
};

struct tx_isp_sensor_attribute sc450ai_attr;
unsigned int sc450ai_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = sc450ai_again_lut;
    while (lut->gain <= sc450ai_attr.again.max) {
        if (isp_gain == 0) {
            *sensor_again = lut[0].value;
            return 0;
        } else if (isp_gain < lut->gain) {
            *sensor_again = (lut - 1)->value;
            return (lut - 1)->gain;
        } else {
            if ((lut->gain == sc450ai_attr.again.max) && (isp_gain >= lut->gain)) {
                *sensor_again = lut->value;
                return lut->gain;
            }
        }

        lut++;
    }

	return isp_gain;
}

unsigned int sc450ai_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus sc450ai_mipi_linear_sboot0 = {
    .mode = SENSOR_MIPI_OTHER_MODE,
    .clk = 720,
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

struct tx_isp_mipi_bus sc450ai_mipi_linear_sboot1 = {
    .mode = SENSOR_MIPI_OTHER_MODE,
    .clk = 720,
    .lans = 2,
    .image_twidth = 2592,
    .image_theight = 1520,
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

struct tx_isp_mipi_bus sc450ai_mipi_linear_sboot2 = {
    .mode = SENSOR_MIPI_OTHER_MODE,
    .clk = 720,
    .lans = 2,
    .image_twidth = 2688,
    .image_theight = 1520,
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

struct tx_isp_mipi_bus sc450ai_mipi_linear_sboot3 = {
    .mode = SENSOR_MIPI_OTHER_MODE,
    .clk = 720,
    .lans = 2,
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
    .mipi_sc.data_type_en = 0,
    .mipi_sc.data_type_value = RAW10,
    .mipi_sc.del_start = 0,
    .mipi_sc.sensor_frame_mode = TX_SENSOR_DEFAULT_FRAME_MODE,
    .mipi_sc.sensor_fid_mode = 0,
    .mipi_sc.sensor_mode = TX_SENSOR_DEFAULT_MODE,
};

struct tx_isp_dvp_bus sc450ai_dvp = {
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

struct tx_isp_sensor_attribute sc450ai_attr = {
    .name = "sc450ai",
    .chip_id = 0xcd2d,
    .cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
    .cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
    .cbus_device = 0x30,
    .sensor_ctrl.alloc_again = sc450ai_alloc_again,
    .sensor_ctrl.alloc_dgain = sc450ai_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
    .sensor_ctrl.alloc_again_short = sc450ai_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

    .dgain = {0},
    .dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
    .attr = &sc450ai_attr,
};

/*
 * the order of the sc450ai_win_sizes is [full_resolution, preview_resolution].
 */
static struct tx_isp_sensor_win_setting sc450ai_win_sizes[] = {
    /* 2560*1440 [0] */
    {
        .width          = 2560,
        .height         = 1440,
        .fps            = 30 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        /* .regs           = sc450ai_init_regs_2560_1440_30fps_mipi, */
        .regs           = NULL,
    },
    /* 2592*1520 [1] */
    {
        .width          = 2592,
        .height         = 1520,
        .fps            = 30 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        /* .regs           = sc450ai_init_regs_2592_1520_30fps_mipi, */
        .regs           = NULL,
    },
    /* 2688*1520 [2] */
    {
        .width          = 2688,
        .height         = 1520,
        .fps            = 30 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        /* .regs           = sc450ai_init_regs_2688_1520_30fps_mipi, */
        .regs           = NULL,
    },
    /* 1280*720 [3] */
    {
        .width          = 1280,
        .height         = 720,
        .fps            = 120 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        /* .regs           = sc450ai_init_regs_1280_720_120fps_mipi, */
        .regs           = NULL,
    },
};

static struct tx_isp_sensor_win_setting *wsize = &sc450ai_win_sizes[0];
static struct regval_list sc450ai_stream_on_mipi[] = {
    {0x0100, 0x01},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list sc450ai_stream_off_mipi[] = {
    {0x0100, 0x00},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

//不修改
static int sc450ai_write_array(unsigned int vinum, void *regval_list)
{
    uint32_t ret=0;
	/* uint32_t i = 1; */
	struct regval_list *vals = (struct regval_list *)regval_list;
#ifdef SENSOR_I2C_REG_8BIT
	while((uint8_t)vals->reg_num != SENSOR_REG_END)
	{
		if((uint8_t)vals->reg_num == SENSOR_REG_DELAY){
			printf("sc450ai send reg_delay:%d\n",vals->value);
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
    return 0;
}

static int sc450ai_attr_set(struct tx_isp_sensor_win_setting *wise)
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
        wsize = &sc450ai_win_sizes[0];
        sc450ai_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        sc450ai_attr.again.value = 0;
        sc450ai_attr.again.max = 61975;
        sc450ai_attr.again.min = 1024;
        sc450ai_attr.again.apply_delay = 2;

        sc450ai_attr.integration_time.value = 0x9c;
        sc450ai_attr.integration_time.max = 1600 -4;
        sc450ai_attr.integration_time.min = 1;
        sc450ai_attr.integration_time.apply_delay = 2;

        sc450ai_attr.total_width = 900;
        sc450ai_attr.total_height = 1600;

        sc450ai_attr.expo_fs = 1;

#ifdef SENSOR_HCG
        sc450ai_attr.hcg.base_gain = ;
        sc450ai_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
        sc450ai_attr.again_short.value = ;
        sc450ai_attr.again_short.max = ;
        sc450ai_attr.again_short.min = ;
        sc450ai_attr.again_short.apply_delay = ;

        sc450ai_attr.integration_time_short.value = ;
        sc450ai_attr.integration_time_short.max = ;
        sc450ai_attr.integration_time_short.min = ;
        sc450ai_attr.integration_time_short.apply_delay = ;

        sc450ai_attr.wdr_cache = wdr_line * sc450ai_attr.total_width;

#ifdef SENSOR_HCG
        sc450ai_attr.hcg_short.base_gain = ;
        sc450ai_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

        memcpy((void *)(&(sc450ai_attr.mipi)), (void *)(&sc450ai_mipi_linear_sboot0), sizeof(sc450ai_attr.mipi));
        break;
    case 1:
        wsize = &sc450ai_win_sizes[1];
        sc450ai_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        sc450ai_attr.again.value = 0;
        sc450ai_attr.again.max = 61975;
        sc450ai_attr.again.min = 1024;
        sc450ai_attr.again.apply_delay = 2;

        sc450ai_attr.integration_time.value = 0x9c;
        sc450ai_attr.integration_time.max = 1560 -4;
        sc450ai_attr.integration_time.min = 1;
        sc450ai_attr.integration_time.apply_delay = 2;

        sc450ai_attr.total_width = 750;
        sc450ai_attr.total_height = 1560;

        sc450ai_attr.expo_fs = 1;

#ifdef SENSOR_HCG
        sc450ai_attr.hcg.base_gain = ;
        sc450ai_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
        sc450ai_attr.again_short.value = ;
        sc450ai_attr.again_short.max = ;
        sc450ai_attr.again_short.min = ;
        sc450ai_attr.again_short.apply_delay = ;

        sc450ai_attr.integration_time_short.value = ;
        sc450ai_attr.integration_time_short.max = ;
        sc450ai_attr.integration_time_short.min = ;
        sc450ai_attr.integration_time_short.apply_delay = ;

        sc450ai_attr.wdr_cache = wdr_line * sc450ai_attr.total_width;

#ifdef SENSOR_HCG
        sc450ai_attr.hcg_short.base_gain = ;
        sc450ai_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

        memcpy((void *)(&(sc450ai_attr.mipi)), (void *)(&sc450ai_mipi_linear_sboot1), sizeof(sc450ai_attr.mipi));
        break;
    case 2:
        wsize = &sc450ai_win_sizes[2];
        sc450ai_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        sc450ai_attr.again.value = 0;
        sc450ai_attr.again.max = 61975;
        sc450ai_attr.again.min = 1024;
        sc450ai_attr.again.apply_delay = 2;

        sc450ai_attr.integration_time.value = 0x9c;
        sc450ai_attr.integration_time.max = 1560 -4;
        sc450ai_attr.integration_time.min = 1;
        sc450ai_attr.integration_time.apply_delay = 2;

        sc450ai_attr.total_width = 750;
        sc450ai_attr.total_height = 1560;

        sc450ai_attr.expo_fs = 1;

#ifdef SENSOR_HCG
        sc450ai_attr.hcg.base_gain = ;
        sc450ai_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
        sc450ai_attr.again_short.value = ;
        sc450ai_attr.again_short.max = ;
        sc450ai_attr.again_short.min = ;
        sc450ai_attr.again_short.apply_delay = ;

        sc450ai_attr.integration_time_short.value = ;
        sc450ai_attr.integration_time_short.max = ;
        sc450ai_attr.integration_time_short.min = ;
        sc450ai_attr.integration_time_short.apply_delay = ;

        sc450ai_attr.wdr_cache = wdr_line * sc450ai_attr.total_width;

#ifdef SENSOR_HCG
        sc450ai_attr.hcg_short.base_gain = ;
        sc450ai_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

        memcpy((void *)(&(sc450ai_attr.mipi)), (void *)(&sc450ai_mipi_linear_sboot2), sizeof(sc450ai_attr.mipi));
        break;
    case 3:
        wsize = &sc450ai_win_sizes[3];
        sc450ai_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        sc450ai_attr.again.value = 0;
        sc450ai_attr.again.max = 61975;
        sc450ai_attr.again.min = 1024;
        sc450ai_attr.again.apply_delay = 2;

        sc450ai_attr.integration_time.value = 0x9c;
        sc450ai_attr.integration_time.max = 780 - 4;
        sc450ai_attr.integration_time.min = 1;
        sc450ai_attr.integration_time.apply_delay = 2;

        sc450ai_attr.total_width = 936;
        sc450ai_attr.total_height = 780;

        sc450ai_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
        sc450ai_attr.hcg.base_gain = ;
        sc450ai_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
        sc450ai_attr.again_short.value = ;
        sc450ai_attr.again_short.max = ;
        sc450ai_attr.again_short.min = ;
        sc450ai_attr.again_short.apply_delay = ;

        sc450ai_attr.integration_time_short.value = ;
        sc450ai_attr.integration_time_short.max = ;
        sc450ai_attr.integration_time_short.min = ;
        sc450ai_attr.integration_time_short.apply_delay = ;

        sc450ai_attr.wdr_cache = wdr_line * sc450ai_attr.total_width;

#ifdef SENSOR_HCG
        sc450ai_attr.hcg_short.base_gain = ;
        sc450ai_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

        memcpy((void *)(&(sc450ai_attr.mipi)), (void *)(&sc450ai_mipi_linear_sboot3), sizeof(sc450ai_attr.mipi));
        break;
    default:
        printf("Have no this Setting Source!!!\n");

	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		sc450ai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc450ai_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		sc450ai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc450ai_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		sc450ai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

    sc450ai_attr_set(wsize);
	return 0;
}

int sc450ai_set_integration_time(int value)
{
	int ret = 0;

    value = value << 1;
    ret += actual_sensor_write(g_vinum, 0x3e00, (unsigned char)((value >> 12) & 0xf));
    ret += actual_sensor_write(g_vinum, 0x3e01, (unsigned char)((value >> 4) & 0xff));
    ret += actual_sensor_write(g_vinum, 0x3e02, (unsigned char)((value & 0xf) << 4));
	if (ret < 0) {
		printf("sc450ai_write error  %d\n" ,__LINE__ );
		return ret;
	}

	/* int i3e00 = actual_sensor_read(g_vinum, 0x3e00); */
	/* int i3e01 = actual_sensor_read(g_vinum, 0x3e01); */
	/* int i3e02 = actual_sensor_read(g_vinum, 0x3e02); */
	/* printf("sc450ai_set_integration_time %d read 3e00:0x%x 3e01:0x%x 3e02:0x%x \n", value, i3e00, i3e01, i3e02); */
	printf("sc450ai_set_integration_time %d\n", value);
	return 0;
}

int sc450ai_set_analog_gain(int value)
{
	  int ret = ISP_SUCCESS;

    ret += actual_sensor_write(g_vinum, 0x3e08, (unsigned char)((value >> 8) & 0xff));
    ret += actual_sensor_write(g_vinum, 0x3e09, (unsigned char)(value & 0xff));

	/* int i3e08 = actual_sensor_read(g_vinum, 0x3e08); */
	/* int i3e09 = actual_sensor_read(g_vinum, 0x3e09); */
	/* printf("sc450ai_set_analog_gain 0x%x read 3e08:0x%x 3e09:0x%x\n", value, i3e08, i3e09); */
	printf("sc450ai_set_analog_gain 0x%x\n", value);
    return ret;
}

static int sc450ai_set_fps(int fps)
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
        sclk = 900 * 1600 * 30;  /**< HTS * VTS * FPS */
        max_fps = 30;
        break;
    case 1:
        sclk = 750 * 1560 * 30;  /**< HTS * VTS * FPS */
        max_fps = 30;
        break;
    case 2:
        sclk = 750 * 1560 * 30;  /**< HTS * VTS * FPS */
        max_fps = 30;
        break;
    case 3:
        sclk = 936 * 1560 * 60;  /**< HTS * VTS * FPS */
        max_fps = 120;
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
        printf("err: sc450ai read err\n");
        return ret;
    }

    vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

    actual_sensor_write(g_vinum, 0x320f, (unsigned char) (vts & 0xff));
    actual_sensor_write(g_vinum, 0x320e, (unsigned char) (vts >> 8));
    if (0 != ret) {
        printf("err: sc450ai_write err\n");
        return ret;
    }

    videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
    /* Linear mode */
    sc450ai_attr.total_height = vts;
    sc450ai_attr.integration_time.max = vts - 4;
#else
    /* WDR mode */
    sc450ai_attr.total_height = vts;
    sc450ai_attr.integration_time.max = vts - xx;
    sc450ai_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

    return ret;
}

void sc450ai_stream_on()
{
	sc450ai_write_array(g_vinum, sc450ai_stream_on_mipi);
	return;
}
void sc450ai_stream_off()
{
	sc450ai_write_array(g_vinum, sc450ai_stream_off_mipi);
	return;
}

static struct regval_list sc450ai_init_regs_2560_1440_30fps_mipi[] = {
    //cleaned_0x23_SC450AI_MIPI_24MInput_2lane_720Mbps_10bit_30fps_2560x1440
    {0x0103,0x01},
    {0x0100,0x00},
    {0x36e9,0x80},
    {0x36f9,0x80},
    {0x3018,0x3a},
    {0x3019,0x0c},
    {0x301c,0x78},
    {0x301f,0x23},
    {0x302e,0x00},
    {0x3200,0x00},
    {0x3201,0x40},
    {0x3202,0x00},
    {0x3203,0x28},
    {0x3204,0x0a},
    {0x3205,0x4f},
    {0x3206,0x05},
    {0x3207,0xd7},
    {0x3208,0x0a},
    {0x3209,0x00},
    {0x320a,0x05},
    {0x320b,0xa0},
    {0x320c,0x03},//hts = 0x384 = 900
    {0x320d,0x84},//
    {0x320e,0x06},//vts = 0x640 = 1600
    {0x320f,0x40},//
    {0x3210,0x00},
    {0x3211,0x08},
    {0x3212,0x00},
    {0x3213,0x08},
    {0x3214,0x11},
    {0x3215,0x11},
    {0x3220,0x00},
    {0x3223,0xc0},
    {0x3253,0x10},
    {0x325f,0x44},
    {0x3274,0x09},
    {0x3280,0x01},
    {0x3301,0x08},
    {0x3306,0x24},
    {0x3309,0x60},
    {0x330b,0x64},
    {0x330d,0x30},
    {0x3315,0x00},
    {0x331f,0x59},
    {0x335d,0x60},
    {0x3364,0x56},
    {0x338f,0x80},
    {0x3390,0x08},
    {0x3391,0x18},
    {0x3392,0x38},
    {0x3393,0x0a},
    {0x3394,0x10},
    {0x3395,0x18},
    {0x3396,0x08},
    {0x3397,0x18},
    {0x3398,0x38},
    {0x3399,0x0f},
    {0x339a,0x12},
    {0x339b,0x14},
    {0x339c,0x18},
    {0x33af,0x18},
    {0x360f,0x13},
    {0x3621,0xec},
    {0x3627,0xa0},
    {0x3630,0x90},
    {0x3633,0x56},
    {0x3637,0x1d},
    {0x3638,0x0a},
    {0x363c,0x0f},
    {0x363d,0x0f},
    {0x363e,0x08},
    {0x3670,0x4a},
    {0x3671,0xe0},
    {0x3672,0xe0},
    {0x3673,0xe0},
    {0x3674,0xb0},
    {0x3675,0x88},
    {0x3676,0x8c},
    {0x367a,0x48},
    {0x367b,0x58},
    {0x367c,0x48},
    {0x367d,0x58},
    {0x3690,0x34},
    {0x3691,0x43},
    {0x3692,0x44},
    {0x3699,0x03},
    {0x369a,0x0f},
    {0x369b,0x1f},
    {0x369c,0x40},
    {0x369d,0x48},
    {0x36a2,0x48},
    {0x36a3,0x78},
    {0x36b0,0x54},
    {0x36b1,0x75},
    {0x36b2,0x35},
    {0x36b3,0x48},
    {0x36b4,0x78},
    {0x36b7,0xa0},
    {0x36b8,0xa0},
    {0x36b9,0x20},
    {0x36bd,0x40},
    {0x36be,0x48},
    {0x36d0,0x20},
    {0x36e0,0x08},
    {0x36e1,0x08},
    {0x36e2,0x12},
    {0x36e3,0x48},
    {0x36e4,0x78},
    {0x36ea,0x0a},
    {0x36eb,0x05},
    {0x36ec,0x43},
    {0x36ed,0x34},
    {0x36fa,0x06},
    {0x36fb,0xa4},
    {0x36fc,0x00},
    {0x36fd,0x34},
    {0x3907,0x00},
    {0x3908,0x41},
    {0x391e,0x01},
    {0x391f,0x11},
    {0x3933,0x82},
    {0x3934,0x0b},
    {0x3935,0x02},
    {0x3936,0x5e},
    {0x3937,0x76},
    {0x3938,0x78},
    {0x3939,0x00},
    {0x393a,0x28},
    {0x393b,0x00},
    {0x393c,0x1d},
    {0x3e00,0x00},
    {0x3e01,0xc7},
    {0x3e02,0x80},
    {0x3e03,0x0b},
    {0x3e08,0x03},
    {0x3e1b,0x2a},
    {0x440e,0x02},
    {0x4509,0x20},
    {0x4837,0x16},
    {0x5000,0x0e},
    {0x5001,0x44},
    {0x5780,0x76},
    {0x5784,0x08},
    {0x5785,0x04},
    {0x5787,0x0a},
    {0x5788,0x0a},
    {0x5789,0x0a},
    {0x578a,0x0a},
    {0x578b,0x0a},
    {0x578c,0x0a},
    {0x578d,0x40},
    {0x5790,0x08},
    {0x5791,0x04},
    {0x5792,0x04},
    {0x5793,0x08},
    {0x5794,0x04},
    {0x5795,0x04},
    {0x5799,0x46},
    {0x579a,0x77},
    {0x57a1,0x04},
    {0x57a8,0xd0},
    {0x57aa,0x2a},
    {0x57ab,0x7f},
    {0x57ac,0x00},
    {0x57ad,0x00},
    {0x59e0,0xfe},
    {0x59e1,0x40},
    {0x59e2,0x3f},
    {0x59e3,0x38},
    {0x59e4,0x30},
    {0x59e5,0x3f},
    {0x59e6,0x38},
    {0x59e7,0x30},
    {0x59e8,0x3f},
    {0x59e9,0x3c},
    {0x59ea,0x38},
    {0x59eb,0x3f},
    {0x59ec,0x3c},
    {0x59ed,0x38},
    {0x59ee,0xfe},
    {0x59ef,0x40},
    {0x59f4,0x3f},
    {0x59f5,0x38},
    {0x59f6,0x30},
    {0x59f7,0x3f},
    {0x59f8,0x38},
    {0x59f9,0x30},
    {0x59fa,0x3f},
    {0x59fb,0x3c},
    {0x59fc,0x38},
    {0x59fd,0x3f},
    {0x59fe,0x3c},
    {0x59ff,0x38},
    {0x36e9,0x20},
    {0x36f9,0x20},
    {0x0100,0x01},
    {SENSOR_REG_END, 0x00},/* END MARKER */
};

void sc450ai_to_large()
{
	sc450ai_write_array(g_vinum, sc450ai_init_regs_2560_1440_30fps_mipi);
	return;
}

void sc450ai_set_deboot()
{
	g_default_boot = 3;
	sensor_attr_check(g_default_boot, 0);
	return;
}

static int sc450ai_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor0(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("sc450ai init default boot:%d\n", g_default_boot);
	sc450ai_attr.dgain.min = 1024;
	sc450ai_attr.dgain.max = 4096;

	sc450ai_attr.sensor_ctrl.set_integration_time = sc450ai_set_integration_time;
	sc450ai_attr.sensor_ctrl.set_analog_gain = sc450ai_set_analog_gain;
	sc450ai_attr.sensor_ctrl.set_fps = sc450ai_set_fps;

    sensor_attr_check(g_default_boot, vi_interface);

    sensor_common->set_intt_common = sc450ai_set_integration_time;
    sensor_common->set_again_common = sc450ai_set_analog_gain;
    sensor_common->array_func = sc450ai_write_array;
	sensor_common->small_to_large_common = sc450ai_to_large;
	sensor_common->set_deboot_common = sc450ai_set_deboot;
	sensor_common->sensor_stream_on = sc450ai_stream_on;
	sensor_common->sensor_stream_off = sc450ai_stream_off;
	sensor_common->set_hvflip_common = sc450ai_set_hvflip;

    return &videoin;
}
