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

struct again_lut sc301iot_again_lut[] = {
    {0x80, 1024},
    {0x84, 1056},
    {0x88, 1089},
    {0x8c, 1120},
    {0x90, 1152},
    {0x94, 1184},
    {0x98, 1216},
    {0x9c, 1248},
    {0xa0, 1280},
    {0xa4, 1312},
    {0xa8, 1344},
    {0xac, 1376},
    {0xb0, 1408},
    {0xb4, 1440},
    {0xb8, 1473},
    {0xbc, 1504},
    {0xc0, 1536},
    {0xc4, 1568},
    {0xc8, 1601},
    {0x4080, 1607},
    {0x4084, 1657},
    {0x4088, 1708},
    {0x408c, 1757},
    {0x4090, 1807},
    {0x4094, 1858},
    {0x4098, 1909},
    {0x409c, 1959},
    {0x40a0, 2008},
    {0x40a4, 2058},
    {0x40a8, 2109},
    {0x40ac, 2159},
    {0x40b0, 2209},
    {0x40b4, 2259},
    {0x40b8, 2310},
    {0x40bc, 2359},
    {0x40c0, 2409},
    {0x40c4, 2460},
    {0x40c8, 2511},
    {0x40cc, 2560},
    {0x40d0, 2610},
    {0x40d4, 2660},
    {0x40d8, 2712},
    {0x40dc, 2762},
    {0x40e0, 2811},
    {0x40e4, 2861},
    {0x40e8, 2912},
    {0x40ec, 2962},
    {0x40f0, 3012},
    {0x40f4, 3062},
    {0x40f8, 3113},
    {0x40fc, 3163},
    {0x4880, 3213},
    {0x4884, 3313},
    {0x4888, 3416},
    {0x488c, 3515},
    {0x4890, 3615},
    {0x4894, 3715},
    {0x4898, 3817},
    {0x489c, 3917},
    {0x48a0, 4017},
    {0x48a4, 4116},
    {0x48a8, 4219},
    {0x48ac, 4318},
    {0x48b0, 4419},
    {0x48b4, 4518},
    {0x48b8, 4620},
    {0x48bc, 4721},
    {0x48c0, 4820},
    {0x48c4, 4919},
    {0x48c8, 5023},
    {0x48cc, 5122},
    {0x48d0, 5221},
    {0x48d4, 5322},
    {0x48d8, 5424},
    {0x48dc, 5523},
    {0x48e0, 5623},
    {0x48e4, 5723},
    {0x48e8, 5825},
    {0x48ec, 5925},
    {0x48f0, 6025},
    {0x48f4, 6125},
    {0x48f8, 6227},
    {0x48fc, 6327},
    {0x4980, 6427},
    {0x4984, 6626},
    {0x4988, 6831},
    {0x498c, 7031},
    {0x4990, 7230},
    {0x4994, 7429},
    {0x4998, 7635},
    {0x499c, 7834},
    {0x49a0, 8033},
    {0x49a4, 8233},
    {0x49a8, 8438},
    {0x49ac, 8637},
    {0x49b0, 8837},
    {0x49b4, 9036},
    {0x49b8, 9242},
    {0x49bc, 9440},
    {0x49c0, 9640},
    {0x49c4, 9840},
    {0x49c8, 10044},
    {0x49cc, 10244},
    {0x49d0, 10443},
    {0x49d4, 10642},
    {0x49d8, 10848},
    {0x49dc, 11047},
    {0x49e0, 11247},
    {0x49e4, 11446},
    {0x49e8, 11651},
    {0x49ec, 11851},
    {0x49f0, 12049},
    {0x49f4, 12249},
    {0x49f8, 12455},
    {0x49fc, 12653},
    {0x4b80, 12853},
    {0x4b84, 13251},
    {0x4b88, 13663},
    {0x4b8c, 14062},
    {0x4b90, 14460},
    {0x4b94, 14858},
    {0x4b98, 15270},
    {0x4b9c, 15668},
    {0x4ba0, 16067},
    {0x4ba4, 16465},
    {0x4ba8, 16876},
    {0x4bac, 17275},
    {0x4bb0, 17673},
    {0x4bb4, 18071},
    {0x4bb8, 18483},
    {0x4bbc, 18881},
    {0x4bc0, 19280},
    {0x4bc4, 19678},
    {0x4bc8, 20090},
    {0x4bcc, 20488},
    {0x4bd0, 20886},
    {0x4bd4, 21285},
    {0x4bd8, 21696},
    {0x4bdc, 22095},
    {0x4be0, 22493},
    {0x4be4, 22891},
    {0x4be8, 23303},
    {0x4bec, 23701},
    {0x4bf0, 24100},
    {0x4bf4, 24498},
    {0x4bf8, 24910},
    {0x4bfc, 25308},
    {0x4f80, 25706},
    {0x4f84, 26503},
    {0x4f88, 27326},
    {0x4f8c, 28123},
    {0x4f90, 28920},
    {0x4f94, 29716},
    {0x4f98, 30540},
    {0x4f9c, 31336},
    {0x4fa0, 32133},
    {0x4fa4, 32930},
    {0x4fa8, 33753},
    {0x4fac, 34550},
    {0x4fb0, 35346},
    {0x4fb4, 36143},
    {0x4fb8, 36966},
    {0x4fbc, 37763},
    {0x4fc0, 38560},
    {0x4fc4, 39356},
    {0x4fc8, 40180},
    {0x4fcc, 40976},
    {0x4fd0, 41773},
    {0x4fd4, 42570},
    {0x4fd8, 43393},
    {0x4fdc, 44189},
    {0x4fe0, 44986},
    {0x4fe4, 45783},
    {0x4fe8, 46606},
    {0x4fec, 47403},
    {0x4ff0, 48200},
    {0x4ff4, 48996},
    {0x4ff8, 49819},
    {0x4ffc, 50616},
};
#endif /* SENSOR_AGAIN_TABLE */

