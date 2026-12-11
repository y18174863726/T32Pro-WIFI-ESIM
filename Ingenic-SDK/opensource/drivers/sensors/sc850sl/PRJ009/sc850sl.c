/*
 * sc850sl.c
 *
 * Copyright (C) 2012 Ingenic Semiconductor Co., Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * Settings:
 * sboot        resolution      fps       interface              mode
 *   0          3840*2160       30        mipi_2lane            linear
 *   1          3840*2160       24        mipi_2lane            linear
 *   2          1920*1080       30        mipi_2lane            binning
 *   3          1920*1080       30        mipi_2lane            binning
 *   4          3840*2160       15        mipi_2lane            linear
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

#define SENSOR_CHIP_ID_H (0x9d)
#define SENSOR_CHIP_ID_L (0x1e)
#define SENSOR_MCLK 27000000
#define SC850SL_REG_END 0xffff
#define SC850SL_REG_DELAY 0xfffe
#define SC850SL_SUPPORT_SCLK_25FPS (37125000) /* 1100*2250*25 */
#define SENSOR_OUTPUT_MAX_FPS 25
#define SENSOR_OUTPUT_MIN_FPS 5
#define DRIVE_CAPABILITY_1
#define TVERSION "V20260418a"
#define SENSOR_VERSION "H20250712a"

#ifdef CONFIG_ZERATUL
#define ZRT_SENSOR_WITHOUT_INIT
static uint8_t zrt_sensor = 0;
#endif

/* mode: 0表示不同步,不区分主从 1表示主机模式, 2表示从机模式, 3表示中继模式 */
static int sensor_mode = 0;
#ifndef CONFIG_ZERATUL
module_param_named(mode, sensor_mode, int, 0644);
MODULE_PARM_DESC(mode, "sensor global mode parameter");
#endif
static int reset_gpio = GPIO_PC(27);
module_param(reset_gpio, int, S_IRUGO);
MODULE_PARM_DESC(reset_gpio, "Reset GPIO NUM");

static int pwdn_gpio = -1;
module_param(pwdn_gpio, int, S_IRUGO);
MODULE_PARM_DESC(pwdn_gpio, "Power down GPIO NUM");

static int shvflip = 1;
module_param(shvflip, int, S_IRUGO);
MODULE_PARM_DESC(shvflip, "Sensor HV Flip Enable interface");

struct regval_list {
	uint16_t reg_num;
	unsigned char value;
};

/*
 * the part of driver maybe modify about different sensor and different board.
 */
struct again_lut {
	unsigned int value;
	unsigned int gain;
};
struct again_lut sc850sl_again_lut[] = {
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
	{0x2340, 3200},
	{0x2341, 3250},
	{0x2342, 3300},
	{0x2343, 3349},
	{0x2344, 3400},
	{0x2345, 3450},
	{0x2346, 3500},
	{0x2347, 3550},
	{0x2348, 3600},
	{0x2349, 3650},
	{0x234a, 3700},
	{0x234b, 3750},
	{0x234c, 3800},
	{0x234d, 3850},
	{0x234e, 3900},
	{0x234f, 3950},
	{0x2350, 4000},
	{0x2351, 4050},
	{0x2352, 4100},
	{0x2353, 4150},
	{0x2354, 4200},
	{0x2355, 4250},
	{0x2356, 4300},
	{0x2357, 4350},
	{0x2358, 4400},
	{0x2359, 4450},
	{0x235a, 4500},
	{0x235b, 4550},
	{0x235c, 4600},
	{0x235d, 4650},
	{0x235e, 4700},
	{0x235f, 4750},
	{0x2360, 4800},
	{0x2361, 4850},
	{0x2362, 4900},
	{0x2363, 4950},
	{0x2364, 5000},
	{0x2365, 5050},
	{0x2366, 5099},
	{0x2367, 5150},
	{0x2368, 5200},
	{0x2369, 5250},
	{0x236a, 5300},
	{0x236b, 5350},
	{0x236c, 5400},
	{0x236d, 5450},
	{0x236e, 5500},
	{0x236f, 5550},
	{0x2370, 5600},
	{0x2371, 5650},
	{0x2372, 5700},
	{0x2373, 5750},
	{0x2374, 5800},
	{0x2375, 5850},
	{0x2376, 5900},
	{0x2377, 5950},
	{0x2378, 6000},
	{0x2379, 6050},
	{0x237a, 6100},
	{0x237b, 6150},
	{0x237c, 6200},
	{0x237d, 6250},
	{0x237e, 6300},
	{0x237f, 6350},
	{0x2740, 6400},
	{0x2741, 6500},
	{0x2742, 6600},
	{0x2743, 6700},
	{0x2744, 6800},
	{0x2745, 6900},
	{0x2746, 7000},
	{0x2747, 7100},
	{0x2748, 7200},
	{0x2749, 7300},
	{0x274a, 7400},
	{0x274b, 7500},
	{0x274c, 7600},
	{0x274d, 7700},
	{0x274e, 7800},
	{0x274f, 7900},
	{0x2750, 8000},
	{0x2751, 8100},
	{0x2752, 8200},
	{0x2753, 8299},
	{0x2754, 8400},
	{0x2755, 8500},
	{0x2756, 8600},
	{0x2757, 8700},
	{0x2758, 8800},
	{0x2759, 8900},
	{0x275a, 9000},
	{0x275b, 9100},
	{0x275c, 9200},
	{0x275d, 9300},
	{0x275e, 9400},
	{0x275f, 9500},
	{0x2760, 9600},
	{0x2761, 9700},
	{0x2762, 9800},
	{0x2763, 9900},
	{0x2764, 10000},
	{0x2765, 10100},
	{0x2766, 10200},
	{0x2767, 10300},
	{0x2768, 10400},
	{0x2769, 10500},
	{0x276a, 10600},
	{0x276b, 10700},
	{0x276c, 10800},
	{0x276d, 10900},
	{0x276e, 11000},
	{0x276f, 11100},
	{0x2770, 11200},
	{0x2771, 11300},
	{0x2772, 11400},
	{0x2773, 11499},
	{0x2774, 11600},
	{0x2775, 11700},
	{0x2776, 11800},
	{0x2777, 11900},
	{0x2778, 12000},
	{0x2779, 12100},
	{0x277a, 12200},
	{0x277b, 12300},
	{0x277c, 12400},
	{0x277d, 12500},
	{0x277e, 12600},
	{0x277f, 12700},
	{0x2f40, 12800},
	{0x2f41, 13000},
	{0x2f42, 13200},
	{0x2f43, 13400},
	{0x2f44, 13600},
	{0x2f45, 13800},
	{0x2f46, 14000},
	{0x2f47, 14200},
	{0x2f48, 14400},
	{0x2f49, 14600},
	{0x2f4a, 14800},
	{0x2f4b, 14999},
	{0x2f4c, 15200},
	{0x2f4d, 15400},
	{0x2f4e, 15600},
	{0x2f4f, 15800},
	{0x2f50, 16000},
	{0x2f51, 16200},
	{0x2f52, 16400},
	{0x2f53, 16600},
	{0x2f54, 16800},
	{0x2f55, 17000},
	{0x2f56, 17200},
	{0x2f57, 17400},
	{0x2f58, 17600},
	{0x2f59, 17800},
	{0x2f5a, 18000},
	{0x2f5b, 18200},
	{0x2f5c, 18400},
	{0x2f5d, 18600},
	{0x2f5e, 18800},
	{0x2f5f, 19000},
	{0x2f60, 19200},
	{0x2f61, 19400},
	{0x2f62, 19600},
	{0x2f63, 19800},
	{0x2f64, 20000},
	{0x2f65, 20200},
	{0x2f66, 20400},
	{0x2f67, 20600},
	{0x2f68, 20800},
	{0x2f69, 21000},
	{0x2f6a, 21200},
	{0x2f6b, 21399},
	{0x2f6c, 21600},
	{0x2f6d, 21800},
	{0x2f6e, 22000},
	{0x2f6f, 22200},
	{0x2f70, 22400},
	{0x2f71, 22600},
	{0x2f72, 22800},
	{0x2f73, 23000},
	{0x2f74, 23200},
	{0x2f75, 23400},
	{0x2f76, 23600},
	{0x2f77, 23800},
	{0x2f78, 24000},
	{0x2f79, 24200},
	{0x2f7a, 24400},
	{0x2f7b, 24599},
	{0x2f7c, 24800},
	{0x2f7d, 25000},
	{0x2f7e, 25200},
	{0x2f7f, 25400},
	{0x3f40, 25600},
	{0x3f41, 26000},
	{0x3f42, 26400},
	{0x3f43, 26800},
	{0x3f44, 27200},
	{0x3f45, 27600},
	{0x3f46, 28000},
	{0x3f47, 28400},
	{0x3f48, 28800},
	{0x3f49, 29200},
	{0x3f4a, 29600},
	{0x3f4b, 30000},
	{0x3f4c, 30400},
	{0x3f4d, 30800},
	{0x3f4e, 31200},
	{0x3f4f, 31600},
	{0x3f50, 32000},
	{0x3f51, 32400},
	{0x3f52, 32800},
	{0x3f53, 33200},
	{0x3f54, 33600},
	{0x3f55, 34000},
	{0x3f56, 34400},
	{0x3f57, 34799},
	{0x3f58, 35200},
	{0x3f59, 35600},
	{0x3f5a, 36000},
	{0x3f5b, 36400},
	{0x3f5c, 36800},
	{0x3f5d, 37200},
	{0x3f5e, 37600},
	{0x3f5f, 37999},
	{0x3f60, 38400},
	{0x3f61, 38800},
	{0x3f62, 39199},
	{0x3f63, 39600},
	{0x3f64, 40000},
	{0x3f65, 40400},
	{0x3f66, 40800},
	{0x3f67, 41199},
	{0x3f68, 41600},
	{0x3f69, 42000},
	{0x3f6a, 42400},
	{0x3f6b, 42800},
	{0x3f6c, 43200},
	{0x3f6d, 43600},
	{0x3f6e, 44000},
	{0x3f6f, 44399},
	{0x3f70, 44800},
	{0x3f71, 45200},
	{0x3f72, 45599},
	{0x3f73, 46000},
	{0x3f74, 46400},
	{0x3f75, 46800},
	{0x3f76, 47200},
	{0x3f77, 47599},
	{0x3f78, 48000},
	{0x3f79, 48400},
	{0x3f7a, 48800},
	{0x3f7b, 49200},
	{0x3f7c, 49600},
	{0x3f7d, 50000},
	{0x3f7e, 50400},
	{0x3f7f, 50799},
};

