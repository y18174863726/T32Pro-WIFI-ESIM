#include "riscv.h"
#include "sensor_common.h"
#include "tx-isp-common.h"
#include "tx-isp-core.h"
#include "riscv_sensor.h"
//#define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MIR_FLIP /**< 镜像翻转功能开关 */
uint32_t g_default_boot = 0;
static uint32_t g_vinum = 0;

/*
 * the part of driver maybe modify about different sensor and different board.
 */
struct again_lut {
	unsigned int value;
	unsigned int gain;
};

struct again_lut sc235hai_again_lut[] = {
	// cnt_gain = 220 cnt_reg = 220
	{0x20, 0},
	{0x21, 2886},
	{0x22, 5776},
	{0x23, 8494},
	{0x24, 11136},
	{0x25, 13706},
	{0x26, 16287},
	{0x27, 18723},
	{0x28, 21097},
	{0x29, 23413},
	{0x2a, 25746},
	{0x2b, 27952},
	{0x2c, 30108},
	{0x2d, 32216},
	{0x2e, 34344},
	{0x2f, 36361},
	{0x30, 38335},
	{0x31, 40269},
	{0x32, 42225},
	{0x33, 44082},
	{0x34, 45903},
	{0x35, 47689},
	{0x36, 49499},
	{0x37, 51220},
	{0x38, 52910},
	{0x39, 54570},
	{0x3a, 56253},
	{0x3b, 57856},
	{0x3c, 59433},
	{0x3d, 60983},
	{0x3e, 62557},
	{0x3f, 64058},
	{0x120, 65535},
	{0x121, 68467},
	{0x122, 71266},
	{0x123, 74029},
	{0x124, 76671},
	{0x125, 79281},
	{0x126, 81782},
	{0x127, 84258},
	{0x128, 86632},
	{0x129, 88985},
	{0x12a, 91245},
	{0x12b, 93487},
	{0x12c, 95643},
	{0x12d, 97785},
	{0x12e, 99846},
	{0x12f, 101896},
	{0x130, 103870},
	{0x131, 105835},
	{0x132, 107730},
	{0x133, 109617},
	{0x134, 111438},
	{0x135, 113253},
	{0x136, 115006},
	{0x137, 116755},
	{0x138, 118445},
	{0x139, 120131},
	{0x13a, 121762},
	{0x13b, 123391},
	{0x8020, 123698},
	{0x8021, 126617},
	{0x8022, 129424},
	{0x8023, 132174},
	{0x8024, 134846},
	{0x8025, 137422},
	{0x8026, 139952},
	{0x8027, 142394},
	{0x8028, 144796},
	{0x8029, 147138},
	{0x802a, 149404},
	{0x802b, 151636},
	{0x802c, 153817},
	{0x802d, 155930},
	{0x802e, 158015},
	{0x802f, 160037},
	{0x8030, 162034},
	{0x8031, 163990},
	{0x8032, 165889},
	{0x8033, 167768},
	{0x8034, 169610},
	{0x8035, 171401},
	{0x8036, 173174},
	{0x8037, 174899},
	{0x8038, 176608},
	{0x8039, 178287},
	{0x803a, 179923},
	{0x803b, 181544},
	{0x803c, 183138},
	{0x803d, 184693},
	{0x803e, 186235},
	{0x803f, 187740},
	{0x8120, 189233},
	{0x8121, 192140},
	{0x8122, 194971},
	{0x8123, 197709},
	{0x8124, 200370},
	{0x8125, 202957},
	{0x8126, 205487},
	{0x8127, 207940},
	{0x8128, 210331},
	{0x8129, 212663},
	{0x812a, 214949},
	{0x812b, 217171},
	{0x812c, 219342},
	{0x812d, 221465},
	{0x812e, 223550},
	{0x812f, 225581},
	{0x8130, 227569},
	{0x8131, 229516},
	{0x8132, 231433},
	{0x8133, 233303},
	{0x8134, 235137},
	{0x8135, 236936},
	{0x8136, 238709},
	{0x8137, 240442},
	{0x8138, 242143},
	{0x8139, 243815},
	{0x813a, 245465},
	{0x813b, 247079},
	{0x813c, 248667},
	{0x813d, 250228},
	{0x813e, 251770},
	{0x813f, 253281},
	{0x8320, 254768},
	{0x8321, 257681},
	{0x8322, 260500},
	{0x8323, 263244},
	{0x8324, 265905},
	{0x8325, 268498},
	{0x8326, 271016},
	{0x8327, 273475},
	{0x8328, 275866},
	{0x8329, 278203},
	{0x832a, 280479},
	{0x832b, 282706},
	{0x832c, 284877},
	{0x832d, 287004},
	{0x832e, 289080},
	{0x832f, 291116},
	{0x8330, 293104},
	{0x8331, 295056},
	{0x8332, 296964},
	{0x8333, 298838},
	{0x8334, 300672},
	{0x8335, 302475},
	{0x8336, 304240},
	{0x8337, 305977},
	{0x8338, 307678},
	{0x8339, 309354},
	{0x833a, 310996},
	{0x833b, 312614},
	{0x833c, 314202},
	{0x833d, 315766},
	{0x833e, 317302},
	{0x833f, 318816},
	{0x8720, 320303},
	{0x8721, 323213},
	{0x8722, 326035},
	{0x8723, 328776},
	{0x8724, 331440},
	{0x8725, 334030},
	{0x8726, 336551},
	{0x8727, 339007},
	{0x8728, 341401},
	{0x8729, 343736},
	{0x872a, 346014},
	{0x872b, 348239},
	{0x872c, 350412},
	{0x872d, 352537},
	{0x872e, 354615},
	{0x872f, 356648},
	{0x8730, 358639},
	{0x8731, 360588},
	{0x8732, 362499},
	{0x8733, 364371},
	{0x8734, 366207},
	{0x8735, 368008},
	{0x8736, 369775},
	{0x8737, 371510},
	{0x8738, 373213},
	{0x8739, 374887},
	{0x873a, 376531},
	{0x873b, 378147},
	{0x873c, 379737},
	{0x873d, 381299},
	{0x873e, 382837},
	{0x873f, 384350},
	{0x8f20, 385838},
	{0x8f21, 388748},
	{0x8f22, 391570},
	{0x8f23, 394311},
	{0x8f24, 396975},
	{0x8f25, 399565},
	{0x8f26, 402086},
	{0x8f27, 404542},
	{0x8f28, 406936},
	{0x8f29, 409271},
	{0x8f2a, 411549},
	{0x8f2b, 413774},
	{0x8f2c, 415947},
	{0x8f2d, 418072},
	{0x8f2e, 420150},
	{0x8f2f, 422183},
	{0x8f30, 424174},
	{0x8f31, 426123},
	{0x8f32, 428034},
	{0x8f33, 429906},
	{0x8f34, 431742},
	{0x8f35, 433543},
	{0x8f36, 435310},
	{0x8f37, 437045},
	{0x8f38, 438748},
	{0x8f39, 440422},
	{0x8f3a, 442066},
	{0x8f3b, 443682},
	{0x8f3c, 445272},
	{0x8f3d, 446834},
	{0x8f3e, 448372},
	{0x8f3f, 449885},
};