struct tx_isp_sensor_attribute sc301iot_attr;

unsigned int sc301iot_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
    /* Analog gain table */
    struct again_lut *lut = sc301iot_again_lut;
    while (lut->gain <= sc301iot_attr.again.max) {
        if (isp_gain == 0) {
            *sensor_again = lut[0].value;
            return 0;
        } else if (isp_gain < lut->gain) {
            *sensor_again = (lut - 1)->value;
            return (lut - 1)->gain;
        } else {
            if ((lut->gain == sc301iot_attr.again.max) && (isp_gain >= lut->gain)) {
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

unsigned int sc301iot_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
    return 0;
}

struct tx_isp_mipi_bus sc301iot_mipi_linear = {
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

struct tx_isp_dvp_bus sc301iot_dvp = {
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

struct tx_isp_sensor_attribute sc301iot_attr = {
    .name = "sc301iot",
    .chip_id = 0xcc40,
    .cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
    .cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
    .cbus_device = 0x30,
    .sensor_ctrl.alloc_again = sc301iot_alloc_again,
    .sensor_ctrl.alloc_dgain = sc301iot_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
    .sensor_ctrl.alloc_again_short = sc301iot_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

    .dgain = {0},
    .dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
    .attr = &sc301iot_attr,
};

static struct tx_isp_sensor_win_setting sc301iot_win_sizes[] = {
    {
        .width          = 2048,
        .height         = 1536,
        .fps            = 30 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        /* .regs           = sc301iot_init_regs_2048_1536_30fps_mipi, */
        .regs           = NULL,
    },
    {
        .width          = 2048,
        .height         = 1536,
        .fps            = 60 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        /* .regs           = sc301iot_init_regs_2048_1536_60fps_mipi, */
        .regs           = NULL,
    },
};

static struct tx_isp_sensor_win_setting *wsize = &sc301iot_win_sizes[0];

static struct regval_list sc301iot_stream_on_mipi[] = {
    {0x0100, 0x01},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list sc301iot_stream_off_mipi[] = {
    {0x0100, 0x00},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

//不修改
static int sc301iot_write(unsigned int vinum, uint16_t reg, uint16_t val)
{
	return actual_sensor_write(vinum, reg, val);
}

static int sc301iot_read(unsigned int vinum, uint16_t reg, unsigned char *val)
{
	int ret = actual_sensor_read(vinum, reg);

	if (ret < 0)
		return ret;
	*val = ret & 0xff;
	return 0;
}

static int sc301iot_write_array(unsigned int vinum, void *regval_list)
{
    uint32_t ret=0;
	/* uint32_t i = 1; */
	struct regval_list *vals = (struct regval_list *)regval_list;
#ifdef SENSOR_I2C_REG_8BIT
	while((uint8_t)vals->reg_num != SENSOR_REG_END)
	{
		if((uint8_t)vals->reg_num == SENSOR_REG_DELAY){
			printf("sc301iot send reg_delay:%d\n",vals->value);
			riscv_mdelay((uint32_t)vals->value);
		}else{
			/* printf("{0x%04x, 0x%02x}\n", vals->reg_num, vals->value); */
			ret = sc301iot_write(g_vinum, vals->reg_num, vals->value);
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
            printf("sc301iot send reg_delay:%d\n",vals->value);
            riscv_mdelay((uint32_t)vals->value);
        }else{
            /* printf("send regnum[%d]:0x%x regval:0x%x\n",i++,vals->reg_num,vals->value); */ 
            ret = sc301iot_write(g_vinum, vals->reg_num, vals->value );
            if(ret != 0){
                return -1;
            }
        }
        vals++;
    }
#endif
    return 0;
}

static int sc301iot_attr_set(struct tx_isp_sensor_win_setting *wise)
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
        wsize = &sc301iot_win_sizes[0];
        sc301iot_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        sc301iot_attr.again.value = 65536;
        sc301iot_attr.again.max = 50616;
        sc301iot_attr.again.min = 1024;
        sc301iot_attr.again.apply_delay = 2;

        sc301iot_attr.integration_time.value = 0x683;
        sc301iot_attr.integration_time.max = 1600 - 4;
        sc301iot_attr.integration_time.min = 2;
        sc301iot_attr.integration_time.apply_delay = 2;

        sc301iot_attr.total_width = 1125;
        sc301iot_attr.total_height = 1600;

        sc301iot_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
        sc301iot_attr.hcg.base_gain = ;
        sc301iot_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
        sc301iot_attr.again_short.value = ;
        sc301iot_attr.again_short.max = ;
        sc301iot_attr.again_short.min = ;
        sc301iot_attr.again_short.apply_delay = ;

        sc301iot_attr.integration_time_short.value = ;
        sc301iot_attr.integration_time_short.max = ;
        sc301iot_attr.integration_time_short.min = ;
        sc301iot_attr.integration_time_short.apply_delay = ;

        sc301iot_attr.wdr_cache = wdr_line * sc301iot_attr.total_width;

#ifdef SENSOR_HCG
        sc301iot_attr.hcg_short.base_gain = ;
        sc301iot_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

        memcpy((void *)(&(sc301iot_attr.mipi)), (void *)(&sc301iot_mipi_linear), sizeof(sc301iot_attr.mipi));
        break;
    case 1:
        wsize = &sc301iot_win_sizes[1];
        sc301iot_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        sc301iot_attr.again.value = 65536;
        sc301iot_attr.again.max = 50616;
        sc301iot_attr.again.min = 1024;
        sc301iot_attr.again.apply_delay = 2;

        sc301iot_attr.integration_time.value = 0x683;
        sc301iot_attr.integration_time.max = 1600 - 4;
        sc301iot_attr.integration_time.min = 2;
        sc301iot_attr.integration_time.apply_delay = 2;

        sc301iot_attr.total_width = 1125;
        sc301iot_attr.total_height = 1600;

        sc301iot_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
        sc301iot_attr.hcg.base_gain = ;
        sc301iot_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
        sc301iot_attr.again_short.value = ;
        sc301iot_attr.again_short.max = ;
        sc301iot_attr.again_short.min = ;
        sc301iot_attr.again_short.apply_delay = ;

        sc301iot_attr.integration_time_short.value = ;
        sc301iot_attr.integration_time_short.max = ;
        sc301iot_attr.integration_time_short.min = ;
        sc301iot_attr.integration_time_short.apply_delay = ;

        sc301iot_attr.wdr_cache = wdr_line * sc301iot_attr.total_width;

#ifdef SENSOR_HCG
        sc301iot_attr.hcg_short.base_gain = ;
        sc301iot_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

        memcpy((void *)(&(sc301iot_attr.mipi)), (void *)(&sc301iot_mipi_linear), sizeof(sc301iot_attr.mipi));
        sc301iot_attr.mipi.clk = 1080;
        break;
	default:
		printf("Have no this Setting Source!!!\n");
	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		sc301iot_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc301iot_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		sc301iot_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc301iot_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		sc301iot_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

    sc301iot_attr_set(wsize);
	return 0;
}

int sc301iot_set_integration_time(int value)
{
	int ret = 0;
    int it = value;
    /*set integration time*/
    ret += sc301iot_write(g_vinum, 0x3e00, (unsigned char)((it >> 12) & 0xf)); 
    ret += sc301iot_write(g_vinum, 0x3e01, (unsigned char)((it >> 4) & 0xff)); 
    ret += sc301iot_write(g_vinum, 0x3e02, (unsigned char)((it & 0xf) << 4));  
	if (ret < 0) {
		printf("sc301iot_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

int sc301iot_set_analog_gain(int value)
{
	int ret = 0;
	int again = value;

    /*set sensor analog gain*/
	ret += sc301iot_write(g_vinum, 0x3e09, (unsigned char)((again >> 8) & 0xff));
	ret += sc301iot_write(g_vinum, 0x3e07, (unsigned char)(again & 0xff));       
	if (ret < 0) {
		printf("sc301iot_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

static int sc301iot_set_fps(int fps)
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
    sc301iot_read(g_vinum, 0x320c, &val);
    hts = val << 8;
    sc301iot_read(g_vinum, 0x320d, &val);
    hts |= val;
    if (0 != ret) {
        printf("err: sc301iot read err\n");
        return ret;
    }

    vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

    sc301iot_write(g_vinum, 0x320f, (unsigned char) (vts & 0xff));
    sc301iot_write(g_vinum, 0x320e, (unsigned char) (vts >> 8));
    if (0 != ret) {
        printf("err: sc301iot_write err\n");
        return ret;
    }

    videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
    /* Linear mode */
    sc301iot_attr.total_height = vts;
    sc301iot_attr.integration_time.max = vts - 4;
#else
    /* WDR mode */
    sc301iot_attr.total_height = vts;
    sc301iot_attr.integration_time.max = vts - xx;
    sc301iot_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

    return ret;
}

void sc301iot_stream_on()
{
	sc301iot_write_array(g_vinum, sc301iot_stream_on_mipi);
	return;
}

void sc301iot_stream_off()
{
	sc301iot_write_array(g_vinum, sc301iot_stream_off_mipi);
	return;
}

void sc301iot_to_large()
{
	/* sc301iot_write_array(g_vinum, sc301iot_init_regs_2560_1440_30fps_mipi); */
	return;
}

void sc301iot_set_deboot()
{
	g_default_boot = 1;
	sensor_attr_check(g_default_boot, g_vi_interface);
	return;
}

static int sc301iot_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
#ifdef SENSOR_MIR_FLIP
	struct tx_isp_video_in *video = g_ispcore->vin[vinum];
	int ret = ISP_SUCCESS;
	unsigned int mbus_code = wsize->mbus_code;
	unsigned char val = 0;

	par->drop_frame = 0;
	par->reset = 0;

	/* 2'b01:mirror,2'b10:filp */
	ret = sc301iot_read(vinum, 0x3221, &val);
	switch (par->hvflip) {
		case TX_ISP_SENSOR_HVFLIP_NOMAL:
			val &= 0x99;
			break;
		case TX_ISP_SENSOR_HVFLIP_HFLIP:
			val = ((val & 0x99) | 0x06);
			break;
		case TX_ISP_SENSOR_HVFLIP_VFLIP:
			val = ((val & 0x99) | 0x60);
			break;
		case TX_ISP_SENSOR_HVFLIP_HVFLIP:
			val |= 0x66;
			break;
	}
	ret += sc301iot_write(vinum, 0x3221, val);

	/* Sensor翻转时要确认Bayer阵列是否跟着变化；本Sensor只翻转寄存器，不需要切Bayer格式。 */
	video->hvflip_mode = par->hvflip;
	if (ret == ISP_SUCCESS) {
		video->mbus.code = mbus_code;
		video->mbus_change = 0;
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
	printf("sc301iot init default boot:%d vi_interface:%d\n", g_default_boot, g_vi_interface);
	sc301iot_attr.dgain.min = 1024;
	sc301iot_attr.dgain.max = 4096;

	sc301iot_attr.sensor_ctrl.set_integration_time = sc301iot_set_integration_time;
	sc301iot_attr.sensor_ctrl.set_analog_gain = sc301iot_set_analog_gain;
	sc301iot_attr.sensor_ctrl.set_fps = sc301iot_set_fps;

    sensor_attr_check(g_default_boot, g_vi_interface);

    sensor_common->set_intt_common = sc301iot_set_integration_time;
    sensor_common->set_again_common = sc301iot_set_analog_gain;
    sensor_common->array_func = sc301iot_write_array;
	sensor_common->small_to_large_common = sc301iot_to_large;
	sensor_common->set_deboot_common = sc301iot_set_deboot;
	sensor_common->sensor_stream_on = sc301iot_stream_on;
	sensor_common->sensor_stream_off = sc301iot_stream_off;
	sensor_common->set_hvflip_common = sc301iot_set_hvflip;

    return &videoin;
}