struct tx_isp_sensor_attribute sc850sl_attr;

unsigned int sc850sl_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{

	printk("isp_gain is %d\n", isp_gain);
	struct again_lut *lut = sc850sl_again_lut;
	while (lut->gain <= sc850sl_attr.again.max) {
		if (isp_gain == 0) {
			*sensor_again = lut[0].value;
			return lut[0].gain;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == sc850sl_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->value;
				return lut->gain;
			}
		}

		lut++;
	}

	return isp_gain;
}

unsigned int sc850sl_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}
struct tx_isp_mipi_bus sc850sl_mipi_raw12 = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 1440,
	.lans = 2,
	.settle_time_apative_en = 0,
	.mipi_sc.sensor_csi_fmt = TX_SENSOR_RAW12, // RAW10
	.mipi_sc.hcrop_diff_en = 0,
	.mipi_sc.mipi_vcomp_en = 0,
	.mipi_sc.mipi_hcomp_en = 0,
	.mipi_sc.line_sync_mode = 0,
	.mipi_sc.work_start_flag = 0,
	.image_twidth = 3840,
	.image_theight = 2160,
	.mipi_sc.mipi_crop_start0x = 0,
	.mipi_sc.mipi_crop_start0y = 0,
	.mipi_sc.mipi_crop_start1x = 0,
	.mipi_sc.mipi_crop_start1y = 0,
	.mipi_sc.mipi_crop_start2x = 0,
	.mipi_sc.mipi_crop_start2y = 0,
	.mipi_sc.mipi_crop_start3x = 0,
	.mipi_sc.mipi_crop_start3y = 0,
	.mipi_sc.data_type_en = 0,
	.mipi_sc.data_type_value = RAW12,
	.mipi_sc.del_start = 0,
	.mipi_sc.sensor_frame_mode = TX_SENSOR_DEFAULT_FRAME_MODE,
	.mipi_sc.sensor_fid_mode = 0,
	.mipi_sc.sensor_mode = TX_SENSOR_DEFAULT_MODE,
};

struct tx_isp_mipi_bus sc850sl_mipi = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 1440,
	.lans = 2,
	.settle_time_apative_en = 0,
	.mipi_sc.sensor_csi_fmt = TX_SENSOR_RAW10, // RAW10
	.mipi_sc.hcrop_diff_en = 0,
	.mipi_sc.mipi_vcomp_en = 0,
	.mipi_sc.mipi_hcomp_en = 0,
	.mipi_sc.line_sync_mode = 0,
	.mipi_sc.work_start_flag = 0,
	.image_twidth = 3840,
	.image_theight = 2160,
	.mipi_sc.mipi_crop_start0x = 0,
	.mipi_sc.mipi_crop_start0y = 0,
	.mipi_sc.mipi_crop_start1x = 0,
	.mipi_sc.mipi_crop_start1y = 0,
	.mipi_sc.mipi_crop_start2x = 0,
	.mipi_sc.mipi_crop_start2y = 0,
	.mipi_sc.mipi_crop_start3x = 0,
	.mipi_sc.mipi_crop_start3y = 0,
	.mipi_sc.data_type_en = 0,
	.mipi_sc.data_type_value = RAW10,
	.mipi_sc.del_start = 0,
	.mipi_sc.sensor_frame_mode = TX_SENSOR_DEFAULT_FRAME_MODE,
	.mipi_sc.sensor_fid_mode = 0,
	.mipi_sc.sensor_mode = TX_SENSOR_DEFAULT_MODE,
};

struct tx_isp_mipi_bus sc850sl_mipi_binning = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 1080,
	.lans = 2,
	.settle_time_apative_en = 0,
	.mipi_sc.sensor_csi_fmt = TX_SENSOR_RAW12, // RAW10
	.mipi_sc.hcrop_diff_en = 0,
	.mipi_sc.mipi_vcomp_en = 0,
	.mipi_sc.mipi_hcomp_en = 0,
	.mipi_sc.line_sync_mode = 0,
	.mipi_sc.work_start_flag = 0,
	.image_twidth = 1920,
	.image_theight = 1080,
	.mipi_sc.mipi_crop_start0x = 0,
	.mipi_sc.mipi_crop_start0y = 0,
	.mipi_sc.mipi_crop_start1x = 0,
	.mipi_sc.mipi_crop_start1y = 0,
	.mipi_sc.mipi_crop_start2x = 0,
	.mipi_sc.mipi_crop_start2y = 0,
	.mipi_sc.mipi_crop_start3x = 0,
	.mipi_sc.mipi_crop_start3y = 0,
	.mipi_sc.data_type_en = 0,
	.mipi_sc.data_type_value = RAW12,
	.mipi_sc.del_start = 0,
	.mipi_sc.sensor_frame_mode = TX_SENSOR_DEFAULT_FRAME_MODE,
	.mipi_sc.sensor_fid_mode = 0,
	.mipi_sc.sensor_mode = TX_SENSOR_DEFAULT_MODE,
};

struct tx_isp_mipi_bus sc850sl_mipi_binning_sum = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 1080,
	.lans = 2,
	.settle_time_apative_en = 0,
	.mipi_sc.sensor_csi_fmt = TX_SENSOR_RAW12, // RAW10
	.mipi_sc.hcrop_diff_en = 0,
	.mipi_sc.mipi_vcomp_en = 0,
	.mipi_sc.mipi_hcomp_en = 0,
	.mipi_sc.line_sync_mode = 0,
	.mipi_sc.work_start_flag = 0,
	.image_twidth = 1920,
	.image_theight = 1080,
	.mipi_sc.mipi_crop_start0x = 0,
	.mipi_sc.mipi_crop_start0y = 0,
	.mipi_sc.mipi_crop_start1x = 0,
	.mipi_sc.mipi_crop_start1y = 0,
	.mipi_sc.mipi_crop_start2x = 0,
	.mipi_sc.mipi_crop_start2y = 0,
	.mipi_sc.mipi_crop_start3x = 0,
	.mipi_sc.mipi_crop_start3y = 0,
	.mipi_sc.data_type_en = 0,
	.mipi_sc.data_type_value = RAW12,
	.mipi_sc.del_start = 0,
	.mipi_sc.sensor_frame_mode = TX_SENSOR_DEFAULT_FRAME_MODE,
	.mipi_sc.sensor_fid_mode = 0,
	.mipi_sc.sensor_mode = TX_SENSOR_DEFAULT_MODE,
};

struct tx_isp_sensor_attribute sc850sl_attr = {
	.name = "sc850sl",
	.chip_id = 0x9d1e,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x30,
	.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI,
	.data_type = TX_SENSOR_DATA_TYPE_LINEAR,
	.sensor_ctrl.alloc_again = sc850sl_alloc_again,
	.sensor_ctrl.alloc_dgain = sc850sl_alloc_dgain,
	.dgain = {0},
};

