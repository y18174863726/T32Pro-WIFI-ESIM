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
struct again_lut {
    unsigned int value;
	unsigned int gain;
};

struct again_lut sc4336p_again_lut[] = {
	{0x0080, 0},
	{0x0084, 2886},
	{0x0088, 5776},
	{0x008c, 8494},
	{0x0090, 11136},
	{0x0094, 13706},
	{0x0098, 16287},
	{0x009c, 18723},
	{0x00a0, 21097},
	{0x00a4, 23414},
	{0x00a8, 25746},
	{0x00ac, 27953},
	{0x00b0, 30109},
	{0x00b4, 32217},
	{0x00b8, 34345},
	{0x00bc, 36361},
	{0x00c0, 38336},
	{0x00c4, 40270},
	{0x00c8, 42226},
	{0x00cc, 44082},
	{0x00d0, 45904},
	{0x00d4, 47690},
	{0x00d8, 49500},
	{0x00dc, 51220},
	{0x00e0, 52910},
	{0x00e4, 54571},
	{0x00e8, 56254},
	{0x00ec, 57857},
	{0x00f0, 59433},
	{0x00f4, 60984},
	{0x00f8, 62558},
	{0x00fc, 64059},
	{0x0880, 65536},
	{0x0884, 68422},
	{0x0888, 71312},
	{0x088c, 74030},
	{0x0890, 76672},
	{0x0894, 79242},
	{0x0898, 81823},
	{0x089c, 84259},
	{0x08a0, 86633},
	{0x08a4, 88950},
	{0x08a8, 91282},
	{0x08ac, 93489},
	{0x08b0, 95645},
	{0x08b4, 97753},
	{0x08b8, 99881},
	{0x08bc, 101897},
	{0x08c0, 103872},
	{0x08c4, 105806},
	{0x08c8, 107762},
	{0x08cc, 109618},
	{0x08d0, 111440},
	{0x08d4, 113226},
	{0x08d8, 115036},
	{0x08dc, 116756},
	{0x08e0, 118446},
	{0x08e4, 120107},
	{0x08e8, 121790},
	{0x08ec, 123393},
	{0x08f0, 124969},
	{0x08f4, 126520},
	{0x08f8, 128094},
	{0x08fc, 129595},
	{0x0980, 131072},
	{0x0984, 133958},
	{0x0988, 136848},
	{0x098c, 139566},
	{0x0990, 142208},
	{0x0994, 144778},
	{0x0998, 147359},
	{0x099c, 149795},
	{0x09a0, 152169},
	{0x09a4, 154486},
	{0x09a8, 156818},
	{0x09ac, 159025},
	{0x09b0, 161181},
	{0x09b4, 163289},
	{0x09b8, 165417},
	{0x09bc, 167433},
	{0x09c0, 169408},
	{0x09c4, 171342},
	{0x09c8, 173298},
	{0x09cc, 175154},
	{0x09d0, 176976},
	{0x09d4, 178762},
	{0x09d8, 180572},
	{0x09dc, 182292},
	{0x09e0, 183982},
	{0x09e4, 185643},
	{0x09e8, 187326},
	{0x09ec, 188929},
	{0x09f0, 190505},
	{0x09f4, 192056},
	{0x09f8, 193630},
	{0x09fc, 195131},
	{0x0b80, 196608},
	{0x0b84, 199494},
	{0x0b88, 202384},
	{0x0b8c, 205102},
	{0x0b90, 207744},
	{0x0b94, 210314},
	{0x0b98, 212895},
	{0x0b9c, 215331},
	{0x0ba0, 217705},
	{0x0ba4, 220022},
	{0x0ba8, 222354},
	{0x0bac, 224561},
	{0x0bb0, 226717},
	{0x0bb4, 228825},
	{0x0bb8, 230953},
	{0x0bbc, 232969},
	{0x0bc0, 234944},
	{0x0bc4, 236878},
	{0x0bc8, 238834},
	{0x0bcc, 240690},
	{0x0bd0, 242512},
	{0x0bd4, 244298},
	{0x0bd8, 246108},
	{0x0bdc, 247828},
	{0x0be0, 249518},
	{0x0be4, 251179},
	{0x0be8, 252862},
	{0x0bec, 254465},
	{0x0bf0, 256041},
	{0x0bf4, 257592},
	{0x0bf8, 259166},
	{0x0bfc, 260667},
	{0x0f80, 262144},
	{0x0f84, 265030},
	{0x0f88, 267920},
	{0x0f8c, 270638},
	{0x0f90, 273280},
	{0x0f94, 275850},
	{0x0f98, 278431},
	{0x0f9c, 280867},
	{0x0fa0, 283241},
	{0x0fa4, 285558},
	{0x0fa8, 287890},
	{0x0fac, 290097},
	{0x0fb0, 292253},
	{0x0fb4, 294361},
	{0x0fb8, 296489},
	{0x0fbc, 298505},
	{0x0fc0, 300480},
	{0x0fc4, 302414},
	{0x0fc8, 304370},
	{0x0fcc, 306226},
	{0x0fd0, 308048},
	{0x0fd4, 309834},
	{0x0fd8, 311644},
	{0x0fdc, 313364},
	{0x0fe0, 315054},
	{0x0fe4, 316715},
	{0x0fe8, 318398},
	{0x0fec, 320001},
	{0x0ff0, 321577},
	{0x0ff4, 323128},
	{0x0ff8, 324702},
	{0x0ffc, 326203},
	{0x1f80, 327680},
};

