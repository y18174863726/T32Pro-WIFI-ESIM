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
	{0x10, 0},
	{0x11, 5731},
	{0x12, 11136},
	{0x13, 16247},
	{0x14, 21097},
	{0x15, 25710},
	{0x16, 30108},
	{0x17, 34311},
	{0x18, 38335},
	{0x19, 42195},
	{0x1a, 45903},
	{0x1b, 49471},
	{0x1c, 52910},
	{0x1d, 56227},
	{0x1e, 59433},
	{0x1f, 62533},
	{0x20, 65535},
	{0x21, 68444},
	{0x22, 71266},
	{0x23, 74007},
	{0x24, 76671},
	{0x25, 79261},
	{0x26, 81782},
	{0x27, 84238},
	{0x28, 86632},
	{0x29, 88967},
	{0x2a, 91245},
	{0x2b, 93470},
	{0x2c, 95643},
	{0x2d, 97768},
	{0x2e, 99846},
	{0x2f, 101879},
	{0x30, 103870},
	{0x31, 105820},
	{0x32, 107730},
	{0x33, 109602},
	{0x34, 111438},
	{0x35, 113239},
	{0x36, 115006},
	{0x37, 116741},
	{0x38, 118445},
	{0x39, 120118},
	{0x3a, 121762},
	{0x3b, 123379},
	{0x3c, 124968},
	{0x3d, 126530},
	{0x3e, 128068},
	{0x3f, 129581},
	{0x40, 131070},
	{0x41, 132535},
	{0x42, 133979},
	{0x43, 135401},
	{0x44, 136801},
	{0x45, 138182},
	{0x46, 139542},
	{0x47, 140883},
	{0x48, 142206},
	{0x49, 143510},
	{0x4a, 144796},
	{0x4b, 146065},
	{0x4c, 147317},
	{0x4d, 148553},
	{0x4e, 149773},
	{0x4f, 150978},
	{0x50, 152167},
	{0x51, 153342},
	{0x52, 154502},
	{0x53, 155648},
	{0x54, 156780},
	{0x55, 157899},
	{0x56, 159005},
	{0x57, 160098},
	{0x58, 161178},
	{0x59, 162247},
	{0x5a, 163303},
	{0x5b, 164348},
	{0x5c, 165381},
	{0x5d, 166403},
	{0x5e, 167414},
	{0x5f, 168415},
	{0x60, 169405},
	{0x61, 170385},
	{0x62, 171355},
	{0x63, 172314},
	{0x64, 173265},
	{0x65, 174205},
	{0x66, 175137},
	{0x67, 176059},
	{0x68, 176973},
	{0x69, 177878},
	{0x6a, 178774},
	{0x6b, 179662},
	{0x6c, 180541},
	{0x6d, 181412},
	{0x6e, 182276},
	{0x6f, 183132},
	{0x70, 183980},
	{0x71, 184820},
	{0x72, 185653},
	{0x73, 186479},
	{0x74, 187297},
	{0x75, 188109},
	{0x76, 188914},
	{0x77, 189711},
	{0x78, 190503},
	{0x79, 191287},
	{0x7a, 192065},
	{0x7b, 192837},
	{0x7c, 193603},
	{0x7d, 194362},
	{0x7e, 195116},
	{0x7f, 195863},
	{0x80, 196605},
	{0x81, 197340},
	{0x82, 198070},
	{0x83, 198795},
	{0x84, 199514},
	{0x85, 200227},
	{0x86, 200936},
	{0x87, 201639},
	{0x88, 202336},
	{0x89, 203029},
	{0x8a, 203717},
	{0x8b, 204399},
	{0x8c, 205077},
	{0x8d, 205750},
	{0x8e, 206418},
	{0x8f, 207082},
	{0x90, 207741},
	{0x91, 208395},
	{0x92, 209045},
	{0x93, 209690},
	{0x94, 210331},
	{0x95, 210968},
	{0x96, 211600},
	{0x97, 212228},
	{0x98, 212852},
	{0x99, 213472},
	{0x9a, 214088},
	{0x9b, 214700},
	{0x9c, 215308},
	{0x9d, 215912},
	{0x9e, 216513},
	{0x9f, 217109},
	{0xa0, 217702},
	{0xa1, 218291},
	{0xa2, 218877},
	{0xa3, 219458},
	{0xa4, 220037},
	{0xa5, 220611},
	{0xa6, 221183},
	{0xa7, 221751},
	{0xa8, 222315},
	{0xa9, 222876},
	{0xaa, 223434},
	{0xab, 223988},
	{0xac, 224540},
	{0xad, 225088},
	{0xae, 225633},
	{0xaf, 226175},
	{0xb0, 226713},
	{0xb1, 227249},
	{0xb2, 227782},
	{0xb3, 228311},
	{0xb4, 228838},
	{0xb5, 229362},
	{0xb6, 229883},
	{0xb7, 230401},
	{0xb8, 230916},
	{0xb9, 231429},
	{0xba, 231938},
	{0xbb, 232445},
	{0xbc, 232949},
	{0xbd, 233451},
	{0xbe, 233950},
	{0xbf, 234446},
	{0xc0, 234940},
	{0xc1, 235431},
	{0xc2, 235920},
	{0xc3, 236406},
	{0xc4, 236890},
	{0xc5, 237371},
	{0xc6, 237849},
	{0xc7, 238326},
	{0xc8, 238800},
	{0xc9, 239271},
	{0xca, 239740},
	{0xcb, 240207},
	{0xcc, 240672},
	{0xcd, 241134},
	{0xce, 241594},
	{0xcf, 242052},
	{0xd0, 242508},
	{0xd1, 242961},
	{0xd2, 243413},
	{0xd3, 243862},
	{0xd4, 244309},
	{0xd5, 244754},
	{0xd6, 245197},
	{0xd7, 245637},
	{0xd8, 246076},
	{0xd9, 246513},
	{0xda, 246947},
	{0xdb, 247380},
	{0xdc, 247811},
	{0xdd, 248240},
	{0xde, 248667},
	{0xdf, 249091},
	{0xe0, 249515},
	{0xe1, 249936},
	{0xe2, 250355},
	{0xe3, 250772},
	{0xe4, 251188},
	{0xe5, 251602},
	{0xe6, 252014},
	{0xe7, 252424},
	{0xe8, 252832},
	{0xe9, 253239},
	{0xea, 253644},
	{0xeb, 254047},
	{0xec, 254449},
	{0xed, 254848},
	{0xee, 255246},
	{0xef, 255643},
	{0xf0, 256038},
	{0xf1, 256431},
	{0xf2, 256822},
	{0xf3, 257212},
	{0xf4, 257600},
	{0xf5, 257987},
	{0xf6, 258372},
	{0xf7, 258756},
	{0xf8, 259138},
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
		ov02b10s1_attr.again.max = 259138;
		ov02b10s1_attr.again.min = 0;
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