static struct regval_list sc850sl_init_regs_3840_2160_25fps_mipi[] = {
	{0x0103, 0x01},
	{0x0100, 0x00},
	{0x36e9, 0x80},
	{0x36f9, 0x80},
	{0x36ea, 0x0c},
	{0x36eb, 0x0c},
	{0x36ec, 0x4a},
	{0x36ed, 0x24},
	{0x36fa, 0xcb},
	{0x36fb, 0x13},
	{0x36fc, 0x00},
	{0x36fd, 0x07},
	{0x36e9, 0x00},
	{0x36f9, 0x53},
	{0x3018, 0x3a},
	{0x3019, 0xfc},
	{0x301a, 0x30},
	{0x301e, 0x3c},
	{0x301f, 0x13},
	{0x302a, 0x00},
	{0x3031, 0x0a},
	{0x3032, 0x20},
	{0x3033, 0x22},
	{0x3037, 0x00},
	{0x303e, 0xb4},
	{0x320c, 0x04},
	{0x320d, 0x4c},
	{0x3226, 0x00},
	{0x3227, 0x03},
	{0x3250, 0x40},
	{0x3253, 0x08},
	{0x327e, 0x00},
	{0x3280, 0x00},
	{0x3281, 0x00},
	{0x3301, 0x3c},
	{0x3304, 0x30},
	{0x3306, 0xe8},
	{0x3308, 0x10},
	{0x3309, 0x70},
	{0x330a, 0x01},
	{0x330b, 0xe0},
	{0x330d, 0x10},
	{0x3314, 0x92},
	{0x331e, 0x29},
	{0x331f, 0x69},
	{0x3333, 0x10},
	{0x3347, 0x05},
	{0x3348, 0xd0},
	{0x3352, 0x01},
	{0x3356, 0x38},
	{0x335d, 0x60},
	{0x3362, 0x70},
	{0x338f, 0x80},
	{0x33af, 0x48},
	{0x33fe, 0x00},
	{0x3400, 0x12},
	{0x3406, 0x04},
	{0x3410, 0x12},
	{0x3416, 0x06},
	{0x3433, 0x01},
	{0x3440, 0x12},
	{0x3446, 0x08},
	{0x3478, 0x01},
	{0x3479, 0x01},
	{0x347a, 0x02},
	{0x347b, 0x01},
	{0x347c, 0x04},
	{0x347d, 0x01},
	{0x3616, 0x0c},
	{0x3620, 0x92},
	{0x3622, 0x74},
	{0x3629, 0x74},
	{0x362a, 0xf0},
	{0x362b, 0x0f},
	{0x362d, 0x00},
	{0x3630, 0x68},
	{0x3633, 0x22},
	{0x3634, 0x22},
	{0x3635, 0x20},
	{0x3637, 0x06},
	{0x3638, 0x26},
	{0x363b, 0x06},
	{0x363c, 0x07},
	{0x363d, 0x05},
	{0x363e, 0x8f},
	{0x3648, 0xe0},
	{0x3649, 0x0a},
	{0x364a, 0x06},
	{0x364c, 0x6a},
	{0x3650, 0x3d},
	{0x3654, 0x40},
	{0x3656, 0x68},
	{0x3657, 0x0f},
	{0x3658, 0x3d},
	{0x365c, 0x40},
	{0x365e, 0x68},
	{0x3901, 0x04},
	{0x3904, 0x20},
	{0x3905, 0x91},
	{0x391e, 0x83},
	{0x3928, 0x04},
	{0x3933, 0xa0},
	{0x3934, 0x0a},
	{0x3935, 0x68},
	{0x3936, 0x00},
	{0x3937, 0x20},
	{0x3938, 0x0a},
	{0x3946, 0x20},
	{0x3961, 0x40},
	{0x3962, 0x40},
	{0x3963, 0xc8},
	{0x3964, 0xc8},
	{0x3965, 0x40},
	{0x3966, 0x40},
	{0x3967, 0x00},
	{0x39cd, 0xc8},
	{0x39ce, 0xc8},
	{0x3e01, 0x82},
	{0x3e02, 0x00},
	{0x3e00, 0x00},
	{0x3e0e, 0x02},
	{0x3e0f, 0x00},
	{0x3e1c, 0x0f},
	{0x3e23, 0x00},
	{0x3e24, 0x00},
	{0x3e53, 0x00},
	{0x3e54, 0x00},
	{0x3e68, 0x00},
	{0x3e69, 0x80},
	{0x3e73, 0x00},
	{0x3e74, 0x00},
	{0x3e86, 0x03},
	{0x3e87, 0x40},
	{0x3f02, 0x24},
	{0x4424, 0x02},
	{0x4501, 0xc4},
	{0x4509, 0x20},
	{0x4561, 0x12},
	{0x4800, 0x24},
	{0x4837, 0x0b},
	{0x4900, 0x24},
	{0x4937, 0x0b},
	{0x5000, 0x0e},
	{0x500f, 0x35},
	{0x5020, 0x00},
	{0x5787, 0x10},
	{0x5788, 0x06},
	{0x5789, 0x00},
	{0x578a, 0x18},
	{0x578b, 0x0c},
	{0x578c, 0x00},
	{0x5790, 0x10},
	{0x5791, 0x06},
	{0x5792, 0x01},
	{0x5793, 0x18},
	{0x5794, 0x0c},
	{0x5795, 0x01},
	{0x5799, 0x06},
	{0x57a2, 0x60},
	{0x59e0, 0xfe},
	{0x59e1, 0x40},
	{0x59e2, 0x38},
	{0x59e3, 0x30},
	{0x59e4, 0x20},
	{0x59e5, 0x38},
	{0x59e6, 0x30},
	{0x59e7, 0x20},
	{0x59e8, 0x3f},
	{0x59e9, 0x38},
	{0x59ea, 0x30},
	{0x59eb, 0x3f},
	{0x59ec, 0x38},
	{0x59ed, 0x30},
	{0x59ee, 0xfe},
	{0x59ef, 0x40},
	{0x59f4, 0x38},
	{0x59f5, 0x30},
	{0x59f6, 0x20},
	{0x59f7, 0x38},
	{0x59f8, 0x30},
	{0x59f9, 0x20},
	{0x59fa, 0x3f},
	{0x59fb, 0x38},
	{0x59fc, 0x30},
	{0x59fd, 0x3f},
	{0x59fe, 0x38},
	{0x59ff, 0x30},
	/* {0x0100, 0x01}, */
	{SC850SL_REG_DELAY, 0x10},
	{0x3e08, 0x03},
	{0x3e09, 0x40},
	{SC850SL_REG_END, 0x00}, /* END MARKER */
};