struct tx_isp_sensor_attribute sc4336p_attr;
unsigned int sc4336p_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = sc4336p_again_lut;
    while (lut->gain <= sc4336p_attr.again.max) {
        if (isp_gain == 0) {
            *sensor_again = lut[0].value;
            return 0;
        } else if (isp_gain < lut->gain) {
            *sensor_again = (lut - 1)->value;
            return (lut - 1)->gain;
        } else {
            if ((lut->gain == sc4336p_attr.again.max) && (isp_gain >= lut->gain)) {
                *sensor_again = lut->value;
                return lut->gain;
            }
        }

        lut++;
    }

	return isp_gain;
}

unsigned int sc4336p_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus sc4336p_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 630,
	.lans = 2,
	.image_twidth = 2560,
	.image_theight = 1440,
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

struct tx_isp_mipi_bus sc4336p_mipi_linear_720P = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 315,
	.lans = 2,
	.image_twidth = 1280,
	.image_theight = 720,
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

struct tx_isp_dvp_bus sc4336p_dvp = {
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

struct tx_isp_sensor_attribute sc4336p_attr = {
	.name = "sc4336p",
	.chip_id = 0x9c42,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x30,
	.sensor_ctrl.alloc_again = sc4336p_alloc_again,
	.sensor_ctrl.alloc_dgain = sc4336p_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = sc4336p_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
    .attr = &sc4336p_attr,
};

static struct tx_isp_sensor_win_setting sc4336p_win_sizes[] = {
	{
		.width          = 2560,
		.height         = 1440,
		.fps            = 30 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		/* .regs           = sc4336p_init_regs_2560_1440_30fps_mipi, */
		.regs           = NULL,
	},
	{
		.width          = 1280,
		.height         = 720,
		.fps            = 30 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		/* .regs           = sc4336p_init_regs_1280_720_30fps_mipi, */
		.regs           = NULL,
	},
	{
		.width          = 1280,
		.height         = 720,
		.fps            = 60 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		/* .regs           = sc4336p_init_regs_1280_720_60fps_mipi_fast, */
		.regs           = NULL,
	},
	{
		.width          = 2560,
		.height         = 1440,
		.fps            = 30 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		/* .regs           = sc4336p_init_regs_2560_1440_30fps_mipi_fast, */
		.regs           = NULL,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &sc4336p_win_sizes[0];

static struct regval_list sc4336p_stream_on_mipi[] = {
	//{0x0100,0x01},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list sc4336p_stream_off_mipi[] = {
	//{0x0100,0x00},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

//不修改
static int sc4336p_write(unsigned int vinum, uint16_t reg, uint16_t val)
{
	return actual_sensor_write(vinum, reg, val);
}

static int sc4336p_read(unsigned int vinum, uint16_t reg, unsigned char *val)
{
	int ret = actual_sensor_read(vinum, reg);

	if (ret < 0)
		return ret;
	*val = ret & 0xff;
	return 0;
}

static int sc4336p_write_array(unsigned int vinum, void *regval_list)
{
    uint32_t ret=0;
	/* uint32_t i = 1; */
	struct regval_list *vals = (struct regval_list *)regval_list;
#ifdef SENSOR_I2C_REG_8BIT
	while((uint8_t)vals->reg_num != SENSOR_REG_END)
	{
		if((uint8_t)vals->reg_num == SENSOR_REG_DELAY){
			printf("gc2063 send reg_delay:%d\n",vals->value);
			riscv_mdelay((uint32_t)vals->value);
		}else{
			/* printf("{0x%04x, 0x%02x}\n", vals->reg_num, vals->value); */
			ret = sc4336p_write(g_vinum, vals->reg_num, vals->value);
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
        }else if(vals->reg_num == 0x0100){
				printf("do not stream on here\n");
				vals++;
				continue;
		}else{
            /* printf("send regnum[%d]:0x%x regval:0x%x\n",i++,vals->reg_num,vals->value); */ 
            ret = sc4336p_write(g_vinum, vals->reg_num, vals->value );
            if(ret != 0){
                return -1;
            }
        }
        vals++;
    }
#endif
	/* unsigned char val = 0; */
    /* val = actual_sensor_read(0, index, 0x3021); */
	/* printf("----------zrt step:0x%x ----------------\n", val); */
    return 0;
}

static int sc4336p_attr_set(struct tx_isp_sensor_win_setting *wise)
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
		wsize = &sc4336p_win_sizes[0];
		sc4336p_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		sc4336p_attr.again.value = 65536;
		sc4336p_attr.again.max = 327680;
		sc4336p_attr.again.min = 0;
		sc4336p_attr.again.apply_delay = 2;

		sc4336p_attr.integration_time.value = 0x5d4;
		sc4336p_attr.integration_time.max = 1500 - 8;
		sc4336p_attr.integration_time.min = 2;
		sc4336p_attr.integration_time.apply_delay = 2;

		sc4336p_attr.total_width = 2800;
		sc4336p_attr.total_height = 1500;

		sc4336p_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		sc4336p_attr.hcg.base_gain = ;
		sc4336p_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		sc4336p_attr.again_short.value = ;
		sc4336p_attr.again_short.max = ;
		sc4336p_attr.again_short.min = ;
		sc4336p_attr.again_short.apply_delay = ;

		sc4336p_attr.integration_time_short.value = ;
		sc4336p_attr.integration_time_short.max = ;
		sc4336p_attr.integration_time_short.min = ;
		sc4336p_attr.integration_time_short.apply_delay = ;

		sc4336p_attr.wdr_cache = wdr_line * sc4336p_attr.total_width;

#ifdef SENSOR_HCG
		sc4336p_attr.hcg_short.base_gain = ;
		sc4336p_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(sc4336p_attr.mipi)), (void *)(&sc4336p_mipi_linear), sizeof(sc4336p_attr.mipi));
		break;
	case 1:
		wsize = &sc4336p_win_sizes[1];
		sc4336p_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		sc4336p_attr.again.value = 65536;
		sc4336p_attr.again.max = 327680;
		sc4336p_attr.again.min = 0;
		sc4336p_attr.again.apply_delay = 2;

