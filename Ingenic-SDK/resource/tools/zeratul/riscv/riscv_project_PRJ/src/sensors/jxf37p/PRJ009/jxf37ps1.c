#include "riscv.h"
#include "sensor_common.h"
#include "riscv_sensor.h"
#include "tx-isp-common.h"
#include "tx-isp-core.h"


#define SENSOR_OUTPUT_MIN_FPS 1
static uint32_t g_default_boot = 0;
static uint32_t g_vinum = 1;

#define SENSOR_I2C_REG_8BIT   /**< 选择Sensor寄存器地址位宽(8bit/16bit) */
#define SENSOR_AGAIN_TABLE    /**< 选择Sensor AGain匹配方式(AGain表/非AGain表) */
//#define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_EXPO
#define SENSOR_MIR_FLIP         /**< 镜像翻转功能开关 */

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

struct again_lut jxf37ps1_again_lut[] = {
	{0x0, 1024 },
	{0x1, 1088 },
	{0x2, 1152},
	{0x3, 1216},
	{0x4, 1280},
	{0x5, 1344},
	{0x6, 1408},
	{0x7, 1472},
	{0x8, 1536},
	{0x9, 1600},
	{0xa, 1664},
	{0xb, 1728},
	{0xc, 1792},
	{0xd, 1856},
	{0xe, 1920},
	{0xf, 1984},
	{0x10, 2048},
	{0x11, 2176},
	{0x12, 2304},
	{0x13, 2432},
	{0x14, 2560},
	{0x15, 2688},
	{0x16, 2816},
	{0x17, 2944},
	{0x18, 3072},
	{0x19, 3200},
	{0x1a, 3328},
	{0x1b, 3456},
	{0x1c, 3584},
	{0x1d, 3712},
	{0x1e, 3840},
	{0x1f, 3968},
	{0x20, 4096},
	{0x21, 4352},
	{0x22, 4608},
	{0x23, 4864},
	{0x24, 5120},
	{0x25, 5376},
	{0x26, 5632},
	{0x27, 5888},
	{0x28, 6144},
	{0x29, 6400},
	{0x2a, 6656},
	{0x2b, 6912},
	{0x2c, 7168},
	{0x2d, 7424},
	{0x2e, 7680},
	{0x2f, 7936},
	{0x30, 8192},
	{0x31, 8704},
	{0x32, 9216},
	{0x33, 9728},
	{0x34, 10240},
	{0x35, 10752},
	{0x36, 11264},
	{0x37, 11776},
	{0x38, 12288},
	{0x39, 12800},
	{0x3a, 13312},
	{0x3b, 13824},
	{0x3c, 14336},
	{0x3d, 14848},
	{0x3e, 15360},
	{0x3f, 15872},
};

#endif /* SENSOR_AGAIN_TABLE */