static struct regval_list sc850sl_init_regs_3840_2160_25fps_mipi_raw12[] = {
	{0x0103, 0x01},
	{0x0100, 0x00},
	{0x36e9, 0x80},
	{0x36f9, 0x80},
	{0x36ea, 0x0c},
	{0x36eb, 0x0c},
	{0x36ec, 0x4a},
	{0x36ed, 0x24},
	{0x36fa, 0x0a},
	{0x36fb, 0x13},
	{0x36fc, 0x00},
	{0x36fd, 0x17},
	{0x36e9, 0x00},
	{0x36f9, 0x20},
	{0x3018, 0x3a},
	{0x3019, 0xfc},
	{0x301a, 0x30},
	{0x301e, 0x3c},
	{0x301f, 0x13},
	{0x302a, 0x00},
	{0x3031, 0x0c},
	{0x3032, 0x20},
	{0x3033, 0x22},
	{0x3037, 0x00},
	{0x303e, 0xb4},
	{0x320c, 0x04},
	{0x320d, 0x4c},
	{0x3226, 0x00},
	{0x3227, 0x03},
	{0x3250, 0x40},
	{0x3253, 0x08},
	{0x327e, 0x00},
	{0x3280, 0x00},
	{0x3281, 0x00},
	{0x3301, 0x3c},
	{0x3304, 0x30},
	{0x3306, 0xe8},
	{0x3308, 0x10},
	{0x3309, 0x70},
	{0x330a, 0x01},
	{0x330b, 0xe0},
	{0x330d, 0x10},
	{0x3314, 0x92},
	{0x331e, 0x29},
	{0x331f, 0x69},
	{0x3333, 0x10},
	{0x3347, 0x05},
	{0x3348, 0xd0},
	{0x3352, 0x01},
	{0x3356, 0x38},
	{0x335d, 0x60},
	{0x3362, 0x70},
	{0x338f, 0x80},
	{0x33af, 0x48},
	{0x33fe, 0x00},
	{0x3400, 0x12},
	{0x3406, 0x04},
	{0x3410, 0x12},
	{0x3416, 0x06},
	{0x3433, 0x01},
	{0x3440, 0x12},
	{0x3446, 0x08},
	{0x3478, 0x01},
	{0x3479, 0x01},
	{0x347a, 0x02},
	{0x347b, 0x01},
	{0x347c, 0x04},
	{0x347d, 0x01},
	{0x3616, 0x0c},
	{0x3620, 0x92},
	{0x3622, 0x74},
	{0x3629, 0x74},
	{0x362a, 0xf0},
	{0x362b, 0x0f},
	{0x362d, 0x00},
	{0x3630, 0x68},
	{0x3633, 0x22},
	{0x3634, 0x22},
	{0x3635, 0x20},
	{0x3637, 0x06},
	{0x3638, 0x26},
	{0x363b, 0x06},
	{0x363c, 0x07},
	{0x363d, 0x05},
	{0x363e, 0x8f},
	{0x3648, 0xe0},
	{0x3649, 0x0a},
	{0x364a, 0x06},
	{0x364c, 0x6a},
	{0x3650, 0x3d},
	{0x3654, 0x40},
	{0x3656, 0x68},
	{0x3657, 0x0f},
	{0x3658, 0x3d},
	{0x365c, 0x40},
	{0x365e, 0x68},
	{0x3901, 0x04},
	{0x3904, 0x20},
	{0x3905, 0x91},
	{0x391e, 0x83},
	{0x3928, 0x04},
	{0x3933, 0xa0},
	{0x3934, 0x0a},
	{0x3935, 0x68},
	{0x3936, 0x00},
	{0x3937, 0x20},
	{0x3938, 0x0a},
	{0x3946, 0x20},
	{0x3961, 0x40},
	{0x3962, 0x40},
	{0x3963, 0xc8},
	{0x3964, 0xc8},
	{0x3965, 0x40},
	{0x3966, 0x40},
	{0x3967, 0x00},
	{0x39cd, 0xc8},
	{0x39ce, 0xc8},
	{0x3e01, 0x82},
	{0x3e02, 0x00},
	{0x3e00, 0x00},
	{0x3e0e, 0x02},
	{0x3e0f, 0x00},
	{0x3e1c, 0x0f},
	{0x3e23, 0x00},
	{0x3e24, 0x00},
	{0x3e53, 0x00},
	{0x3e54, 0x00},
	{0x3e68, 0x00},
	{0x3e69, 0x80},
	{0x3e73, 0x00},
	{0x3e74, 0x00},
	{0x3e86, 0x03},
	{0x3e87, 0x40},
	{0x3f02, 0x24},
	{0x4424, 0x02},
	{0x4501, 0xc4},
	{0x4509, 0x20},
	{0x4561, 0x12},
	{0x4800, 0x24},
	{0x4837, 0x0b},
	{0x4900, 0x24},
	{0x4937, 0x0b},
	{0x5000, 0x0e},
	{0x500f, 0x35},
	{0x5020, 0x00},
	{0x5787, 0x10},
	{0x5788, 0x06},
	{0x5789, 0x00},
	{0x578a, 0x18},
	{0x578b, 0x0c},
	{0x578c, 0x00},
	{0x5790, 0x10},
	{0x5791, 0x06},
	{0x5792, 0x01},
	{0x5793, 0x18},
	{0x5794, 0x0c},
	{0x5795, 0x01},
	{0x5799, 0x06},
	{0x57a2, 0x60},
	{0x59e0, 0xfe},
	{0x59e1, 0x40},
	{0x59e2, 0x38},
	{0x59e3, 0x30},
	{0x59e4, 0x20},
	{0x59e5, 0x38},
	{0x59e6, 0x30},
	{0x59e7, 0x20},
	{0x59e8, 0x3f},
	{0x59e9, 0x38},
	{0x59ea, 0x30},
	{0x59eb, 0x3f},
	{0x59ec, 0x38},
	{0x59ed, 0x30},
	{0x59ee, 0xfe},
	{0x59ef, 0x40},
	{0x59f4, 0x38},
	{0x59f5, 0x30},
	{0x59f6, 0x20},
	{0x59f7, 0x38},
	{0x59f8, 0x30},
	{0x59f9, 0x20},
	{0x59fa, 0x3f},
	{0x59fb, 0x38},
	{0x59fc, 0x30},
	{0x59fd, 0x3f},
	{0x59fe, 0x38},
	{0x59ff, 0x30},
	/* {0x0100, 0x01}, */
	{SC850SL_REG_DELAY, 0x10},
	{0x3e08, 0x03},
	{0x3e09, 0x40},
	{SC850SL_REG_END, 0x00}, /* END MARKER */
};
static struct regval_list sc850sl_init_regs_1920_1080_30fps_mipi_binning[] = {
	{0x0103, 0x01},
	{0x0100, 0x00},
	{0x36e9, 0x80},
	{0x36f9, 0x80},
	{0x36ea, 0x09},
	{0x36eb, 0x0c},
	{0x36ec, 0x4a},
	{0x36ed, 0x24},
	{0x36fa, 0xcb},
	{0x36fb, 0x17},
	{0x36fc, 0x10},
	{0x36fd, 0x07},
	{0x36e9, 0x00},
	{0x36f9, 0x53},
	{0x3018, 0x3a},
	{0x3019, 0xfc},
	{0x301a, 0x30},
	{0x301e, 0x3c},
	{0x301f, 0xb5},
	{0x302a, 0x00},
	{0x3031, 0x0c},
	{0x3032, 0x20},
	{0x3033, 0x22},
	{0x3037, 0x00},
	{0x303e, 0xb4},
	{0x3208, 0x07},
	{0x3209, 0x80},
	{0x320a, 0x04},
	{0x320b, 0x38},
	{0x320c, 0x04},
	{0x320d, 0x4c},
	{0x320e, 0x04},
	{0x320f, 0x65},
	{0x3211, 0x08},
	{0x3213, 0x04},
	{0x3215, 0x31},
	{0x3220, 0x01},
	{0x3226, 0x00},
	{0x3227, 0x03},
	{0x3250, 0x40},
	{0x3253, 0x08},
	{0x327e, 0x00},
	{0x3280, 0x00},
	{0x3281, 0x00},
	{0x3301, 0x3c},
	{0x3304, 0x30},
	{0x3306, 0xe8},
	{0x3308, 0x10},
	{0x3309, 0x70},
	{0x330a, 0x01},
	{0x330b, 0xe0},
	{0x330d, 0x10},
	{0x3314, 0x92},
	{0x331e, 0x29},
	{0x331f, 0x69},
	{0x3333, 0x10},
	{0x3347, 0x05},
	{0x3348, 0xd0},
	{0x3352, 0x01},
	{0x3356, 0x38},
	{0x335d, 0x60},
	{0x3362, 0x70},
	{0x338f, 0x80},
	{0x33af, 0x48},
	{0x33fe, 0x00},
	{0x3400, 0x12},
	{0x3406, 0x04},
	{0x3410, 0x12},
	{0x3416, 0x06},
	{0x3433, 0x01},
	{0x3440, 0x12},
	{0x3446, 0x08},
	{0x3450, 0x55},
	{0x3451, 0xaa},
	{0x3452, 0x55},
	{0x3453, 0xaa},
	{0x3478, 0x01},
	{0x3479, 0x01},
	{0x347a, 0x02},
	{0x347b, 0x01},
	{0x347c, 0x04},
	{0x347d, 0x01},
	{0x3616, 0x0c},
	{0x3620, 0x92},
	{0x3622, 0x74},
	{0x3629, 0x74},
	{0x362a, 0xf0},
	{0x362b, 0x0f},
	{0x362d, 0x00},
	{0x3630, 0x68},
	{0x3633, 0x22},
	{0x3634, 0x22},
	{0x3635, 0x20},
	{0x3637, 0x06},
	{0x3638, 0x26},
	{0x363b, 0x06},
	{0x363c, 0x07},
	{0x363d, 0x05},
	{0x363e, 0x8f},
	{0x3648, 0xe0},
	{0x3649, 0x0a},
	{0x364a, 0x06},
	{0x364c, 0x6a},
	{0x3650, 0x3d},
	{0x3654, 0x40},
	{0x3656, 0x68},
	{0x3657, 0x0f},
	{0x3658, 0x3d},
	{0x365c, 0x40},
	{0x365e, 0x68},
	{0x3901, 0x04},
	{0x3904, 0x20},
	{0x3905, 0x91},
	{0x391e, 0x83},
	{0x3928, 0x04},
	{0x3933, 0xa0},
	{0x3934, 0x0a},
	{0x3935, 0x68},
	{0x3936, 0x00},
	{0x3937, 0x20},
	{0x3938, 0x0a},
	{0x3946, 0x20},
	{0x3961, 0x40},
	{0x3962, 0x40},
	{0x3963, 0xc8},
	{0x3964, 0xc8},
	{0x3965, 0x40},
	{0x3966, 0x40},
	{0x3967, 0x00},
	{0x39cd, 0xc8},
	{0x39ce, 0xc8},
	{0x3e00, 0x00},
	{0x3e01, 0x45},
	{0x3e02, 0xf0},
	{0x3e0e, 0x02},
	{0x3e0f, 0x00},
	{0x3e1c, 0x0f},
	{0x3e23, 0x00},
	{0x3e24, 0x00},
	{0x3e53, 0x00},
	{0x3e54, 0x00},
	{0x3e68, 0x00},
	{0x3e69, 0x80},
	{0x3e73, 0x00},
	{0x3e74, 0x00},
	{0x3e86, 0x03},
	{0x3e87, 0x40},
	{0x3f02, 0x24},
	{0x4424, 0x02},
	{0x4501, 0xc4},
	{0x4509, 0x20},
	{0x4561, 0x12},
	{0x4800, 0x24},
	{0x4837, 0x0e},
	{0x4900, 0x24},
	{0x4937, 0x0e},
	{0x5000, 0x4e},
	{0x500f, 0x35},
	{0x5020, 0x00},
	{0x5787, 0x10},
	{0x5788, 0x06},
	{0x5789, 0x00},
	{0x578a, 0x18},
	{0x578b, 0x0c},
	{0x578c, 0x00},
	{0x5790, 0x10},
	{0x5791, 0x06},
	{0x5792, 0x01},
	{0x5793, 0x18},
	{0x5794, 0x0c},
	{0x5795, 0x01},
	{0x5799, 0x06},
	{0x57a2, 0x60},
	{0x5900, 0xf1},
	{0x5901, 0x04},
	{0x59e0, 0xfe},
	{0x59e1, 0x40},
	{0x59e2, 0x38},
	{0x59e3, 0x30},
	{0x59e4, 0x20},
	{0x59e5, 0x38},
	{0x59e6, 0x30},
	{0x59e7, 0x20},
	{0x59e8, 0x3f},
	{0x59e9, 0x38},
	{0x59ea, 0x30},
	{0x59eb, 0x3f},
	{0x59ec, 0x38},
	{0x59ed, 0x30},
	{0x59ee, 0xfe},
	{0x59ef, 0x40},
	{0x59f4, 0x38},
	{0x59f5, 0x30},
	{0x59f6, 0x20},
	{0x59f7, 0x38},
	{0x59f8, 0x30},
	{0x59f9, 0x20},
	{0x59fa, 0x3f},
	{0x59fb, 0x38},
	{0x59fc, 0x30},
	{0x59fd, 0x3f},
	{0x59fe, 0x38},
	{0x59ff, 0x30},
	/* {0x0100, 0x01}, */
	{SC850SL_REG_DELAY, 0x10},
	{0x3e08, 0x03},
	{0x3e09, 0x40},
	{SC850SL_REG_END, 0x00}, /* END MARKER */
};