		sc4336p_attr.integration_time.value = 0x2dc;
		sc4336p_attr.integration_time.max = 740 - 8;
		sc4336p_attr.integration_time.min = 2;
		sc4336p_attr.integration_time.apply_delay = 2;

		sc4336p_attr.total_width = 2837;
		sc4336p_attr.total_height = 740;

		sc4336p_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		sc4336p_attr.hcg.base_gain = ;
		sc4336p_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		sc4336p_attr.again_short.value = ;
		sc4336p_attr.again_short.max = ;
		sc4336p_attr.again_short.min = ;
		sc4336p_attr.again_short.apply_delay = ;

		sc4336p_attr.integration_time_short.value = ;
		sc4336p_attr.integration_time_short.max = ;
		sc4336p_attr.integration_time_short.min = ;
		sc4336p_attr.integration_time_short.apply_delay = ;

		sc4336p_attr.wdr_cache = wdr_line * sc4336p_attr.total_width;

#ifdef SENSOR_HCG
		sc4336p_attr.hcg_short.base_gain = ;
		sc4336p_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(sc4336p_attr.mipi)), (void *)(&sc4336p_mipi_linear), sizeof(sc4336p_attr.mipi));
		sc4336p_attr.mipi.clk = 315;
		sc4336p_attr.mipi.image_twidth = 1280;
		sc4336p_attr.mipi.image_theight = 720;
		break;
	case 2:
		wsize = &sc4336p_win_sizes[2];
		printf("-------sboot 2-------\n");
		sc4336p_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		sc4336p_attr.again.value = 65536;
		sc4336p_attr.again.max = 327680;
		sc4336p_attr.again.min = 0;
		sc4336p_attr.again.apply_delay = 2;

		sc4336p_attr.integration_time.value = 740 - 8;
		sc4336p_attr.integration_time.max = 740 - 8;
		sc4336p_attr.integration_time.min = 2;
		sc4336p_attr.integration_time.apply_delay = 2;

		sc4336p_attr.total_width = 2837;
		sc4336p_attr.total_height = 740;

		sc4336p_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		sc4336p_attr.hcg.base_gain = ;
		sc4336p_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		sc4336p_attr.again_short.value = ;
		sc4336p_attr.again_short.max = ;
		sc4336p_attr.again_short.min = ;
		sc4336p_attr.again_short.apply_delay = ;

		sc4336p_attr.integration_time_short.value = ;
		sc4336p_attr.integration_time_short.max = ;
		sc4336p_attr.integration_time_short.min = ;
		sc4336p_attr.integration_time_short.apply_delay = ;

		sc4336p_attr.wdr_cache = wdr_line * sc4336p_attr.total_width;