struct tx_isp_sensor_attribute sc235hai_attr;
unsigned int sc235hai_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = sc235hai_again_lut;
	while (lut->gain <= sc235hai_attr.again.max) {
		if (isp_gain == 0) {
			*sensor_again = lut[0].value;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == sc235hai_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->value;
				return lut->gain;
			}
		}

		lut++;
	}

	return isp_gain;
}

unsigned int sc235hai_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

int sc235hai_set_integration_time(int value);
int sc235hai_set_analog_gain(int value);

struct tx_isp_mipi_bus sc235hai_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 743,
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

struct tx_isp_dvp_bus sc235hai_dvp = {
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

struct tx_isp_sensor_attribute sc235hai_attr = {
	.name = "sc235hai",
	.chip_id = 0xcb6a,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x30,
	.sensor_ctrl.alloc_again = sc235hai_alloc_again,
	.sensor_ctrl.alloc_dgain = sc235hai_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = sc235hai_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
	.attr = &sc235hai_attr,
};

//不修改
static int sc235hai_write(unsigned int vinum, uint16_t reg, uint16_t val)
{
	return actual_sensor_write(vinum, reg, val);
}

static int sc235hai_read(unsigned int vinum, uint16_t reg, unsigned char *val)
{
	int ret = actual_sensor_read(vinum, reg);

	if (ret < 0)
		return ret;
	*val = ret & 0xff;
	return 0;
}

int sc235hai_set_integration_time(int value)
{
	int ret = ISP_SUCCESS;

	value = value << 1;
	ret += sc235hai_write(g_vinum,  0x3e00, (unsigned char)((value >> 12) & 0xf));
	ret += sc235hai_write(g_vinum,  0x3e01, (unsigned char)((value >> 4) & 0xff));
	ret += sc235hai_write(g_vinum,  0x3e02, (unsigned char)((value & 0xf) << 4));


	printf("sc235hai_set_integration_time %d\n", value);
	return 0;
}

int sc235hai_set_analog_gain(int value)
{
	int ret = ISP_SUCCESS;
	ret += sc235hai_write(g_vinum,0x3e08, (unsigned char)((value >> 8) & 0xff));
	ret += sc235hai_write(g_vinum,0x3e09, (unsigned char)(value & 0xff));

	printf("sc235hai_set_analog_gain %d\n", value);
	return ret;
}

static struct tx_isp_sensor_win_setting sc235hai_win_sizes[] = {
	{
		.width          = 1920,
		.height         = 1080,
		.fps            = 15 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		.regs           = NULL,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &sc235hai_win_sizes[0];

#define SENSOR_REG_DELAY    0xfffe
#define SENSOR_REG_END      0xffff
//不修改
static int sc235hai_write_array(unsigned int vinum, void *regval_list)
{
	uint32_t ret=0;
	uint32_t i = 1;
	struct regval_list *vals = (struct regval_list *)regval_list;

	while(vals->reg_num != SENSOR_REG_END)
	{
		if(vals->reg_num == SENSOR_REG_DELAY){
			printf("send reg_delay:%d\n",vals->value);
			riscv_mdelay((uint32_t)vals->value);
		}else if(vals->reg_num == 0x0100){
			printf("do not stream on here\n");
			vals++;
			continue;
		}else{
			//printf("send regnum[%d]:0x%x regval:0x%x\n",i++,vals->reg_num,vals->value); 
			ret = sc235hai_write(g_vinum,vals->reg_num, vals->value );
			if(ret != 0){
				return -1;
			}
		}
		vals++;
	}
	return 0;
}

static int sc235hai_attr_set(struct tx_isp_sensor_win_setting *wise)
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

