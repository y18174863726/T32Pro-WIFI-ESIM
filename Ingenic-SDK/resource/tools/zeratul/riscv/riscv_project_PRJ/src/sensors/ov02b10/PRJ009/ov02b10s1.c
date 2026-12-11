#include "riscv.h"
#include "sensor_common.h"
#include "riscv_sensor.h"
#include "tx-isp-common.h"
#include "tx-isp-core.h"

//#define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MIR_FLIP /**< 镜像翻转功能开关 */
static uint32_t g_default_boot = 0;
static uint32_t g_vinum = 1;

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

struct again_lut ov02b10s1_again_lut[] = {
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
	{0x21, 2112},
	{0x22, 2176},
	{0x23, 2240},
	{0x24, 2304},
	{0x25, 2368},
	{0x26, 2432},
	{0x27, 2496},
	{0x28, 2560},
	{0x29, 2624},
	{0x2a, 2688},
	{0x2b, 2752},
	{0x2c, 2816},
	{0x2d, 2880},
	{0x2e, 2944},
	{0x2f, 3008},
	{0x30, 3072},
	{0x31, 3136},
	{0x32, 3200},
	{0x33, 3264},
	{0x34, 3328},
	{0x35, 3392},
	{0x36, 3456},
	{0x37, 3520},
	{0x38, 3584},
	{0x39, 3648},
	{0x3a, 3712},
	{0x3b, 3776},
	{0x3c, 3840},
	{0x3d, 3904},
	{0x3e, 3968},
	{0x3f, 4032},
	{0x40, 4096},
	{0x41, 4160},
	{0x42, 4224},
	{0x43, 4288},
	{0x44, 4352},
	{0x45, 4416},
	{0x46, 4480},
	{0x47, 4544},
	{0x48, 4608},
	{0x49, 4672},
	{0x4a, 4736},
	{0x4b, 4800},
	{0x4c, 4864},
	{0x4d, 4928},
	{0x4e, 4992},
	{0x4f, 5056},
	{0x50, 5120},
	{0x51, 5184},
	{0x52, 5248},
	{0x53, 5312},
	{0x54, 5376},
	{0x55, 5440},
	{0x56, 5504},
	{0x57, 5568},
	{0x58, 5632},
	{0x59, 5696},
	{0x5a, 5760},
	{0x5b, 5824},
	{0x5c, 5888},
	{0x5d, 5952},
	{0x5e, 6016},
	{0x5f, 6080},
	{0x60, 6144},
	{0x61, 6208},
	{0x62, 6272},
	{0x63, 6336},
	{0x64, 6400},
	{0x65, 6464},
	{0x66, 6528},
	{0x67, 6592},
	{0x68, 6656},
	{0x69, 6720},
	{0x6a, 6784},
	{0x6b, 6848},
	{0x6c, 6912},
	{0x6d, 6976},
	{0x6e, 7040},
	{0x6f, 7104},
	{0x70, 7168},
	{0x71, 7232},
	{0x72, 7296},
	{0x73, 7360},
	{0x74, 7424},
	{0x75, 7488},
	{0x76, 7552},
	{0x77, 7616},
	{0x78, 7680},
	{0x79, 7744},
	{0x7a, 7808},
	{0x7b, 7872},
	{0x7c, 7936},
	{0x7d, 8000},
	{0x7e, 8064},
	{0x7f, 8128},
	{0x80, 8192},
	{0x81, 8256},
	{0x82, 8320},
	{0x83, 8384},
	{0x84, 8448},
	{0x85, 8512},
	{0x86, 8576},
	{0x87, 8640},
	{0x88, 8704},
	{0x89, 8768},
	{0x8a, 8832},
	{0x8b, 8896},
	{0x8c, 8960},
	{0x8d, 9024},
	{0x8e, 9088},
	{0x8f, 9152},
	{0x90, 9216},
	{0x91, 9280},
	{0x92, 9344},
	{0x93, 9408},
	{0x94, 9472},
	{0x95, 9536},
	{0x96, 9600},
	{0x97, 9664},
	{0x98, 9728},
	{0x99, 9792},
	{0x9a, 9856},
	{0x9b, 9920},
	{0x9c, 9984},
	{0x9d, 10048},
	{0x9e, 10112},
	{0x9f, 10176},
	{0xa0, 10240},
	{0xa1, 10304},
	{0xa2, 10368},
	{0xa3, 10432},
	{0xa4, 10496},
	{0xa5, 10560},
	{0xa6, 10624},
	{0xa7, 10688},
	{0xa8, 10752},
	{0xa9, 10816},
	{0xaa, 10880},
	{0xab, 10943},
	{0xac, 11008},
	{0xad, 11072},
	{0xae, 11136},
	{0xaf, 11200},
	{0xb0, 11263},
	{0xb1, 11328},
	{0xb2, 11392},
	{0xb3, 11455},
	{0xb4, 11520},
	{0xb5, 11584},
	{0xb6, 11648},
	{0xb7, 11712},
	{0xb8, 11775},
	{0xb9, 11840},
	{0xba, 11903},
	{0xbb, 11967},
	{0xbc, 12031},
	{0xbd, 12095},
	{0xbe, 12159},
	{0xbf, 12223},
	{0xc0, 12287},
	{0xc1, 12351},
	{0xc2, 12415},
	{0xc3, 12479},
	{0xc4, 12544},
	{0xc5, 12607},
	{0xc6, 12671},
	{0xc7, 12735},
	{0xc8, 12799},
	{0xc9, 12863},
	{0xca, 12927},
	{0xcb, 12991},
	{0xcc, 13055},
	{0xcd, 13119},
	{0xce, 13183},
	{0xcf, 13247},
	{0xd0, 13311},
	{0xd1, 13375},
	{0xd2, 13439},
	{0xd3, 13503},
	{0xd4, 13567},
	{0xd5, 13631},
	{0xd6, 13695},
	{0xd7, 13759},
	{0xd8, 13823},
	{0xd9, 13887},
	{0xda, 13951},
	{0xdb, 14015},
	{0xdc, 14079},
	{0xdd, 14143},
	{0xde, 14207},
	{0xdf, 14271},
	{0xe0, 14335},
	{0xe1, 14399},
	{0xe2, 14463},
	{0xe3, 14527},
	{0xe4, 14591},
	{0xe5, 14655},
	{0xe6, 14719},
	{0xe7, 14783},
	{0xe8, 14847},
	{0xe9, 14911},
	{0xea, 14975},
	{0xeb, 15039},
	{0xec, 15103},
	{0xed, 15167},
	{0xee, 15231},
	{0xef, 15295},
	{0xf0, 15359},
	{0xf1, 15423},
	{0xf2, 15487},
	{0xf3, 15551},
	{0xf4, 15615},
	{0xf5, 15679},
	{0xf6, 15743},
	{0xf7, 15807},
	{0xf8, 15871},
};

