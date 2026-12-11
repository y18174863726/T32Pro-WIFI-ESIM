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

#define SENSOR_I2C_REG_8BIT   /**< 选择Sensor寄存器地址位宽(8bit/16bit) */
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
    unsigned int value;
    unsigned int gain;
};

struct again_lut os04l10_again_lut[] = {
	{0x10, 1024},
	{0x11, 1088},
	{0x12, 1152},
	{0x13, 1216},
	{0x14, 1280},
	{0x15, 1344},
	{0x16, 1408},
	{0x17, 1472},
	{0x18, 1536},
	{0x19, 1600},
	{0x1a, 1664},
	{0x1b, 1728},
	{0x1c, 1792},
	{0x1d, 1856},
	{0x1e, 1920},
	{0x1f, 1984},
	{0x20, 2048},
	{0x22, 2176},
	{0x24, 2304},
	{0x26, 2432},
	{0x28, 2560},
	{0x2a, 2688},
	{0x2c, 2816},
	{0x2e, 2944},
	{0x30, 3072},
	{0x32, 3200},
	{0x34, 3328},
	{0x36, 3444},
	{0x38, 3584},
	{0x3a, 3712},
	{0x3c, 3840},
	{0x3e, 3968},
	{0x40, 4096},
	{0x44, 4352},
	{0x48, 4608},
	{0x4c, 4864},
	{0x50, 5120},
	{0x54, 5376},
	{0x58, 5632},
	{0x5c, 5888},
	{0x60, 6144},
	{0x64, 6400},
	{0x68, 6656},
	{0x6c, 6912},
	{0x70, 7168},
	{0x74, 7424},
	{0x78, 7680},
	{0x7c, 7936},
	{0x80, 8192},
	{0x88, 8704},
	{0x90, 9216},
	{0x98, 9728},
	{0xa0, 10240},
	{0xa8, 10752},
	{0xb0, 11264},
	{0xb8, 11776},
	{0xc0, 12288},
	{0xc8, 12800},
	{0xd0, 13312},
	{0xd8, 13824},
	{0xe0, 14336},
	{0xe8, 14848},
	{0xf0, 15360},
	{0xf8, 15872},
};

struct tx_isp_sensor_attribute os04l10_attr;
unsigned int os04l10_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
    /* Analog gain table */
    struct again_lut *lut = os04l10_again_lut;
    while (lut->gain <= os04l10_attr.again.max) {
        if (isp_gain == 0) {
            *sensor_again = lut[0].value;
            return 0;
        } else if (isp_gain < lut->gain) {
            *sensor_again = (lut - 1)->value;
            return (lut - 1)->gain;
        } else {
            if ((lut->gain == os04l10_attr.again.max) && (isp_gain >= lut->gain)) {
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


unsigned int os04l10_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus os04l10_mipi_linear = {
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

struct tx_isp_dvp_bus os04l10_dvp = {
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

struct tx_isp_sensor_attribute os04l10_attr = {
    .name = "os04l10",
    .chip_id = 0x53044c,
    .cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
    .cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
    .cbus_device = 0x3d,
    .sensor_ctrl.alloc_again = os04l10_alloc_again,
    .sensor_ctrl.alloc_dgain = os04l10_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
    .sensor_ctrl.alloc_again_short = os04l10_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

    .dgain = {0},
    .dgain_short = {0},
};

static struct tx_isp_video_in videoin0 = {
    .attr = &os04l10_attr,
};

/*
 * the order of the os04l10_win_sizes is [full_resolution, preview_resolution].
 */
static struct tx_isp_sensor_win_setting os04l10_win_sizes[] = {
    {
        .width          = 2560,
        .height         = 1440,
        .fps            = 25 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        //.regs           = os04l10_init_regs_2560_1440_25fps_mipi,
		.regs			= NULL,
    },
};

static struct tx_isp_sensor_win_setting *wsize = &os04l10_win_sizes[0];

static struct regval_list os04l10_stream_on_mipi[] = {
	//{0xfd, 0x03},
	//{0xc2, 0x01},
	//{0xfb, 0x01},
    {SENSOR_REG_END, 0x00}, /* END MARKER */
};

static struct regval_list os04l10_stream_off_mipi[] = {
	//{0xfd, 0x03},
	//{0xc2, 0x00},
	//{0xfb, 0x01},
    {SENSOR_REG_END, 0x00}, /* END MARKER */
};

//不修改
static int os04l10_write_array(unsigned int vinum, void *reglist)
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

static int os04l10_attr_set(struct tx_isp_sensor_win_setting *wise)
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
		wsize = &os04l10_win_sizes[0];
		os04l10_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		os04l10_attr.again.value = 65536;
		os04l10_attr.again.max = 15872;
		os04l10_attr.again.min = 1024;
		os04l10_attr.again.apply_delay = 2;

		os04l10_attr.integration_time.value = 0x7b6;
		os04l10_attr.integration_time.max = 1764 - 9;
		os04l10_attr.integration_time.min = 4;
		os04l10_attr.integration_time.apply_delay = 2;

		os04l10_attr.total_width = 816;
		os04l10_attr.total_height = 1764;

		os04l10_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		os04l10_attr.hcg.base_gain = ;
		os04l10_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		os04l10_attr.again_short.value = ;
		os04l10_attr.again_short.max = ;
		os04l10_attr.again_short.min = ;
		os04l10_attr.again_short.apply_delay = ;

		os04l10_attr.integration_time_short.value = ;
		os04l10_attr.integration_time_short.max = ;
		os04l10_attr.integration_time_short.min = ;
		os04l10_attr.integration_time_short.apply_delay = ;

		os04l10_attr.wdr_cache = wdr_line * os04l10_attr.total_width;

#ifdef SENSOR_HCG
		os04l10_attr.hcg_short.base_gain = ;
		os04l10_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(os04l10_attr.mipi)), (void *)(&os04l10_mipi_linear), sizeof(os04l10_attr.mipi));
		break;
	default:
		printf("Have no this Setting Source!!!\n");
		break;
	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		os04l10_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		os04l10_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		os04l10_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		os04l10_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		os04l10_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

    os04l10_attr_set(wsize);
	return 0;
}

int os04l10_set_integration_time(int value)
{
	int ret = 0;
    int it = value;
    ret += actual_sensor_write(g_vinum,0xfd, (unsigned char)(0x01));
    ret += actual_sensor_write(g_vinum,0x03, (unsigned char)((it >> 8) & 0xff));
    ret += actual_sensor_write(g_vinum,0x04, (unsigned char)(it & 0xff));
    ret += actual_sensor_write(g_vinum,0x01, (unsigned char)(0x01));
	if (ret < 0) {
		printf("os04l10_write error  %d\n" ,__LINE__ );
		return ret;
	}

	//int i3e00 = actual_sensor_read(g_vinum, 0x3e00);
	//int i3e01 = actual_sensor_read(g_vinum, 0x3e01);
	//int i3e02 = actual_sensor_read(g_vinum, 0x3e02);
	/* printf("os04l10_set_integration_time %d read 03:0x%x 04:0x%x\n", it, (unsigned char)((it >> 8) & 0xff), (unsigned char)(it & 0xff)); */
	return 0;
}

int os04l10_set_analog_gain(int value)
{
	int ret = 0;
    int again = value;
    ret += actual_sensor_write(g_vinum,0xfd, (unsigned char)(0x01));
    ret += actual_sensor_write(g_vinum,0x24, (unsigned char)(again & 0xff));
    ret += actual_sensor_write(g_vinum,0x01, (unsigned char)(0x01));

	//int i3e08 = actual_sensor_read(g_vinum, 0x3e08);
	//int i3e09 = actual_sensor_read(g_vinum, 0x3e09);
	/* printf("os04l10_set_analog_gain 0x%x\n", value); */
    return ret;
}

static int os04l10_set_fps(int fps)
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
        printf("err: os04l10 read err\n");
        return ret;
    }

    vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);
    vb = vts - vts_base;

    actual_sensor_write(g_vinum, 0xfd, (unsigned char)0x01);
    actual_sensor_write(g_vinum, 0x06, (unsigned char)(vb & 0xff));
    actual_sensor_write(g_vinum, 0x05, (unsigned char)(vb >> 8));
    actual_sensor_write(g_vinum, 0x01, (unsigned char)0x01);
    if (0 != ret) {
        printf("err: os04l10_write err\n");
        return ret;
    }

    videoin0.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
    /* Linear mode */
    os04l10_attr.total_height = vts;
    os04l10_attr.integration_time.max = vts - 4;
