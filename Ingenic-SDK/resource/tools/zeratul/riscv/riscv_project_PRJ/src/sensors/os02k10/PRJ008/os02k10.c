#include "riscv.h"
#include "sensor_common.h"
#include "tx-isp-common.h"
#include "tx-isp-core.h"
#include "riscv_sensor.h"
//#define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MIR_FLIP /**< 镜像翻转功能开关 */
uint32_t g_default_boot = 1;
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

struct again_lut os02k10_again_lut[] = {
	{0x0100, 0},
    {0x0110, 5732},
    {0x0120, 11136},
    {0x0130, 16248},
    {0x0140, 21098},
    {0x0150, 25711},
    {0x0160, 30109},
    {0x0170, 34312},
    {0x0180, 38336},
    {0x0190, 42196},
    {0x01a0, 45904},
    {0x01b0, 49472},
    {0x01c0, 52911},
    {0x01d0, 56229},
    {0x01e0, 59434},
    {0x01f0, 62534},
    {0x0200, 65536},
    {0x0220, 71268},
    {0x0240, 76672},
    {0x0260, 81784},
    {0x0280, 86634},
    {0x02a0, 91247},
    {0x02c0, 95645},
    {0x02e0, 99848},
    {0x0300, 103872},
    {0x0320, 107732},
    {0x0340, 111440},
    {0x0360, 115008},
    {0x0380, 118447},
    {0x03a0, 121765},
    {0x03c0, 124970},
    {0x03e0, 128070},
    {0x0400, 131072},
    {0x0440, 136804},
    {0x0480, 142208},
    {0x04c0, 147320},
    {0x0500, 152170},
    {0x0540, 156783},
    {0x0580, 161181},
    {0x05c0, 165384},
    {0x0600, 169408},
    {0x0640, 173268},
    {0x0680, 176976},
    {0x06c0, 180544},
    {0x0700, 183983},
    {0x0740, 187301},
    {0x0780, 190506},
    {0x07c0, 193606},
    {0x0800, 196608},
    {0x0880, 202340},
    {0x0900, 207744},
    {0x0980, 212856},
    {0x0a00, 217706},
    {0x0a80, 222319},
    {0x0b00, 226717},
    {0x0b80, 230920},
    {0x0c00, 234944},
    {0x0c80, 238804},
    {0x0d00, 242512},
    {0x0d80, 246080},
    {0x0e00, 249519},
    {0x0e80, 252837},
    {0x0f00, 256042},
    {0x0f80, 259142},
};


struct tx_isp_sensor_attribute os02k10_attr;
unsigned int os02k10_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = os02k10_again_lut;
    while (lut->gain <= os02k10_attr.again.max) {
        if (isp_gain == 0) {
            *sensor_again = lut[0].value;
            return 0;
        } else if (isp_gain < lut->gain) {
            *sensor_again = (lut - 1)->value;
            return (lut - 1)->gain;
        } else {
            if ((lut->gain == os02k10_attr.again.max) && (isp_gain >= lut->gain)) {
                *sensor_again = lut->value;
                return lut->gain;
            }
        }

        lut++;
    }

	return isp_gain;
}