struct tx_isp_sensor_attribute ov02b10s1_attr;
unsigned int ov02b10s1_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
    /* Analog gain table */
    struct again_lut *lut = ov02b10s1_again_lut;
    while (lut->gain <= ov02b10s1_attr.again.max) {
        if (isp_gain == 0) {
            *sensor_again = lut[0].value;
            return 0;
        } else if (isp_gain < lut->gain) {
            *sensor_again = (lut - 1)->value;
            return (lut - 1)->gain;
        } else {
            if ((lut->gain == ov02b10s1_attr.again.max) && (isp_gain >= lut->gain)) {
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


unsigned int ov02b10s1_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

int ov02b10s1_set_integration_time(int value);
int ov02b10s1_set_analog_gain(int value);
struct tx_isp_mipi_bus ov02b10s1_mipi_linear = {
    .mode = SENSOR_MIPI_OTHER_MODE,
    .clk = 720,
    .lans = 1,
    .image_twidth = 1600,
    .image_theight = 1200,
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

struct tx_isp_dvp_bus ov02b10s1_dvp = {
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

struct tx_isp_sensor_attribute ov02b10s1_attr = {
    .name = "ov02b10s1",
    .chip_id = 0x530243,
    .cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
    .cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
    .cbus_device = 0x3c,
    .sensor_ctrl.alloc_again = ov02b10s1_alloc_again,
    .sensor_ctrl.alloc_dgain = ov02b10s1_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
    .sensor_ctrl.alloc_again_short = ov02b10s1_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

    .dgain = {0},
    .dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
    .attr = &ov02b10s1_attr,
};

/*
 * the order of the ov02b10s1_win_sizes is [full_resolution, preview_resolution].
 */
static struct tx_isp_sensor_win_setting ov02b10s1_win_sizes[] = {
    {
        .width          = 1600,
        .height         = 1200,
        .fps            = 25 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        //.regs           = ov02b10s1_init_regs_1600_1200_25fps_mipi,
		.regs			= NULL,
    },
};

static struct tx_isp_sensor_win_setting *wsize = &ov02b10s1_win_sizes[0];

//不修改
static int ov02b10s1_write_array(unsigned int vinum, void *reglist)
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

static int ov02b10s1_attr_set(struct tx_isp_sensor_win_setting *wise)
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
		wsize = &ov02b10s1_win_sizes[0];
		ov02b10s1_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		ov02b10s1_attr.again.value = 65536;
		ov02b10s1_attr.again.max = 15871;
		ov02b10s1_attr.again.min = 1024;
		ov02b10s1_attr.again.apply_delay = 2;

		ov02b10s1_attr.integration_time.value = 0x4;
		ov02b10s1_attr.integration_time.max = 1465 - 7;
		ov02b10s1_attr.integration_time.min = 4;
		ov02b10s1_attr.integration_time.apply_delay = 2;

		ov02b10s1_attr.total_width = 474;
		ov02b10s1_attr.total_height = 1465;

		ov02b10s1_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		ov02b10s1_attr.hcg.base_gain = ;
		ov02b10s1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		ov02b10s1_attr.again_short.value = ;
		ov02b10s1_attr.again_short.max = ;
		ov02b10s1_attr.again_short.min = ;
		ov02b10s1_attr.again_short.apply_delay = ;

		ov02b10s1_attr.integration_time_short.value = ;
		ov02b10s1_attr.integration_time_short.max = ;
		ov02b10s1_attr.integration_time_short.min = ;
		ov02b10s1_attr.integration_time_short.apply_delay = ;

		ov02b10s1_attr.wdr_cache = wdr_line * ov02b10s1_attr.total_width;

#ifdef SENSOR_HCG
		ov02b10s1_attr.hcg_short.base_gain = ;
		ov02b10s1_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(ov02b10s1_attr.mipi)), (void *)(&ov02b10s1_mipi_linear), sizeof(ov02b10s1_attr.mipi));
		break;
	default:
		printf("Have no this Setting Source!!!\n");
		break;
	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		ov02b10s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		ov02b10s1_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		ov02b10s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		ov02b10s1_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		ov02b10s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

    ov02b10s1_attr_set(wsize);
	return 0;
}

static int ov02b10s1_set_fps(int fps)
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
        printf("err: ov02b10s1 read err\n");
        return ret;
    }

    vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);
    vb = vts - vts_base;

    actual_sensor_write(g_vinum, 0xfd, (unsigned char)0x01);
    actual_sensor_write(g_vinum, 0x06, (unsigned char)(vb & 0xff));
    actual_sensor_write(g_vinum, 0x05, (unsigned char)(vb >> 8));
    actual_sensor_write(g_vinum, 0x01, (unsigned char)0x01);
    if (0 != ret) {
        printf("err: ov02b10s1_write err\n");
        return ret;
    }

    videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
    /* Linear mode */
    ov02b10s1_attr.total_height = vts;
    ov02b10s1_attr.integration_time.max = vts - 4;
