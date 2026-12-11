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
	{0x00, 0},
	{0x01, 377},
	{0x02, 753},
	{0x03, 1127},
	{0x04, 1500},
	{0x05, 1872},
	{0x06, 2242},
	{0x07, 2610},
	{0x08, 2978},
	{0x09, 3343},
	{0x0a, 3799},
	{0x0b, 4161},
	{0x0c, 4522},
	{0x0f, 4882},
	{0x0d, 5330},
	{0x0e, 5687},
	{0x10, 6131},
	{0x11, 6485},
	{0x12, 6925},
	{0x13, 7276},
	{0x14, 7713},
	{0x15, 8061},
	{0x16, 8494},
	{0x17, 8925},
	{0x18, 9268},
	{0x19, 9696},
	{0x1a, 10122},
	{0x1b, 10546},
	{0x1c, 10967},
	{0x1d, 11388},
	{0x1e, 11806},
	{0x1f, 12222},
	{0x20, 12637},
	{0x21, 13049},
	{0x22, 13460},
	{0x23, 13869},
	{0x24, 14358},
	{0x25, 14763},
	{0x26, 15167},
	{0x27, 15649},
	{0x28, 16048},
	{0x29, 16526},
	{0x2a, 16922},
	{0x2b, 17395},
	{0x2c, 17866},
	{0x2d, 18256},
	{0x2e, 18723},
	{0x2f, 19187},
	{0x30, 19649},
	{0x31, 20109},
	{0x32, 20566},
	{0x33, 21022},
	{0x34, 21475},
	{0x35, 21926},
	{0x36, 22375},
	{0x37, 22896},
	{0x38, 23340},
	{0x39, 23782},
	{0x3a, 24295},
	{0x3b, 24733},
	{0x3c, 25241},
	{0x3d, 25746},
	{0x3e, 26249},
	{0x3f, 26678},
	{0x40, 27176},
	{0x41, 27671},
	{0x42, 28164},
	{0x43, 28654},
	{0x44, 29211},
	{0x45, 29695},
	{0x46, 30178},
	{0x47, 30726},
	{0x48, 31203},
	{0x49, 31745},
	{0x4a, 32284},
	{0x4b, 32753},
	{0x4c, 33287},
	{0x4d, 33817},
	{0x4e, 34345},
	{0x4f, 34869},
	{0x50, 35456},
	{0x51, 35974},
	{0x52, 36490},
	{0x53, 37066},
	{0x54, 37576},
	{0x55, 38146},
	{0x56, 38713},
	{0x57, 39276},
	{0x58, 39836},
	{0x59, 40393},
	{0x5a, 40947},
	{0x5b, 41558},
	{0x5c, 42104},
	{0x5d, 42708},
	{0x5e, 43248},
	{0x5f, 43845},
	{0x60, 44438},
	{0x61, 45027},
	{0x62, 45612},
	{0x63, 46252},
	{0x64, 46830},
	{0x65, 47462},
	{0x66, 48032},
	{0x67, 48656},
	{0x68, 49276},
	{0x69, 49891},
	{0x6a, 50558},
	{0x6b, 51165},
	{0x6c, 51824},
	{0x6d, 52423},
	{0x6e, 53072},
	{0x6f, 53771},
	{0x70, 54411},
	{0x71, 55047},
	{0x72, 55731},
	{0x73, 56411},
	{0x74, 57085},
	{0x75, 57755},
	{0x76, 58420},
	{0x77, 59130},
	{0x78, 59786},
	{0x79, 60487},
	{0x7a, 61182},
	{0x7b, 61922},
	{0x7c, 62607},
	{0x7d, 63335},
	{0x7e, 64059},
	{0x7f, 64776},
	{0x80, 65536},
	{0x81, 66289},
	{0x82, 67036},
	{0x83, 67778},
	{0x84, 68559},
	{0x85, 69289},
	{0x86, 70058},
	{0x87, 70866},
	{0x88, 71623},
	{0x89, 72417},
	{0x8a, 73205},
	{0x8b, 74030},
	{0x8c, 74847},
	{0x8d, 75658},
	{0x8e, 76503},
	{0x8f, 77300},
	{0x90, 78173},
	{0x91, 78996},
	{0x92, 79853},
	{0x93, 80743},
	{0x94, 81584},
	{0x95, 82498},
	{0x96, 83363},
	{0x97, 84259},
	{0x98, 85185},
	{0x99, 86064},
	{0x9a, 87011},
	{0x9b, 87948},
	{0x9c, 88876},
	{0x9d, 89831},
	{0x9e, 90777},
	{0x9f, 91749},
	{0xa0, 92747},
	{0xa1, 93735},
	{0xa2, 94712},
	{0xa3, 95748},
	{0xa4, 96773},
	{0xa5, 97786},
	{0xa6, 98823},
	{0xa7, 99881},
	{0xa8, 100959},
	{0xa9, 102058},
	{0xaa, 103144},
	{0xab, 104249},
	{0xac, 105372},
	{0xad, 106483},
	{0xae, 107640},
	{0xaf, 108784},
	{0xb0, 109974},
	{0xb1, 111177},
	{0xb2, 112366},
	{0xb3, 113597},
	{0xb4, 114812},
	{0xb5, 116066},
	{0xb6, 117332},
	{0xb7, 118635},
	{0xb8, 119947},
	{0xb9, 121267},
	{0xba, 122595},
	{0xbb, 123956},
	{0xbc, 125347},
	{0xbd, 126743},
	{0xbe, 128167},
	{0xbf, 129595},
	{0xc0, 131072},
	{0xc1, 132549},
	{0xc2, 134073},
	{0xc3, 135617},
	{0xc4, 137181},
	{0xc5, 138763},
	{0xc6, 140383},
	{0xc7, 142018},
	{0xc8, 143688},
	{0xc9, 145410},
	{0xca, 147140},
	{0xcb, 148899},
	{0xcc, 150702},
	{0xcd, 152547},
	{0xce, 154412},
	{0xcf, 156313},
	{0xd0, 158265},
	{0xd1, 160265},
	{0xd2, 162292},
	{0xd3, 164375},
	{0xd4, 166495},
	{0xd5, 168664},
	{0xd6, 170893},
	{0xd7, 173176},
	{0xd8, 175510},
	{0xd9, 177902},
	{0xda, 180362},
	{0xdb, 182882},
	{0xdc, 185470},
	{0xdd, 188131},
	{0xde, 190870},
	{0xdf, 193703},
	{0xe0, 196608},
	{0xe1, 199609},
	{0xe2, 202706},
	{0xe3, 205919},
	{0xe4, 209234},
	{0xe5, 212666},
	{0xe6, 216238},
	{0xe7, 219948},
	{0xe8, 223810},
	{0xe9, 227828},
	{0xea, 232031},
	{0xeb, 236429},
	{0xec, 241046},
	{0xed, 245898},
	{0xee, 251006},
	{0xef, 256413},
	{0xf0, 262144},
	{0xf1, 268247},
	{0xf2, 274770},
	{0xf3, 281774},
	{0xf4, 289342},
	{0xf5, 297571},
	{0xf6, 306582},
	{0xf7, 316542},
	{0xf8, 327680},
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
			cv2005_attr.again.max = 327680;
			cv2005_attr.again.min = 0;
			cv2005_attr.again.apply_delay = 2;
	
			cv2005_attr.integration_time.value = 2000;
			cv2005_attr.integration_time.max = 3624 - 5;
			cv2005_attr.integration_time.min = 1;
			cv2005_attr.integration_time.apply_delay = 2;
	
			cv2005_attr.total_width = 1104;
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

struct tx_isp_video_in *init_sensor0(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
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
