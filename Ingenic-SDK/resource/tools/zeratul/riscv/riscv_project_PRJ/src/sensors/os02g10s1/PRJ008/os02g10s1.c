#include "riscv.h"
#include "sensor_common.h"
#include "riscv_sensor.h"
#include "tx-isp-common.h"
#include "tx-isp-core.h"

//#define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MIR_FLIP /**< 镜像翻转功能开关 */
static uint32_t g_default_boot = 1;
static uint32_t g_vinum = 1;

#define SENSOR_I2C_REG_8BIT   /**< 选择Sensor寄存器地址位宽(8bit/16bit) */

#ifndef SENSOR_I2C_REG_8BIT
#define SENSOR_I2C_REG_16BIT
#endif /* SENSOR_I2C_REG_8BIT */
#ifdef SENSOR_I2C_REG_8BIT
#define SENSOR_REG_END    0xffff
#define SENSOR_REG_DELAY  0xfffe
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

struct again_lut os02g10s1_again_lut[] = {
    {0x10, 0},
    {0x11, 5731},
    {0x12, 11136},
    {0x13, 16248},
    {0x14, 21097},
    {0x15, 25710},
    {0x16, 30109},
    {0x17, 34312},
    {0x18, 38336},
    {0x19, 42195},
    {0x1a, 45904},
    {0x1b, 49472},
    {0x1c, 52910},
    {0x1d, 56228},
    {0x1e, 59433},
    {0x1f, 62534},
    {0x20, 65536},
    {0x22, 71267},
    {0x24, 76672},
    {0x26, 81784},
    {0x28, 86633},
    {0x2a, 91246},
    {0x2c, 95645},
    {0x2e, 99848},
    {0x30, 103872},
    {0x32, 107731},
    {0x34, 111440},
    {0x36, 115008},
    {0x38, 118446},
    {0x3a, 121764},
    {0x3c, 124969},
    {0x3e, 128070},
    {0x40, 131072},
    {0x44, 136803},
    {0x48, 142208},
    {0x4c, 147320},
    {0x50, 152169},
    {0x54, 156782},
    {0x58, 161181},
    {0x5c, 165384},
    {0x60, 169408},
    {0x64, 173267},
    {0x68, 176976},
    {0x6c, 180544},
    {0x70, 183982},
    {0x74, 187300},
    {0x78, 190505},
    {0x7c, 193606},
    {0x80, 196608},
    {0x88, 202339},
    {0x90, 207744},
    {0x98, 212856},
    {0xa0, 217705},
    {0xa8, 222318},
    {0xb0, 226717},
    {0xb8, 230920},
    {0xc0, 234944},
    {0xc8, 238803},
    {0xd0, 242512},
    {0xd8, 246080},
    {0xe0, 249518},
    {0xe8, 252836},
    {0xf0, 256041},
    {0xf8, 259142},
};

struct tx_isp_sensor_attribute os02g10s1_attr;
unsigned int os02g10s1_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = os02g10s1_again_lut;
    while (lut->gain <= os02g10s1_attr.again.max) {
        if (isp_gain == 0) {
            *sensor_again = lut[0].value;
            return 0;
        } else if (isp_gain < lut->gain) {
            *sensor_again = (lut - 1)->value;
            return (lut - 1)->gain;
        } else {
            if ((lut->gain == os02g10s1_attr.again.max) && (isp_gain >= lut->gain)) {
                *sensor_again = lut->value;
                return lut->gain;
            }
        }

        lut++;
    }

	return isp_gain;
}

unsigned int os02g10s1_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

int os02g10s1_set_integration_time(int value);
int os02g10s1_set_analog_gain(int value);
struct tx_isp_mipi_bus os02g10s1_mipi_linear = {
    .mode = SENSOR_MIPI_OTHER_MODE,
    .clk = 360,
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

struct tx_isp_dvp_bus os02g10s1_dvp = {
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

struct tx_isp_sensor_attribute os02g10s1_attr = {
    .name = "os02g10s1",
    .chip_id = 0x560247,
    .cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
    .cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
    .cbus_device = 0x3c,
    .sensor_ctrl.alloc_again = os02g10s1_alloc_again,
    .sensor_ctrl.alloc_dgain = os02g10s1_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
    .sensor_ctrl.alloc_again_short = os02g10s1_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