static struct regval_list sc850sl_init_regs_1920_1080_30fps_mipi_binning_sum[] = {
	{0x0103, 0x01},
	{0x0100, 0x00},
	{0x36e9, 0x80},
	{0x36f9, 0x80},
	{0x36ea, 0x09},
	{0x36eb, 0x0c},
	{0x36ec, 0x4a},
	{0x36ed, 0x24},
	{0x36fa, 0xcb},
	{0x36fb, 0x17},
	{0x36fc, 0x10},
	{0x36fd, 0x07},
	{0x36e9, 0x00},
	{0x36f9, 0x53},
	{0x3018, 0x3a},
	{0x3019, 0xfc},
	{0x301a, 0x30},
	{0x301e, 0x3c},
	{0x301f, 0xb5},
	{0x302a, 0x00},
	{0x3031, 0x0c},
	{0x3032, 0x20},
	{0x3033, 0x22},
	{0x3037, 0x00},
	{0x303e, 0xb4},
	{0x3208, 0x07},
	{0x3209, 0x80},
	{0x320a, 0x04},
	{0x320b, 0x38},
	{0x320c, 0x04},
	{0x320d, 0x4c},
	{0x320e, 0x04},
	{0x320f, 0x65},
	{0x3211, 0x08},
	{0x3213, 0x04},
	{0x3215, 0x31},
	{0x3220, 0x01},
	{0x3226, 0x00},
	{0x3227, 0x03},
	{0x3250, 0x40},
	{0x3253, 0x08},
	{0x327e, 0x00},
	{0x3280, 0x00},
	{0x3281, 0x00},
	{0x3301, 0x3c},
	{0x3304, 0x30},
	{0x3306, 0xe8},
	{0x3308, 0x10},
	{0x3309, 0x70},
	{0x330a, 0x01},
	{0x330b, 0xe0},
	{0x330d, 0x10},
	{0x3314, 0x92},
	{0x331e, 0x29},
	{0x331f, 0x69},
	{0x3333, 0x10},
	{0x3347, 0x05},
	{0x3348, 0xd0},
	{0x3352, 0x01},
	{0x3356, 0x38},
	{0x335d, 0x60},
	{0x3362, 0x70},
	{0x338f, 0x80},
	{0x33af, 0x48},
	{0x33fe, 0x00},
	{0x3400, 0x12},
	{0x3406, 0x04},
	{0x3410, 0x12},
	{0x3416, 0x06},
	{0x3433, 0x01},
	{0x3440, 0x12},
	{0x3446, 0x08},
	{0x3450, 0x55},
	{0x3451, 0xaa},
	{0x3452, 0x55},
	{0x3453, 0xaa},
	{0x3478, 0x01},
	{0x3479, 0x01},
	{0x347a, 0x02},
	{0x347b, 0x01},
	{0x347c, 0x04},
	{0x347d, 0x01},
	{0x3616, 0x0c},
	{0x3620, 0x92},
	{0x3622, 0x74},
	{0x3629, 0x74},
	{0x362a, 0xf0},
	{0x362b, 0x0f},
	{0x362d, 0x00},
	{0x3630, 0x68},
	{0x3633, 0x22},
	{0x3634, 0x22},
	{0x3635, 0x20},
	{0x3637, 0x06},
	{0x3638, 0x26},
	{0x363b, 0x06},
	{0x363c, 0x07},
	{0x363d, 0x05},
	{0x363e, 0x8f},
	{0x3648, 0xe0},
	{0x3649, 0x0a},
	{0x364a, 0x06},
	{0x364c, 0x6a},
	{0x3650, 0x3d},
	{0x3654, 0x40},
	{0x3656, 0x68},
	{0x3657, 0x0f},
	{0x3658, 0x3d},
	{0x365c, 0x40},
	{0x365e, 0x68},
	{0x3901, 0x04},
	{0x3904, 0x20},
	{0x3905, 0x91},
	{0x3907, 0x00},
	{0x3908, 0x88},
	{0x391e, 0x83},
	{0x3928, 0x04},
	{0x3933, 0xa0},
	{0x3934, 0x0a},
	{0x3935, 0x68},
	{0x3936, 0x00},
	{0x3937, 0x20},
	{0x3938, 0x0a},
	{0x3946, 0x20},
	{0x3961, 0x40},
	{0x3962, 0x40},
	{0x3963, 0xc8},
	{0x3964, 0xc8},
	{0x3965, 0x40},
	{0x3966, 0x40},
	{0x3967, 0x00},
	{0x39cd, 0xc8},
	{0x39ce, 0xc8},
	{0x3e00, 0x00},
	{0x3e01, 0x45},
	{0x3e02, 0xf0},
	{0x3e0e, 0x02},
	{0x3e0f, 0x00},
	{0x3e1c, 0x0f},
	{0x3e23, 0x00},
	{0x3e24, 0x00},
	{0x3e53, 0x00},
	{0x3e54, 0x00},
	{0x3e68, 0x00},
	{0x3e69, 0x80},
	{0x3e73, 0x00},
	{0x3e74, 0x00},
	{0x3e86, 0x03},
	{0x3e87, 0x40},
	{0x3f02, 0x24},
	{0x4424, 0x02},
	{0x4501, 0xc4},
	{0x4509, 0x20},
	{0x4561, 0x12},
	{0x4800, 0x24},
	{0x4837, 0x0e},
	{0x4900, 0x24},
	{0x4937, 0x0e},
	{0x5000, 0x4e},
	{0x500f, 0x35},
	{0x5020, 0x00},
	{0x5787, 0x10},
	{0x5788, 0x06},
	{0x5789, 0x00},
	{0x578a, 0x18},
	{0x578b, 0x0c},
	{0x578c, 0x00},
	{0x5790, 0x10},
	{0x5791, 0x06},
	{0x5792, 0x01},
	{0x5793, 0x18},
	{0x5794, 0x0c},
	{0x5795, 0x01},
	{0x5799, 0x06},
	{0x57a2, 0x60},
	{0x5900, 0xf2},
	{0x5901, 0x04},
	{0x59e0, 0xfe},
	{0x59e1, 0x40},
	{0x59e2, 0x38},
	{0x59e3, 0x30},
	{0x59e4, 0x20},
	{0x59e5, 0x38},
	{0x59e6, 0x30},
	{0x59e7, 0x20},
	{0x59e8, 0x3f},
	{0x59e9, 0x38},
	{0x59ea, 0x30},
	{0x59eb, 0x3f},
	{0x59ec, 0x38},
	{0x59ed, 0x30},
	{0x59ee, 0xfe},
	{0x59ef, 0x40},
	{0x59f4, 0x38},
	{0x59f5, 0x30},
	{0x59f6, 0x20},
	{0x59f7, 0x38},
	{0x59f8, 0x30},
	{0x59f9, 0x20},
	{0x59fa, 0x3f},
	{0x59fb, 0x38},
	{0x59fc, 0x30},
	{0x59fd, 0x3f},
	{0x59fe, 0x38},
	{0x59ff, 0x30},
	/* {0x0100, 0x01}, */
	{SC850SL_REG_DELAY, 0x10},
	{0x3e08, 0x03},
	{0x3e09, 0x40},
	{SC850SL_REG_END, 0x00}, /* END MARKER */
};

static struct regval_list sc850sl_init_regs_3840_2160_15fps_mipi_raw12[] = {
	// Cleaned_0x8e_SC850SL_MIPI_24Minput_1C2D_1080Mbps_12bit_3840x2160_15fps_one_expo
	//[gain<2x]  {0x363c,0x05},
	//[gain>=2x] {0x363c,0x07},
	{0x0103, 0x01},
	{0x0100, 0x00},
	{0x36e9, 0x80},
	{0x36f9, 0x80},
	{0x36ea, 0x09},
	{0x36eb, 0x0c},
	{0x36ec, 0x4a},
	{0x36ed, 0x24},
	{0x36fa, 0xcb},
	{0x36fb, 0x13},
	{0x36fc, 0x00},
	{0x36fd, 0x07},
	{0x36e9, 0x00},
	{0x36f9, 0x53},
	{0x3018, 0x3a},
	{0x3019, 0xfc},
	{0x301a, 0x30},
	{0x301e, 0x3c},
	{0x301f, 0x8e},
	{0x302a, 0x00},
	{0x3031, 0x0c},
	{0x3032, 0x20},
	{0x3033, 0x22},
	{0x3037, 0x00},
	{0x303e, 0xb4},
	{0x320c, 0x08}, // hts = 0x898 = 2200
	{0x320d, 0x98}, //
	{0x320e, 0x08}, // vts = 0x8ca = 2250
	{0x320f, 0xca}, //
	{0x3211, 0x10},
	{0x3213, 0x08},
	{0x3226, 0x00},
	{0x3227, 0x03},
	{0x3250, 0x40},
	{0x3253, 0x08},
	{0x327e, 0x00},
	{0x3280, 0x00},
	{0x3281, 0x00},
	{0x3301, 0x3c},
	{0x3304, 0x30},
	{0x3306, 0xe8},
	{0x3308, 0x10},
	{0x3309, 0x70},
	{0x330a, 0x01},
	{0x330b, 0xe0},
	{0x330d, 0x10},
	{0x3314, 0x92},
	{0x331e, 0x29},
	{0x331f, 0x69},
	{0x3333, 0x10},
	{0x3347, 0x05},
	{0x3348, 0xd0},
	{0x3352, 0x01},
	{0x3356, 0x38},
	{0x335d, 0x60},
	{0x3362, 0x70},
	{0x338f, 0x80},
	{0x33af, 0x48},
	{0x33fe, 0x00},
	{0x3400, 0x12},
	{0x3406, 0x04},
	{0x3410, 0x12},
	{0x3416, 0x06},
	{0x3433, 0x01},
	{0x3440, 0x12},
	{0x3446, 0x08},
	{0x3478, 0x01},
	{0x3479, 0x01},
	{0x347a, 0x02},
	{0x347b, 0x01},
	{0x347c, 0x04},
	{0x347d, 0x01},
	{0x3616, 0x0c},
	{0x3620, 0x92},
	{0x3622, 0x74},
	{0x3629, 0x74},
	{0x362a, 0xf0},
	{0x362b, 0x0f},
	{0x362d, 0x00},
	{0x3630, 0x68},
	{0x3633, 0x22},
	{0x3634, 0x22},
	{0x3635, 0x20},
	{0x3637, 0x06},
	{0x3638, 0x26},
	{0x363b, 0x06},
	{0x363c, 0x07},
	{0x363d, 0x05},
	{0x363e, 0x8f},
	{0x3648, 0xe0},
	{0x3649, 0x0a},
	{0x364a, 0x06},
	{0x364c, 0x6a},
	{0x3650, 0x3d},
	{0x3654, 0x40},
	{0x3656, 0x68},
	{0x3657, 0x0f},
	{0x3658, 0x3d},
	{0x365c, 0x40},
	{0x365e, 0x68},
	{0x3901, 0x04},
	{0x3904, 0x20},
	{0x3905, 0x91},
	{0x391e, 0x83},
	{0x3928, 0x04},
	{0x3933, 0x90},
	{0x3934, 0x10},
	{0x3935, 0x70},
	{0x3936, 0x00},
	{0x3937, 0x10},
	{0x3938, 0x14},
	{0x3946, 0x20},
	{0x3961, 0x40},
	{0x3962, 0x40},
	{0x3963, 0xc8},
	{0x3964, 0xc8},
	{0x3965, 0x40},
	{0x3966, 0x40},
	{0x3967, 0x00},
	{0x39cd, 0xc8},
	{0x39ce, 0xc8},
	{0x3e01, 0x82},
	{0x3e02, 0x00},
	{0x3e00, 0x00},
	{0x3e0e, 0x02},
	{0x3e0f, 0x00},
	{0x3e1c, 0x0f},
	{0x3e23, 0x00},
	{0x3e24, 0x00},
	{0x3e53, 0x00},
	{0x3e54, 0x00},
	{0x3e68, 0x00},
	{0x3e69, 0x80},
	{0x3e73, 0x00},
	{0x3e74, 0x00},
	{0x3e86, 0x03},
	{0x3e87, 0x40},
	{0x3f02, 0x24},
	{0x4424, 0x02},
	{0x4501, 0xc4},
	{0x4509, 0x20},
	{0x4561, 0x12},
	{0x4800, 0x24},
	{0x4837, 0x0e},
	{0x4900, 0x24},
	{0x4937, 0x0e},
	{0x5000, 0x0e},
	{0x500f, 0x35},
	{0x5020, 0x00},
	{0x5787, 0x10},
	{0x5788, 0x06},
	{0x5789, 0x00},
	{0x578a, 0x18},
	{0x578b, 0x0c},
	{0x578c, 0x00},
	{0x5790, 0x10},
	{0x5791, 0x06},
	{0x5792, 0x01},
	{0x5793, 0x18},
	{0x5794, 0x0c},
	{0x5795, 0x01},
	{0x5799, 0x06},
	{0x57a2, 0x60},
	{0x59e0, 0xfe},
	{0x59e1, 0x40},
	{0x59e2, 0x38},
	{0x59e3, 0x30},
	{0x59e4, 0x20},
	{0x59e5, 0x38},
	{0x59e6, 0x30},
	{0x59e7, 0x20},
	{0x59e8, 0x3f},
	{0x59e9, 0x38},
	{0x59ea, 0x30},
	{0x59eb, 0x3f},
	{0x59ec, 0x38},
	{0x59ed, 0x30},
	{0x59ee, 0xfe},
	{0x59ef, 0x40},
	{0x59f4, 0x38},
	{0x59f5, 0x30},
	{0x59f6, 0x20},
	{0x59f7, 0x38},
	{0x59f8, 0x30},
	{0x59f9, 0x20},
	{0x59fa, 0x3f},
	{0x59fb, 0x38},
	{0x59fc, 0x30},
	{0x59fd, 0x3f},
	{0x59fe, 0x38},
	{0x59ff, 0x30},
	/* {0x0100, 0x01}, */
	{SC850SL_REG_DELAY, 0x10},
	{0x3e08, 0x03},
	{0x3e09, 0x40},
	{SC850SL_REG_END, 0x00}, /* END MARKER */
};
static struct tx_isp_sensor_win_setting sc850sl_win_sizes[] = {
	{
		.width = 3840,
		.height = 2160,
		.fps = 30 << 16 | 1,
		.mbus_code = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs = sc850sl_init_regs_3840_2160_25fps_mipi,
	},
	{
		.width = 3840,
		.height = 2160,
		.fps = 24 << 16 | 1,
		.mbus_code = TISP_VI_FMT_SBGGR12_1X12,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs = sc850sl_init_regs_3840_2160_25fps_mipi_raw12,
	},
	{
		.width = 1920,
		.height = 1080,
		.fps = 30 << 16 | 1,
		.mbus_code = TISP_VI_FMT_SBGGR12_1X12,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs = sc850sl_init_regs_1920_1080_30fps_mipi_binning,
	},
	{
		.width = 1920,
		.height = 1080,
		.fps = 30 << 16 | 1,
		.mbus_code = TISP_VI_FMT_SBGGR12_1X12,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs = sc850sl_init_regs_1920_1080_30fps_mipi_binning_sum,
	},
	{
		.width = 3840,
		.height = 2160,
		.fps = 15 << 16 | 1,
		.mbus_code = TISP_VI_FMT_SBGGR12_1X12,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs = sc850sl_init_regs_3840_2160_15fps_mipi_raw12,
	},
};
struct tx_isp_sensor_win_setting *wsize = &sc850sl_win_sizes[0];

