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
    unsigned int value;
    unsigned int gain;
};

struct again_lut cv5003_again_lut[] = {
	{0,0},
	{1,3266},
	{2,6531},
	{3,9797},
	{4,13062},
	{5,16328},
	{6,19594},
	{7,22859},
	{8,26125},
	{9,29390},
	{10,32656},
	{11,35921},
	{12,39187},
	{13,42453},
	{14,45718},
	{15,48984},
	{16,52249},
	{17,55515},
	{18,58781},
	{19,62046},
	{20,65312},
	{21,68577},
	{22,71843},
	{23,75109},
	{24,78374},
	{25,81640},
	{26,84905},
	{27,88171},
	{28,91436},
	{29,94702},
	{30,97968},
	{31,101233},
	{32,104499},
	{33,107764},
	{34,111030},
	{35,114296},
	{36,117561},
	{37,120827},
	{38,124092},
	{39,127358},
	{40,130624},
	{41,133889},
	{42,137155},
	{43,140420},
	{44,143686},
	{45,146951},
	{46,150217},
	{47,153483},
	{48,156748},
	{49,160014},
	{50,163279},
	{51,166545},
	{52,169811},
	{53,173076},
	{54,176342},
	{55,179607},
	{56,182873},
	{57,186139},
	{58,189404},
	{59,192670},
	{60,195935},
	{61,199201},
	{62,202466},
	{63,205732},
	{64,208998},
	{65,212263},
	{66,215529},
	{67,218794},
	{68,222060},
	{69,225326},
	{70,228591},
	{71,231857},
	{72,235122},
	{73,238388},
	{74,241654},
	{75,244919},
	{76,248185},
	{77,251450},
	{78,254716},
	{79,257981},
	{80,261247},
	{81,264513},
	{82,267778},
	{83,271044},
	{84,274309},
	{85,277575},
	{86,280841},
	{87,284106},
	{88,287372},
	{89,290637},
	{90,293903},
	{91,297169},
	{92,300434},
	{93,303700},
	{94,306965},
	{95,310231},
	{96,313496},
	{97,316762},
	{98,320028},
	{99,323293},
	{100,326559},
};
#endif /* SENSOR_AGAIN_TABLE */

struct tx_isp_sensor_attribute cv5003_attr;

