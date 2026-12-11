#include "riscv.h"
#include "sensor_common.h"
#include "riscv_sensor.h"
#include "tx-isp-common.h"
#include "tx-isp-core.h"

//#define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MIR_FLIP /**< 镜像翻转功能开关 */
static uint32_t g_default_boot = 1;
static uint32_t g_vinum = 1;

//#define SENSOR_I2C_REG_8BIT   /**< 选择Sensor寄存器地址位宽(8bit/16bit) */

#ifndef SENSOR_I2C_REG_8BIT
#define SENSOR_I2C_REG_16BIT
#endif /* SENSOR_I2C_REG_8BIT */
#ifdef SENSOR_I2C_REG_8BIT
#define SENSOR_REG_END    0xffff
#define SENSOR_REG_DELAY  0xfffe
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

struct again_lut ov9732s1_again_lut[] = {
	{0x0010, 0},
	{0x0011, 5732},
	{0x0012, 11136},
	{0x0013, 16248},
	{0x0014, 21098},
	{0x0015, 25711},
	{0x0016, 30109},
	{0x0017, 34312},
	{0x0018, 38336},
	{0x0019, 42196},
	{0x001a, 45904},
	{0x001b, 49472},
	{0x001c, 52911},
	{0x001d, 56229},
	{0x001e, 59434},
	{0x001f, 62534},
	{0x0020, 65536},
	{0x0022, 71268},
	{0x0024, 76672},
	{0x0026, 81784},
	{0x0028, 86634},
	{0x002a, 91247},
	{0x002c, 95645},
	{0x002e, 99848},
	{0x0030, 103872},
	{0x0032, 107732},
	{0x0034, 111440},
	{0x0036, 115008},
	{0x0038, 118447},
	{0x003a, 121765},
	{0x003c, 124970},
	{0x003e, 128070},
	{0x0040, 131072},
	{0x0044, 136804},
	{0x0048, 142208},
	{0x004c, 147320},
	{0x0050, 152170},
	{0x0054, 156783},
	{0x0058, 161181},
	{0x005c, 165384},
	{0x0060, 169408},
	{0x0064, 173268},
	{0x0068, 176976},
	{0x006c, 180544},
	{0x0070, 183983},
	{0x0074, 187301},
	{0x0078, 190506},
	{0x007c, 193606},
	{0x0080, 196608},
	{0x0088, 202340},
	{0x0090, 207744},
	{0x0098, 212856},
	{0x00a0, 217706},
	{0x00a8, 222319},
	{0x00b0, 226717},
	{0x00b8, 230920},
	{0x00c0, 234944},
	{0x00c8, 238804},
	{0x00d0, 242512},
	{0x00d8, 246080},
	{0x00e0, 249519},
	{0x00e8, 252837},
	{0x00f0, 256042},
	{0x00f8, 259142},
};

struct tx_isp_sensor_attribute ov9732s1_attr;
unsigned int ov9732s1_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = ov9732s1_again_lut;
	while (lut->gain <= ov9732s1_attr.again.max) {
		if (isp_gain == 0) {
			*sensor_again = lut[0].value;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == ov9732s1_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->value;
				return lut->gain;
			}
		}

		lut++;
	}

	return isp_gain;
}

unsigned int ov9732s1_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

int ov9732s1_set_integration_time(int value);
struct tx_isp_mipi_bus ov9732s1_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 360,
	.lans = 1,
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