/*
 * the part of driver was fixed.
 */

static struct regval_list sc850sl_stream_on_mipi[] = {
	{0x0100, 0x01},
	{SC850SL_REG_END, 0x00}, /* END MARKER */
};

static struct regval_list sc850sl_stream_off_mipi[] = {
	{0x0100, 0x00},
	{SC850SL_REG_END, 0x00}, /* END MARKER */
};

int sc850sl_read(struct tx_isp_subdev *sd, uint16_t reg,
				 unsigned char *value)
{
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
	int ret;
	ret = private_i2c_transfer(client->adapter, msg, 2);
	if (ret > 0)
		ret = 0;

	return ret;
}

int sc850sl_write(struct tx_isp_subdev *sd, uint16_t reg,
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
static int sc850sl_read_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	unsigned char val;
	while (vals->reg_num != SC850SL_REG_END) {
		if (vals->reg_num == SC850SL_REG_DELAY) {
			msleep(vals->value);
		} else {
			ret = sc850sl_read(sd, vals->reg_num, &val);
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}
#endif

static int sc850sl_write_array(struct tx_isp_subdev *sd, struct regval_list *vals)
{
	int ret;
	while (vals->reg_num != SC850SL_REG_END) {
		if (vals->reg_num == SC850SL_REG_DELAY) {
			msleep(vals->value);
		} else {
			ret = sc850sl_write(sd, vals->reg_num, vals->value);
			if (ret < 0)
				return ret;
		}
		vals++;
	}

	return 0;
}

static int __maybe_unused sc850sl_reset(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	return 0;
}

static int sc850sl_detect(struct tx_isp_subdev *sd, unsigned int *ident)
{
	int ret;
	unsigned char v;

	ret = sc850sl_read(sd, 0x3107, &v);
	ISP_WARNING("-----%s: %d ret = %d, v = 0x%02x\n", __func__, __LINE__, ret, v);
	if (ret < 0)
		return ret;
	if (v != SENSOR_CHIP_ID_H)
		return -ENODEV;
	*ident = v;

	ret = sc850sl_read(sd, 0x3108, &v);
	ISP_WARNING("-----%s: %d ret = %d, v = 0x%02x\n", __func__, __LINE__, ret, v);
	if (ret < 0)
		return ret;
	if (v != SENSOR_CHIP_ID_L)
		return -ENODEV;
	*ident = (*ident << 8) | v;

	return 0;
}

static int sc850sl_set_expo(struct tx_isp_subdev *sd, int value)
{
	int ret = -1;
	int it = (value & 0xffff);
	int again = (value & 0xffff0000) >> 16;

	ret += sc850sl_write(sd, 0x3e00, (unsigned char)((it >> 12) & 0xf));
	ret += sc850sl_write(sd, 0x3e01, (unsigned char)((it >> 4) & 0xff));
	ret += sc850sl_write(sd, 0x3e02, (unsigned char)((it & 0x0f) << 4));
	ret += sc850sl_write(sd, 0x3e09, (unsigned char)(again & 0xff));
	ret += sc850sl_write(sd, 0x3e08, (unsigned char)(((again >> 8) & 0xff)));
	if (again < 0x740)
		ret += sc850sl_write(sd, 0x363c, 0x05);
	else
		ret += sc850sl_write(sd, 0x363c, 0x07);
	if (ret < 0)
		return ret;

	return 0;
}

#if 0
static int sc850sl_set_integration_time(struct tx_isp_subdev *sd, int value)
{
	int ret = 0;

	ret = sc850sl_write(sd, 0x3e00, (unsigned char)((value >> 12) & 0x0f));
	ret += sc850sl_write(sd, 0x3e01, (unsigned char)((value >> 4) & 0xff));
	ret += sc850sl_write(sd, 0x3e02, (unsigned char)((value & 0x0f) << 4));
	if (ret < 0)
		return ret;

	return 0;
}

static int sc850sl_set_analog_gain(struct tx_isp_subdev *sd, int value)
{
	int ret = 0;

	ret += sc850sl_write(sd, 0x3e09, (unsigned char)(value & 0xff));
	ret += sc850sl_write(sd, 0x3e08, (unsigned char)((value & 0xff00) >> 8));
	if (again < 0x740) ret += sc850sl_write(sd,0x363c,0x05);
	else ret += sc850sl_write(sd,0x363c,0x07);
	if (ret < 0)
		return ret;

	return 0;
}
#endif

static int sc850sl_set_digital_gain(struct tx_isp_subdev *sd, int value)
{
	return 0;
}

static int sc850sl_get_black_pedestal(struct tx_isp_subdev *sd, int value)
{
	return 0;
}

static int sc850sl_attr_set(struct tx_isp_subdev *sd, struct tx_isp_sensor_win_setting *wise)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);

	sensor->video.vi_max_width = wise->width;
	sensor->video.vi_max_height = wise->height;
	sensor->video.mbus.width = wise->width;
	sensor->video.mbus.height = wise->height;
	sensor->video.mbus.code = wise->mbus_code;
	sensor->video.mbus.field = TISP_FIELD_NONE;
	sensor->video.mbus.colorspace = wise->colorspace;
	sensor->video.fps.value = wise->fps;
	sensor->video.fps.max = wise->fps;
	sensor->video.fps.min = SENSOR_OUTPUT_MIN_FPS << 16 | 1;
	sensor->video.fps.apply_delay = 1;

	return ISP_SUCCESS;
}

static int __maybe_unused sc850sl_init(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	int ret = ISP_SUCCESS;

	if (!init->enable) {
		sensor->video.state = TX_ISP_MODULE_INFO_DEINIT;
		return ISP_SUCCESS;
	}

	ret = sc850sl_attr_set(sd, wsize);
	sensor->video.state = TX_ISP_MODULE_INFO_INIT;
	sensor->priv = wsize;

	return ret;
}

static int sc850sl_s_stream(struct tx_isp_subdev *sd, struct tx_isp_cmd_argdata *init)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	int ret = 0;

	if (init->enable) {
		if (sensor->video.state == TX_ISP_MODULE_INFO_INIT) {
			ret = sc850sl_write_array(sd, sc850sl_stream_on_mipi);
			sensor->video.state = TX_ISP_MODULE_INFO_BUSY;
			ISP_WARNING("sc850sl stream on\n");
		}
	} else {
		if (sensor->video.state > TX_ISP_MODULE_INFO_SLAKE) {
			ret = sc850sl_write_array(sd, sc850sl_stream_off_mipi);
			sensor->video.state = TX_ISP_MODULE_INFO_INIT;
			ISP_WARNING("sc850sl stream off\n");
		}
	}

	return ret;
}