	switch(default_boot){
	case 0:
		wsize = &sc235hai_win_sizes[0];
		sc235hai_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		sc235hai_attr.again.value = 65536;
		sc235hai_attr.again.max = 449885;
		sc235hai_attr.again.min = 0;
		sc235hai_attr.again.apply_delay = 2;

		sc235hai_attr.integration_time.value = 4500 - 6;
		sc235hai_attr.integration_time.max = 4500 - 6;
		sc235hai_attr.integration_time.min = 2;
		sc235hai_attr.integration_time.apply_delay = 2;

		sc235hai_attr.total_width = 2200;
		sc235hai_attr.total_height = 4500;

		sc235hai_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		sc235hai_attr.hcg.base_gain = ;
		sc235hai_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		sc235hai_attr.again_short.value = ;
		sc235hai_attr.again_short.max = ;
		sc235hai_attr.again_short.min = ;
		sc235hai_attr.again_short.apply_delay = ;

		sc235hai_attr.integration_time_short.value = ;
		sc235hai_attr.integration_time_short.max = ;
		sc235hai_attr.integration_time_short.min = ;
		sc235hai_attr.integration_time_short.apply_delay = ;

		sc235hai_attr.wdr_cache = wdr_line * sc235hai_attr.total_width;

#ifdef SENSOR_HCG
		sc235hai_attr.hcg_short.base_gain = ;
		sc235hai_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(sc235hai_attr.mipi)), (void *)(&sc235hai_mipi_linear), sizeof(sc235hai_attr.mipi));
		break;
	default:
		printf("Have no this Setting Source!!!\n");

	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		sc235hai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc235hai_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		sc235hai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc235hai_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		sc235hai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

