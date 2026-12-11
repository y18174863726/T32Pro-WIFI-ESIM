#include "riscv.h"
#include "sensor_common.h"
#include "riscv_sensor.h"
#include "tx-isp-common.h"

//#define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_OUTPUT_MIN_FPS 1

//#define SENSOR_I2C_REG_8BIT   /**< 选择Sensor寄存器地址位宽(8bit/16bit) */
#define SENSOR_AGAIN_TABLE    /**< 选择Sensor AGain匹配方式(AGain表/非AGain表) */

static uint32_t g_default_boot = 0;
static uint32_t g_vi_interface = 0;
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
#ifdef SENSOR_AGAIN_TABLE
struct again_lut {
	unsigned int value;
	unsigned int gain;
};

struct again_lut cv4003_again_lut[] = {
	{0x00, 1024},//1.0
	{0x01, 1028},//1.004
	{0x02, 1032},//1.008
	{0x03, 1036},//1.012
	{0x04, 1040},//1.016
	{0x05, 1044},//1.02
	{0x06, 1049},//1.024
	{0x07, 1053},//1.028
	{0x08, 1057},//1.032
	{0x09, 1061},//1.036
	{0x0a, 1066},//1.041
	{0x0b, 1070},//1.045
	{0x0c, 1074},//1.049
	{0x0d, 1079},//1.053
	{0x0e, 1083},//1.058
	{0x0f, 1088},//1.062
	{0x10, 1092},//1.067
	{0x11, 1097},//1.071
	{0x12, 1101},//1.076
	{0x13, 1106},//1.08
	{0x14, 1111},//1.085
	{0x15, 1115},//1.089
	{0x16, 1120},//1.094
	{0x17, 1125},//1.099
	{0x18, 1130},//1.103
	{0x19, 1135},//1.108
	{0x1a, 1140},//1.113
	{0x1b, 1145},//1.118
	{0x1c, 1150},//1.123
	{0x1d, 1155},//1.128
	{0x1e, 1160},//1.133
	{0x1f, 1165},//1.138
	{0x20, 1170},//1.143
	{0x21, 1176},//1.148
	{0x22, 1181},//1.153
	{0x23, 1186},//1.158
	{0x24, 1192},//1.164
	{0x25, 1197},//1.169
	{0x26, 1202},//1.174
	{0x27, 1208},//1.18
	{0x28, 1214},//1.185
	{0x29, 1219},//1.191
	{0x2a, 1225},//1.196
	{0x2b, 1231},//1.202
	{0x2c, 1237},//1.208
	{0x2d, 1242},//1.213
	{0x2e, 1248},//1.219
	{0x2f, 1254},//1.225
	{0x30, 1260},//1.231
	{0x31, 1266},//1.237
	{0x32, 1273},//1.243
	{0x33, 1279},//1.249
	{0x34, 1285},//1.255
	{0x35, 1291},//1.261
	{0x36, 1298},//1.267
	{0x37, 1304},//1.274
	{0x38, 1311},//1.28
	{0x39, 1317},//1.286
	{0x3a, 1324},//1.293
	{0x3b, 1331},//1.299
	{0x3c, 1337},//1.306
	{0x3d, 1344},//1.313
	{0x3e, 1351},//1.32
	{0x3f, 1358},//1.326
	{0x40, 1365},//1.333
	{0x41, 1372},//1.34
	{0x42, 1380},//1.347
	{0x43, 1387},//1.354
	{0x44, 1394},//1.362
	{0x45, 1402},//1.369
	{0x46, 1409},//1.376
	{0x47, 1417},//1.384
	{0x48, 1425},//1.391
	{0x49, 1432},//1.399
	{0x4a, 1440},//1.407
	{0x4b, 1448},//1.414
	{0x4c, 1456},//1.422
	{0x4d, 1464},//1.43
	{0x4e, 1473},//1.438
	{0x4f, 1481},//1.446
	{0x50, 1489},//1.455
	{0x51, 1498},//1.463
	{0x52, 1507},//1.471
	{0x53, 1515},//1.48
	{0x54, 1524},//1.488
	{0x55, 1533},//1.497
	{0x56, 1542},//1.506
	{0x57, 1551},//1.515
	{0x58, 1560},//1.524
	{0x59, 1570},//1.533
	{0x5a, 1579},//1.542
	{0x5b, 1589},//1.552
	{0x5c, 1598},//1.561
	{0x5d, 1608},//1.571
	{0x5e, 1618},//1.58
	{0x5f, 1628},//1.59
	{0x60, 1638},//1.6
	{0x61, 1649},//1.61
	{0x62, 1659},//1.62
	{0x63, 1670},//1.631
	{0x64, 1680},//1.641
	{0x65, 1691},//1.652
	{0x66, 1702},//1.662
	{0x67, 1713},//1.673
	{0x68, 1725},//1.684
	{0x69, 1736},//1.695
	{0x6a, 1748},//1.707
	{0x6b, 1759},//1.718
	{0x6c, 1771},//1.73
	{0x6d, 1783},//1.741
	{0x6e, 1795},//1.753
	{0x6f, 1808},//1.766
	{0x70, 1820},//1.778
	{0x71, 1833},//1.79
	{0x72, 1846},//1.803
	{0x73, 1859},//1.816
	{0x74, 1872},//1.829
	{0x75, 1886},//1.842
	{0x76, 1900},//1.855
	{0x77, 1913},//1.869
	{0x78, 1928},//1.882
	{0x79, 1942},//1.896
	{0x7a, 1956},//1.91
	{0x7b, 1971},//1.925
	{0x7c, 1986},//1.939
	{0x7d, 2001},//1.954
	{0x7e, 2016},//1.969
	{0x7f, 2032},//1.984
	{0x80, 2048},//2.0
	{0x81, 2064},//2.016
	{0x82, 2080},//2.032
	{0x83, 2097},//2.048
	{0x84, 2114},//2.065
	{0x85, 2131},//2.081
	{0x86, 2149},//2.098
	{0x87, 2166},//2.116
	{0x88, 2185},//2.133
	{0x89, 2203},//2.151
	{0x8a, 2222},//2.169
	{0x8b, 2241},//2.188
	{0x8c, 2260},//2.207
	{0x8d, 2279},//2.226
	{0x8e, 2299},//2.246
	{0x8f, 2320},//2.265
	{0x90, 2341},//2.286
	{0x91, 2362},//2.306
	{0x92, 2383},//2.327
	{0x93, 2405},//2.349
	{0x94, 2427},//2.37
	{0x95, 2450},//2.393
	{0x96, 2473},//2.415
	{0x97, 2497},//2.438
	{0x98, 2521},//2.462
	{0x99, 2545},//2.485
	{0x9a, 2570},//2.51
	{0x9b, 2595},//2.535
	{0x9c, 2621},//2.56
	{0x9d, 2648},//2.586
	{0x9e, 2675},//2.612
	{0x9f, 2703},//2.639
	{0xa0, 2731},//2.667
	{0xa1, 2759},//2.695
	{0xa2, 2789},//2.723
	{0xa3, 2819},//2.753
	{0xa4, 2849},//2.783
	{0xa5, 2881},//2.813
	{0xa6, 2913},//2.844
	{0xa7, 2945},//2.876
	{0xa8, 2979},//2.909
	{0xa9, 3013},//2.943
	{0xaa, 3048},//2.977
	{0xab, 3084},//3.012
	{0xac, 3121},//3.048
	{0xad, 3158},//3.084
	{0xae, 3197},//3.122
	{0xaf, 3236},//3.16
	{0xb0, 3277},//3.2
	{0xb1, 3318},//3.241
	{0xb2, 3361},//3.282
	{0xb3, 3404},//3.325
	{0xb4, 3449},//3.368
	{0xb5, 3495},//3.413
	{0xb6, 3542},//3.459
	{0xb7, 3591},//3.507
	{0xb8, 3641},//3.556
	{0xb9, 3692},//3.606
	{0xba, 3745},//3.657
	{0xbb, 3799},//3.71
	{0xbc, 3855},//3.765
	{0xbd, 3913},//3.821
	{0xbe, 3972},//3.879
	{0xbf, 4033},//3.938
	{0xc0, 4096},//4.0
	{0xc1, 4161},//4.063
	{0xc2, 4228},//4.129
	{0xc3, 4297},//4.197
	{0xc4, 4369},//4.267
	{0xc5, 4443},//4.339
	{0xc6, 4520},//4.414
	{0xc7, 4599},//4.491
	{0xc8, 4681},//4.571
	{0xc9, 4766},//4.655
	{0xca, 4854},//4.741
	{0xcb, 4946},//4.83
	{0xcc, 5041},//4.923
	{0xcd, 5140},//5.02
	{0xce, 5243},//5.12
	{0xcf, 5350},//5.224
	{0xd0, 5461},//5.333
	{0xd1, 5578},//5.447
	{0xd2, 5699},//5.565
	{0xd3, 5825},//5.689
	{0xd4, 5958},//5.818
	{0xd5, 6096},//5.953
	{0xd6, 6242},//6.095
	{0xd7, 6394},//6.244
	{0xd8, 6554},//6.4
	{0xd9, 6722},//6.564
	{0xda, 6898},//6.737
	{0xdb, 7085},//6.919
	{0xdc, 7282},//7.111
	{0xdd, 7490},//7.314
	{0xde, 7710},//7.529
	{0xdf, 7944},//7.758
	{0xe0, 8192},//8.0
	{0xe1, 8456},//8.258
	{0xe2, 8738},//8.533
	{0xe3, 9039},//8.828
	{0xe4, 9362},//9.143
	{0xe5, 9709},//9.481
	{0xe6, 10082},//9.846
	{0xe7, 10486},//10.24
	{0xe8, 10923},//10.667
	{0xe9, 11397},//11.13
	{0xea, 11916},//11.636
	{0xeb, 12483},//12.19
	{0xec, 13107},//12.8
	{0xed, 13797},//13.474
	{0xee, 14563},//14.222
	{0xef, 15420},//15.059
	{0xf0, 16384},//16.0
	{0xf1, 17476},//17.067
	{0xf2, 18725},//18.286
	{0xf3, 20165},//19.692
	{0xf4, 21845},//21.333
	{0xf5, 23831},//23.273
	{0xf6, 26214},//25.6
	{0xf7, 29127},//28.444
	{0xf8, 32768},//32.0
};
#endif /* SENSOR_AGAIN_TABLE */