static int sc850sl_set_fps(struct tx_isp_subdev *sd, int fps)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	unsigned int sclk = 0;
	unsigned int hts = 0;
	unsigned int vts = 0;
	unsigned int max_fps;
	unsigned char val = 0;
	unsigned int newformat = 0; // the format is 24.8
	int ret = 0;

	switch (sensor->info.default_boot) {
		case 0:
			sclk = 0x8ca * 30 * 0x44c * 2;
			max_fps = 30;
			break;
		case 1:
			sclk = 0x8ca * 24 * 0x44c * 2;
			max_fps = 24;
			break;
		case 2:
			sclk = 0x465 * 30 * 0x44c * 2;
			max_fps = 30;
			break;
		case 3:
			sclk = 0x465 * 30 * 0x44c * 2;
			max_fps = 30;
			break;
		case 4:
			sclk = 2200 * 2250 * 15 * 2;
			max_fps = 15;
			break;
		default:
			ISP_ERROR("Now we do not support this framerate!!!\n");
	}

	newformat = (((fps >> 16) / (fps & 0xffff)) << 8) + ((((fps >> 16) % (fps & 0xffff)) << 8) / (fps & 0xffff));
	if (newformat > (max_fps << 8) || newformat < (SENSOR_OUTPUT_MIN_FPS << 8)) {
		ISP_ERROR("warn: fps(%d) no in range\n", fps);
		return -1;
	}

	ret += sc850sl_read(sd, 0x320c, &val);
	hts = val << 8;
	ret += sc850sl_read(sd, 0x320d, &val);
	hts = (hts | val);
	hts = hts << 1;
	if (0 != ret) {
		ISP_ERROR("err: sc850sl read err\n");
		return -1;
	}

	vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);
	ret = sc850sl_write(sd, 0x320f, (unsigned char)(vts & 0xff));
	ret += sc850sl_write(sd, 0x320e, (unsigned char)(vts >> 8));
	if (0 != ret) {
		ISP_ERROR("err: sc850sl_write err\n");
		return ret;
	}
	sensor->video.fps.value = fps;
	sensor->video.attr->integration_time.max = vts - 4;
	sensor->video.attr->total_height = vts;
	return ret;
}

static int sc850sl_set_vflip(struct tx_isp_subdev *sd, int enable)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	int ret = ISP_SUCCESS;
	unsigned int mbus_code = wsize->mbus_code;
	unsigned char val = 0x0;

	ret = sc850sl_read(sd, 0x3221, &val);
	switch (enable) {
		case 0:
			val &= 0x99;
			break;
		case 1:
			val &= 0x9F;
			val |= 0x06;
			break;
		case 2:
			val &= 0xF9;
			val |= 0x60;
			break;
		case 3:
			val |= 0x66;
			break;
	}
	ret += sc850sl_write(sd, 0x3221, val);

	/* Sensor翻转时要确认Bayer阵列是否跟着变化；本Sensor只翻转寄存器，不需要切Bayer格式。 */
	sensor->video.hvflip_mode = enable;
	if (ret == ISP_SUCCESS) {
		sensor->video.mbus.code = mbus_code;
		sensor->video.mbus_change = 0;
	}

	return ret;
}

static int sc850sl_set_mode(struct tx_isp_subdev *sd, int value)
{
	(void)value;
	if (wsize)
		return sc850sl_attr_set(sd, wsize);

	return ISP_SUCCESS;
}

static const char *sc850sl_get_divisible_clk_name(struct device *dev, int mclk)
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

static int sensor_attr_check(struct tx_isp_subdev *sd)
{
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	unsigned long rate;
	struct clk *sclka;
	int ret = 0;
	switch (info->default_boot) {
		case 0:
			wsize = &sc850sl_win_sizes[0];
			sc850sl_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
			sc850sl_attr.mipi.clk = 1440;
			memcpy(&(sc850sl_attr.mipi), &sc850sl_mipi, sizeof(sc850sl_mipi));
			sc850sl_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
			sc850sl_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
			sc850sl_attr.integration_time.max = 0X8CA - 4;
			sc850sl_attr.integration_time.min = 2;
			sc850sl_attr.integration_time.apply_delay = 2;
			sc850sl_attr.total_width = 2200;
			sc850sl_attr.total_height = 0x8ca;
			sc850sl_attr.again.value = 1024;
			sc850sl_attr.again.max = 50799;
			sc850sl_attr.again.min = 1024;
			sc850sl_attr.again.apply_delay = 2;
			sc850sl_attr.dgain.value = 1024;
			sc850sl_attr.dgain.max = 1024;
			sc850sl_attr.dgain.min = 1024;
			sc850sl_attr.integration_time.value = 0x820;
			break;
		case 1:
			sc850sl_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
			sc850sl_attr.mipi.clk = 1440;
			wsize = &sc850sl_win_sizes[1];
			memcpy(&(sc850sl_attr.mipi), &sc850sl_mipi_raw12, sizeof(sc850sl_mipi_raw12));
			sc850sl_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
			sc850sl_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
			sc850sl_attr.integration_time.max = 0X8CA - 4;
			sc850sl_attr.integration_time.min = 2;
			sc850sl_attr.integration_time.apply_delay = 2;
			sc850sl_attr.total_width = 2200;
			sc850sl_attr.total_height = 0x8ca;
			sc850sl_attr.again.value = 1024;
			sc850sl_attr.again.max = 50799;
			sc850sl_attr.again.min = 1024;
			sc850sl_attr.again.apply_delay = 2;
			sc850sl_attr.dgain.value = 1024;
			sc850sl_attr.dgain.max = 1024;
			sc850sl_attr.dgain.min = 1024;
			sc850sl_attr.integration_time.value = 0x820;
			break;
		case 2:
			sc850sl_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
			sc850sl_attr.mipi.clk = 1440;
			wsize = &sc850sl_win_sizes[2];
			memcpy(&(sc850sl_attr.mipi), &sc850sl_mipi_binning, sizeof(sc850sl_mipi_binning));
			sc850sl_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
			sc850sl_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
			sc850sl_attr.integration_time.max = 0x465 - 4;
			sc850sl_attr.integration_time.min = 2;
			sc850sl_attr.integration_time.apply_delay = 2;
			sc850sl_attr.total_width = 2200;
			sc850sl_attr.total_height = 0x465;
			sc850sl_attr.again.value = 1024;
			sc850sl_attr.again.max = 50799;
			sc850sl_attr.again.min = 1024;
			sc850sl_attr.again.apply_delay = 2;
			sc850sl_attr.dgain.value = 1024;
			sc850sl_attr.dgain.max = 1024;
			sc850sl_attr.dgain.min = 1024;
			sc850sl_attr.integration_time.value = 0x45f;
			break;
		case 3:
			sc850sl_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
			sc850sl_attr.mipi.clk = 1440;
			wsize = &sc850sl_win_sizes[3];
			memcpy(&(sc850sl_attr.mipi), &sc850sl_mipi_binning_sum, sizeof(sc850sl_mipi_binning_sum));
			sc850sl_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
			sc850sl_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
			sc850sl_attr.integration_time.max = 0x465 - 4;
			sc850sl_attr.integration_time.min = 2;
			sc850sl_attr.integration_time.apply_delay = 2;
			sc850sl_attr.total_width = 2200;
			sc850sl_attr.total_height = 0x465;
			sc850sl_attr.again.value = 1024;
			sc850sl_attr.again.max = 50799;
			sc850sl_attr.again.min = 1024;
			sc850sl_attr.again.apply_delay = 2;
			sc850sl_attr.dgain.value = 1024;
			sc850sl_attr.dgain.max = 1024;
			sc850sl_attr.dgain.min = 1024;
			sc850sl_attr.integration_time.value = 0x45f;
			break;
		case 4:
			wsize = &sc850sl_win_sizes[4];
			sc850sl_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
			memcpy(&(sc850sl_attr.mipi), &sc850sl_mipi_raw12, sizeof(sc850sl_mipi_raw12));
			sc850sl_attr.mipi.clk = 1080;
			sc850sl_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
			sc850sl_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
			sc850sl_attr.integration_time.max = 2250 - 4;
			sc850sl_attr.integration_time.min = 2;
			sc850sl_attr.integration_time.apply_delay = 2;
			sc850sl_attr.total_width = 2200;
			sc850sl_attr.total_height = 2250;
			sc850sl_attr.again.value = 1024;
			sc850sl_attr.again.max = 50799;
			sc850sl_attr.again.min = 1024;
			sc850sl_attr.again.apply_delay = 2;
			sc850sl_attr.dgain.value = 1024;
			sc850sl_attr.dgain.max = 1024;
			sc850sl_attr.dgain.min = 1024;
			sc850sl_attr.integration_time.value = 0x820;
			break;
		default:
			ISP_ERROR("Have no this MCLK Source!!!\n");
	}

	switch (info->video_interface) {
		case TISP_SENSOR_VI_MIPI_CSI0:
			sc850sl_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
			sc850sl_attr.mipi.index = 0;
			break;
		case TISP_SENSOR_VI_DVP:
			sc850sl_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
			break;
		default:
			ISP_ERROR("Have no this Interface Source!!!\n");
	}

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

	rate = clk_get_rate(sensor->mclk);
	switch(info->default_boot){
	case 0:
	case 1:
	case 2:
	case 3:
	case 4:
		{
			const char *parent_name = NULL;
			struct clk *parent = NULL;

			if (((rate / 1000) % (27000000 / 1000)) != 0) {
				parent_name = sc850sl_get_divisible_clk_name(&client->dev, 27000000);
				if (parent_name) {
					parent = devm_clk_get(&client->dev, parent_name);
					if (IS_ERR(parent)) {
						ret = -1;
						goto err_get_mclk;
					}

					ret = clk_set_parent(sclka, parent);
					if (ret)
						goto err_get_mclk;
				} else {
					parent = devm_clk_get(&client->dev, SEN_TCLK);
					if (IS_ERR(parent)) {
						pr_err("get sclka failed\n");
						ret = -1;
						goto err_get_mclk;
					}

					ret = clk_set_parent(sclka, parent);
					if (ret)
						goto err_get_mclk;

					clk_set_rate(parent, 1080000000);
				}
			}

			clk_set_rate(sensor->mclk, 24000000);
			clk_prepare_enable(sensor->mclk);
			break;
		}
	}
	sensor->priv = wsize;
	sc850sl_attr_set(sd, wsize);
	reset_gpio = info->rst_gpio;
	pwdn_gpio = info->pwdn_gpio;

	return 0;

err_get_mclk:
	return -1;
}

static int sc850sl_g_chip_ident(struct tx_isp_subdev *sd,
								struct tx_isp_chip_ident *chip)
{
	struct i2c_client *client = tx_isp_get_subdevdata(sd);
	struct tx_isp_sensor *sensor = sd_to_sensor_device(sd);
	struct tx_isp_sensor_register_info *info = &sensor->info;
	unsigned int ident = 0;
	int ret = ISP_SUCCESS;