    .dgain = {0},
    .dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
    .attr = &os02g10s1_attr,
};

int os02g10s1_set_integration_time(int value)
{
	int ret = 0;
    int it = value;
    ret += actual_sensor_write(g_vinum,0xfd, (unsigned char)(0x01));
    ret += actual_sensor_write(g_vinum,0x03, (unsigned char)((it >> 8) & 0xff));
    ret += actual_sensor_write(g_vinum,0x04, (unsigned char)(it & 0xff));
    ret += actual_sensor_write(g_vinum,0x01, (unsigned char)(0x01));
	if (ret < 0) {
		printf("os02g10s1_write error  %d\n" ,__LINE__ );
		return ret;
	}

	//int i3e00 = actual_sensor_read(g_vinum, 0x3e00);
	//int i3e01 = actual_sensor_read(g_vinum, 0x3e01);
	//int i3e02 = actual_sensor_read(g_vinum, 0x3e02);
	/* printf("os02g10s1_set_integration_time %d read 03:0x%x 04:0x%x\n", it, (unsigned char)((it >> 8) & 0xff), (unsigned char)(it & 0xff)); */
	return 0;
}

int os02g10s1_set_analog_gain(int value)
{
	int ret = 0;
    int again = value;
    ret += actual_sensor_write(g_vinum,0xfd, (unsigned char)(0x01));
    ret += actual_sensor_write(g_vinum,0x24, (unsigned char)(again & 0xff));
    ret += actual_sensor_write(g_vinum,0x01, (unsigned char)(0x01));

	//int i3e08 = actual_sensor_read(g_vinum, 0x3e08);
	//int i3e09 = actual_sensor_read(g_vinum, 0x3e09);
	/* printf("os02g10s1_set_analog_gain 0x%x\n", value); */
    return ret;
}

static struct tx_isp_sensor_win_setting os02g10s1_win_sizes[] = {
    {
        .width          = 1920,
        .height         = 1080,
        .fps            = 15 << 16 | 1,
        /* .fps            = 30 << 16 | 1, */
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        .regs           = NULL,
    },
    {
        /* .width          = 960, */
        .width          = 964,
        .height         = 544,
        /* .fps            = 15 << 16 | 1, */
        /* .fps            = 30 << 16 | 1, */
        /* .fps            = 35 << 16 | 1, */
        /* .fps            = 40 << 16 | 1, */
        /* .fps            = 45 << 16 | 1, */
        /* .fps            = 50 << 16 | 1, */
        .fps            = 60 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        .regs           = NULL,
    },
    {
        .width          = 560,
        .height         = 320,
        .fps            = 100 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        .regs           = NULL,
    },
    {
        .width          = 1920,
        .height         = 1080,
        .fps            = 15 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        /* .regs           = os02g10s1_init_regs_1920_1080_15fps_mipi_master, */
        .regs           = NULL,
    },
};

static struct tx_isp_sensor_win_setting *wsize = &os02g10s1_win_sizes[0];

//不修改
static int os02g10s1_write_array(unsigned int vinum, void *reglist)
{
    uint32_t ret=0;
	struct regval_list *vals = (struct regval_list *)reglist;
#ifdef SENSOR_I2C_REG_8BIT
    while(vals->reg_num != SENSOR_REG_END)
    {
		if(vals->reg_num == SENSOR_REG_DELAY){
            printf("send reg_delay:%d\n",vals->value);
            riscv_mdelay((uint32_t)vals->value);
        }else{
            /* printf("{0x%02x, 0x%02x}\n",(uint8_t)vals->reg_num,(uint8_t)vals->value); */
            ret = actual_sensor_write(vinum, vals->reg_num, vals->value);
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
            ret = actual_sensor_write(vinum, vals->reg_num, vals->value );
            if(ret != 0){
                return -1;
            }
        }
        vals++;
    }
#endif
    return 0;
}

static int os02g10s1_attr_set(struct tx_isp_sensor_win_setting *wise)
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
            wsize = &os02g10s1_win_sizes[0];
            os02g10s1_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