#ifdef SENSOR_HCG
		sc4336p_attr.hcg_short.base_gain = ;
		sc4336p_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(sc4336p_attr.mipi)), (void *)(&sc4336p_mipi_linear), sizeof(sc4336p_attr.mipi));
		sc4336p_attr.mipi.clk = 315;
		sc4336p_attr.mipi.image_twidth = 1280;
		sc4336p_attr.mipi.image_theight = 720;
		break;
	case 3:
		wsize = &sc4336p_win_sizes[3];
		printf("-------sboot 3-------\n");
		sc4336p_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		sc4336p_attr.again.value = 65536;
		sc4336p_attr.again.max = 327680;
		sc4336p_attr.again.min = 0;
		sc4336p_attr.again.apply_delay = 2;

		sc4336p_attr.integration_time.value = 1535 - 8;
		sc4336p_attr.integration_time.max = 1535 - 8;
		sc4336p_attr.integration_time.min = 2;
		sc4336p_attr.integration_time.apply_delay = 2;

		sc4336p_attr.total_width = 2736;
		sc4336p_attr.total_height = 1535;

		sc4336p_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		sc4336p_attr.hcg.base_gain = ;
		sc4336p_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		sc4336p_attr.again_short.value = ;
		sc4336p_attr.again_short.max = ;
		sc4336p_attr.again_short.min = ;
		sc4336p_attr.again_short.apply_delay = ;

		sc4336p_attr.integration_time_short.value = ;
		sc4336p_attr.integration_time_short.max = ;
		sc4336p_attr.integration_time_short.min = ;
		sc4336p_attr.integration_time_short.apply_delay = ;

		sc4336p_attr.wdr_cache = wdr_line * sc4336p_attr.total_width;

#ifdef SENSOR_HCG
		sc4336p_attr.hcg_short.base_gain = ;
		sc4336p_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(sc4336p_attr.mipi)), (void *)(&sc4336p_mipi_linear), sizeof(sc4336p_attr.mipi));
		break;
    default:
        printf("Have no this Setting Source!!!\n");

	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		sc4336p_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc4336p_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		sc4336p_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc4336p_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		sc4336p_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

    sc4336p_attr_set(wsize);
	return 0;
}