struct tx_isp_dvp_bus ov9732s1_dvp = {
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

struct tx_isp_sensor_attribute ov9732s1_attr = {
	.name = "ov9732s1",
	.chip_id = 0x530641,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x36,
	.sensor_ctrl.alloc_again = ov9732s1_alloc_again,
	.sensor_ctrl.alloc_dgain = ov9732s1_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = ov9732s1_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
	.attr = &ov9732s1_attr,
};

static struct tx_isp_sensor_win_setting ov9732s1_win_sizes[] = {
	{
		.width          = 1280,
		.height         = 720,
		.fps            = 15 << 16 | 1,
		/* .fps            = 30 << 16 | 1, */
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		.regs           = NULL,
	},
	{
		.width			= 640,
		.height			= 360,
		/* .fps			= 40 << 16 | 1, */
		.fps			= 60 << 16 | 1,
		.mbus_code		= TISP_VI_FMT_SBGGR10_1X10,
		.colorspace		= TISP_COLORSPACE_SRGB,
		/* .regs			= ov9732s1_init_regs_640_360_60fps_mipi, */
		.regs           = NULL,
	},
    {
        .width			= 1280,
        .height			= 720,
        .fps			= 15 << 16 | 1,
        .mbus_code		= TISP_VI_FMT_SBGGR10_1X10,
        .colorspace		= TISP_COLORSPACE_SRGB,
        /* .regs			= ov9732s1_init_regs_1280_720_30fps_mipi_slave, */
		.regs           = NULL,
    },
};

static struct tx_isp_sensor_win_setting *wsize = &ov9732s1_win_sizes[0];

static struct regval_list ov9732s1_stream_on_mipi[] = {
	{0x0100, 0x01},
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list ov9732s1_stream_off_mipi[] = {
	{0x0100, 0x00},
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

//不修改
static int ov9732s1_write_array(unsigned int vinum, void *reglist)
{
	uint32_t ret=0;
	struct regval_list *vals = (struct regval_list *)reglist;
#ifdef SENSOR_I2C_REG_8BIT
	while(vals->reg_num != SENSOR_REG_END)
	{
		if(vals->reg_num == SENSOR_REG_DELAY){
			printf("send reg_delay:%d\n",vals->value);
			riscv_mdelay((uint32_t)vals->value);
		}else{
			/* printf("{0x%02x, 0x%02x}\n",(uint8_t)vals->reg_num,(uint8_t)vals->value); */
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
			/* printf("{0x%02x, 0x%02x}\n",(uint8_t)vals->reg_num,(uint8_t)vals->value); */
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

static int ov9732s1_attr_set(struct tx_isp_sensor_win_setting *wise)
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
		wsize = &ov9732s1_win_sizes[0];
		ov9732s1_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		ov9732s1_attr.again.value = -1;
		ov9732s1_attr.again.max = 259142;
		ov9732s1_attr.again.min = 0;
		ov9732s1_attr.again.apply_delay = 2;

		ov9732s1_attr.integration_time.value = -1;
		ov9732s1_attr.integration_time.min = 2;
		ov9732s1_attr.integration_time.apply_delay = 2;

		ov9732s1_attr.total_width = 1478;
		ov9732s1_attr.total_height = 1620; //15fps
		/* ov9732s1_attr.total_height = 810; //30fps */

		ov9732s1_attr.integration_time.max = ov9732s1_attr.total_height - 8;

		ov9732s1_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		ov9732s1_attr.hcg.base_gain = ;
		ov9732s1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		ov9732s1_attr.again_short.value = ;
		ov9732s1_attr.again_short.max = ;
		ov9732s1_attr.again_short.min = ;
		ov9732s1_attr.again_short.apply_delay = ;

		ov9732s1_attr.integration_time_short.value = ;
		ov9732s1_attr.integration_time_short.max = ;
		ov9732s1_attr.integration_time_short.min = ;
		ov9732s1_attr.integration_time_short.apply_delay = ;

		ov9732s1_attr.wdr_cache = wdr_line * ov9732s1_attr.total_width;

#ifdef SENSOR_HCG
		ov9732s1_attr.hcg_short.base_gain = ;
		ov9732s1_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(ov9732s1_attr.mipi)), (void *)(&ov9732s1_mipi_linear), sizeof(ov9732s1_attr.mipi));
		break;
	case 1:
		wsize = &ov9732s1_win_sizes[1];
		ov9732s1_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		ov9732s1_attr.again.value = 0;
		ov9732s1_attr.again.max = 259142;
		ov9732s1_attr.again.min = 0;
		ov9732s1_attr.again.apply_delay = 2;

		ov9732s1_attr.integration_time.value = 0x7b6;
		ov9732s1_attr.integration_time.min = 2;
		ov9732s1_attr.integration_time.apply_delay = 2;

		ov9732s1_attr.total_width = 1500;
		/* ov9732s1_attr.total_height = 609;//40fps */
		ov9732s1_attr.total_height = 406;//60fps
		ov9732s1_attr.integration_time.max = ov9732s1_attr.total_height - 8;

		ov9732s1_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		ov9732s1_attr.hcg.base_gain = ;
		ov9732s1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		ov9732s1_attr.again_short.value = ;
		ov9732s1_attr.again_short.max = ;
		ov9732s1_attr.again_short.min = ;
		ov9732s1_attr.again_short.apply_delay = ;

		ov9732s1_attr.integration_time_short.value = ;
		ov9732s1_attr.integration_time_short.max = ;
		ov9732s1_attr.integration_time_short.min = ;
		ov9732s1_attr.integration_time_short.apply_delay = ;

		ov9732s1_attr.wdr_cache = wdr_line * ov9732s1_attr.total_width;

#ifdef SENSOR_HCG
		ov9732s1_attr.hcg_short.base_gain = ;
		ov9732s1_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(ov9732s1_attr.mipi)), (void *)(&ov9732s1_mipi_linear), sizeof(ov9732s1_attr.mipi));
		ov9732s1_attr.mipi.image_twidth = 640;
		ov9732s1_attr.mipi.image_theight = 360;
		break;
    case 2:
        wsize = &ov9732s1_win_sizes[2];
        ov9732s1_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        ov9732s1_attr.again.value = 0;
        ov9732s1_attr.again.max = 259142;
        ov9732s1_attr.again.min = 0;
        ov9732s1_attr.again.apply_delay = 2;