struct tx_isp_sensor_attribute jxf37ps1_attr;
unsigned int jxf37ps1_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
    /* Analog gain table */
    struct again_lut *lut = jxf37ps1_again_lut;
    while (lut->gain <= jxf37ps1_attr.again.max) {
        if (isp_gain == 0) {
            *sensor_again = lut[0].value;
            return 0;
        } else if (isp_gain < lut->gain) {
            *sensor_again = (lut - 1)->value;
            return (lut - 1)->gain;
        } else {
            if ((lut->gain == jxf37ps1_attr.again.max) && (isp_gain >= lut->gain)) {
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

unsigned int jxf37ps1_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus jxf37ps1_mipi_linear = {
    .mode = SENSOR_MIPI_OTHER_MODE,
    .clk = 432,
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

struct tx_isp_dvp_bus jxf37ps1_dvp = {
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

struct tx_isp_sensor_attribute jxf37ps1_attr = {
    .name = "jxf37ps1",
    .chip_id = 0x841,
    .cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
    .cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
    .cbus_device = 0x40,
    .sensor_ctrl.alloc_again = jxf37ps1_alloc_again,
    .sensor_ctrl.alloc_dgain = jxf37ps1_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
    .sensor_ctrl.alloc_again_short = jxf37ps1_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

    .dgain = {0},
    .dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
	.attr = &jxf37ps1_attr,
};

/*
 * the order of the jxf37ps1_win_sizes is [full_resolution, preview_resolution].
 */
static struct tx_isp_sensor_win_setting jxf37ps1_win_sizes[] = {
	{
		.width          = 1920,
		.height         = 1080,
		.fps            = 25 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SRGGB10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		.regs           = NULL,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &jxf37ps1_win_sizes[0];

static struct regval_list jxf37ps1_stream_on_mipi[] = {
    {0x12, 0x00},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list jxf37ps1_stream_off_mipi[] = {
	{0x12, 0x40},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

//不修改
static int jxf37ps1_write_array(unsigned int vinum, void *regval_list)
{
	uint32_t ret=0;
	/* uint32_t i = 1; */
	struct regval_list *vals = (struct regval_list *)regval_list;
	/* printf("jxf37ps1_write_array start\n"); */
#ifdef SENSOR_I2C_REG_8BIT
	while((uint8_t)vals->reg_num != SENSOR_REG_END)
	{
		/* if((uint8_t)vals->reg_num == SENSOR_REG_DELAY){ */
		/* 	printf("jxf37ps1 send reg_delay:%d\n",vals->value); */
		/* 	riscv_mdelay((uint32_t)vals->value); */
		/* }else{ */
		/* printf("{0x%02x, 0x%02x}\n", vals->reg_num, vals->value); */
		ret = actual_sensor_write(g_vinum, vals->reg_num, vals->value);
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
		//printf("send regnum[%d]:0x%x regval:0x%x\n",i++,vals->reg_num,vals->value);
		ret = actual_sensor_write(vinum,index,vals->reg_num, vals->value );
		if(ret != 0){
			return -1;
		}
		/* } */
		vals++;
	}
#endif
	return 0;
}

static int jxf37ps1_attr_set(struct tx_isp_sensor_win_setting *wise)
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
		wsize = &jxf37ps1_win_sizes[0];
        jxf37ps1_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        jxf37ps1_attr.again.value = 65536;
        jxf37ps1_attr.again.max = 15872;
        jxf37ps1_attr.again.min = 1024;
        jxf37ps1_attr.again.apply_delay = 2;

        jxf37ps1_attr.total_width = 2560;
        /* jxf37ps1_attr.total_height = 1125;//30fps */
        jxf37ps1_attr.total_height = 0x546;//25fps
        jxf37ps1_attr.integration_time.value = 0x4;
        jxf37ps1_attr.integration_time.max = jxf37ps1_attr.total_height - 4;
        jxf37ps1_attr.integration_time.min = 2;
        jxf37ps1_attr.integration_time.apply_delay = 2;


        jxf37ps1_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
        jxf37ps1_attr.hcg.base_gain = ;
        jxf37ps1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
        jxf37ps1_attr.again_short.value = ;
        jxf37ps1_attr.again_short.max = ;
        jxf37ps1_attr.again_short.min = ;
        jxf37ps1_attr.again_short.apply_delay = ;

        jxf37ps1_attr.integration_time_short.value = ;
        jxf37ps1_attr.integration_time_short.max = ;
        jxf37ps1_attr.integration_time_short.min = ;
        jxf37ps1_attr.integration_time_short.apply_delay = ;

        jxf37ps1_attr.wdr_cache = wdr_line * jxf37ps1_attr.total_width;

#ifdef SENSOR_HCG
        jxf37ps1_attr.hcg_short.base_gain = ;
        jxf37ps1_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

        memcpy((void *)(&(jxf37ps1_attr.mipi)), (void *)(&jxf37ps1_mipi_linear), sizeof(jxf37ps1_attr.mipi));
        break;
	default:
		printf("this data interface is not supported yet!!!\n");
		break;
	}

	jxf37ps1_attr_set(wsize);
	return 0;
}

int jxf37ps1_set_integration_time(int value)
{
	int ret = 0;

	int expo = value;
	/* printf("jxf37ps1 set intt 0x%x\n", expo); */
	ret = actual_sensor_write(g_vinum,  0x01, (unsigned char)(expo & 0xff));
	ret += actual_sensor_write(g_vinum, 0x02, (unsigned char)((expo >> 8) & 0xff));
	if (ret < 0) {
		printf("jxf37ps1_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

int jxf37ps1_set_analog_gain(int value)
{
	int ret = 0;
	
	int again = value;
	/* printf("jxf37ps1 set again 0x%x\n", again); */
	ret = actual_sensor_write(g_vinum, 0x00, (unsigned char)(again & 0x7f));
	if (ret < 0) {
		printf("jxf37ps1_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

static int jxf37ps1_set_fps(int fps)
{
	int ret = 0;
	printf("====>%s enter\n", __func__);
	return ret;
}

void jxf37ps1_stream_on()
{
	printf("sensor 1 stream on\n");
	jxf37ps1_write_array(g_vinum, jxf37ps1_stream_on_mipi);
	return;
}

void jxf37ps1_stream_off()
{
	printf("sensor 1 stream off\n");
	jxf37ps1_write_array(g_vinum, jxf37ps1_stream_off_mipi);
	return;
}

void jxf37ps1_to_large()
{
	/* jxf37ps1_write_array(0, g_sensor1_i2c_index, jxf37ps1_init_regs_2880_1620_30fps_mipi); */
	return;
}

void jxf37ps1_set_deboot()
{
	g_default_boot = 0;
	sensor_attr_check(g_default_boot, 0);
	return;
}

static int jxf37ps1_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor1(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("jxf37ps1 init default boot:%d %dx%d fps:0x%x(%dfps)\n", g_default_boot, jxf37ps1_win_sizes[g_default_boot].width, jxf37ps1_win_sizes[g_default_boot].height,
		   jxf37ps1_win_sizes[g_default_boot].fps, (jxf37ps1_win_sizes[g_default_boot].fps>>16)/(jxf37ps1_win_sizes[g_default_boot].fps&0xffff));

	jxf37ps1_attr.dgain.max = 4096;
	jxf37ps1_attr.dgain.min = 1024;

	jxf37ps1_attr.sensor_ctrl.set_integration_time = jxf37ps1_set_integration_time;
	jxf37ps1_attr.sensor_ctrl.set_analog_gain = jxf37ps1_set_analog_gain;
	jxf37ps1_attr.sensor_ctrl.set_fps = jxf37ps1_set_fps;

	sensor_attr_check(default_boot, vi_interface);

	sensor_common->set_intt_common = jxf37ps1_set_integration_time;
	sensor_common->set_again_common = jxf37ps1_set_analog_gain;
	sensor_common->array_func = jxf37ps1_write_array;
	sensor_common->small_to_large_common = jxf37ps1_to_large;
	sensor_common->set_deboot_common = jxf37ps1_set_deboot;
	sensor_common->sensor_stream_on = jxf37ps1_stream_on;
	sensor_common->sensor_stream_off = jxf37ps1_stream_off;
	sensor_common->set_hvflip_common = jxf37ps1_set_hvflip;

	return &videoin;
}