int sc4336p_set_integration_time(int value)
{
	int ret = 0;

	/* printf("sc4336p_set_integration_time:%d 0x3e00=0x%x 0x3e01=0x%x 0x3e02=0x%x\n", value, */
		   /* (unsigned char)((value >> 12) & 0xf), (unsigned char)((value >> 4) & 0xff), (unsigned char)((value & 0xf) << 4)); */
    ret += sc4336p_write(g_vinum,0x3e00, (unsigned char)((value >> 12) & 0xf));
    ret += sc4336p_write(g_vinum,0x3e01, (unsigned char)((value >> 4) & 0xff));
    ret += sc4336p_write(g_vinum,0x3e02, (unsigned char)((value & 0xf) << 4));
	if (ret < 0) {
		printf("sc4336p_write error  %d\n" ,__LINE__ );
		return ret;
	}

	/* int i3e00 = actual_sensor_read(g_vinum, 0x3e00); */
	/* int i3e01 = actual_sensor_read(g_vinum, 0x3e01); */
	/* int i3e02 = actual_sensor_read(g_vinum, 0x3e02); */
	/* printf("sc4336p_set_integration_time %d read 3e00:0x%x 3e01:0x%x 3e02:0x%x \n", value, i3e00, i3e01, i3e02); */
	return 0;
}

int sc4336p_set_analog_gain(int value)
{
	int ret = ISP_SUCCESS;

	/* printf("sc4336p_set_analog_gain:0x%x 0x3e07=0x%x 0x3e09=0x%x\n", value, (unsigned char)((value >> 8) & 0xff), (unsigned char)(value & 0xff)); */
    ret += sc4336p_write(g_vinum,0x3e09, (unsigned char)((value >> 8) & 0xff));
    ret += sc4336p_write(g_vinum,0x3e07, (unsigned char)(value & 0xff));

	/* int i3e07 = actual_sensor_read(g_vinum, 0x3e09); */
	/* int i3e09 = actual_sensor_read(g_vinum, 0x3e07); */
	/* printf("sc4336p_set_analog_gain 0x%x read 3e07:0x%x 3e09:0x%x\n", value, i3e07, i3e09); */
    return ret;
}

static int sc4336p_set_fps(int fps)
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
        sclk = 2800 * 1500 * 30;  /**< HTS * VTS * FPS */
        max_fps = 30;
        break;
    case 1:
        sclk = 2837 * 740 * 60;  /**< HTS * VTS * FPS */
        max_fps = 60;
        break;
    case 2:
        sclk = 2837 * 740 * 60;  /**< HTS * VTS * FPS */
        max_fps = 60;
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
    sc4336p_read(g_vinum, 0x320c, &val);
    hts = val << 8;
    sc4336p_read(g_vinum, 0x320d, &val);
    hts |= val;
    if (0 != ret) {
        printf("err: sc4336p read err\n");
        return ret;
    }

    vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

    sc4336p_write(g_vinum, 0x320f, (unsigned char) (vts & 0xff));
    sc4336p_write(g_vinum, 0x320e, (unsigned char) (vts >> 8));
    if (0 != ret) {
        printf("err: sc4336p_write err\n");
        return ret;
    }

    videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
    /* Linear mode */
    sc4336p_attr.total_height = vts;
    sc4336p_attr.integration_time.max = vts - 4;
#else
    /* WDR mode */
    sc4336p_attr.total_height = vts;
    sc4336p_attr.integration_time.max = vts - xx;
    sc4336p_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

    return ret;
}