        ov9732s1_attr.integration_time.value = 0x7b6;
        ov9732s1_attr.integration_time.max = 1620 - 8;
        ov9732s1_attr.integration_time.min = 2;
        ov9732s1_attr.integration_time.apply_delay = 2;

        ov9732s1_attr.total_width = 1478;
        ov9732s1_attr.total_height = 1620;

        ov9732s1_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
        ov9732s1_attr.hcg.base_gain = ;
        ov9732s1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
        ov9732s1_attr.again_short.value = ;
        ov9732s1_attr.again_short.max = ;
        ov9732s1_attr.again_short.min = ;
        ov9732s1_attr.again_short.apply_delay = ;

        ov9732s1_attr.integration_time_short.value = ;
        ov9732s1_attr.integration_time_short.max = ;
        ov9732s1_attr.integration_time_short.min = ;
        ov9732s1_attr.integration_time_short.apply_delay = ;

        ov9732s1_attr.wdr_cache = wdr_line * ov9732s1_attr.total_width;

#ifdef SENSOR_HCG
        ov9732s1_attr.hcg_short.base_gain = ;
        ov9732s1_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

        memcpy((void *)(&(ov9732s1_attr.mipi)), (void *)(&ov9732s1_mipi_linear), sizeof(ov9732s1_attr.mipi));
        break;
	default:
		printf("Have no this Setting Source!!!\n");

	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		ov9732s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		ov9732s1_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		ov9732s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		ov9732s1_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		ov9732s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