            os02g10s1_attr.again.value = 65536;
            os02g10s1_attr.again.max = 259142;
            os02g10s1_attr.again.min = 0;
            os02g10s1_attr.again.apply_delay = 2;

            os02g10s1_attr.integration_time.value = -1;
            os02g10s1_attr.integration_time.min = 4;
            os02g10s1_attr.integration_time.apply_delay = 2;

            os02g10s1_attr.total_width = 1082;
            /* os02g10s1_attr.total_height = 1109; */
            os02g10s1_attr.total_height = 2218;
            os02g10s1_attr.integration_time.max = os02g10s1_attr.total_height - 8;

            os02g10s1_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
            os02g10s1_attr.hcg.base_gain = ;
            os02g10s1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
            os02g10s1_attr.again_short.value = ;
            os02g10s1_attr.again_short.max = ;
            os02g10s1_attr.again_short.min = ;
            os02g10s1_attr.again_short.apply_delay = ;

            os02g10s1_attr.integration_time_short.value = ;
            os02g10s1_attr.integration_time_short.max = ;
            os02g10s1_attr.integration_time_short.min = ;
            os02g10s1_attr.integration_time_short.apply_delay = ;

            os02g10s1_attr.wdr_cache = wdr_line * os02g10s1_attr.total_width;

#ifdef SENSOR_HCG
            os02g10s1_attr.hcg_short.base_gain = ;
            os02g10s1_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

            memcpy((void *)(&(os02g10s1_attr.mipi)), (void *)(&os02g10s1_mipi_linear), sizeof(os02g10s1_attr.mipi));
            break;
        case 1:
            wsize = &os02g10s1_win_sizes[1];
            os02g10s1_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

            os02g10s1_attr.again.value = 65536;
            os02g10s1_attr.again.max = 259142;
            os02g10s1_attr.again.min = 0;
            os02g10s1_attr.again.apply_delay = 2;

            os02g10s1_attr.integration_time.value = -1;
            os02g10s1_attr.integration_time.min = 4;
            os02g10s1_attr.integration_time.apply_delay = 2;

            os02g10s1_attr.total_width = 1082;
            /* os02g10s1_attr.total_height = 2220; //15fps */
            /* os02g10s1_attr.total_height = 1110; //30fps */
            /* os02g10s1_attr.total_height = 951; //35fps */
            /* os02g10s1_attr.total_height = 832; //40fps */
            /* os02g10s1_attr.total_height = 740; //45fps */
            /* os02g10s1_attr.total_height = 666; //50fps */
            os02g10s1_attr.total_height = 555; //60fps
            os02g10s1_attr.integration_time.max = os02g10s1_attr.total_height - 8;

            os02g10s1_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
            os02g10s1_attr.hcg.base_gain = ;
            os02g10s1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
            os02g10s1_attr.again_short.value = ;
            os02g10s1_attr.again_short.max = ;
            os02g10s1_attr.again_short.min = ;
            os02g10s1_attr.again_short.apply_delay = ;

            os02g10s1_attr.integration_time_short.value = ;
            os02g10s1_attr.integration_time_short.max = ;
            os02g10s1_attr.integration_time_short.min = ;
            os02g10s1_attr.integration_time_short.apply_delay = ;

            os02g10s1_attr.wdr_cache = wdr_line * os02g10s1_attr.total_width;

#ifdef SENSOR_HCG
            os02g10s1_attr.hcg_short.base_gain = ;
            os02g10s1_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

            memcpy((void *)(&(os02g10s1_attr.mipi)), (void *)(&os02g10s1_mipi_linear), sizeof(os02g10s1_attr.mipi));
            os02g10s1_attr.mipi.clk = 720;
            os02g10s1_attr.mipi.image_twidth = 964;
            os02g10s1_attr.mipi.image_theight = 544;
            break;
        case 2:
            wsize = &os02g10s1_win_sizes[2];
            os02g10s1_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