#else
    /* WDR mode */
    ov02b10s1_attr.total_height = vts;
    ov02b10s1_attr.integration_time.max = vts - xx;
    ov02b10s1_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

    return ret;
}

static struct regval_list ov02b10s1_stream_on_mipi[] = {
	{0xfd, 0x03},
	{0xc2, 0x01},
	{0xfb, 0x01},
    {SENSOR_REG_END, 0x00}, /* END MARKER */
};

static struct regval_list ov02b10s1_stream_off_mipi[] = {
	{0xfd, 0x03},
	{0xc2, 0x00},
	{0xfb, 0x01},
    {SENSOR_REG_END, 0x00}, /* END MARKER */
};

void ov02b10s1_stream_on()
{
	ov02b10s1_write_array(g_vinum, ov02b10s1_stream_on_mipi);
	return;
}

void ov02b10s1_stream_off()
{
	ov02b10s1_write_array(g_vinum, ov02b10s1_stream_off_mipi);
	return;
}

int ov02b10s1_set_integration_time(int value)
{
	int ret = 0;
    int it = value;
    ret += actual_sensor_write(g_vinum,0xfd, (unsigned char)(0x01));
    ret += actual_sensor_write(g_vinum,0x0e, (unsigned char)((it >> 8) & 0xff));
    ret += actual_sensor_write(g_vinum,0x0f, (unsigned char)(it & 0xff));
    ret += actual_sensor_write(g_vinum,0xfe, (unsigned char)(0x02));
	if (ret < 0) {
		printf("ov02b10s1_write error  %d\n" ,__LINE__ );
		return ret;
	}

	//int i3e00 = actual_sensor_read(g_vinum, 0x3e00);
	//int i3e01 = actual_sensor_read(g_vinum, 0x3e01);
	//int i3e02 = actual_sensor_read(g_vinum, 0x3e02);
	/* printf("ov02b10s1_set_integration_time %d read 03:0x%x 04:0x%x\n", it, (unsigned char)((it >> 8) & 0xff), (unsigned char)(it & 0xff)); */
	return 0;
}