#else
    /* WDR mode */
    os04l10_attr.total_height = vts;
    os04l10_attr.integration_time.max = vts - xx;
    os04l10_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

    return ret;
}

void os04l10_stream_on()
{
	os04l10_write_array(g_vinum, os04l10_stream_on_mipi);
	return;
}

void os04l10_stream_off()
{
	os04l10_write_array(g_vinum, os04l10_stream_off_mipi);
	return;
}

void os04l10_to_large()
{
	//os04l10_write_array(1, g_sensor0_i2c_index, os04l10_init_regs_1920_1080_15fps_mipi_master);
	/* os04l10_write_array(1, g_sensor0_i2c_index, os04l10_init_regs_1920_1080_15fps_mipi_master_test); */
	return;
}

void os04l10_set_deboot()
{
	g_default_boot = 0;
	sensor_attr_check(g_default_boot, 0);
	return;
}

static int os04l10_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor0(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("os04l10 init default boot:%d fps:0x%x(%dfps)\n", g_default_boot, os04l10_win_sizes[g_default_boot].fps, (os04l10_win_sizes[g_default_boot].fps>>16)/(os04l10_win_sizes[g_default_boot].fps&0xffff));
	os04l10_attr.dgain.min = 1024;
	os04l10_attr.dgain.max = 32768;

	os04l10_attr.sensor_ctrl.set_integration_time = os04l10_set_integration_time;
	os04l10_attr.sensor_ctrl.set_analog_gain = os04l10_set_analog_gain;
	os04l10_attr.sensor_ctrl.set_fps = os04l10_set_fps;

    sensor_attr_check(g_default_boot, vi_interface);
    //cbus type mipi clk相关参数
    /* sensor_attr_set(); */
    //copy sensor参数和函数指针
    /* sensor_param_set(); */
    sensor_common->set_intt_common = os04l10_set_integration_time;
    sensor_common->set_again_common = os04l10_set_analog_gain;
    sensor_common->array_func = os04l10_write_array;
	sensor_common->small_to_large_common = os04l10_to_large;
	sensor_common->set_deboot_common = os04l10_set_deboot;
	sensor_common->sensor_stream_on = os04l10_stream_on;
	sensor_common->sensor_stream_off = os04l10_stream_off;
	sensor_common->set_hvflip_common = os04l10_set_hvflip;

    return &videoin0;
}