	ov9732s1_attr_set(wsize);
	return 0;
}

int ov9732s1_set_integration_time(int value)
{
	int ret = 0;
	int it = value;
	ret += actual_sensor_write(g_vinum,0x3500, (unsigned char)((it >> 12) & 0x0f));
	ret += actual_sensor_write(g_vinum,0x3501, (unsigned char)((it >> 4) & 0xff));
	ret += actual_sensor_write(g_vinum,0x3502, (unsigned char)((it & 0x0f) << 4));
	if (ret < 0) {
		printf("ov9732s1_write error  %d\n" ,__LINE__ );
		return ret;
	}

	printf("ov9732s1_set_integration_time %d 3500:0x%x 3501:0x%x 3502:0x%x\n", it,
		   (unsigned char)((it >> 12) & 0x0f), (unsigned char)((it >> 4) & 0xff), (unsigned char)(it & 0x0f) << 4);
	return 0;
}

int ov9732s1_set_analog_gain(int value)
{
	int ret = 0;
	ret += actual_sensor_write(g_vinum,0x350a, (unsigned char)((value >> 8) & 0x03));
	ret += actual_sensor_write(g_vinum,0x350b, (unsigned char)(value & 0xff));

	//int i3e08 = actual_sensor_read(g_vinum, 0x3e08);
	//int i3e09 = actual_sensor_read(g_vinum, 0x3e09);

	printf("ov9732s1_set_analog_gain 0x%x 350a:0x%x 350b:0x%x\n", value, (unsigned char)((value >> 8) & 0x03), (unsigned char)(value & 0xff));
	return ret;
}

static int ov9732s1_set_fps(int fps)
{
	printf("====>%s enter\n", __func__);
	//return 0;
	unsigned int sclk = 0;
	unsigned int hts = 0;
	unsigned int vts = 0;
	unsigned char val = 0;
	unsigned int newformat = 0; //the format is 24.8
	unsigned int max_fps = 0;
	int ret = ISP_SUCCESS;

	switch (g_default_boot) {
	case 0:
		sclk = 1478 * 810 * 30;  /**< HTS * VTS * FPS */
		max_fps = 30;
		break;
	case 1:
		sclk = 1500 * 406 * 60;  /**< HTS * VTS * FPS */
		max_fps = 60;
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

	actual_sensor_write(g_vinum, 0xfd, (unsigned char)(0x01));

	val = 0;
	val = actual_sensor_read(g_vinum, 0x380c);
	hts = val << 8;
	val = actual_sensor_read(g_vinum, 0x380d);
	hts |= val;
	if (0 != ret) {
		printf("err: ov9732s1 read err\n");
		return ret;
	}

	vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

	actual_sensor_write(g_vinum, 0x380f, (unsigned char) (vts & 0xff));
	actual_sensor_write(g_vinum, 0x380e, (unsigned char) (vts >> 8));
	if (0 != ret) {
		printf("err: ov9732s1_write err\n");
		return ret;
	}

	videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
	/* Linear mode */
	ov9732s1_attr.total_height = vts;
	ov9732s1_attr.integration_time.max = vts - 4;
#else
	/* WDR mode */
	ov9732s1_attr.total_height = vts;
	ov9732s1_attr.integration_time.max = vts - xx;
	ov9732s1_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

	return ret;
}

void ov9732s1_stream_on()
{
	ov9732s1_write_array(g_vinum, ov9732s1_stream_on_mipi);
	return;
}

void ov9732s1_stream_off()
{
	ov9732s1_write_array(g_vinum, ov9732s1_stream_off_mipi);
	return;
}

static struct regval_list ov9732s1_init_regs_1280_720_30fps_mipi_slave[] = {
#if 0
    {0x0103, 0x01},
    {0x0100, 0x00},
    {0x3001, 0x00},
    {0x3002, 0x00},
    {0x3007, 0x1f},
    {0x3008, 0xff},
    {0x3009, 0x02},
    {0x3010, 0x00},
    {0x3011, 0x08},
    {0x3014, 0x22},
    {0x301e, 0x15},
    {0x3030, 0x19},
    {0x3080, 0x02},
    {0x3081, 0x3e},
    {0x3082, 0x04},
    {0x3083, 0x00},
    {0x3084, 0x02},
    {0x3085, 0x01},
    {0x3086, 0x01},
    {0x3089, 0x01},
    {0x308a, 0x00},
    {0x3103, 0x01},
    {0x3600, 0xf6},
    {0x3601, 0x72},
    {0x3605, 0x66},
    {0x3610, 0x0c},
    {0x3611, 0x60},
    {0x3612, 0x35},
    {0x3654, 0x10},
    {0x3655, 0x77},
    {0x3656, 0x77},
    {0x3657, 0x07},
    {0x3658, 0x22},
    {0x3659, 0x22},
    {0x365a, 0x02},
    {0x3700, 0x1f},
    {0x3701, 0x10},
    {0x3702, 0x0c},
    {0x3703, 0x0b},
    {0x3704, 0x3c},
    {0x3705, 0x51},
    {0x370d, 0x20},
    {0x3710, 0x0d},
    {0x3782, 0x58},
    {0x3783, 0x60},
    {0x3784, 0x05},
    {0x3785, 0x55},
    {0x37c0, 0x07},
    {0x3800, 0x00},
    {0x3801, 0x04},
    {0x3802, 0x00},
    {0x3803, 0x04},
    {0x3804, 0x05},
    {0x3805, 0x0b},
    {0x3806, 0x02},
    {0x3807, 0xdb},
    {0x3808, 0x05},
    {0x3809, 0x00},
    {0x380a, 0x02},
    {0x380b, 0xd0},
    {0x380c, 0x05},//hts = 0x5c6 = 1478
    {0x380d, 0xc6},//
    {0x380e, 0x06},//30fps@vts=0x348=840 15fps@vts=0x690=1680
    {0x380f, 0x90},//
    {0x3810, 0x00},
    {0x3811, 0x04},
    {0x3812, 0x00},
    {0x3813, 0x04},
    {0x3816, 0x00},
    {0x3817, 0x00},
    {0x3818, 0x00},
    {0x3819, 0x04},
    {0x3820, 0x10},
    {0x3821, 0x00},
    {0x382c, 0x06},
    {0x3500, 0x00},
    {0x3501, 0x31},
    {0x3502, 0x00},
    {0x3503, 0x03},
    {0x3504, 0x00},
    {0x3505, 0x00},
    {0x3509, 0x10},
    {0x350a, 0x00},
    {0x350b, 0x40},
    {0x3d00, 0x00},
    {0x3d01, 0x00},
    {0x3d02, 0x00},
    {0x3d03, 0x00},
    {0x3d04, 0x00},
    {0x3d05, 0x00},
    {0x3d06, 0x00},
    {0x3d07, 0x00},
    {0x3d08, 0x00},
    {0x3d09, 0x00},
    {0x3d0a, 0x00},
    {0x3d0b, 0x00},
    {0x3d0c, 0x00},
    {0x3d0d, 0x00},
    {0x3d0e, 0x00},
    {0x3d0f, 0x00},
    {0x3d80, 0x00},
    {0x3d81, 0x00},
    {0x3d82, 0x38},
    {0x3d83, 0xa4},
    {0x3d84, 0x00},
    {0x3d85, 0x00},
    {0x3d86, 0x1f},
    {0x3d87, 0x03},
    {0x3d8b, 0x00},
    {0x3d8f, 0x00},
    {0x4001, 0xe0},
    {0x4004, 0x00},
    {0x4005, 0x02},
    {0x4006, 0x01},
    {0x4007, 0x40},
    {0x4009, 0x0b},
    {0x4300, 0x03},
    {0x4301, 0xff},
    {0x4304, 0x00},
    {0x4305, 0x00},
    {0x4309, 0x00},
    {0x4600, 0x00},
    {0x4601, 0x04},
    {0x4800, 0x00},
    {0x4805, 0x00},
    {0x4821, 0x50},
    {0x4823, 0x50},
    {0x4837, 0x2b},
    {0x4a00, 0x00},
    {0x4f00, 0x80},
    {0x4f01, 0x10},
    {0x4f02, 0x00},
    {0x4f03, 0x00},
    {0x4f04, 0x00},
    {0x4f05, 0x00},
    {0x4f06, 0x00},
    {0x4f07, 0x00},
    {0x4f08, 0x00},
    {0x4f09, 0x00},
    {0x5000, 0x07},
    {0x500c, 0x00},
    {0x500d, 0x00},
    {0x500e, 0x00},
    {0x500f, 0x00},
    {0x5010, 0x00},
    {0x5011, 0x00},
    {0x5012, 0x00},
    {0x5013, 0x00},
    {0x5014, 0x00},
    {0x5015, 0x00},
    {0x5016, 0x00},
    {0x5017, 0x00},
    {0x5080, 0x00},
    {0x5180, 0x01},
    {0x5181, 0x00},
    {0x5182, 0x01},
    {0x5183, 0x00},
    {0x5184, 0x01},
    {0x5185, 0x00},
    {0x5708, 0x06},
    {0x5781, 0x0e},
    {0x5783, 0x0f},
    {0x3603, 0x70},
    {0x3620, 0x1e},
    {0x400a, 0x01},
    {0x400b, 0xc0},
//    {0x0100, 0x01},
	{0x3001, 0x00},
	{0x381c, 0x25},

    {0x3824, 0x07},
    {0x3825, 0x30},

	/* {0x3816, 0x00}, */
	/* {0x3817, 0x00}, */
	/* {0x3818, 0x00}, */
	/* {0x3819, 0x01}, */
	/* {0x3001, 0x04}, */
	/* {0x3007, 0x5b}, */
    /* {SENSOR_REG_DELAY, 100},/1* END MARKER *1/ */
    {SENSOR_REG_END, 0x00},/* END MARKER */
#else
	{0x3081, 0x3e},
    {0x37c0, 0x07},
    {0x3801, 0x04},
    {0x3803, 0x04},
    {0x3805, 0x0b},
    {0x3807, 0xdb},
    {0x3808, 0x05},
    {0x3809, 0x00},
    {0x380a, 0x02},
    {0x380b, 0xd0},
    {0x380c, 0x05},//hts = 0x5c6 = 1478
    {0x380d, 0xc6},//
    {0x380e, 0x06},//30fps@vts=0x348=840 15fps@vts=0x690=1680
    {0x380f, 0x90},//
    {0x3820, 0x10},
    {0x3821, 0x00},
    {0x4009, 0x0b},
    /* {0x3500, 0x00}, */
    /* {0x3501, 0x4b}, */
    /* {0x3502, 0x00}, */
    /* {0x350a, 0x00}, */
    /* {0x350b, 0x10}, */
    /* {0x0100, 0x01}, */
	{0x3001, 0x00},
#if 0
	{0x381c, 0x25},
	{0x3824, 0x07},
	{0x3825, 0x30},
#else
	{0x381c, 0x2d},
	{0x3824, 0x00},
    {0x3825, 0x00},
#endif
    {SENSOR_REG_END, 0x00},/* END MARKER */
#endif
};

void ov9732s1_to_large()
{
	/* ov9732s1_write_array(g_vinum, ov9732s1_init_regs_1280_720_30fps_mipi); */
	ov9732s1_write_array(g_vinum, ov9732s1_init_regs_1280_720_30fps_mipi_slave);
	return;
}

void ov9732s1_set_deboot()
{
	g_default_boot = 2;
	sensor_attr_check(g_default_boot, 1);
	return;
}

static int ov9732s1_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor1(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("ov9732s1 init default boot:%d fps:0x%x(%dfps)\n", g_default_boot, ov9732s1_win_sizes[g_default_boot].fps, (ov9732s1_win_sizes[g_default_boot].fps>>16)/(ov9732s1_win_sizes[g_default_boot].fps&0xffff));
	ov9732s1_attr.dgain.min = 1024;
	ov9732s1_attr.dgain.max = 8192;

	ov9732s1_attr.sensor_ctrl.set_integration_time = ov9732s1_set_integration_time;
	ov9732s1_attr.sensor_ctrl.set_analog_gain = ov9732s1_set_analog_gain;
	ov9732s1_attr.sensor_ctrl.set_fps = ov9732s1_set_fps;

	sensor_attr_check(g_default_boot, vi_interface);
	//cbus type mipi clk相关参数
	/* sensor_attr_set(); */
	//copy sensor参数和函数指针
	/* sensor_param_set(); */
	sensor_common->set_intt_common = ov9732s1_set_integration_time;
	sensor_common->set_again_common = ov9732s1_set_analog_gain;
	sensor_common->array_func = ov9732s1_write_array;
	sensor_common->small_to_large_common = ov9732s1_to_large;
	sensor_common->set_deboot_common = ov9732s1_set_deboot;
	sensor_common->sensor_stream_on = ov9732s1_stream_on;
	sensor_common->sensor_stream_off = ov9732s1_stream_off;
	sensor_common->set_hvflip_common = ov9732s1_set_hvflip;

	return &videoin;
}
