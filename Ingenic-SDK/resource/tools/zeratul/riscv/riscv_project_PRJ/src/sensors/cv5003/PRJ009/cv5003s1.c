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
static uint32_t g_vi_interface = 0;
static uint32_t g_vinum = 1;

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
    unsigned int value;
    unsigned int gain;
};

struct again_lut cv5003s1_again_lut[] = {
	{0,1024},
	{1,1060},
	{2,1097},
	{3,1136},
	{4,1176},
	{5,1217},
	{6,1260},
	{7,1304},
	{8,1350},
	{9,1397},
	{10,1446},
	{11,1497},
	{12,1550},
	{13,1604},
	{14,1661},
	{15,1719},
	{16,1780},
	{17,1842},
	{18,1907},
	{19,1974},
	{20,2043},
	{21,2115},
	{22,2189},
	{23,2266},
	{24,2346},
	{25,2428},
	{26,2514},
	{27,2602},
	{28,2693},
	{29,2788},
	{30,2886},
	{31,2987},
	{32,3092},
	{33,3201},
	{34,3314},
	{35,3430},
	{36,3551},
	{37,3675},
	{38,3805},
	{39,3938},
	{40,4077},
	{41,4220},
	{42,4368},
	{43,4522},
	{44,4681},
	{45,4845},
	{46,5015},
	{47,5192},
	{48,5374},
	{49,5563},
	{50,5758},
	{51,5961},
	{52,6170},
	{53,6387},
	{54,6612},
	{55,6844},
	{56,7084},
	{57,7333},
	{58,7591},
	{59,7858},
	{60,8134},
	{61,8420},
	{62,8716},
	{63,9022},
	{64,9339},
	{65,9667},
	{66,10007},
	{67,10359},
	{68,10723},
	{69,11099},
	{70,11489},
	{71,11893},
	{72,12311},
	{73,12744},
	{74,13192},
	{75,13655},
	{76,14135},
	{77,14632},
	{78,15146},
	{79,15678},
	{80,16229},
	{81,16800},
	{82,17390},
	{83,18001},
	{84,18634},
	{85,19289},
	{86,19966},
	{87,20668},
	{88,21394},
	{89,22146},
	{90,22925},
	{91,23730},
	{92,24564},
	{93,25427},
	{94,26321},
	{95,27246},
	{96,28203},
	{97,29194},
	{98,30220},
	{99,31282},
	{100,32382},
};
#endif /* SENSOR_AGAIN_TABLE */

struct tx_isp_sensor_attribute cv5003s1_attr;

