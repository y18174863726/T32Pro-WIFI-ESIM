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
    {0x80, 0},
    {0x84, 2886},
    {0x88, 5776},
    {0x8c, 8494},
    {0x90, 11136},
    {0x94, 13706},
    {0x98, 16287},
    {0x9c, 18723},
    {0xa0, 21097},
    {0xa4, 23414},
    {0xa8, 25746},
    {0xac, 27953},
    {0xb0, 30109},
    {0xb4, 32217},
    {0xb8, 34345},
    {0xbc, 36361},
    {0xc0, 38336},
    {0xc4, 40270},
    {0xc8, 42226},
    {0x4080, 42588},
    {0x4084, 45495},
    {0x4088, 48373},
    {0x408c, 51055},
    {0x4090, 53717},
    {0x4094, 56306},
    {0x4098, 58877},
    {0x409c, 61331},
    {0x40a0, 63674},
    {0x40a4, 66007},
    {0x40a8, 68330},
    {0x40ac, 70508},
    {0x40b0, 72681},
    {0x40b4, 74804},
    {0x40b8, 76924},
    {0x40bc, 78914},
    {0x40c0, 80904},
    {0x40c4, 82852},
    {0x40c8, 84800},
    {0x40cc, 86633},
    {0x40d0, 88469},
    {0x40d4, 90269},
    {0x40d8, 92071},
    {0x40dc, 93805},
    {0x40e0, 95473},
    {0x40e4, 97146},
    {0x40e8, 98823},
    {0x40ec, 100438},
    {0x40f0, 101994},
    {0x40f4, 103556},
    {0x40f8, 105124},
    {0x40fc, 106636},
    {0x4880, 108124},
    {0x4884, 111002},
    {0x4888, 113909},
    {0x488c, 116619},
    {0x4890, 119253},
    {0x4894, 121842},
    {0x4898, 124413},
    {0x489c, 126842},
    {0x48a0, 129234},
    {0x48a4, 131543},
    {0x48a8, 133866},
    {0x48ac, 136066},
    {0x48b0, 138239},
    {0x48b4, 140340},
    {0x48b8, 142460},
    {0x48bc, 144491},
    {0x48c0, 146460},
    {0x48c4, 148388},
    {0x48c8, 150356},
    {0x48cc, 152207},
    {0x48d0, 154023},
    {0x48d4, 155823},
    {0x48d8, 157625},
    {0x48dc, 159341},
    {0x48e0, 161026},
    {0x48e4, 162699},
    {0x48e8, 164375},
    {0x48ec, 165974},
    {0x48f0, 167562},
    {0x48f4, 169108},
    {0x48f8, 170675},
    {0x48fc, 172187},
    {0x4980, 173660},
    {0x4984, 176553},
    {0x4988, 179431},
    {0x498c, 182155},
    {0x4990, 184803},
    {0x4994, 187365},
    {0x4998, 189949},
    {0x499c, 192378},
    {0x49a0, 194758},
    {0x49a4, 197079},
    {0x49a8, 199402},
    {0x49ac, 201614},
    {0x49b0, 203775},
    {0x49b4, 205876},
    {0x49b8, 208006},
    {0x49bc, 210017},
    {0x49c0, 211996},
    {0x49c4, 213934},
    {0x49c8, 215882},
    {0x49cc, 217743},
    {0x49d0, 219559},
    {0x49d4, 221350},
    {0x49d8, 223161},
    {0x49dc, 224877},
    {0x49e0, 226571},
    {0x49e4, 228235},
    {0x49e8, 229911},
    {0x49ec, 231518},
    {0x49f0, 233090},
    {0x49f4, 234644},
    {0x49f8, 236219},
    {0x49fc, 237715},
    {0x4b80, 239196},
    {0x4b84, 242081},
    {0x4b88, 244974},
    {0x4b8c, 247691},
    {0x4b90, 250332},
    {0x4b94, 252901},
    {0x4b98, 255485},
    {0x4b9c, 257920},
    {0x4ba0, 260294},
    {0x4ba4, 262609},
    {0x4ba8, 264944},
    {0x4bac, 267150},
    {0x4bb0, 269305},
    {0x4bb4, 271412},
    {0x4bb8, 273542},
    {0x4bbc, 275558},
    {0x4bc0, 277532},
    {0x4bc4, 279465},
    {0x4bc8, 281423},
    {0x4bcc, 283279},
    {0x4bd0, 285100},
    {0x4bd4, 286886},
    {0x4bd8, 288697},
    {0x4bdc, 290417},
    {0x4be0, 292107},
    {0x4be4, 293766},
    {0x4be8, 295451},
    {0x4bec, 297054},
    {0x4bf0, 298630},
    {0x4bf4, 300180},
    {0x4bf8, 301755},
    {0x4bfc, 303255},
    {0x4f80, 304732},
    {0x4f84, 307617},
    {0x4f88, 310510},
    {0x4f8c, 313227},
    {0x4f90, 315868},
    {0x4f94, 318437},
    {0x4f98, 321021},
    {0x4f9c, 323456},
    {0x4fa0, 325830},
    {0x4fa4, 328145},
    {0x4fa8, 330480},
    {0x4fac, 332686},
    {0x4fb0, 334841},
    {0x4fb4, 336948},
    {0x4fb8, 339078},
    {0x4fbc, 341094},
    {0x4fc0, 343068},
    {0x4fc4, 345001},
    {0x4fc8, 346959},
    {0x4fcc, 348815},
    {0x4fd0, 350636},
    {0x4fd4, 352422},
    {0x4fd8, 354233},
    {0x4fdc, 355953},
    {0x4fe0, 357643},
    {0x4fe4, 359302},
    {0x4fe8, 360987},
    {0x4fec, 362590},
    {0x4ff0, 364166},
    {0x4ff4, 365716},
    {0x4ff8, 367291},
    {0x4ffc, 368791},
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
        sc301iot_attr.again.max = 368791;
        sc301iot_attr.again.min = 0;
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
        sc301iot_attr.again.max = 368791;
        sc301iot_attr.again.min = 0;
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