struct tx_isp_sensor_attribute cv4003_attr;

unsigned int cv4003_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
	/* Analog gain table */
	struct again_lut *lut = cv4003_again_lut;
	while (lut->gain <= cv4003_attr.again.max) {
		if (isp_gain == 0) {
			*sensor_again = lut[0].value;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == cv4003_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->value;
				return lut->gain;
			}
		}

		lut++;
	}

#else
	/* Non analog gain table */
	...;
#endif  /* SENSOR_AGAIN_TABLE */
#endif /* SENSOR_TEST */

	return isp_gain;
}

unsigned int cv4003_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus cv4003_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 1317,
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

struct tx_isp_dvp_bus cv4003_dvp = {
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

struct tx_isp_sensor_attribute cv4003_attr = {
	.name = "cv4003",
	.chip_id = 0x8001,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x35,
	.sensor_ctrl.alloc_again = cv4003_alloc_again,
	.sensor_ctrl.alloc_dgain = cv4003_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = cv4003_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
	.attr = &cv4003_attr,
};

static struct tx_isp_sensor_win_setting cv4003_win_sizes[] = {
	{
		.width          = 2560,
		.height         = 1440,
		.fps            = 30 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SRGGB10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		.regs           = NULL,
	},

};

static struct tx_isp_sensor_win_setting *wsize = &cv4003_win_sizes[0];

static struct regval_list cv4003_stream_on_mipi[] = {
	{0x3000, 0x00},
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list cv4003_stream_off_mipi[] = {
	{0x3000, 0x01},
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

//不修改
static int cv4003_write_array(unsigned int vinum, void *regval_list)
{
	uint32_t ret=0;
	uint32_t i = 1;
	/* uint32_t i = 1; */
	struct regval_list *vals = (struct regval_list *)regval_list;
#ifdef SENSOR_I2C_REG_8BIT
	while((uint8_t)vals->reg_num != SENSOR_REG_END)
	{
		if((uint8_t)vals->reg_num == SENSOR_REG_DELAY){
			printf("cv4003 send reg_delay:%d\n",vals->value);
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
			printf("cv4003 send reg_delay:%d\n",vals->value);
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

static int cv4003_attr_set(struct tx_isp_sensor_win_setting *wise)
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
		wsize = &cv4003_win_sizes[0];
		cv4003_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		cv4003_attr.again.value = 65536;
		cv4003_attr.again.max = 32768;
		cv4003_attr.again.min = 1024;
		cv4003_attr.again.apply_delay = 2;

		cv4003_attr.integration_time.value = 0xb60;
		cv4003_attr.integration_time.max = 5600 - 8;
		cv4003_attr.integration_time.min = 4;
		cv4003_attr.integration_time.apply_delay = 2;

		cv4003_attr.total_width = 393;
		cv4003_attr.total_height = 5600;

		cv4003_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		cv4003_attr.hcg.base_gain = ;
		cv4003_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		cv4003_attr.again_short.value = ;
		cv4003_attr.again_short.max = ;
		cv4003_attr.again_short.min = ;
		cv4003_attr.again_short.apply_delay = ;

		cv4003_attr.integration_time_short.value = ;
		cv4003_attr.integration_time_short.max = ;
		cv4003_attr.integration_time_short.min = ;
		cv4003_attr.integration_time_short.apply_delay = ;

		cv4003_attr.wdr_cache = wdr_line * cv4003_attr.total_width;

#ifdef SENSOR_HCG
		cv4003_attr.hcg_short.base_gain = ;
		cv4003_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(cv4003_attr.mipi)), (void *)(&cv4003_mipi_linear), sizeof(cv4003_attr.mipi));
		break;
	default:
		printf("Have no this Setting Source!!!\n");
	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		cv4003_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		cv4003_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		cv4003_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		cv4003_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		cv4003_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

	cv4003_attr_set(wsize);
	return 0;
}

int cv4003_set_integration_time(int value)
{
	int ret = 0;
	int it = value;
	/*set integration time*/
	int shr0 = 0;
	shr0 = cv4003_attr.total_height - it;
	shr0 = ((shr0 >> 1) << 1);

	ret += actual_sensor_write(g_vinum, 0x3049, (unsigned char)((shr0 >> 8) & 0xff)); 
	ret += actual_sensor_write(g_vinum, 0x3048, (unsigned char)(shr0 & 0xff));  
	if (ret < 0) {
		printf("cv4003_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

int cv4003_set_analog_gain(int value)
{
	int ret = 0;
	int again = value;

	/*set sensor analog gain*/
	ret += actual_sensor_write(g_vinum, 0x3118, (unsigned char)(again & 0xff));
	if (ret < 0) {
		printf("cv4003_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

static int cv4003_set_fps(int fps)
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
		printf("err: cv4003 read err\n");
		return ret;
	}

	vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

	actual_sensor_write(g_vinum, 0x320f, (unsigned char) (vts & 0xff));
	actual_sensor_write(g_vinum, 0x320e, (unsigned char) (vts >> 8));
	if (0 != ret) {
		printf("err: cv4003_write err\n");
		return ret;
	}

	videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
	/* Linear mode */
	cv4003_attr.total_height = vts;
	cv4003_attr.integration_time.max = vts - 4;
#else
	/* WDR mode */
	cv4003_attr.total_height = vts;
	cv4003_attr.integration_time.max = vts - xx;
	cv4003_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

	return ret;
}

void cv4003_stream_on()
{
	cv4003_write_array(g_vinum, cv4003_stream_on_mipi);
	return;
}

void cv4003_stream_off()
{
	cv4003_write_array(g_vinum, cv4003_stream_off_mipi);
	return;
}

void cv4003_to_large()
{
	/* cv4003_write_array(g_vinum, cv4003_init_regs_2560_1440_30fps_mipi); */
	return;
}

void cv4003_set_deboot()
{
	g_default_boot = 1;
	sensor_attr_check(g_default_boot, g_vi_interface);
	return;
}

static int cv4003_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor0(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	g_vi_interface = vi_interface;
	printf("cv4003 init default boot:%d vi_interface:%d\n", g_default_boot, g_vi_interface);
	cv4003_attr.dgain.min = 1024;
	cv4003_attr.dgain.max = 4096;

	cv4003_attr.sensor_ctrl.set_integration_time = cv4003_set_integration_time;
	cv4003_attr.sensor_ctrl.set_analog_gain = cv4003_set_analog_gain;
	cv4003_attr.sensor_ctrl.set_fps = cv4003_set_fps;

	sensor_attr_check(g_default_boot, g_vi_interface);

	sensor_common->set_intt_common = cv4003_set_integration_time;
	sensor_common->set_again_common = cv4003_set_analog_gain;
	sensor_common->array_func = cv4003_write_array;
	sensor_common->small_to_large_common = cv4003_to_large;
	sensor_common->set_deboot_common = cv4003_set_deboot;
	sensor_common->sensor_stream_on = cv4003_stream_on;
	sensor_common->sensor_stream_off = cv4003_stream_off;
	sensor_common->set_hvflip_common = cv4003_set_hvflip;

	return &videoin;
}
