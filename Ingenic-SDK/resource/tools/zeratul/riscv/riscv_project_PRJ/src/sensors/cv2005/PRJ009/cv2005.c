#include "riscv.h"
#include "sensor_common.h"
#include "riscv_sensor.h"
#include "tx-isp-common.h"
#include "tx-isp-core.h"

//#define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MIR_FLIP /**< 镜像翻转功能开关 */
static uint32_t g_default_boot = 0;
static uint32_t g_vinum = 0;

//#define SENSOR_I2C_REG_8BIT   /**< 选择Sensor寄存器地址位宽(8bit/16bit) */
#define SENSOR_AGAIN_TABLE    /**< 选择Sensor AGain匹配方式(AGain表/非AGain表) */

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

struct again_lut {
	uint16_t value;
	unsigned int gain;
};

struct again_lut cv2005_again_lut[] = {
	{0x00, 1024},
	{0x01, 1028},
	{0x02, 1032},
	{0x03, 1036},
	{0x04, 1040},
	{0x05, 1044},
	{0x06, 1049},
	{0x07, 1053},
	{0x08, 1057},
	{0x09, 1061},
	{0x0a, 1066},
	{0x0b, 1070},
	{0x0c, 1074},
	{0x0f, 1078},
	{0x0d, 1083},
	{0x0e, 1087},
	{0x10, 1093},
	{0x11, 1097},
	{0x12, 1102},
	{0x13, 1106},
	{0x14, 1111},
	{0x15, 1115},
	{0x16, 1120},
	{0x17, 1125},
	{0x18, 1129},
	{0x19, 1135},
	{0x1a, 1140},
	{0x1b, 1145},
	{0x1c, 1150},
	{0x1d, 1155},
	{0x1e, 1160},
	{0x1f, 1165},
	{0x20, 1170},
	{0x21, 1176},
	{0x22, 1181},
	{0x23, 1186},
	{0x24, 1192},
	{0x25, 1197},
	{0x26, 1202},
	{0x27, 1208},
	{0x28, 1213},
	{0x29, 1220},
	{0x2a, 1225},
	{0x2b, 1231},
	{0x2c, 1237},
	{0x2d, 1242},
	{0x2e, 1248},
	{0x2f, 1254},
	{0x30, 1261},
	{0x31, 1267},
	{0x32, 1273},
	{0x33, 1279},
	{0x34, 1285},
	{0x35, 1291},
	{0x36, 1297},
	{0x37, 1305},
	{0x38, 1311},
	{0x39, 1317},
	{0x3a, 1324},
	{0x3b, 1330},
	{0x3c, 1337},
	{0x3d, 1344},
	{0x3e, 1352},
	{0x3f, 1358},
	{0x40, 1365},
	{0x41, 1372},
	{0x42, 1379},
	{0x43, 1386},
	{0x44, 1395},
	{0x45, 1402},
	{0x46, 1409},
	{0x47, 1417},
	{0x48, 1424},
	{0x49, 1433},
	{0x4a, 1441},
	{0x4b, 1448},
	{0x4c, 1456},
	{0x4d, 1464},
	{0x4e, 1473},
	{0x4f, 1481},
	{0x50, 1490},
	{0x51, 1498},
	{0x52, 1506},
	{0x53, 1516},
	{0x54, 1524},
	{0x55, 1533},
	{0x56, 1542},
	{0x57, 1551},
	{0x58, 1561},
	{0x59, 1570},
	{0x5a, 1579},
	{0x5b, 1589},
	{0x5c, 1598},
	{0x5d, 1609},
	{0x5e, 1618},
	{0x5f, 1628},
	{0x60, 1638},
	{0x61, 1649},
	{0x62, 1659},
	{0x63, 1670},
	{0x64, 1680},
	{0x65, 1692},
	{0x66, 1702},
	{0x67, 1713},
	{0x68, 1724},
	{0x69, 1736},
	{0x6a, 1748},
	{0x6b, 1759},
	{0x6c, 1772},
	{0x6d, 1783},
	{0x6e, 1795},
	{0x6f, 1808},
	{0x70, 1821},
	{0x71, 1833},
	{0x72, 1846},
	{0x73, 1860},
	{0x74, 1873},
	{0x75, 1886},
	{0x76, 1900},
	{0x77, 1914},
	{0x78, 1927},
	{0x79, 1942},
	{0x7a, 1956},
	{0x7b, 1971},
	{0x7c, 1986},
	{0x7d, 2001},
	{0x7e, 2016},
	{0x7f, 2032},
	{0x80, 2048},
	{0x81, 2064},
	{0x82, 2081},
	{0x83, 2097},
	{0x84, 2115},
	{0x85, 2131},
	{0x86, 2148},
	{0x87, 2167},
	{0x88, 2184},
	{0x89, 2203},
	{0x8a, 2221},
	{0x8b, 2241},
	{0x8c, 2260},
	{0x8d, 2279},
	{0x8e, 2300},
	{0x8f, 2319},
	{0x90, 2341},
	{0x91, 2361},
	{0x92, 2383},
	{0x93, 2405},
	{0x94, 2427},
	{0x95, 2450},
	{0x96, 2473},
	{0x97, 2496},
	{0x98, 2521},
	{0x99, 2545},
	{0x9a, 2570},
	{0x9b, 2596},
	{0x9c, 2621},
	{0x9d, 2648},
	{0x9e, 2675},
	{0x9f, 2702},
	{0xa0, 2731},
	{0xa1, 2760},
	{0xa2, 2788},
	{0xa3, 2819},
	{0xa4, 2850},
	{0xa5, 2880},
	{0xa6, 2912},
	{0xa7, 2945},
	{0xa8, 2979},
	{0xa9, 3014},
	{0xaa, 3048},
	{0xab, 3084},
	{0xac, 3121},
	{0xad, 3158},
	{0xae, 3197},
	{0xaf, 3236},
	{0xb0, 3277},
	{0xb1, 3319},
	{0xb2, 3361},
	{0xb3, 3405},
	{0xb4, 3449},
	{0xb5, 3495},
	{0xb6, 3542},
	{0xb7, 3591},
	{0xb8, 3641},
	{0xb9, 3693},
	{0xba, 3745},
	{0xbb, 3799},
	{0xbc, 3855},
	{0xbd, 3913},
	{0xbe, 3972},
	{0xbf, 4033},
	{0xc0, 4096},
	{0xc1, 4160},
	{0xc2, 4228},
	{0xc3, 4298},
	{0xc4, 4369},
	{0xc5, 4443},
	{0xc6, 4520},
	{0xc7, 4599},
	{0xc8, 4681},
	{0xc9, 4767},
	{0xca, 4855},
	{0xcb, 4946},
	{0xcc, 5041},
	{0xcd, 5140},
	{0xce, 5243},
	{0xcf, 5349},
	{0xd0, 5461},
	{0xd1, 5578},
	{0xd2, 5699},
	{0xd3, 5825},
	{0xd4, 5958},
	{0xd5, 6096},
	{0xd6, 6241},
	{0xd7, 6394},
	{0xd8, 6554},
	{0xd9, 6722},
	{0xda, 6899},
	{0xdb, 7085},
	{0xdc, 7282},
	{0xdd, 7489},
	{0xde, 7710},
	{0xdf, 7944},
	{0xe0, 8192},
	{0xe1, 8456},
	{0xe2, 8738},
	{0xe3, 9040},
	{0xe4, 9362},
	{0xe5, 9708},
	{0xe6, 10082},
	{0xe7, 10486},
	{0xe8, 10923},
	{0xe9, 11397},
	{0xea, 11915},
	{0xeb, 12483},
	{0xec, 13107},
	{0xed, 13797},
	{0xee, 14563},
	{0xef, 15420},
	{0xf0, 16384},
	{0xf1, 17476},
	{0xf2, 18725},
	{0xf3, 20165},
	{0xf4, 21845},
	{0xf5, 23831},
	{0xf6, 26214},
	{0xf7, 29127},
	{0xf8, 32768},
};