unsigned int cv5003_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
    /* Analog gain table */
    struct again_lut *lut = cv5003_again_lut;
    while (lut->gain <= cv5003_attr.again.max) {
        if (isp_gain == 0) {
            *sensor_again = lut[0].value;
            return 0;
        } else if (isp_gain < lut->gain) {
            *sensor_again = (lut - 1)->value;
            return (lut - 1)->gain;
        } else {
            if ((lut->gain == cv5003_attr.again.max) && (isp_gain >= lut->gain)) {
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

unsigned int cv5003_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
    return 0;
}

struct tx_isp_mipi_bus cv5003_mipi_linear_1620P = {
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

struct tx_isp_mipi_bus cv5003_mipi_linear = {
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

struct tx_isp_dvp_bus cv5003_dvp = {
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

struct tx_isp_sensor_attribute cv5003_attr = {
    .name = "cv5003",
    .chip_id = 0x5002,
    .cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
    .cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
    .cbus_device = 0x35,
    .sensor_ctrl.alloc_again = cv5003_alloc_again,
    .sensor_ctrl.alloc_dgain = cv5003_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
    .sensor_ctrl.alloc_again_short = cv5003_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

    .dgain = {0},
    .dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
    .attr = &cv5003_attr,
};

static struct tx_isp_sensor_win_setting cv5003_win_sizes[] = {
    {
        .width          = 2880,
        .height         = 1620,
        .fps            = 30 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        /* .regs           = cv5003_init_regs_2048_1536_30fps_mipi, */
        .regs           = NULL,
    },
    {
        .width          = 2880,
        .height         = 1620,
        .fps            = 60 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        /* .regs           = cv5003_init_regs_2048_1536_60fps_mipi, */
        .regs           = NULL,
    },
};

static struct tx_isp_sensor_win_setting *wsize = &cv5003_win_sizes[0];

static struct regval_list cv5003_stream_on_mipi[] = {
    {0x3000, 0x00},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list cv5003_stream_off_mipi[] = {
    {0x3000, 0x01},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

//不修改
static int cv5003_write(unsigned int vinum, uint16_t reg, uint16_t val)
{
	return actual_sensor_write(vinum, reg, val);
}

static int cv5003_read(unsigned int vinum, uint16_t reg, unsigned char *val)
{
	int ret = actual_sensor_read(vinum, reg);

	if (ret < 0)
		return ret;
	*val = ret & 0xff;
	return 0;
}

static int cv5003_write_array(unsigned int vinum, void *regval_list)
{
    uint32_t ret=0;
	uint32_t i = 1;
	/* uint32_t i = 1; */
	struct regval_list *vals = (struct regval_list *)regval_list;
#ifdef SENSOR_I2C_REG_8BIT
	while((uint8_t)vals->reg_num != SENSOR_REG_END)
	{
		if((uint8_t)vals->reg_num == SENSOR_REG_DELAY){
			printf("cv5003 send reg_delay:%d\n",vals->value);
			riscv_mdelay((uint32_t)vals->value);
		}else{
			/* printf("{0x%04x, 0x%02x}\n", vals->reg_num, vals->value); */
			ret = cv5003_write(g_vinum, vals->reg_num, vals->value);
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
            printf("cv5003 send reg_delay:%d\n",vals->value);
            riscv_mdelay((uint32_t)vals->value);
        }else{
            /* printf("send regnum[%d]:0x%x regval:0x%x\n",i++,vals->reg_num,vals->value); */ 
            ret = cv5003_write(g_vinum, vals->reg_num, vals->value );
            if(ret != 0){
                return -1;
            }
        }
        vals++;
    }
#endif
    return 0;
}

static int cv5003_attr_set(struct tx_isp_sensor_win_setting *wise)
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
        wsize = &cv5003_win_sizes[0];
        cv5003_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        cv5003_attr.again.value = 32381;
        cv5003_attr.again.max = 326559;
        cv5003_attr.again.min = 0;
        cv5003_attr.again.apply_delay = 2;

        cv5003_attr.integration_time.value = -1;
        cv5003_attr.integration_time.max = 3300 - 8;
        cv5003_attr.integration_time.min = 2;
        cv5003_attr.integration_time.apply_delay = 2;

        cv5003_attr.total_width = 400;
        cv5003_attr.total_height = 3300;

        cv5003_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
        cv5003_attr.hcg.base_gain = ;
        cv5003_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
        cv5003_attr.again_short.value = ;
        cv5003_attr.again_short.max = ;
        cv5003_attr.again_short.min = ;
        cv5003_attr.again_short.apply_delay = ;

        cv5003_attr.integration_time_short.value = ;
        cv5003_attr.integration_time_short.max = ;
        cv5003_attr.integration_time_short.min = ;
        cv5003_attr.integration_time_short.apply_delay = ;

        cv5003_attr.wdr_cache = wdr_line * cv5003_attr.total_width;

#ifdef SENSOR_HCG
        cv5003_attr.hcg_short.base_gain = ;
        cv5003_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

        memcpy((void *)(&(cv5003_attr.mipi)), (void *)(&cv5003_mipi_linear_1620P), sizeof(cv5003_attr.mipi));
        break;
    case 1:
        wsize = &cv5003_win_sizes[1];
        cv5003_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        cv5003_attr.again.value = -1;
        cv5003_attr.again.max = 368791;
        cv5003_attr.again.min = 0;
        cv5003_attr.again.apply_delay = 2;

        cv5003_attr.integration_time.value = 0x683;
        cv5003_attr.integration_time.max = 1600 - 4;
        cv5003_attr.integration_time.min = 2;
        cv5003_attr.integration_time.apply_delay = 2;

        cv5003_attr.total_width = 1125;
        cv5003_attr.total_height = 1600;

        cv5003_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
        cv5003_attr.hcg.base_gain = ;
        cv5003_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
        cv5003_attr.again_short.value = ;
        cv5003_attr.again_short.max = ;
        cv5003_attr.again_short.min = ;
        cv5003_attr.again_short.apply_delay = ;

        cv5003_attr.integration_time_short.value = ;
        cv5003_attr.integration_time_short.max = ;
        cv5003_attr.integration_time_short.min = ;
        cv5003_attr.integration_time_short.apply_delay = ;

        cv5003_attr.wdr_cache = wdr_line * cv5003_attr.total_width;

#ifdef SENSOR_HCG
        cv5003_attr.hcg_short.base_gain = ;
        cv5003_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

        memcpy((void *)(&(cv5003_attr.mipi)), (void *)(&cv5003_mipi_linear), sizeof(cv5003_attr.mipi));
        cv5003_attr.mipi.clk = 1080;
        break;
	default:
		printf("Have no this Setting Source!!!\n");
	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		cv5003_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		cv5003_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		cv5003_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		cv5003_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		cv5003_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

    cv5003_attr_set(wsize);
	return 0;
}

int cv5003_set_integration_time(int value)
{
	int ret = 0;
    int it = value;
    /*set integration time*/
  	int shr0 = 0;
	shr0 = cv5003_attr.total_height - it;
	shr0 = ((shr0 >> 1) << 1);
	
	ret += cv5003_write(g_vinum, 0x304a, ((shr0 >> 16) & 0xf)); 
	ret += cv5003_write(g_vinum, 0x3049, (unsigned char)((shr0 >> 8) & 0xff));  
	ret += cv5003_write(g_vinum, 0x3048, (unsigned char)(shr0 & 0xff));  
	if (ret < 0) {
		printf("cv5003_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

int cv5003_set_analog_gain(int value)
{
	int ret = 0;
	int again = value;

    /*set sensor analog gain*/
	ret += cv5003_write(g_vinum, 0x3114, (unsigned char)(again & 0xff));
	if (ret < 0) {
		printf("cv5003_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

static int cv5003_set_fps(int fps)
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
    cv5003_read(g_vinum, 0x320c, &val);
    hts = val << 8;
    cv5003_read(g_vinum, 0x320d, &val);
    hts |= val;
    if (0 != ret) {
        printf("err: cv5003 read err\n");
        return ret;
    }

    vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

    cv5003_write(g_vinum, 0x320f, (unsigned char) (vts & 0xff));
    cv5003_write(g_vinum, 0x320e, (unsigned char) (vts >> 8));
    if (0 != ret) {
        printf("err: cv5003_write err\n");
        return ret;
    }

    videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
    /* Linear mode */
    cv5003_attr.total_height = vts;
    cv5003_attr.integration_time.max = vts - 4;
#else
    /* WDR mode */
    cv5003_attr.total_height = vts;
    cv5003_attr.integration_time.max = vts - xx;
    cv5003_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

    return ret;
}

void cv5003_stream_on()
{
	cv5003_write_array(g_vinum, cv5003_stream_on_mipi);
	return;
}

void cv5003_stream_off()
{
	cv5003_write_array(g_vinum, cv5003_stream_off_mipi);
	return;
}

void cv5003_to_large()
{
	/* cv5003_write_array(g_vinum, cv5003_init_regs_2560_1440_30fps_mipi); */
	return;
}

void cv5003_set_deboot()
{
	g_default_boot = 1;
	sensor_attr_check(g_default_boot, g_vi_interface);
	return;
}

static int cv5003_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
#ifdef SENSOR_MIR_FLIP
	struct tx_isp_video_in *video = g_ispcore->vin[vinum];
	int ret = ISP_SUCCESS;
	unsigned char val = 0;
	unsigned int mbus_code = wsize->mbus_code;

	par->drop_frame = 0;
	par->reset = 0;

	/* 0x3028[0]: mirror, 0x3028[1]: flip */
	ret = cv5003_read(vinum, 0x3028, &val);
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
	ret += cv5003_write(vinum, 0x3028, val);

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
struct tx_isp_video_in *init_sensor0(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	g_vi_interface = vi_interface;
	printf("cv5003 init default boot:%d vi_interface:%d\n", g_default_boot, g_vi_interface);
	cv5003_attr.dgain.min = 1024;
	cv5003_attr.dgain.max = 4096;

	cv5003_attr.sensor_ctrl.set_integration_time = cv5003_set_integration_time;
	cv5003_attr.sensor_ctrl.set_analog_gain = cv5003_set_analog_gain;
	cv5003_attr.sensor_ctrl.set_fps = cv5003_set_fps;

    sensor_attr_check(g_default_boot, g_vi_interface);

    sensor_common->set_intt_common = cv5003_set_integration_time;
    sensor_common->set_again_common = cv5003_set_analog_gain;
    sensor_common->array_func = cv5003_write_array;
	sensor_common->small_to_large_common = cv5003_to_large;
	sensor_common->set_deboot_common = cv5003_set_deboot;
	sensor_common->sensor_stream_on = cv5003_stream_on;
	sensor_common->sensor_stream_off = cv5003_stream_off;
	sensor_common->set_hvflip_common = cv5003_set_hvflip;

    return &videoin;
}
