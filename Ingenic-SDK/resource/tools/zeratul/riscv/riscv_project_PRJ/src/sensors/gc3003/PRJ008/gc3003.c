#include "riscv.h"
#include "sensor_common.h"
#include "riscv_sensor.h"
#include "tx-isp-common.h"
#include "tx-isp-core.h"

//#define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MIR_FLIP /**< 镜像翻转功能开关 */

//#define SENSOR_I2C_REG_8BIT   /**< 选择Sensor寄存器地址位宽(8bit/16bit) */
#define SENSOR_AGAIN_TABLE    /**< 选择Sensor AGain匹配方式(AGain表/非AGain表) */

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
#ifdef SENSOR_AGAIN_TABLE
struct again_lut {
	unsigned int index;
	unsigned char regd1;
	unsigned char regd0;
	unsigned char regb8;
	unsigned char regb9;
	unsigned char reg155;
	unsigned char reg6e;
	unsigned char reg80;
	unsigned int gain;
};

struct again_lut gc3003_again_lut[] = {
    /*index 00d1 00d0 00b8 00b9 0155 006e 0080 ispgain */
	{0x00, 0x00,0x00,0x01,0x00,0x04,0x03,0x09, 0},   // 1.000000
	{0x01, 0x0A,0x00,0x01,0x0c,0x04,0x03,0x0b, 16247},   // 1.187500
	{0x02, 0x00,0x01,0x01,0x1a,0x04,0x03,0x0d, 32233},   // 1.406250
	{0x03, 0x0A,0x01,0x01,0x2a,0x04,0x04,0x10, 47704},   // 1.656250
	{0x04, 0x20,0x00,0x02,0x00,0x04,0x05,0x17, 65536},   // 2.000000
	{0x05, 0x25,0x00,0x02,0x18,0x04,0x06,0x1e, 81783},   // 2.375000
	{0x06, 0x20,0x01,0x02,0x33,0x04,0x07,0x22, 97243},   // 2.796875
	{0x07, 0x25,0x01,0x03,0x14,0x04,0x08,0x28, 113240},   // 3.312500
	{0x08, 0x30,0x00,0x04,0x00,0x04,0x08,0x2c, 131072},   // 4.000000
	{0x09, 0x32,0x80,0x04,0x2f,0x04,0x08,0x2e, 147007},   // 4.734375
	{0x0a, 0x30,0x01,0x05,0x26,0x04,0x08,0x2f, 162779},   // 5.593750
	{0x0b, 0x32,0x81,0x06,0x29,0x04,0x08,0x30, 178999},   // 6.640625
	{0x0c, 0x38,0x00,0x08,0x00,0x04,0x07,0x2f, 196608},   // 8.000000
	{0x0d, 0x39,0x40,0x09,0x1f,0x06,0x07,0x2e, 212700},   // 9.484375
	{0x0e, 0x38,0x01,0x0b,0x0d,0x06,0x06,0x2b, 228315},   // 11.187500
	{0x0f, 0x39,0x41,0x0d,0x12,0x06,0x04,0x24, 244312},   // 13.250000
	{0x10, 0x30,0x08,0x10,0x00,0x06,0x03,0x27, 262144},   // 16.000000
	{0x11, 0x32,0x88,0x12,0x3e,0x06,0x03,0x29, 278236},   // 18.968750
	{0x12, 0x30,0x09,0x16,0x1a,0x06,0x03,0x2a, 293982},   // 22.406250
	{0x13, 0x32,0x89,0x1a,0x23,0x06,0x03,0x2d, 310015},   // 26.546875
	{0x14, 0x38,0x08,0x20,0x00,0x06,0x03,0x31, 327680},   // 32.000000
	{0x15, 0x39,0x48,0x25,0x3b,0x09,0x03,0x36, 343732},   // 37.921875
	{0x16, 0x38,0x09,0x2c,0x33,0x0b,0x03,0x3a, 359419},   // 44.765625
	{0x17, 0x39,0x49,0x35,0x06,0x0d,0x03,0x3c, 375411},   // 53.015625
	{0x18, 0x38,0x0A,0x3f,0x3f,0x0f,0x03,0x3f, 393216},   // 64.000000
};
#endif /* SENSOR_AGAIN_TABLE */