unsigned int cv5003s1_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
    /* Analog gain table */
    struct again_lut *lut = cv5003s1_again_lut;
    while (lut->gain <= cv5003s1_attr.again.max) {
        if (isp_gain == 0) {
            *sensor_again = lut[0].value;
            return 0;
        } else if (isp_gain < lut->gain) {
            *sensor_again = (lut - 1)->value;
            return (lut - 1)->gain;
        } else {
            if ((lut->gain == cv5003s1_attr.again.max) && (isp_gain >= lut->gain)) {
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

unsigned int cv5003s1_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
    return 0;
}

struct tx_isp_mipi_bus cv5003s1_mipi_linear_1620P = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 792,
	.lans = 2,
	.image_twidth = 2880,
	.image_theight = 1620,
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

struct tx_isp_mipi_bus cv5003s1_mipi_linear = {
    .mode = SENSOR_MIPI_OTHER_MODE,
    .clk = 540,
    .lans = 2,
    .image_twidth = 2048,
    .image_theight = 1536,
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

struct tx_isp_dvp_bus cv5003s1_dvp = {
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

struct tx_isp_sensor_attribute cv5003s1_attr = {
    .name = "cv5003s1",
    .chip_id = 0x5002,
    .cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
    .cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
    .cbus_device = 0x35,
    .sensor_ctrl.alloc_again = cv5003s1_alloc_again,
    .sensor_ctrl.alloc_dgain = cv5003s1_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
    .sensor_ctrl.alloc_again_short = cv5003s1_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

    .dgain = {0},
    .dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
    .attr = &cv5003s1_attr,
};

static struct tx_isp_sensor_win_setting cv5003s1_win_sizes[] = {
    {
        .width          = 2880,
        .height         = 1620,
        .fps            = 30 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        /* .regs           = cv5003s1_init_regs_2048_1536_30fps_mipi, */
        .regs           = NULL,
    },
    {
        .width          = 2880,
        .height         = 1620,
        .fps            = 60 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        /* .regs           = cv5003s1_init_regs_2048_1536_60fps_mipi, */
        .regs           = NULL,
    },
};

static struct tx_isp_sensor_win_setting *wsize = &cv5003s1_win_sizes[0];

static struct regval_list cv5003s1_stream_on_mipi[] = {
    {0x3000, 0x00},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list cv5003s1_stream_off_mipi[] = {
    {0x3000, 0x01},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

//不修改
static int cv5003s1_write(unsigned int vinum, uint16_t reg, uint16_t val)
{
	return actual_sensor_write(vinum, reg, val);
}

static int cv5003s1_read(unsigned int vinum, uint16_t reg, unsigned char *val)
{
	int ret = actual_sensor_read(vinum, reg);

	if (ret < 0)
		return ret;
	*val = ret & 0xff;
	return 0;
}

static int cv5003s1_write_array(unsigned int vinum, void *regval_list)
{
    uint32_t ret=0;
	uint32_t i = 1;
	/* uint32_t i = 1; */
	struct regval_list *vals = (struct regval_list *)regval_list;
#ifdef SENSOR_I2C_REG_8BIT
	while((uint8_t)vals->reg_num != SENSOR_REG_END)
	{
		if((uint8_t)vals->reg_num == SENSOR_REG_DELAY){
			printf_debug("cv5003s1 send reg_delay:%d\n",vals->value);
			riscv_mdelay((uint32_t)vals->value);
		}else{
			/* printf("{0x%04x, 0x%02x}\n", vals->reg_num, vals->value); */
			ret = cv5003s1_write(g_vinum, vals->reg_num, vals->value);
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
            printf_debug("cv5003s1 send reg_delay:%d\n",vals->value);
            riscv_mdelay((uint32_t)vals->value);
        }else{
            /* printf("send regnum[%d]:0x%x regval:0x%x\n",i++,vals->reg_num,vals->value); */ 
            ret = cv5003s1_write(g_vinum, vals->reg_num, vals->value );
            if(ret != 0){
                return -1;
            }
        }
        vals++;
    }
#endif
    return 0;
}

static int cv5003s1_attr_set(struct tx_isp_sensor_win_setting *wise)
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
        wsize = &cv5003s1_win_sizes[0];
        cv5003s1_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        cv5003s1_attr.again.value = 32381;
        cv5003s1_attr.again.max = 32382;
        cv5003s1_attr.again.min = 1024;
        cv5003s1_attr.again.apply_delay = 2;

        cv5003s1_attr.integration_time.value = -1;
        cv5003s1_attr.integration_time.max = 6600 - 8;
        cv5003s1_attr.integration_time.min = 2;
        cv5003s1_attr.integration_time.apply_delay = 2;

        cv5003s1_attr.total_width = 400;
        cv5003s1_attr.total_height = 6600;

        cv5003s1_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
        cv5003s1_attr.hcg.base_gain = ;
        cv5003s1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
        cv5003s1_attr.again_short.value = ;
        cv5003s1_attr.again_short.max = ;
        cv5003s1_attr.again_short.min = ;
        cv5003s1_attr.again_short.apply_delay = ;

        cv5003s1_attr.integration_time_short.value = ;
        cv5003s1_attr.integration_time_short.max = ;
        cv5003s1_attr.integration_time_short.min = ;
        cv5003s1_attr.integration_time_short.apply_delay = ;

        cv5003s1_attr.wdr_cache = wdr_line * cv5003s1_attr.total_width;

#ifdef SENSOR_HCG
        cv5003s1_attr.hcg_short.base_gain = ;
        cv5003s1_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

        memcpy((void *)(&(cv5003s1_attr.mipi)), (void *)(&cv5003s1_mipi_linear_1620P), sizeof(cv5003s1_attr.mipi));
        break;
    case 1:
        wsize = &cv5003s1_win_sizes[1];
        cv5003s1_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        cv5003s1_attr.again.value = -1;
        cv5003s1_attr.again.max = 32382;
        cv5003s1_attr.again.min = 1024;
        cv5003s1_attr.again.apply_delay = 2;

        cv5003s1_attr.integration_time.value = 0x683;
        cv5003s1_attr.integration_time.max = 1600 - 4;
        cv5003s1_attr.integration_time.min = 2;
        cv5003s1_attr.integration_time.apply_delay = 2;

        cv5003s1_attr.total_width = 1125;
        cv5003s1_attr.total_height = 1600;

        cv5003s1_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
        cv5003s1_attr.hcg.base_gain = ;
        cv5003s1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
        cv5003s1_attr.again_short.value = ;
        cv5003s1_attr.again_short.max = ;
        cv5003s1_attr.again_short.min = ;
        cv5003s1_attr.again_short.apply_delay = ;

        cv5003s1_attr.integration_time_short.value = ;
        cv5003s1_attr.integration_time_short.max = ;
        cv5003s1_attr.integration_time_short.min = ;
        cv5003s1_attr.integration_time_short.apply_delay = ;

        cv5003s1_attr.wdr_cache = wdr_line * cv5003s1_attr.total_width;

#ifdef SENSOR_HCG
        cv5003s1_attr.hcg_short.base_gain = ;
        cv5003s1_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

        memcpy((void *)(&(cv5003s1_attr.mipi)), (void *)(&cv5003s1_mipi_linear), sizeof(cv5003s1_attr.mipi));
        cv5003s1_attr.mipi.clk = 1080;
        break;
	default:
		printf("Have no this Setting Source!!!\n");
	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		cv5003s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		cv5003s1_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		cv5003s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		cv5003s1_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		cv5003s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

    cv5003s1_attr_set(wsize);
	return 0;
}

int cv5003s1_set_integration_time(int value)
{
	int ret = 0;
    int it = value;
    /*set integration time*/
  	int shr0 = 0;
	shr0 = cv5003s1_attr.total_height - it;
	shr0 = ((shr0 >> 1) << 1);
	
	ret += cv5003s1_write(g_vinum, 0x304a, ((shr0 >> 16) & 0xf)); 
	ret += cv5003s1_write(g_vinum, 0x3049, (unsigned char)((shr0 >> 8) & 0xff));  
	ret += cv5003s1_write(g_vinum, 0x3048, (unsigned char)(shr0 & 0xff));  
	if (ret < 0) {
		printf("cv5003s1_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

int cv5003s1_set_analog_gain(int value)
{
	int ret = 0;
	int again = value;

    /*set sensor analog gain*/
	ret += cv5003s1_write(g_vinum, 0x3114, (unsigned char)(again & 0xff));
	if (ret < 0) {
		printf("cv5003s1_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

static int cv5003s1_set_fps(int fps)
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
    cv5003s1_read(g_vinum, 0x320c, &val);
    hts = val << 8;
    cv5003s1_read(g_vinum, 0x320d, &val);
    hts |= val;
    if (0 != ret) {
        printf("err: cv5003s1 read err\n");
        return ret;
    }

    vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

    cv5003s1_write(g_vinum, 0x320f, (unsigned char) (vts & 0xff));
    cv5003s1_write(g_vinum, 0x320e, (unsigned char) (vts >> 8));
    if (0 != ret) {
        printf("err: cv5003s1_write err\n");
        return ret;
    }

    videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
    /* Linear mode */
    cv5003s1_attr.total_height = vts;
    cv5003s1_attr.integration_time.max = vts - 4;
#else
    /* WDR mode */
    cv5003s1_attr.total_height = vts;
    cv5003s1_attr.integration_time.max = vts - xx;
    cv5003s1_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

    return ret;
}

void cv5003s1_stream_on()
{
	cv5003s1_write_array(g_vinum, cv5003s1_stream_on_mipi);
	return;
}

void cv5003s1_stream_off()
{
	cv5003s1_write_array(g_vinum, cv5003s1_stream_off_mipi);
	return;
}

void cv5003s1_to_large()
{
	/* cv5003s1_write_array(g_vinum, cv5003s1_init_regs_2560_1440_30fps_mipi); */
	return;
}

void cv5003s1_set_deboot()
{
	g_default_boot = 1;
	sensor_attr_check(g_default_boot, g_vi_interface);
	return;
}

static int cv5003s1_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
#ifdef SENSOR_MIR_FLIP
	struct tx_isp_video_in *video = g_ispcore->vin[vinum];
	int ret = ISP_SUCCESS;
	unsigned char val = 0;
	unsigned int mbus_code = wsize->mbus_code;

	par->drop_frame = 0;
	par->reset = 0;

	/* 0x3028[0]: mirror, 0x3028[1]: flip */
	ret = cv5003s1_read(vinum, 0x3028, &val);
	switch (par->hvflip) {
		case TX_ISP_SENSOR_HVFLIP_NOMAL:
			val &= 0xfc;
			mbus_code = TISP_VI_FMT_SRGGB10_1X10;
			break;
		case TX_ISP_SENSOR_HVFLIP_HFLIP:
			val = ((val & 0xfc) | 0x01);
			mbus_code = TISP_VI_FMT_SGRBG10_1X10;
			break;
		case TX_ISP_SENSOR_HVFLIP_VFLIP:
			val = ((val & 0xfc) | 0x02);
			mbus_code = TISP_VI_FMT_SGBRG10_1X10;
			break;
		case TX_ISP_SENSOR_HVFLIP_HVFLIP:
			val = ((val & 0xfc) | 0x03);
			mbus_code = TISP_VI_FMT_SBGGR10_1X10;
			break;
		default:
			return -1;
	}
	ret += cv5003s1_write(vinum, 0x3028, val);

	/* Sensor翻转时要确认Bayer阵列是否跟着变化；本Sensor翻转会切Bayer格式，所以需要同步更新mbus格式。 */
	video->hvflip_mode = par->hvflip;
	if (ret == ISP_SUCCESS) {
		video->mbus.code = mbus_code;
		video->mbus_change = 1;
	}

	return ret;
#else
	return -1;
#endif /* SENSOR_MIR_FLIP */
}
struct tx_isp_video_in *init_sensor1(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	g_vi_interface = vi_interface;
	printf_info("cv5003s1 init default boot:%d vi_interface:%d\n", g_default_boot, g_vi_interface);
	cv5003s1_attr.dgain.min = 1024;
	cv5003s1_attr.dgain.max = 4096;

	cv5003s1_attr.sensor_ctrl.set_integration_time = cv5003s1_set_integration_time;
	cv5003s1_attr.sensor_ctrl.set_analog_gain = cv5003s1_set_analog_gain;
	cv5003s1_attr.sensor_ctrl.set_fps = cv5003s1_set_fps;

    sensor_attr_check(g_default_boot, g_vi_interface);
    /* 交班给大核：让它按同一档选 init 寄存器表 */
    set_actual_deboot(g_vinum, g_default_boot);

    sensor_common->set_intt_common = cv5003s1_set_integration_time;
    sensor_common->set_again_common = cv5003s1_set_analog_gain;
    sensor_common->array_func = cv5003s1_write_array;
	sensor_common->small_to_large_common = cv5003s1_to_large;
	sensor_common->set_deboot_common = cv5003s1_set_deboot;
	sensor_common->sensor_stream_on = cv5003s1_stream_on;
	sensor_common->sensor_stream_off = cv5003s1_stream_off;
	sensor_common->set_hvflip_common = cv5003s1_set_hvflip;

    return &videoin;
}
