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

#define AGAIN_MAX_DB 0x64
#define DGAIN_MAX_DB 0x64
#define LOG2_GAIN_SHIFT 16

//#define SENSOR_I2C_REG_8BIT	 /**< 选择Sensor寄存器地址位宽(8bit/16bit) */
//#define SENSOR_AGAIN_TABLE	/**< 选择Sensor AGain匹配方式(AGain表/非AGain表) */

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


#ifdef SENSOR_AGAIN_TABLE
struct again_lut {
	unsigned int value;
	unsigned int gain;
};

struct again_lut imx179_again_lut[] = {
	{0x0, 0},
	{0xc, 5687},
	{0x17, 9781},
	{0x21, 13706},
	{0x2a, 17474},
	{0x34, 22300},
	{0x3b, 25674},
	{0x42, 29002},
	{0x49, 32216},
	{0x4f, 35325},
	{0x55, 38335},
	{0x5b, 42164},
	{0x60, 44967},
	{0x65, 47689},
	{0x69, 50336},
	{0x6e, 53770},
	{0x72, 56201},
	{0x76, 59433},
	{0x79, 60983},
	{0x7d, 63286},
	{0x80, 65535},
	{0x83, 68421},
	{0x86, 70552},
	{0x89, 72636},
	{0x8b, 74675},
	{0x8e, 76671},
	{0x91, 79241},
	{0x93, 81143},
	{0x95, 82417},
	{0x97, 84838},
	{0x99, 86632},
	{0x9c, 88948},
	{0x9e, 91245},
	{0x9f, 91820},
	{0xa1, 94013},
	{0xa3, 95643},
	{0xa5, 97751},
	{0xa6, 98821},
	{0xa8, 101379},
	{0xa9, 102377},
	{0xab, 104373},
	{0xac, 105804},
	{0xae, 107730},
	{0xaf, 109141},
	{0xb0, 110061},
	{0xb1, 111438},
	{0xb3, 113680},
	{0xb4, 115006},
	{0xb5, 116314},
	{0xb6, 117603},
	{0xb7, 118876},
	{0xb8, 120105},
	{0xb9, 121762},
	{0xba, 122980},
	{0xbb, 124183},
	{0xbc, 125370},
	{0xbd, 126914},
	{0xbe, 128457},
	{0xbf, 129952},
	{0xc0, 131070},
	{0xc1, 132524},
	{0xc2, 134345},
	{0xc3, 135750},
	{0xc4, 137489},
	{0xc5, 138870},
	{0xc6, 140552},
	{0xc7, 142206},
	{0xc8, 143830},
	{0xc9, 145428},
	{0xca, 147317},
	{0xcb, 149170},
	{0xcc, 150680},
	{0xcd, 152751},
	{0xce, 154502},
	{0xcf, 156491},
	{0xd0, 158458},
	{0xd1, 160367},
	{0xd2, 162510},
	{0xd3, 164605},
	{0xd4, 166655},
	{0xd5, 168661},
	{0xd7, 173265},
	{0xd9, 177870},
	{0xda, 180541},
	{0xdb, 182920},
	{0xdd, 188102},
	{0xde, 190893},
	{0xdf, 193798},
	{0xe0, 196605},
};
#endif /* SENSOR_AGAIN_TABLE */