unsigned int os02k10_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus os02k10_mipi_linear_sboot0 = {
   .mode = SENSOR_MIPI_OTHER_MODE,
    .clk = 768,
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

int os02k10_set_integration_time(int value);
int os02k10_set_analog_gain(int value);
struct tx_isp_sensor_attribute os02k10_attr={
	  .name = "os02k10",
    .chip_id = 0x530243,
    .cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
    .cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
    .cbus_device = 0x36,
    .sensor_ctrl.alloc_again = os02k10_alloc_again,
    .sensor_ctrl.alloc_dgain = os02k10_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
    .sensor_ctrl.alloc_again_short = os02k10_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

    .dgain = {0},
    .dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
    .attr = &os02k10_attr,
};

int os02k10_set_integration_time(int value)
{
     int ret = ISP_SUCCESS;
	//int ret = 0;
    value = value << 1;
    ret += actual_sensor_write(g_vinum,0x3501, (unsigned char)((value >> 4) & 0xff));
    ret += actual_sensor_write(g_vinum,0x3502, (unsigned char)((value & 0xf) << 4));
	if (ret < 0) {
		printf("os02k10_write error  %d\n" ,__LINE__ );
		return ret;
	}

	printf("os02k10_set_integration_time %d\n", value);
	return 0;
}

int os02k10_set_analog_gain(int value)
{
	  int ret = ISP_SUCCESS;

    ret += actual_sensor_write(g_vinum,0x3508, (unsigned char)((value>>8) & 0xff));
    ret += actual_sensor_write(g_vinum,0x3509, (unsigned char)(value &0xff));
	printf("os02k10_set_analog_gain %d\n", value);
    return ret;
}

static struct tx_isp_sensor_win_setting os02k10_win_sizes[] = {
    {
        .width          = 1920,
        .height         = 1080,
        .fps            = 30 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        .regs           = NULL,
    },
};

static struct tx_isp_sensor_win_setting *wsize = &os02k10_win_sizes[0];

//不修改
static int os02k10_write_array(unsigned int vinum, void *regval_list)
{
    uint32_t ret=0;
	uint32_t i = 1;
	struct regval_list *vals = (struct regval_list *)regval_list;

    while(vals->reg_num != SENSOR_REG_END)
    {
		if(vals->reg_num == SENSOR_REG_DELAY){
            printf("send reg_delay:%d\n",vals->value);
            riscv_mdelay((uint32_t)vals->value);
        }else{
            //printf("send regnum[%d]:0x%x regval:0x%x\n",i++,vals->reg_num,vals->value); 
            ret = actual_sensor_write(g_vinum,vals->reg_num, vals->value );
            if(ret != 0){
                return -1;
            }
        }
        vals++;
    }
    return 0;
}

static int os02k10_attr_set(struct tx_isp_sensor_win_setting *wise)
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
	unsigned long rate;
	int ret;

	switch(default_boot){
	case 0:
        wsize = &os02k10_win_sizes[0];
        os02k10_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        os02k10_attr.again.value = 65536;
        os02k10_attr.again.max = 259142;
        os02k10_attr.again.min = 0;
        os02k10_attr.again.apply_delay = 2;

        os02k10_attr.integration_time.value = 0xb60;
        os02k10_attr.integration_time.max = 2500 - 8;
        os02k10_attr.integration_time.min = 2;
        os02k10_attr.integration_time.apply_delay = 2;

        os02k10_attr.total_width = 1440;
        os02k10_attr.total_height = 2500;

        os02k10_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
        os02k10_attr.hcg.base_gain = ;
        os02k10_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
        os02k10_attr.again_short.value = ;
        os02k10_attr.again_short.max = ;
        os02k10_attr.again_short.min = ;
        os02k10_attr.again_short.apply_delay = ;

        os02k10_attr.integration_time_short.value = ;
        os02k10_attr.integration_time_short.max = ;
        os02k10_attr.integration_time_short.min = ;
        os02k10_attr.integration_time_short.apply_delay = ;

        os02k10_attr.wdr_cache = wdr_line * os02k10_attr.total_width;

#ifdef SENSOR_HCG
        os02k10_attr.hcg_short.base_gain = ;
        os02k10_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */
      //  memcpy((void *)(&(os02k10_attr.mipi)), (void *)(&os02k10_mipi_linear), sizeof(os02k10_attr.mipi));

        memcpy((void *)(&(os02k10_attr.mipi)), (void *)(&os02k10_mipi_linear_sboot0), sizeof(os02k10_attr.mipi));
        break;
    default:
        printf("Have no this Setting Source!!!\n");

	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		os02k10_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		os02k10_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		os02k10_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		os02k10_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		os02k10_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

    os02k10_attr_set(wsize);
	return 0;
}

static int os02k10_set_fps(int fps)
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
        sclk = 1440 * 2500 * 30;  /**< HTS * VTS * FPS */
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
    val = actual_sensor_read(g_vinum,0x380c);
    hts = val << 8;
    val = actual_sensor_read(g_vinum,0x380d);
    hts |= val;
    if (0 != ret) {
        printf("err: os02k10 read err\n");
        return ret;
    }

    vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

    actual_sensor_write(g_vinum,0x380f, (unsigned char) (vts & 0xff));
    actual_sensor_write(g_vinum,0x380e, (unsigned char) (vts >> 8));
    if (0 != ret) {
        printf("err: os02k10_write err\n");
        return ret;
    }

    videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
    /* Linear mode */
    os02k10_attr.total_height = vts;
    os02k10_attr.integration_time.max = vts - 4;
#else
    /* WDR mode */
    os02k10_attr.total_height = vts;
    os02k10_attr.integration_time.max = vts - xx;
    os02k10_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

    return ret;
}