static struct regval_list sc4336p_init_regs_2560_1440_30fps_mipi[] = {
    {0x0103,0x01},
    {0x36e9,0x80},
    {0x37f9,0x80},
    {0x301f,0x05},
    {0x30b8,0x44},
    {0x320c,0x0a},//hts = 0xaf0 = 2800
    {0x320d,0xf0},//
    {0x320e,0x05},//vts = 0x5dc = 1500
    {0x320f,0xdc},//
    {0x3253,0x10},
    {0x3301,0x0a},
    {0x3302,0xff},
    {0x3305,0x00},
    {0x3306,0x90},
    {0x3308,0x08},
    {0x330a,0x01},
    {0x330b,0xb0},
    {0x330d,0xf0},
    {0x3314,0x14},
    {0x3333,0x10},
    {0x3334,0x40},
    {0x335e,0x06},
    {0x335f,0x0a},
    {0x3364,0x5e},
    {0x337d,0x0e},
    {0x338f,0x20},
    {0x3390,0x08},
    {0x3391,0x09},
    {0x3392,0x0f},
    {0x3393,0x18},
    {0x3394,0x60},
    {0x3395,0xff},
    {0x3396,0x08},
    {0x3397,0x09},
    {0x3398,0x0f},
    {0x3399,0x0a},
    {0x339a,0x18},
    {0x339b,0x60},
    {0x339c,0xff},
    {0x33a2,0x04},
    {0x33ad,0x0c},
    {0x33b2,0x40},
    {0x33b3,0x30},
    {0x33f8,0x00},
    {0x33f9,0xb0},
    {0x33fa,0x00},
    {0x33fb,0xf8},
    {0x33fc,0x09},
    {0x33fd,0x1f},
    {0x349f,0x03},
    {0x34a6,0x09},
    {0x34a7,0x1f},
    {0x34a8,0x28},
    {0x34a9,0x28},
    {0x34aa,0x01},
    {0x34ab,0xe0},
    {0x34ac,0x02},
    {0x34ad,0x28},
    {0x34f8,0x1f},
    {0x34f9,0x20},
    {0x3630,0xc0},
    {0x3631,0x84},
    {0x3632,0x54},
    {0x3633,0x44},
    {0x3637,0x49},
    {0x363f,0xc0},
    {0x3641,0x28},
    {0x3670,0x56},
    {0x3674,0xb0},
    {0x3675,0xa0},
    {0x3676,0xa0},
    {0x3677,0x84},
    {0x3678,0x88},
    {0x3679,0x8d},
    {0x367c,0x09},
    {0x367d,0x0b},
    {0x367e,0x08},
    {0x367f,0x0f},
    {0x3696,0x24},
    {0x3697,0x34},
    {0x3698,0x34},
    {0x36a0,0x0f},
    {0x36a1,0x1f},
    {0x36b0,0x81},
    {0x36b1,0x83},
    {0x36b2,0x85},
    {0x36b3,0x8b},
    {0x36b4,0x09},
    {0x36b5,0x0b},
    {0x36b6,0x0f},
    {0x370f,0x01},
    {0x3722,0x09},
    {0x3724,0x21},
    {0x3771,0x09},
    {0x3772,0x05},
    {0x3773,0x05},
    {0x377a,0x0f},
    {0x377b,0x1f},
    {0x3905,0x8c},
    {0x391d,0x02},
    {0x391f,0x49},
    {0x3926,0x21},
    {0x3933,0x80},
    {0x3934,0x03},
    {0x3937,0x7b},
    {0x3939,0x00},
    {0x393a,0x00},
    {0x39dc,0x02},
    {0x3e00,0x00},
    {0x3e01,0x5d},
    {0x3e02,0x40},
    {0x440d,0x10},
    {0x440e,0x01},
    {0x4509,0x28},
    {0x450d,0x32},
    {0x5000,0x06},
    {0x5780,0x76},
    {0x5784,0x10},
    {0x5785,0x04},
    {0x5787,0x0a},
    {0x5788,0x0a},
    {0x5789,0x08},
    {0x578a,0x0a},
    {0x578b,0x0a},
    {0x578c,0x08},
    {0x578d,0x40},
    {0x5790,0x08},
    {0x5791,0x04},
    {0x5792,0x04},
    {0x5793,0x08},
    {0x5794,0x04},
    {0x5795,0x04},
    {0x5799,0x46},
    {0x579a,0x77},
    {0x57a1,0x04},
    {0x57a8,0xd2},
    {0x57aa,0x2a},
    {0x57ab,0x7f},
    {0x57ac,0x00},
    {0x57ad,0x00},
    {0x57d9,0x46},
    {0x57da,0x77},
    {0x59e2,0x08},
    {0x59e3,0x03},
    {0x59e4,0x00},
    {0x59e5,0x10},
    {0x59e6,0x06},
    {0x59e7,0x00},
    {0x59e8,0x08},
    {0x59e9,0x02},
    {0x59ea,0x00},
    {0x59eb,0x10},
    {0x59ec,0x04},
    {0x59ed,0x00},
    {0x5ae0,0xfe},
    {0x5ae1,0x40},
    {0x5ae2,0x38},
    {0x5ae3,0x30},
    {0x5ae4,0x28},
    {0x5ae5,0x38},
    {0x5ae6,0x30},
    {0x5ae7,0x28},
    {0x5ae8,0x3f},
    {0x5ae9,0x34},
    {0x5aea,0x2c},
    {0x5aeb,0x3f},
    {0x5aec,0x34},
    {0x5aed,0x2c},
    {0x36e9,0x53},
    {0x37f9,0x53},
    {0x0100,0x01},
    {SENSOR_REG_END, 0x00},/* END MARKER */
};