            os02g10s1_attr.again.value = 65536;
            os02g10s1_attr.again.max = 259142;
            os02g10s1_attr.again.min = 0;
            os02g10s1_attr.again.apply_delay = 2;

            os02g10s1_attr.integration_time.value = 0x7b6;
            os02g10s1_attr.integration_time.max = 343 - 8;
            os02g10s1_attr.integration_time.min = 4;
            os02g10s1_attr.integration_time.apply_delay = 2;

            os02g10s1_attr.total_width = 1082;
            os02g10s1_attr.total_height = 343;

            os02g10s1_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
            os02g10s1_attr.hcg.base_gain = ;
            os02g10s1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
            os02g10s1_attr.again_short.value = ;
            os02g10s1_attr.again_short.max = ;
            os02g10s1_attr.again_short.min = ;
            os02g10s1_attr.again_short.apply_delay = ;

            os02g10s1_attr.integration_time_short.value = ;
            os02g10s1_attr.integration_time_short.max = ;
            os02g10s1_attr.integration_time_short.min = ;
            os02g10s1_attr.integration_time_short.apply_delay = ;

            os02g10s1_attr.wdr_cache = wdr_line * os02g10s1_attr.total_width;

#ifdef SENSOR_HCG
            os02g10s1_attr.hcg_short.base_gain = ;
            os02g10s1_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

			memcpy((void *)(&(os02g10s1_attr.mipi)), (void *)(&os02g10s1_mipi_linear), sizeof(os02g10s1_attr.mipi));
			os02g10s1_attr.mipi.clk = 720;
			os02g10s1_attr.mipi.image_twidth = 568;
			os02g10s1_attr.mipi.image_theight = 320;
			break;
		case 3:
			wsize = &os02g10s1_win_sizes[3];
			os02g10s1_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

			os02g10s1_attr.again.value = 65536;
			os02g10s1_attr.again.max = 259142;
			os02g10s1_attr.again.min = 0;
			os02g10s1_attr.again.apply_delay = 2;

			os02g10s1_attr.integration_time.value = 0x7b6;
			os02g10s1_attr.integration_time.max = 1109 - 8;
			os02g10s1_attr.integration_time.min = 4;
			os02g10s1_attr.integration_time.apply_delay = 2;

			os02g10s1_attr.total_width = 1082;
			os02g10s1_attr.total_height = 1109;

			os02g10s1_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
			os02g10s1_attr.hcg.base_gain = ;
			os02g10s1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
			os02g10s1_attr.again_short.value = ;
			os02g10s1_attr.again_short.max = ;
			os02g10s1_attr.again_short.min = ;
			os02g10s1_attr.again_short.apply_delay = ;

			os02g10s1_attr.integration_time_short.value = ;
			os02g10s1_attr.integration_time_short.max = ;
			os02g10s1_attr.integration_time_short.min = ;
			os02g10s1_attr.integration_time_short.apply_delay = ;

			os02g10s1_attr.wdr_cache = wdr_line * os02g10s1_attr.total_width;

#ifdef SENSOR_HCG
			os02g10s1_attr.hcg_short.base_gain = ;
			os02g10s1_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

			memcpy((void *)(&(os02g10s1_attr.mipi)), (void *)(&os02g10s1_mipi_linear), sizeof(os02g10s1_attr.mipi));
			break;
		default:
			printf("Have no this Setting Source!!!\n");

	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		os02g10s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		os02g10s1_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		os02g10s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		os02g10s1_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		os02g10s1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

    os02g10s1_attr_set(wsize);
	return 0;
}

static int os02g10s1_set_fps(int fps)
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
        printf("err: os02g10s1 read err\n");
        return ret;
    }

    vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);
    vb = vts - vts_base;

    actual_sensor_write(g_vinum, 0xfd, (unsigned char)0x01);
    actual_sensor_write(g_vinum, 0x06, (unsigned char)(vb & 0xff));
    actual_sensor_write(g_vinum, 0x05, (unsigned char)(vb >> 8));
    actual_sensor_write(g_vinum, 0x01, (unsigned char)0x01);
    if (0 != ret) {
        printf("err: os02g10s1_write err\n");
        return ret;
    }

    videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
    /* Linear mode */
    os02g10s1_attr.total_height = vts;
    os02g10s1_attr.integration_time.max = vts - 4;