struct tx_isp_sensor_attribute imx179_attr;
unsigned int imx179_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
		/* Analog gain table */
		struct again_lut *lut = imx179_again_lut;
		while (lut->gain <= imx179_attr.again.max) {
			if (isp_gain == 0) {
				*sensor_again = lut[0].value;
				return 0;
			} else if (isp_gain < lut->gain) {
				*sensor_again = (lut - 1)->value;
				return (lut - 1)->gain;
			} else {
				if ((lut->gain == imx179_attr.again.max) && (isp_gain >= lut->gain)) {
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
#endif	/* SENSOR_AGAIN_TABLE */
#endif /* SENSOR_TEST */

    return isp_gain;
}


unsigned int imx179_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

//int imx179_set_integration_time(int value);
//int imx179_set_analog_gain(int value);
struct tx_isp_mipi_bus imx179_mipi_linear = {
	.mode = SENSOR_MIPI_SONY_MODE,
	.clk = 640,
	.lans = 4,
	.image_twidth = 3280,
	.image_theight = 2460,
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
	.mipi_sc.data_type_en = 0,
	.mipi_sc.data_type_value = RAW10,
	.mipi_sc.del_start = 4,
	.mipi_sc.sensor_frame_mode = TX_SENSOR_DEFAULT_FRAME_MODE,
	.mipi_sc.sensor_fid_mode = 0,
	.mipi_sc.sensor_mode = TX_SENSOR_DEFAULT_MODE,
};

struct tx_isp_dvp_bus imx179_dvp = {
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

struct tx_isp_sensor_attribute imx179_attr = {
	.name = "imx179",
	.chip_id = 0x2823,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x10,
	.sensor_ctrl.alloc_again = imx179_alloc_again,
	.sensor_ctrl.alloc_dgain = imx179_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = imx179_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct tx_isp_video_in videoin0 = {
    .attr = &imx179_attr,
};

/*
 * the order of the imx179_win_sizes is [full_resolution, preview_resolution].
 */
static struct tx_isp_sensor_win_setting imx179_win_sizes[] = {
	/* 3840*2160@25fps [0] */
	{
		.width			= 3280,
		.height 		= 2160,
		.fps			= 30 << 16 | 1,
		.mbus_code		= TISP_VI_FMT_SRGGB10_1X10,
		.colorspace 	= TISP_COLORSPACE_SRGB,
		//.regs			= imx179_init_regs_3280_2464_30fps_mipi,
		.regs			= NULL,
	}
};

static struct tx_isp_sensor_win_setting *wsize = &imx179_win_sizes[0];

static struct regval_list imx179_stream_on_mipi[] = {
	{0x0100, 0x01},
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list imx179_stream_off_mipi[] = {
	{0x0100, 0x00},
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

//不修改
static int imx179_write_array(unsigned int vinum, void *reglist)
{
    uint32_t ret=0;
	struct regval_list *vals = (struct regval_list *)reglist;
#ifdef SENSOR_I2C_REG_8BIT
    while((uint8_t)vals->reg_num != SENSOR_REG_END)
    {
		if((uint8_t)vals->reg_num == SENSOR_REG_DELAY){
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
            ret = actual_sensor_write(g_vinum, vals->reg_num, vals->value);
            if(ret != 0){
                return -1;
            }
        }
        vals++;
    }
#endif
    return 0;
}

static int imx179_attr_set(struct tx_isp_sensor_win_setting *wise)
{
    int ret = ISP_SUCCESS;

    videoin0.vi_max_width = wsize->width;
    videoin0.vi_max_height = wsize->height;
    videoin0.mbus.width = wsize->width;
    videoin0.mbus.height = wsize->height;
    videoin0.mbus.code = wsize->mbus_code;
    videoin0.mbus.field = TISP_FIELD_NONE;
    videoin0.mbus.colorspace = wsize->colorspace;
    videoin0.fps.value = wsize->fps;
    videoin0.fps.min = SENSOR_OUTPUT_MIN_FPS << 16 | 1;
    videoin0.fps.max = wsize->fps;
    videoin0.fps.apply_delay = 1;

    return ret;
}

static int sensor_attr_check(int32_t default_boot, int32_t vi_interface)
{
	//int sensor_gpio_func = DVP_PA_LOW_10BIT;
	switch(default_boot){
	case 0:
		wsize = &imx179_win_sizes[0];
		imx179_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		imx179_attr.again.value = 0;
		imx179_attr.again.max = 196605;
		imx179_attr.again.min = 0;
		imx179_attr.again.apply_delay = 2;

		imx179_attr.integration_time.value = 0;
		imx179_attr.integration_time.max = 2478 - 4;
		imx179_attr.integration_time.min = 2;
		imx179_attr.integration_time.apply_delay = 2;

		imx179_attr.total_width = 3440;
		imx179_attr.total_height = 2478;

		imx179_attr.expo_fs = 1;

#ifdef SENSOR_HCG
		imx179_attr.hcg.base_gain = ;
		imx179_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

		printf(" 123y192456y192046y19024710243971 \n");
		memcpy((void *)(&(imx179_attr.mipi)), (void *)(&imx179_mipi_linear), sizeof(imx179_attr.mipi));
		break;
	default:
		printf("Have no this Setting Source!!!\n");
		break;
	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		imx179_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		imx179_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		imx179_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		imx179_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		imx179_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

    imx179_attr_set(wsize);
	return 0;
}

static int imx179_set_fps(int fps)
{
	printf("====>%s enter\n", __func__);
	return 0;
    unsigned int sclk = 0;
    unsigned int hts = 0;
    unsigned int vts = 0;
    unsigned int vts_base = 0;
    unsigned int vb = 0;
    unsigned char val = 0;
    unsigned int newformat = 0; //the format is 24.8
    unsigned int max_fps = 0;
    int ret = ISP_SUCCESS;

    switch (g_default_boot) {
    case 0:
        sclk = 1082 * 1109 * 30;  /**< HTS * VTS * FPS */
        max_fps = 30;
        vts_base = 1109;
        break;
    case 1:
        sclk = 1082 * 555 * 60;  /**< HTS * VTS * FPS */
        max_fps = 60;
        vts_base = 555;
        break;
    case 2:
        sclk = 1082 * 343 * 100;  /**< HTS * VTS * FPS */
        max_fps = 100;
        vts_base = 335;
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
    val = actual_sensor_read(g_vinum, 0x41);
    hts = val << 8;
    val = actual_sensor_read(g_vinum, 0x42);
    hts |= val;
    if (0 != ret) {
        printf("err: imx179 read err\n");
        return ret;
    }

    vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);
    vb = vts - vts_base;

   actual_sensor_write(g_vinum, 0xfd, (unsigned char)0x01);
   actual_sensor_write(g_vinum, 0x06, (unsigned char)(vb & 0xff));
   actual_sensor_write(g_vinum, 0x05, (unsigned char)(vb >> 8));
   actual_sensor_write(g_vinum, 0x01, (unsigned char)0x01);
    if (0 != ret) {
        printf("err: imx179_write err\n");
        return ret;
    }

    videoin0.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
    /* Linear mode */
    imx179_attr.total_height = vts;
    imx179_attr.integration_time.max = vts - 4;
#else
    /* WDR mode */
    imx179_attr.total_height = vts;
    imx179_attr.integration_time.max = vts - xx;
    imx179_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

    return ret;
}

void imx179_stream_on()
{
	imx179_write_array(g_vinum, imx179_stream_on_mipi);
	return;
}

void imx179_stream_off()
{
	imx179_write_array(g_vinum, imx179_stream_off_mipi);
	return;
}

int imx179_set_integration_time(int value)
{
	int ret = 0;
	
	printf("imx179_set_integration_time %d\n", value);
    ret += actual_sensor_write(g_vinum, 0x0104, (unsigned char)(0x01));
    ret += actual_sensor_write(g_vinum, 0x0202, (unsigned char)((value >> 8) & 0xff));
    ret += actual_sensor_write(g_vinum, 0x0203, (unsigned char)(value & 0xff));	
    ret += actual_sensor_write(g_vinum, 0x0104, (unsigned char)(0x00));
	if (ret < 0) {
		printf("imx179_write error  %d\n" ,__LINE__ );
		return ret;
	}

	//int i3e00 = actual_sensor_read(1, g_sensor0_i2c_index, 0x3e00);
	//int i3e01 = actual_sensor_read(1, g_sensor0_i2c_index, 0x3e01);
	//int i3e02 = actual_sensor_read(1, g_sensor0_i2c_index, 0x3e02);
	/* printf("imx179_set_integration_time %d read 03:0x%x 04:0x%x\n", it, (unsigned char)((it >> 8) & 0xff), (unsigned char)(it & 0xff)); */
	return 0;
}

int imx179_set_analog_gain(int value)
{
	int ret = 0;
	printf("imx179_set_analog_gain 0x%x\n", value);
    ret += actual_sensor_write(g_vinum, 0x0104, (unsigned char)(0x01));
    ret += actual_sensor_write(g_vinum, 0x0204, (unsigned char)((value >> 8) & 0xff));
    ret += actual_sensor_write(g_vinum, 0x0205, (unsigned char)(value & 0xff));
    ret += actual_sensor_write(g_vinum, 0x0104, (unsigned char)(0x00));

	//int i3e08 = actual_sensor_read(1, g_sensor0_i2c_index, 0x3e08);
	//int i3e09 = actual_sensor_read(1, g_sensor0_i2c_index, 0x3e09);
	/* printf("imx179_set_analog_gain 0x%x\n", value); */
    return ret;
}

void imx179_to_large()
{
	/* imx179_write_array(1, g_sensor0_i2c_index, imx179_init_regs_1920_1080_15fps_mipi_master_test); */
	return;
}

void imx179_set_deboot()
{
	g_default_boot = 0;
	sensor_attr_check(g_default_boot, 0);
	return;
}

static int imx179_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor0(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("imx179 init default boot:%d fps:0x%x(%dfps)\n", g_default_boot, imx179_win_sizes[g_default_boot].fps, (imx179_win_sizes[g_default_boot].fps>>16)/(imx179_win_sizes[g_default_boot].fps&0xffff));
	imx179_attr.dgain.min = 1024;
	imx179_attr.dgain.max = 32768;

	imx179_attr.sensor_ctrl.set_integration_time = imx179_set_integration_time;
	imx179_attr.sensor_ctrl.set_analog_gain = imx179_set_analog_gain;
	imx179_attr.sensor_ctrl.set_fps = imx179_set_fps;

    sensor_attr_check(g_default_boot, vi_interface);
    //cbus type mipi clk相关参数
    /* sensor_attr_set(); */
    //copy sensor参数和函数指针
    /* sensor_param_set(); */
    sensor_common->set_intt_common = imx179_set_integration_time;
    sensor_common->set_again_common = imx179_set_analog_gain;
    sensor_common->array_func = imx179_write_array;
	sensor_common->small_to_large_common = imx179_to_large;
	sensor_common->set_deboot_common = imx179_set_deboot;
	sensor_common->sensor_stream_on = imx179_stream_on;
	sensor_common->sensor_stream_off = imx179_stream_off;
	sensor_common->set_hvflip_common = imx179_set_hvflip;

    return &videoin0;
}