	sc235hai_attr_set(wsize);
	return 0;
}

static int sc235hai_set_fps(int fps)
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
		sclk = 2200 * 1200 * 30;  /**< HTS * VTS * FPS */
		max_fps = 30;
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


	vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

       actual_sensor_write(g_vinum, 0x320f, (unsigned char) (vts & 0xff));
       actual_sensor_write(g_vinum, 0x320e, (unsigned char) (vts >> 8));

	if (0 != ret) {
		return ret;
	}

	/* sensor->video.fps = fps; */
	videoin.fps.value = fps;

	sc235hai_attr.total_height = vts;
	sc235hai_attr.integration_time.max = vts - 6;

	return ret;
}

void sc235hai_stream_on()
{
	printf("sensor 0 stream on\n");
	actual_sensor_write(g_vinum, 0x0100, 0x01);
	return;
}

void sc235hai_stream_off()
{
	printf("sensor 0 stream off\n");
	actual_sensor_write(g_vinum, 0x0100, 0x00);
	return;
}

void sc235hai_to_large()
{
	//sc4336p_write_array(g_vinum, sc4336p_init_regs_2560_1440_30fps_mipi_fast);
	return;
}

void sc235hai_set_deboot()
{
	g_default_boot = 3;
	sensor_attr_check(g_default_boot, 0);
	return;
}

static int sc235hai_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
#ifdef SENSOR_MIR_FLIP
	struct tx_isp_video_in *video = g_ispcore->vin[vinum];
	int ret = ISP_SUCCESS;
	unsigned int mbus_code = wsize->mbus_code;
	unsigned char val = 0;

	par->drop_frame = 0;
	par->reset = 0;

	/* 2'b01:mirror,2'b10:filp */
	ret = sc235hai_read(vinum, 0x3221, &val);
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
	ret += sc235hai_write(vinum, 0x3221, val);

	/* Sensor翻转时要确认Bayer阵列是否跟着变化；本Sensor只翻转寄存器，不需要切Bayer格式。 */
	video->hvflip_mode = par->hvflip;
	if (ret == ISP_SUCCESS) {
		video->mbus.code = mbus_code;
		video->mbus_change = 0;
	}

	return ret;
#else
	return -1;
#endif /* SENSOR_MIR_FLIP */
}
struct tx_isp_video_in *init_sensor0(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("sc235hai init default boot:%d\n", g_default_boot);
	sc235hai_attr.dgain.min = 1024;
	sc235hai_attr.dgain.max = 4096;

	sc235hai_attr.sensor_ctrl.set_integration_time = sc235hai_set_integration_time;
	sc235hai_attr.sensor_ctrl.set_analog_gain = sc235hai_set_analog_gain;
	sc235hai_attr.sensor_ctrl.set_fps = sc235hai_set_fps;

	sensor_attr_check(g_default_boot, vi_interface);
	//cbus type mipi clk相关参数
	/* sensor_attr_set(); */
	//copy sensor参数和函数指针
	/* sensor_param_set(); */
	sensor_common->set_intt_common = sc235hai_set_integration_time;
	sensor_common->set_again_common = sc235hai_set_analog_gain;
	/* printf("write array func 0x%x\n", (uint32_t)sc235hai_write_array); */
	sensor_common->array_func = sc235hai_write_array;
	sensor_common->small_to_large_common = sc235hai_to_large;
	sensor_common->set_deboot_common = sc235hai_set_deboot;
	sensor_common->sensor_stream_on = sc235hai_stream_on;
	sensor_common->sensor_stream_off = sc235hai_stream_off;
	sensor_common->set_hvflip_common = sc235hai_set_hvflip;

	return &videoin;
}