static struct regval_list os02k10_stream_on_mipi[] = {
	{0x0100,0x01},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list os02k10_stream_off_mipi[] = {
      {0x0100, 0x00},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

void os02k10_stream_on()
{
	os02k10_write_array(g_vinum,os02k10_stream_on_mipi);
	return;
}
void os02k10_stream_off()
{
	os02k10_write_array(g_vinum,os02k10_stream_off_mipi);
	return;
}

static struct regval_list os02k10_init_regs_2560_1440_30fps_mipi[] = {
   {0x0100, 0x00},
    {0x302a, 0x00},
    {0x0103, 0x01},
    {0x0109, 0x01},
    {0x0104, 0x02},
    {0x0102, 0x00},
    {0x0305, 0x80},
    {0x0307, 0x01},
    {0x030a, 0x01},
    {0x0323, 0x07},
    {0x0324, 0x01},
    {0x0325, 0xb0},
    {0x0327, 0x07},
    {0x032c, 0x02},
    {0x3012, 0x21},
    {0x3026, 0x10},
    {0x3027, 0x08},
    {0x302d, 0x24},
    {0x3103, 0x29},
    {0x3106, 0x11},
    {0x3408, 0x05},
    {0x340c, 0x05},
    {0x3425, 0x51},
    {0x3426, 0x10},
    {0x3427, 0x14},
    {0x3428, 0x10},
    {0x3429, 0x10},
    {0x342a, 0x10},
    {0x342b, 0x04},
    {0x3601, 0x70},
    {0x3604, 0xe3},
    {0x3605, 0x7f},
    {0x3606, 0x00},
    {0x3608, 0xa8},
    {0x360a, 0xd0},
    {0x360b, 0x08},
    {0x360e, 0xc8},
    {0x360f, 0x66},
    {0x3610, 0x81},
    {0x3611, 0x89},
    {0x3612, 0x4e},
    {0x3613, 0xbd},
    {0x362e, 0x0c},
    {0x362f, 0x1a},
    {0x3630, 0x32},
    {0x3631, 0x64},
    {0x3638, 0x00},
    {0x3643, 0x00},
    {0x3644, 0x00},
    {0x3645, 0x00},
    {0x3646, 0x00},
    {0x3647, 0x00},
    {0x3648, 0x00},
    {0x3649, 0x00},
    {0x364a, 0x04},
    {0x364c, 0x0e},
    {0x364d, 0x0e},
    {0x364e, 0x0e},
    {0x364f, 0x0e},
    {0x3650, 0xff},
    {0x3651, 0xff},
    {0x3662, 0x02},
    {0x366f, 0x00},
    {0x3670, 0xc7},
    {0x3671, 0x08},
    {0x3673, 0x2a},
    {0x3681, 0x80},
    {0x3706, 0x3e},
    {0x3709, 0x55},
    {0x3714, 0x01},
    {0x3756, 0x9b},
    {0x3757, 0x9b},
    {0x3762, 0x1d},
    {0x3777, 0x22},
    {0x3779, 0x60},
    {0x3784, 0x06},
    {0x3785, 0x0a},
    {0x3793, 0x04},
    {0x3794, 0x07},
    {0x3797, 0x02},
    {0x379c, 0x4d},
    {0x37bf, 0x00},
    {0x37c7, 0x56},
    {0x37cc, 0x13},
    {0x37cd, 0x90},
    {0x37d1, 0x3e},
    {0x37d5, 0x3e},
    /* {0x3820, 0x02}, */
    {0x3822, 0x14},
    {0x384c, 0x04},
    {0x384d, 0x38},
    {0x3858, 0x0d},
    {0x3c0f, 0x1c},
    {0x3c12, 0x0d},
    {0x3c14, 0x21},
    {0x3c19, 0x01},
    {0x3c21, 0x40},
    {0x3c3b, 0x18},
    {0x3c3d, 0xc9},
    {0x3c5d, 0xcf},
    {0x3c5e, 0xcf},
    {0x3d8c, 0x70},
    {0x3d8d, 0x10},
    {0x4001, 0x2f},
    {0x4033, 0x80},
    {0x4008, 0x02},
    {0x4009, 0x11},
    {0x400a, 0x01},
    {0x400b, 0x3c},
    {0x400e, 0x40},
    {0x4011, 0xbb},
    {0x410f, 0x01},
    {0x4032, 0x0f},
    {0x4051, 0x07},
    {0x4289, 0x03},
    {0x430b, 0x0f},
    {0x430c, 0xfc},
    {0x4314, 0x04},
    {0x4500, 0x18},
    {0x4504, 0x00},
    {0x4d00, 0x4e},
    {0x4d01, 0x0c},
    {0x4d09, 0x4f},
    {0x5201, 0x70},
    {0x5203, 0x7f},
    {0x5780, 0x53},
    {0x5786, 0x01},
    {0x4837, 0x14},
    {0x380c, 0x05},//hts = 0x5a0 = 1440
    {0x380d, 0xa0},//
    {0x380e, 0x09},//vts = 0x9c4 = 2500
    {0x380f, 0xc4},//
    {0x3501, 0x04},
    {0x3502, 0xda},
    {0x0100, 0x01},
    {SENSOR_REG_END, 0x00},/* END MARKER */
};

void os02k10_to_large()
{
	os02k10_write_array(g_vinum,os02k10_init_regs_2560_1440_30fps_mipi);
	return;
}

void os02k10_set_deboot()
{
	g_default_boot = 4;
	sensor_attr_check(g_default_boot, 0);
	return;
}

static int os02k10_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor0(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("os02k10 init default boot:%d\n", g_default_boot);
	os02k10_attr.dgain.min = 1024;
	os02k10_attr.dgain.max = 4096;

	os02k10_attr.sensor_ctrl.set_integration_time = os02k10_set_integration_time;
	os02k10_attr.sensor_ctrl.set_analog_gain = os02k10_set_analog_gain;
	os02k10_attr.sensor_ctrl.set_fps = os02k10_set_fps;

    sensor_attr_check(g_default_boot, vi_interface);
    sensor_common->set_intt_common = os02k10_set_integration_time;
    sensor_common->set_again_common = os02k10_set_analog_gain;
    sensor_common->array_func = os02k10_write_array;
	sensor_common->small_to_large_common = os02k10_to_large;
	sensor_common->set_deboot_common = os02k10_set_deboot;
	sensor_common->sensor_stream_on = os02k10_stream_on;
	sensor_common->sensor_stream_off = os02k10_stream_off;
	sensor_common->set_hvflip_common = os02k10_set_hvflip;

    return &videoin;
}