struct tx_isp_sensor_attribute cv2005_attr;

unsigned int cv2005_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = cv2005_again_lut;

	while(lut->gain <= cv2005_attr.again.max) {
		if(isp_gain == 0) {
			*sensor_again = lut[0].value;
			return lut[0].gain;
		} else if(isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if((lut->gain == cv2005_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->value;
				return lut->gain;
			}
		}

		lut++;
	}

	return isp_gain;
}

unsigned int cv2005_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus cv2005_mipi_15fps_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 1200,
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

struct tx_isp_dvp_bus cv2005_dvp = {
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

struct tx_isp_sensor_attribute cv2005_attr = {
	.name = "cv2005",
	.chip_id = 0x2005,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x35,
	.sensor_ctrl.alloc_again = cv2005_alloc_again,
	.sensor_ctrl.alloc_dgain = cv2005_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = cv2005_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
	.attr = &cv2005_attr,
};

/*
 * the order of the cv2005_reboot
 _sizes is [full_resolution, preview_resolution].
 */
static struct tx_isp_sensor_win_setting cv2005_win_sizes[] = {
	{
		.width          = 1920,
		.height         = 1080,
		.fps            = 15 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SRGGB10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		.regs           = NULL,
	}
};

static struct tx_isp_sensor_win_setting *wsize = &cv2005_win_sizes[0];

#if 0
static struct regval_list cv2005_stream_on_mipi[] = {
	{0x023e,0x99},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

static struct regval_list cv2005_stream_off_mipi[] = {
	{0x023e,0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};
#endif

//不修改
static int cv2005_write_array(unsigned int vinum, void *regval_list)
{
	uint32_t ret=0;
	/* uint32_t i = 1; */
	struct regval_list *vals = (struct regval_list *)regval_list;
#ifdef SENSOR_I2C_REG_8BIT
	while((uint8_t)vals->reg_num != SENSOR_REG_END)
	{
		/* if((uint8_t)vals->reg_num == SENSOR_REG_DELAY){ */
		/* 	printf("cv2005 send reg_delay:%d\n",vals->value); */
		/* 	riscv_mdelay((uint32_t)vals->value); */
		/* }else{ */
		/* printf("{0x%04x, 0x%02x}\n", vals->reg_num, vals->value); */
		ret = actual_sensor_write(vinum, vals->reg_num, vals->value);
		if(ret != 0){
			return -1;
		}
		/* } */
		vals++;
	}
#else
	while(vals->reg_num != SENSOR_REG_END)
	{
		/* if(vals->reg_num == SENSOR_REG_DELAY){ */
		/* printf("send reg_delay:%d\n",vals->value); */
		/* riscv_mdelay((uint32_t)vals->value); */
		/* }else{ */
		/* printf("{0x%04x, 0x%02x}\n", vals->reg_num, vals->value); */
		if(vals->reg_num == 0x3000){
			printf("do not stream on here\n");
			vals++;
			continue;
		}
		ret = actual_sensor_write(vinum, vals->reg_num, vals->value );
		if(ret != 0){
			return -1;
		}
		/* } */
		vals++;
	}
#endif
	return 0;
}

static int cv2005_attr_set(struct tx_isp_sensor_win_setting *wise)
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
    printf("default boot = %d , intreface = %d \n",default_boot, vi_interface);
	switch(default_boot){
		case 0:
			wsize = &cv2005_win_sizes[0];
			cv2005_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
	
			cv2005_attr.again.value = 0;
			cv2005_attr.again.max = 32768;
			cv2005_attr.again.min = 1024;
			cv2005_attr.again.apply_delay = 2;
	
			cv2005_attr.integration_time.value = 2000;
			cv2005_attr.integration_time.max = 3624 - 5;
			cv2005_attr.integration_time.min = 1;
			cv2005_attr.integration_time.apply_delay = 2;
	
			cv2005_attr.total_width = 1242;
			cv2005_attr.total_height = 3624;
	
			cv2005_attr.expo_fs = 1;
	
#ifdef SENSOR_HCG
			cv2005_attr.hcg.base_gain = ;
			cv2005_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */
	
#ifdef SENSOR_WDR_2_FRAME
			cv2005_attr.again_short.value = ;
			cv2005_attr.again_short.max = ;
			cv2005_attr.again_short.min = ;
			cv2005_attr.again_short.apply_delay = ;
	
			cv2005_attr.integration_time_short.value = ;
			cv2005_attr.integration_time_short.max = ;
			cv2005_attr.integration_time_short.min = ;
			cv2005_attr.integration_time_short.apply_delay = ;
	
			cv2005_attr.wdr_cache = wdr_line * cv2005_attr.total_width;
	
#ifdef SENSOR_HCG
			cv2005_attr.hcg_short.base_gain = ;
			cv2005_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */
	
			memcpy((void *)(&(cv2005_attr.mipi)), (void *)(&cv2005_mipi_15fps_linear), sizeof(cv2005_attr.mipi));
		break;
	default:
		printf("Have no this Setting Source!!!\n");
	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		cv2005_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		cv2005_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		cv2005_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		cv2005_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		cv2005_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

	cv2005_attr_set(wsize);
	return 0;
}

int cv2005_set_integration_time(int value)
{
	int ret = 0;
	int it = value;
	int shr0 = 0;
	if(it > (cv2005_attr.total_height - 1))
	{
		printf("s0 it(0x%X),total_height(0x%X)\n",it,cv2005_attr.total_height);
		it = cv2005_attr.total_height - 1;
	}
	cv2005_attr.integration_time.value = it;
	shr0 = cv2005_attr.total_height - it;
	/* printf("cv2005_set_integration_time %d\n", value); */
	ret =  actual_sensor_write(g_vinum, 0x304a, (unsigned char)((shr0 >> 16) & 0xff));
	ret += actual_sensor_write(g_vinum, 0x3049, (unsigned char)((shr0 >> 8) & 0xff));
	ret +=  actual_sensor_write(g_vinum, 0x3048, (unsigned char)(shr0 & 0xff));
	if (ret < 0) {
		printf("cv2005_write integration error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

int cv2005_set_analog_gain(int value)
{
	int ret = 0;
	int again = value;
	
	/* printf("cv2005_set_analog_gain %d\n", again); */
	ret += actual_sensor_write(g_vinum, 0x3118, (unsigned char)(again & 0xff));
	if (ret < 0) {
		printf("cv2005_write analog_gain error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

static int cv2005_set_fps(int fps)
{
	int ret = 0;
	printf("====>%s enter\n", __func__);
	return ret;
}

void sensor0_stream_on()
{
	printf("sensor 0 stream on\n");
	actual_sensor_write(g_vinum, 0x3000, 0x00);
	return;
}

void sensor0_stream_off()
{
	printf("sensor 0 stream off\n");
	actual_sensor_write(g_vinum, 0x3000, 0x01);
	return;
}

void cv2005_to_large()
{
	/* cv2005_write_array(g_vinum, cv2005_init_regs_2880_1620_30fps_mipi); */
	return;
}

void cv2005_set_deboot()
{
	g_default_boot = 4;
	sensor_attr_check(g_default_boot, 0);
	return;
}

static int cv2005_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("cv2005 init default boot:%d fps:0x%x(%dfps)\n", g_default_boot, cv2005_win_sizes[g_default_boot].fps, (cv2005_win_sizes[g_default_boot].fps>>16)/(cv2005_win_sizes[g_default_boot].fps&0xffff));

	cv2005_attr.dgain.max = 4096;
	cv2005_attr.dgain.min = 1024;

	cv2005_attr.sensor_ctrl.set_integration_time = cv2005_set_integration_time;
	cv2005_attr.sensor_ctrl.set_analog_gain = cv2005_set_analog_gain;
	cv2005_attr.sensor_ctrl.set_fps = cv2005_set_fps;

	sensor_attr_check(default_boot, vi_interface);

	sensor_common->set_intt_common = cv2005_set_integration_time;
	sensor_common->set_again_common = cv2005_set_analog_gain;
	sensor_common->array_func = cv2005_write_array;
	sensor_common->small_to_large_common = cv2005_to_large;
	sensor_common->set_deboot_common = cv2005_set_deboot;
	sensor_common->set_hvflip_common = cv2005_set_hvflip;

	return &videoin;
}