static struct regval_list sc4336p_init_regs_2560_1440_30fps_mipi_fast[] = {
	{0x3208,0x0a},
	{0x3209,0x00},
	{0x320a,0x05},
	{0x320b,0xa0},
	{0x320c,0x0a},
	{0x320d,0xb0},
	{0x320e,0x05},
	{0x320f,0xff},
	{0x3211,0x04},
	{0x3213,0x04},
	{0x3215,0x11},
	{0x3220,0x00},
	{0x36ec,0x0c},
	{0x36ed,0xaa},
	{0x5000,0x06},
	{0x5900,0x01},
	{0x5901,0x00},
	{0x5988,0x84},
	{0x0100,0x01},
    {SENSOR_REG_END, 0x00},/* END MARKER */
};

void sc4336p_stream_on()
{
	printf("sensor 0 stream on\n");
	sc4336p_write(g_vinum, 0x0100, 0x01);
	return;
}

void sc4336p_stream_off()
{
	printf("sensor 0 stream off\n");
	sc4336p_write(g_vinum, 0x0100, 0x00);
	return;
}

void sc4336p_to_large()
{
	sc4336p_write_array(g_vinum, sc4336p_init_regs_2560_1440_30fps_mipi_fast);
	return;
}

void sc4336p_set_deboot()
{
	g_default_boot = 3;
	sensor_attr_check(g_default_boot, 0);
	return;
}

static int sc4336p_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
#ifdef SENSOR_MIR_FLIP
	struct tx_isp_video_in *video = g_ispcore->vin[vinum];
	int ret = ISP_SUCCESS;
	unsigned int mbus_code = wsize->mbus_code;
	unsigned char val = 0;

	par->drop_frame = 2;
	par->reset = 0;

	/* 2'b01:mirror,2'b10:filp */
	ret = sc4336p_read(vinum, 0x3221, &val);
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
	ret += sc4336p_write(vinum, 0x3221, val);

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
	printf("sc4336p init default boot:%d %d\n", g_default_boot, default_boot);
	sc4336p_attr.dgain.min = 1024;
	sc4336p_attr.dgain.max = 4096;

	sc4336p_attr.sensor_ctrl.set_integration_time = sc4336p_set_integration_time;
	sc4336p_attr.sensor_ctrl.set_analog_gain = sc4336p_set_analog_gain;
	sc4336p_attr.sensor_ctrl.set_fps = sc4336p_set_fps;

    sensor_attr_check(g_default_boot, vi_interface);
    //cbus type mipi clk相关参数
    /* sensor_attr_set(); */
    //copy sensor参数和函数指针
    /* sensor_param_set(); */

    sensor_common->set_intt_common = sc4336p_set_integration_time;
    sensor_common->set_again_common = sc4336p_set_analog_gain;
    sensor_common->array_func = sc4336p_write_array;
	sensor_common->small_to_large_common = sc4336p_to_large;
	sensor_common->set_deboot_common = sc4336p_set_deboot;
	sensor_common->sensor_stream_on = sc4336p_stream_on;
	sensor_common->sensor_stream_off = sc4336p_stream_off;
	sensor_common->set_hvflip_common = sc4336p_set_hvflip;

    return &videoin;
}