int ov02b10s1_set_analog_gain(int value)
{
	int ret = 0;
    int again = value;
    ret += actual_sensor_write(g_vinum,0xfd, (unsigned char)(0x01));
    ret += actual_sensor_write(g_vinum,0x22, (unsigned char)(again & 0xff));
    ret += actual_sensor_write(g_vinum,0xfe, (unsigned char)(0x02));

	//int i3e08 = actual_sensor_read(g_vinum, 0x3e08);
	//int i3e09 = actual_sensor_read(g_vinum, 0x3e09);
	/* printf("ov02b10s1_set_analog_gain 0x%x\n", value); */
    return ret;
}

void ov02b10s1_to_large()
{
	//ov02b10s1_write_array(g_vinum, ov02b10s1_init_regs_1920_1080_15fps_mipi_master);
	/* ov02b10s1_write_array(g_vinum, ov02b10s1_init_regs_1920_1080_15fps_mipi_master_test); */
	return;
}

void ov02b10s1_set_deboot()
{
	g_default_boot = 0;
	sensor_attr_check(g_default_boot, 0);
	return;
}

static int ov02b10s1_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor1(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("ov02b10s1 init default boot:%d fps:0x%x(%dfps)\n", g_default_boot, ov02b10s1_win_sizes[g_default_boot].fps, (ov02b10s1_win_sizes[g_default_boot].fps>>16)/(ov02b10s1_win_sizes[g_default_boot].fps&0xffff));
	ov02b10s1_attr.dgain.min = 1024;
	ov02b10s1_attr.dgain.max = 32768;

	ov02b10s1_attr.sensor_ctrl.set_integration_time = ov02b10s1_set_integration_time;
	ov02b10s1_attr.sensor_ctrl.set_analog_gain = ov02b10s1_set_analog_gain;
	ov02b10s1_attr.sensor_ctrl.set_fps = ov02b10s1_set_fps;

    sensor_attr_check(g_default_boot, vi_interface);
    sensor_common->set_intt_common = ov02b10s1_set_integration_time;
    sensor_common->set_again_common = ov02b10s1_set_analog_gain;
    sensor_common->array_func = ov02b10s1_write_array;
	sensor_common->small_to_large_common = ov02b10s1_to_large;
	sensor_common->set_deboot_common = ov02b10s1_set_deboot;
	sensor_common->sensor_stream_on = ov02b10s1_stream_on;
	sensor_common->sensor_stream_off = ov02b10s1_stream_off;
	sensor_common->set_hvflip_common = ov02b10s1_set_hvflip;

    return &videoin;
}