#else
    /* WDR mode */
    os02g10s1_attr.total_height = vts;
    os02g10s1_attr.integration_time.max = vts - xx;
    os02g10s1_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

    return ret;
}

static struct regval_list os02g10s1_stream_on_mipi[] = {
    {0xfd, 0x01},
    {0xb1, 0x03},
    {0x01, 0x01},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list os02g10s1_stream_off_mipi[] = {
    {0xfd, 0x01},
    {0xb1, 0x01},
    {0x01, 0x01},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

void os02g10s1_stream_on()
{
	os02g10s1_write_array(g_vinum, os02g10s1_stream_on_mipi);
	return;
}

void os02g10s1_stream_off()
{
	os02g10s1_write_array(g_vinum, os02g10s1_stream_off_mipi);
	return;
}

static struct regval_list os02g10s1_init_regs_1920_1080_15fps_mipi_master[] = {
	{0xfd,0x00},
	{0x36,0x01},

	{0xfd,0x00},
	// {0x20,0x00},
	{SENSOR_REG_DELAY ,0x5},
	{0xfd,0x00},
	{0xfd,0x00},
	{0x35,0x04},
	{0x2e,0x1f},  //clyde0806
	{0xfd,0x00},
	{0x36,0x00},
	{0x30,0x0a},

	{0x38,0x11},
	{0x41,0x07},
	{0x44,0x20},
	{0xfd,0x01},
	{0x03,0x01},
	{0x04,0x4c},
	{0x05,0x05},
	{0x06,0x6f},  //clyde0806
	{0x24,0x30},
	{0x01,0x01},
	{0x19,0x50},
	{0x1a,0x0c},
	{0x1b,0x0d},
	{0x1c,0x00},
	{0x1d,0x75},
	{0x1e,0x52},
	{0x22,0x14},
	{0x25,0x44},
	{0x26,0x0f},
	{0x3c,0xca},
	{0x3d,0x4a},
	{0x40,0x0f},
	{0x43,0x38},
	{0x46,0x00},
	{0x47,0x00},
	{0x49,0x32},
	{0x50,0x01},
	{0x51,0x28},
	{0x52,0x20},
	{0x53,0x03},
	{0x57,0x16},
	{0x59,0x01},
	{0x5a,0x04},  //clyde0806
	{0x5d,0x04},
	{0x6a,0x04},
	{0x6b,0x03},
	{0x6e,0x28},
	{0x71,0xbe},
	{0x72,0x06},
	{0x73,0x38},
	{0x74,0x06},
	{0x79,0x00},
	{0x7a,0xb2},
	{0x7b,0x10},
	{0x8f,0x80},
	{0x91,0x38},
	{0x92,0x02},
#if 0
	{0x9d,0x03},
#else
	{0x9d,0x01},
#endif
	{0x9e,0x55},
	{0xb8,0x70},
	{0xb9,0x70},
	{0xba,0x70},
	{0xbb,0x70},
	{0xbc,0x00},
	{0xc0,0x00},
	{0xc1,0x00},
	{0xc2,0x00},
	{0xc3,0x00},
	{0xc4,0x6e},
	{0xc5,0x6e},
	{0xc6,0x6b},
	{0xc7,0x6b},
	{0xcc,0x11},
	{0xcd,0xe0},
	{0xd0,0x1b},
	{0xd2,0x76},
	{0xd3,0x68},
	{0xd4,0x68},
	{0xd5,0x73},
	{0xd6,0x73},
	{0xe8,0x55},
	{0xf0,0x40},
	{0xf1,0x40},
	{0xf2,0x40},
	{0xf3,0x40},
	{0xf4,0x00},
	{0xfa,0x1c},
	{0xfb,0x33},
	{0xfc,0xff},
	{0xfe,0x01},
	{0xfd,0x03},
	{0x03,0x67},
	{0x00,0x59},
	{0x04,0x11},
	{0x05,0x04},
	{0x06,0x0c},
	{0x07,0x08},
	{0x08,0x08},
	{0x09,0x4f},
	{0x0b,0x08},
	{0x0d,0x26},
	{0x0f,0x00},
	{0xfd,0x02},
	{0x34,0xfe},
	{0x5e,0x22},
	{0xa1,0x06},
	{0xa3,0x38},
	{0xa5,0x02},
	{0xa7,0x80},
	{0xfd,0x01},
	{0xa1,0x05},
	{0x94,0x44},
	{0x95,0x44},
	{0x96,0x09},
	{0x98,0x44},
	{0x9c,0x0e},


	{0xfd,0x01}, //master
	{0x0c,0x20}, //width of sync signal output
	{0xfd,0x00}, //master
	{0x40,0x03}, //dataout[0]=ext_sync_out
	{0x1b,0x27}, //enable master dataout_pad0
	{0xe7,0x03},
	{0xe7,0x00},
	{0xfd,0x01},
	{0x0b,0x19}, //enter into master mode
	{0x15,0x01}, //send a sync signal every 1 frames
	{0x01,0x01},

	{0xfd,0x01},
	{0xb1,0x01},
	/* {0xfd,0x01}, */
	/* {0xb1,0x03}, */
	{SENSOR_REG_END, 0x00},/* END MARKER */
};

static struct regval_list os02g10s1_init_regs_1920_1080_15fps_mipi_master_test[] = {
	{0xfd, 0x00},
	{0x36, 0x01},
	{0xfd, 0x00},
	/* {20, 00}, */
	{SENSOR_REG_DELAY ,0x5},
	{0xfd, 0x00},
	{0xfd, 0x00},

	{0x35, 0x04},
	{0xfd, 0x00},
	{0x2e, 0x19},
	{0x2f, 0x02},
	{0x36, 0x00},
	{0x30, 0x0a},
	{0x31, 0x11},
	{0x38, 0x11},
	{0x41, 0x05},
	{0x44, 0x20},
	{0xfd, 0x01},
	{0x03, 0x01},
	{0x04, 0x4c},
	{0x05, 0x00}, //05
	{0x06, 0x6b}, //eb;6f;clyde0806
	{0x24, 0x30},
	{0x01, 0x01},
	{0x19, 0x50},
	{0x1a, 0x0c},
	{0x1b, 0x0d},
	{0x1c, 0x00},
	{0x1d, 0x75},
	{0x1e, 0x52},
	{0x22, 0x14},
	{0x25, 0x44},
	{0x26, 0x0f},
	{0x3c, 0xca},
	{0x3d, 0x4a},
	{0x40, 0x0f},
	{0x43, 0x38},
	{0x46, 0x00},
	{0x47, 0x00},
	{0x49, 0x32},
	{0x50, 0x01},
	{0x51, 0x28},
	{0x52, 0x20},
	{0x53, 0x03},
	{0x57, 0x16},
	{0x59, 0x01},
	{0x5a, 0x4a}, //55;d2 ;04;clyde0806
	{0x5d, 0x04},
	{0x6a, 0x04},
	{0x6b, 0x03},
	{0x6e, 0x28},
	{0x71, 0xbe},
	{0x72, 0x06},
	{0x73, 0x38},
	{0x74, 0x06},
	{0x79, 0x00},
	{0x7a, 0xb2},
	{0x7b, 0x10},
	{0x8f, 0x80},
	{0x91, 0x38},
	{0x92, 0x02},
	{0x9d, 0x03},
	{0x9e, 0x55},
	{0xb8, 0x70},
	{0xb9, 0x70},
	{0xba, 0x70},
	{0xbb, 0x70},
	{0xbc, 0x00},
	{0xc0, 0x00},
	{0xc1, 0x00},
	{0xc2, 0x00},
	{0xc3, 0x00},
	{0xc4, 0x6e},
	{0xc5, 0x6e},
	{0xc6, 0x6b},
	{0xc7, 0x6b},
	{0xcc, 0x11},
	{0xcd, 0xe0},
	{0xd0, 0x1b},
	{0xd2, 0x76},
	{0xd3, 0x68},
	{0xd4, 0x68},
	{0xd5, 0x73},
	{0xd6, 0x73},
	{0xe8, 0x55},
	{0xf0, 0x40},
	{0xf1, 0x40},
	{0xf2, 0x40},
	{0xf3, 0x40},
	{0xf4, 0x00},
	{0xfa, 0x1c},
	{0xfb, 0x33},
	{0xfc, 0xff},
	{0xfe, 0x01},
	{0xfd, 0x03},
	{0x03, 0x67},
	{0x00, 0x59},
	{0x04, 0x11},
	{0x05, 0x04},
	{0x06, 0x0c},
	{0x07, 0x08},
	{0x08, 0x08},
	{0x09, 0x4f},
	{0x0b, 0x08},
	{0x0d, 0x26},
	{0x0f, 0x00},
	{0xfd, 0x02},
	{0x34, 0xfe},
	{0x5e, 0x22},
	{0xa1, 0x06},
	{0xa3, 0x38},
	{0xa5, 0x02},
	{0xa7, 0x80},
	{0xfd, 0x01},
	{0xa1, 0x05},
	{0x94, 0x44},
	{0x95, 0x44},
	{0x96, 0x09},
	{0x98, 0x44},
	{0x9c, 0x0e},

	{0xfd, 0x01},
	{0x0c, 0x20}, //08;width of sync signal output
	{0xfd, 0x00}, // ;master
	{0x40, 0x03}, //dataout[0]=ext_sync_out
	{0x1b, 0x27}, //enable master dataout_pad0
	{0xe7, 0x03},
	{0xe7, 0x00},
	{0xfd, 0x01},
	{0x0b, 0x19}, //09;enter into master mode
	{0x15, 0x01}, //send a sync signal every 1 frames
	{0x01, 0x01},

	{0xfd, 0x01},
	{0xb1, 0x01},
	/* {0xfd, 0x01}, */
	/* {0xb1, 0x03}, */
	{SENSOR_REG_END, 0x00},/* END MARKER */
};

void os02g10s1_to_large()
{
	os02g10s1_write_array(g_vinum, os02g10s1_init_regs_1920_1080_15fps_mipi_master);
	/* os02g10s1_write_array(g_vinum, os02g10s1_init_regs_1920_1080_15fps_mipi_master_test); */
	return;
}

void os02g10s1_set_deboot()
{
	g_default_boot = 3;
	sensor_attr_check(g_default_boot, 0);
	return;
}

static int os02g10s1_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor1(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("os02g10s1 init default boot:%d fps:0x%x(%dfps)\n", g_default_boot, os02g10s1_win_sizes[g_default_boot].fps, (os02g10s1_win_sizes[g_default_boot].fps>>16)/(os02g10s1_win_sizes[g_default_boot].fps&0xffff));
	os02g10s1_attr.dgain.min = 1024;
	os02g10s1_attr.dgain.max = 32768;

	os02g10s1_attr.sensor_ctrl.set_integration_time = os02g10s1_set_integration_time;
	os02g10s1_attr.sensor_ctrl.set_analog_gain = os02g10s1_set_analog_gain;
	os02g10s1_attr.sensor_ctrl.set_fps = os02g10s1_set_fps;

    sensor_attr_check(g_default_boot, vi_interface);
    //cbus type mipi clk相关参数
    /* sensor_attr_set(); */
    //copy sensor参数和函数指针
    /* sensor_param_set(); */
    sensor_common->set_intt_common = os02g10s1_set_integration_time;
    sensor_common->set_again_common = os02g10s1_set_analog_gain;
    sensor_common->array_func = os02g10s1_write_array;
	sensor_common->small_to_large_common = os02g10s1_to_large;
	sensor_common->set_deboot_common = os02g10s1_set_deboot;
	sensor_common->sensor_stream_on = os02g10s1_stream_on;
	sensor_common->sensor_stream_off = os02g10s1_stream_off;
	sensor_common->set_hvflip_common = os02g10s1_set_hvflip;

    return &videoin;
}