	sensor_attr_check(sd);
	if (reset_gpio != -1) {
		ret = private_gpio_request(reset_gpio, "sc850sl_reset");
		if (!ret) {
			#if defined(CONFIG_PLATFORM_PRJ009_ATLAS) || defined(CONFIG_DT_ATLAS_PRJ009) || defined(CONFIG_DT_PRJ009_ATLAS)
			private_gpio_direction_output(reset_gpio, TX_SENSOR_RST_GPIO_LOW);
			private_msleep(5);
			private_gpio_direction_output(reset_gpio, TX_SENSOR_RST_GPIO_HIGH);
			private_msleep(5);
			private_gpio_direction_output(reset_gpio, TX_SENSOR_RST_GPIO_LOW);
			private_msleep(5);
			#else
			private_gpio_direction_output(reset_gpio, TX_SENSOR_RST_GPIO_HIGH);
			private_msleep(5);
			private_gpio_direction_output(reset_gpio, TX_SENSOR_RST_GPIO_LOW);
			private_msleep(5);
			private_gpio_direction_output(reset_gpio, TX_SENSOR_RST_GPIO_HIGH);
			private_msleep(5);
			#endif
		} else {
			ISP_ERROR("gpio requrest fail %d\n", reset_gpio);
		}
	}
	if (pwdn_gpio != -1) {
		ret = private_gpio_request(pwdn_gpio, "sc850sl_pwdn");
		if (!ret) {
			private_gpio_direction_output(pwdn_gpio, 1);
			private_msleep(10);
			private_gpio_direction_output(pwdn_gpio, 0);
			private_msleep(10);
		} else {
			ISP_ERROR("gpio requrest fail %d\n", pwdn_gpio);
		}
	}
	ret = sc850sl_detect(sd, &ident);
	if (ret) {
		ISP_ERROR("chip found @ 0x%x (%s) is not an sc850sl chip.\n",
				  client->addr, client->adapter->name);
		return ret;
	}
	ISP_WARNING("===================================================\n");
	ISP_WARNING("Template version is %s\n", TVERSION);
	ISP_WARNING("Sensor driver version is %s\n", SENSOR_VERSION);
	ISP_WARNING("Sensor name is %s\n", sc850sl_attr.name);
	ISP_WARNING("Sensor chip found @ 0x%02x (%s)\n", client->addr, client->adapter->name);
	ISP_WARNING("Sensor video interface is %d\n", info->video_interface);
	ISP_WARNING("Sensor default boot is [%d-->%dx%d@(%d/%d)fps]\n",
				info->default_boot, wsize->width, wsize->height, wsize->fps >> 16, wsize->fps & 0xffff);
	ISP_WARNING("===================================================\n");
	if (chip) {
		memcpy(chip->name, "sc850sl", sizeof("sc850sl"));
		chip->ident = ident;
		chip->revision = SENSOR_VERSION;
	}

	if (sensor->video.state == TX_ISP_MODULE_INFO_SLAKE) {
		ret = sc850sl_write_array(sd, wsize->regs);
		if (ret)
			return ret;
		sensor->video.state = TX_ISP_MODULE_INFO_INIT;
	}

	return 0;
}

static int sc850sl_g_register(struct tx_isp_subdev *sd, struct tx_isp_dbg_register *reg);
static int sc850sl_s_register(struct tx_isp_subdev *sd, const struct tx_isp_dbg_register *reg);

static int sc850sl_subdev_ioctl(struct tx_isp_subdev *sd, unsigned int cmd, void *arg)
{
	long ret = 0;
	struct tx_isp_cmd_argdata *sensor_val = arg;

	if (IS_ERR_OR_NULL(sd)) {
		ISP_ERROR("[%d]The pointer is invalid!\n", __LINE__);
		return -EINVAL;
	}

	switch (cmd) {
		case TX_ISP_IOCTL_SENSOR_REGISTER:
			if (arg)
				ret = sc850sl_g_chip_ident(sd, (struct tx_isp_chip_ident *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_G_REGISTER:
			if (arg)
				ret = sc850sl_g_register(sd, (struct tx_isp_dbg_register *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_S_REGISTER:
			if (arg)
				ret = sc850sl_s_register(sd, (const struct tx_isp_dbg_register *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_STREAM:
			if (arg)
				ret = sc850sl_s_stream(sd, (struct tx_isp_cmd_argdata *)arg);
			break;
		case TX_ISP_IOCTL_SENSOR_RELEASE:
			sd_to_sensor_device(sd)->video.state = TX_ISP_MODULE_INFO_DEINIT;
			break;
		case TX_ISP_IOCTL_SENSOR_EXPO:
			if (arg)
				ret = sc850sl_set_expo(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_INT_TIME:
			// if(arg)
			//	ret = sc850sl_set_integration_time(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_AGAIN:
			// if(arg)
			//	ret = sc850sl_set_analog_gain(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_DGAIN:
			if (arg)
				ret = sc850sl_set_digital_gain(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_BLACK_LEVEL:
			if (arg)
				ret = sc850sl_get_black_pedestal(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_RESIZE:
			if (arg)
				ret = sc850sl_set_mode(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_PREPARE_CHANGE:
			if (arg)
				ret = sc850sl_write_array(sd, sc850sl_stream_off_mipi);
			break;
		case TX_ISP_IOCTL_SENSOR_FINISH_CHANGE:
			if (arg)
				ret = sc850sl_write_array(sd, sc850sl_stream_on_mipi);
			break;
		case TX_ISP_IOCTL_SENSOR_FPS:
			if (arg)
				ret = sc850sl_set_fps(sd, sensor_val->value);
			break;
		case TX_ISP_IOCTL_SENSOR_HVFLIP:
			if (arg)
				ret = sc850sl_set_vflip(sd, sensor_val->value);
			break;
		default:
			break;
	}

	return ret;
}

static int sc850sl_g_register(struct tx_isp_subdev *sd, struct tx_isp_dbg_register *reg)
{
	unsigned char val = 0;
	int len = 0;
	int ret = 0;

	len = strlen(sd->chip.name);
	if (len && strncmp(sd->chip.name, reg->name, len)) {
		return -EINVAL;
	}
	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;
	ret = sc850sl_read(sd, reg->reg & 0xffff, &val);
	reg->val = val;
	reg->size = 2;

	return ret;
}

static int sc850sl_s_register(struct tx_isp_subdev *sd, const struct tx_isp_dbg_register *reg)
{
	int len = 0;

	len = strlen(sd->chip.name);
	if (len && strncmp(sd->chip.name, reg->name, len)) {
		return -EINVAL;
	}
	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;
	sc850sl_write(sd, reg->reg & 0xffff, reg->val & 0xff);

	return 0;
}

static int sc850sl_probe(struct i2c_client *client,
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
	sensor->dev = &client->dev;
	sc850sl_attr.expo_fs = 1;
	sensor->video.attr = &sc850sl_attr;
	sensor->video.state = TX_ISP_MODULE_INFO_SLAKE;
	sensor->video.vi_max_width = wsize->width;
	sensor->video.vi_max_height = wsize->height;
	sensor->video.mbus.width = wsize->width;
	sensor->video.mbus.height = wsize->height;
	sensor->video.mbus.code = wsize->mbus_code;
	sensor->video.mbus.field = TISP_FIELD_NONE;
	sensor->video.mbus.colorspace = wsize->colorspace;
	sensor->video.fps.value = wsize->fps;
	sensor->video.fps.max = wsize->fps;
	sensor->video.fps.apply_delay = 1;
	sd->ioctl = sc850sl_subdev_ioctl;
	tx_isp_set_subdevdata(sd, client);
	tx_isp_set_subdev_hostdata(sd, sensor);
	private_i2c_set_clientdata(client, sd);
#ifdef ZRT_SENSOR_WITHOUT_INIT
	if (zrt_sensor == 1) {
		zrt_sensor = 0;
		sensor->video.state = TX_ISP_MODULE_INFO_INIT;
	}
#endif /* ZRT_SENSOR_WITHOUT_INIT */

	return 0;
}

static int sc850sl_remove(struct i2c_client *client)
{
	struct tx_isp_subdev *sd = private_i2c_get_clientdata(client);
	struct tx_isp_sensor *sensor = tx_isp_get_subdev_hostdata(sd);

	if (reset_gpio != -1)
		private_gpio_free(reset_gpio);
	if (pwdn_gpio != -1)
		private_gpio_free(pwdn_gpio);

	clk_disable_unprepare(sensor->mclk);
	devm_clk_put(&client->dev, sensor->mclk);
	sd->ioctl = NULL;
	kfree(sensor);

	return 0;
}

static const struct i2c_device_id sc850sl_id[] = {
	{"sc850sl", 0},
	{}};
#ifndef CONFIG_ZERATUL
MODULE_DEVICE_TABLE(i2c, sc850sl_id);
#endif /* CONFIG_ZERATUL */

static struct i2c_driver sc850sl_driver = {
	.driver = {
		.owner = NULL,
		.name = "sc850sl",
	},
	.probe = sc850sl_probe,
	.remove = sc850sl_remove,
	.id_table = sc850sl_id,
};

#ifndef CONFIG_ZERATUL
static __init int init_sc850sl(void)
{
	return private_i2c_add_driver(&sc850sl_driver);
}

static __exit void exit_sc850sl(void)
{
	private_i2c_del_driver(&sc850sl_driver);
}

module_init(init_sc850sl);
module_exit(exit_sc850sl);
#endif /* CONFIG_ZERATUL */

#ifdef CONFIG_ZERATUL
static int init_first_sc850sl(void)
{
	zrt_sensor = 1;
	return private_i2c_add_driver(&sc850sl_driver);
}

static void exit_first_sc850sl(void)
{
	private_i2c_del_driver(&sc850sl_driver);
}

struct tx_isp_sensor_fast_attr sensor0 = {
	.name = "sc850sl",
	.i2c_addr = 0x30,
	.width = 3840,
	.height = 2160,
#ifdef SENSOR_WDR_2_FRAME
	.wdr = 1,
#else
	.wdr = 0,
#endif /* SENSOR_WDR_2_FRAME */
	.init_sensor = init_first_sc850sl,
	.exit_sensor = exit_first_sc850sl};
#endif /* CONFIG_ZERATUL */

MODULE_DESCRIPTION("A low-level driver for Smartsens sc850sl sensors");
MODULE_LICENSE("GPL");