struct tx_isp_sensor_attribute gc3003_attr;

unsigned int gc3003_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifdef SENSOR_AGAIN_TABLE
    /* Analog gain table */
    struct again_lut *lut = gc3003_again_lut;
    while (lut->gain <= gc3003_attr.again.max) {
        if (isp_gain == 0) {
            *sensor_again = lut[0].index;
            return 0;
        } else if (isp_gain < lut->gain) {
            *sensor_again = (lut - 1)->index;
            return (lut - 1)->gain;
        } else {
            if ((lut->gain == gc3003_attr.again.max) && (isp_gain >= lut->gain)) {
                *sensor_again = lut->index;
                return lut->gain;
            }
        }

        lut++;
    }

#else
    /* Non analog gain table */
#endif  /* SENSOR_AGAIN_TABLE */

    return isp_gain;
}


unsigned int gc3003_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus gc3003_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 632,
	.lans = 2,
	.image_twidth = 2304,
	.image_theight = 1296,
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

struct tx_isp_dvp_bus gc3003_dvp = {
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

struct tx_isp_sensor_attribute gc3003_attr = {
	.name = "gc3003",
	.chip_id = 0x3003,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x37,
	.sensor_ctrl.alloc_again = gc3003_alloc_again,
	.sensor_ctrl.alloc_dgain = gc3003_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = gc3003_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
    .attr = &gc3003_attr,
};

static struct tx_isp_sensor_win_setting gc3003_win_sizes[] = {
	{
		.width          = 2304,
		.height         = 1296,
		.fps            = 30 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SRGGB10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		/* .regs           = gc3003_init_regs_2304_1296_30fps_mipi, */
		.regs           = NULL,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &gc3003_win_sizes[0];

static struct regval_list gc3003_stream_on_mipi[] = {
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list gc3003_stream_off_mipi[] = {
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

//不修改
static int gc3003_write_array(unsigned int vinum, void *regval_list)
{
    uint32_t ret=0;
	/* uint32_t i = 1; */
	struct regval_list *vals = (struct regval_list *)regval_list;
#ifdef SENSOR_I2C_REG_8BIT
	while((uint8_t)vals->reg_num != SENSOR_REG_END)
	{
		if((uint8_t)vals->reg_num == SENSOR_REG_DELAY){
			printf("gc3003 send reg_delay:%d\n",vals->value);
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

static int gc3003_attr_set(struct tx_isp_sensor_win_setting *wise)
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
		wsize = &gc3003_win_sizes[0];
		gc3003_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		gc3003_attr.again.value = 65536;
		gc3003_attr.again.max = 393216;
		gc3003_attr.again.min = 0;
		gc3003_attr.again.apply_delay = 2;

		gc3003_attr.integration_time.value = 0x5b8;
		gc3003_attr.integration_time.max = 1340 - 8;
		gc3003_attr.integration_time.min = 2;
		gc3003_attr.integration_time.apply_delay = 2;

		gc3003_attr.total_width = 1344;
		gc3003_attr.total_height = 1340;

		gc3003_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		gc3003_attr.hcg.base_gain = ;
		gc3003_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		gc3003_attr.again_short.value = ;
		gc3003_attr.again_short.max = ;
		gc3003_attr.again_short.min = ;
		gc3003_attr.again_short.apply_delay = ;

		gc3003_attr.integration_time_short.value = ;
		gc3003_attr.integration_time_short.max = ;
		gc3003_attr.integration_time_short.min = ;
		gc3003_attr.integration_time_short.apply_delay = ;

		gc3003_attr.wdr_cache = wdr_line * gc3003_attr.total_width;

#ifdef SENSOR_HCG
		gc3003_attr.hcg_short.base_gain = ;
		gc3003_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(gc3003_attr.mipi)), (void *)(&gc3003_mipi_linear), sizeof(gc3003_attr.mipi));
		break;
	default:
		printf("Have no this Setting Source!!!\n");
	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		gc3003_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		gc3003_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		gc3003_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		gc3003_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		gc3003_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

    gc3003_attr_set(wsize);
	return 0;
}

int gc3003_set_integration_time(int value)
{
	int ret = 0;
    int it = value;
    /*set integration time*/
    ret = actual_sensor_write(g_vinum, 0x0d04, it & 0xff);
    ret += actual_sensor_write(g_vinum, 0x0d03, it >> 8);
	if (ret < 0) {
		printf("gc3003_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

int gc3003_set_analog_gain(int value)
{
	int ret = 0;
	struct again_lut *val_lut = gc3003_again_lut;
	int again = value;

    /*set sensor analog gain*/
	ret += actual_sensor_write(g_vinum, 0x00d1, val_lut[again].regd1);
	ret += actual_sensor_write(g_vinum, 0x00d0, val_lut[again].regd0);
	ret += actual_sensor_write(g_vinum, 0x00b8, val_lut[again].regb8);
	ret += actual_sensor_write(g_vinum, 0x00b9, val_lut[again].regb9);
	ret += actual_sensor_write(g_vinum, 0x0155, val_lut[again].reg155);
	ret += actual_sensor_write(g_vinum, 0x006e, val_lut[again].reg6e);
	ret += actual_sensor_write(g_vinum, 0x0080, val_lut[again].reg80);
	if (ret < 0) {
		printf("gc3003_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

static int gc3003_set_fps(int fps)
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
        printf("err: gc3003 read err\n");
        return ret;
    }

    vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

    actual_sensor_write(g_vinum, 0x320f, (unsigned char) (vts & 0xff));
    actual_sensor_write(g_vinum, 0x320e, (unsigned char) (vts >> 8));
    if (0 != ret) {
        printf("err: gc3003_write err\n");
        return ret;
    }

    videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
    /* Linear mode */
    gc3003_attr.total_height = vts;
    gc3003_attr.integration_time.max = vts - 4;
#else
    /* WDR mode */
    gc3003_attr.total_height = vts;
    gc3003_attr.integration_time.max = vts - xx;
    gc3003_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

    return ret;
}

void gc3003_stream_on()
{
	gc3003_write_array(g_vinum, gc3003_stream_on_mipi);
	return;
}

void gc3003_stream_off()
{
	gc3003_write_array(g_vinum, gc3003_stream_off_mipi);
	return;
}

void gc3003_to_large()
{
	/* gc3003_write_array(g_vinum, gc3003_init_regs_2560_1440_30fps_mipi); */
	return;
}

void gc3003_set_deboot()
{
	g_default_boot = 3;
	sensor_attr_check(g_default_boot, 0);
	return;
}

static int gc3003_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor0(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("gc3003 init default boot:%d\n", g_default_boot);
	gc3003_attr.dgain.min = 1024;
	gc3003_attr.dgain.max = 4096;

	gc3003_attr.sensor_ctrl.set_integration_time = gc3003_set_integration_time;
	gc3003_attr.sensor_ctrl.set_analog_gain = gc3003_set_analog_gain;
	gc3003_attr.sensor_ctrl.set_fps = gc3003_set_fps;

    sensor_attr_check(g_default_boot, vi_interface);

    sensor_common->set_intt_common = gc3003_set_integration_time;
    sensor_common->set_again_common = gc3003_set_analog_gain;
    sensor_common->array_func = gc3003_write_array;
	sensor_common->small_to_large_common = gc3003_to_large;
	sensor_common->set_deboot_common = gc3003_set_deboot;
	sensor_common->sensor_stream_on = gc3003_stream_on;
	sensor_common->sensor_stream_off = gc3003_stream_off;
	sensor_common->set_hvflip_common = gc3003_set_hvflip;

    return &videoin;
}
