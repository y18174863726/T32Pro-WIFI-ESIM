#include "riscv.h"
#include "sensor_common.h"
#include "riscv_sensor.h"
#include "tx-isp-common.h"
#include "tx-isp-core.h"

//#define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MIR_FLIP /**< 镜像翻转功能开关 */
static uint32_t g_default_boot = 2;
static uint32_t g_vinum = 0;

//#define SENSOR_I2C_REG_8BIT   /**< 选择Sensor寄存器地址位宽(8bit/16bit) */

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

struct again_lut sc3336_again_lut[] = {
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
	{0x4080, 39588},
	{0x4084, 42467},
	{0x4088, 45378},
	{0x408c, 48089},
	{0x4090, 50724},
	{0x4094, 53288},
	{0x4098, 55888},
	{0x409c, 58318},
	{0x40a0, 60686},
	{0x40a4, 62996},
	{0x40a8, 65346},
	{0x40ac, 67547},
	{0x40b0, 69697},
	{0x40b4, 71800},
	{0x40b8, 73943},
	{0x40bc, 75955},
	{0x40c0, 77924},
	{0x40c4, 79853},
	{0x40c8, 81823},
	{0x40cc, 83676},
	{0x40d0, 85492},
	{0x40d4, 87274},
	{0x40d8, 89097},
	{0x40dc, 90813},
	{0x40e0, 92499},
	{0x40e4, 94155},
	{0x40e8, 95851},
	{0x40ec, 97450},
	{0x40f0, 99022},
	{0x40f4, 100568},
	{0x40f8, 102154},
	{0x40fc, 103651},
	{0x4880, 105124},
	{0x4884, 108003},
	{0x4888, 110914},
	{0x488c, 113625},
	{0x4890, 116260},
	{0x4894, 118824},
	{0x4898, 121424},
	{0x489c, 123854},
	{0x48a0, 126222},
	{0x48a4, 128532},
	{0x48a8, 130882},
	{0x48ac, 133083},
	{0x48b0, 135233},
	{0x48b4, 137336},
	{0x48b8, 139479},
	{0x48bc, 141491},
	{0x48c0, 143460},
	{0x48c4, 145389},
	{0x48c8, 147359},
	{0x48cc, 149212},
	{0x48d0, 151028},
	{0x48d4, 152810},
	{0x48d8, 154633},
	{0x48dc, 156349},
	{0x48e0, 158035},
	{0x48e4, 159691},
	{0x48e8, 161387},
	{0x48ec, 162986},
	{0x48f0, 164558},
	{0x48f4, 166104},
	{0x48f8, 167690},
	{0x48fc, 169187},
	{0x4980, 170660},
	{0x4984, 173539},
	{0x4988, 176436},
	{0x498c, 179161},
	{0x4990, 181796},
	{0x4994, 184360},
	{0x4998, 186947},
	{0x499c, 189390},
	{0x49a0, 191758},
	{0x49a4, 194068},
	{0x49a8, 196406},
	{0x49ac, 198619},
	{0x49b0, 200769},
	{0x49b4, 202872},
	{0x49b8, 205005},
	{0x49bc, 207027},
	{0x49c0, 208996},
	{0x49c4, 210925},
	{0x49c8, 212886},
	{0x49cc, 214748},
	{0x49d0, 216564},
	{0x49d4, 218346},
	{0x49d8, 220160},
	{0x49dc, 221885},
	{0x49e0, 223571},
	{0x49e4, 225227},
	{0x49e8, 226914},
	{0x49ec, 228522},
	{0x49f0, 230094},
	{0x49f4, 231640},
	{0x49f8, 233218},
	{0x49fc, 234723},
	{0x4b80, 236196},
	{0x4b84, 239083},
	{0x4b88, 241972},
	{0x4b8c, 244690},
	{0x4b90, 247332},
	{0x4b94, 249902},
	{0x4b98, 252483},
	{0x4b9c, 254919},
	{0x4ba0, 257294},
	{0x4ba4, 259610},
	{0x4ba8, 261942},
	{0x4bac, 264149},
	{0x4bb0, 266305},
	{0x4bb4, 268413},
	{0x4bb8, 270541},
	{0x4bbc, 272557},
	{0x4bc0, 274532},
	{0x4bc4, 276466},
	{0x4bc8, 278422},
	{0x4bcc, 280279},
	{0x4bd0, 282100},
	{0x4bd4, 283887},
	{0x4bd8, 285696},
	{0x4bdc, 287417},
	{0x4be0, 289107},
	{0x4be4, 290767},
	{0x4be8, 292450},
	{0x4bec, 294053},
	{0x4bf0, 295630},
	{0x4bf4, 297181},
	{0x4bf8, 298754},
	{0x4bfc, 300255},
	{0x4f80, 301732},
	{0x4f84, 304619},
	{0x4f88, 307508},
	{0x4f8c, 310226},
	{0x4f90, 312868},
	{0x4f94, 315438},
	{0x4f98, 318019},
	{0x4f9c, 320455},
	{0x4fa0, 322830},
	{0x4fa4, 325146},
	{0x4fa8, 327478},
	{0x4fac, 329685},
	{0x4fb0, 331841},
	{0x4fb4, 333949},
	{0x4fb8, 336077},
	{0x4fbc, 338093},
	{0x4fc0, 340068},
	{0x4fc4, 342002},
	{0x4fc8, 343958},
	{0x4fcc, 345815},
	{0x4fd0, 347636},
	{0x4fd4, 349423},
	{0x4fd8, 351232},
	{0x4fdc, 352953},
	{0x4fe0, 354643},
	{0x4fe4, 356303},
	{0x4fe8, 357986},
	{0x4fec, 359589},
	{0x4ff0, 361166},
	{0x4ff4, 362717},
	{0x4ff8, 364290},
	{0x4ffc, 365791},
};


struct tx_isp_sensor_attribute sc3336_attr;
unsigned int sc3336_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = sc3336_again_lut;
	while (lut->gain <= sc3336_attr.again.max) {
		if (isp_gain == 0) {
			*sensor_again = lut[0].value;
			return 0;
		} else if (isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->value;
			return (lut - 1)->gain;
		} else {
			if ((lut->gain == sc3336_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->value;
				return lut->gain;
			}
		}

		lut++;
	}

	return isp_gain;
}

unsigned int sc3336_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus sc3336_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 506,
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

struct tx_isp_dvp_bus sc3336_dvp = {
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

struct tx_isp_sensor_attribute sc3336_attr = {
	.name = "sc3336",
	.chip_id = 0xcc41,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x30,
	.sensor_ctrl.alloc_again = sc3336_alloc_again,
	.sensor_ctrl.alloc_dgain = sc3336_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = sc3336_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
	.attr = &sc3336_attr,
};

static struct tx_isp_sensor_win_setting sc3336_win_sizes[] = {
	{
		.width          = 2304,
		.height         = 1296,
		.fps            = 30 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		/* .regs           = sc3336_init_regs_2304_1296_30fps_mipi, */
		.regs           = NULL,
	},
	{
		.width          = 2304,
		.height         = 1296,
		.fps            = 15 << 16 | 1,
		/* .fps            = 30 << 16 | 1, */
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		/* .regs           = sc3336_init_regs_2304_1296_30fps_24M_mipi, */
		.regs           = NULL,
	},
	{
		.width          = 1152,
		.height         = 648,
		/* .fps            = 40 << 16 | 1, */
		.fps            = 60 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		/* .regs           = sc3336_init_regs_1152_648_60fps_mipi, */
		.regs           = NULL,
	},
    {
        .width          = 2304,
        .height         = 1296,
        .fps            = 15 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        /* .regs           = sc3336_init_regs_2304_1296_15fps_mipi_master, */
		.regs           = NULL,
    },
    {
        .width          = 2144,
        .height         = 1296,
        .fps            = 15 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        /* .regs           = sc3336_init_regs_2144_1296_15fps_mipi_master, */
		.regs           = NULL,
    },
};

static struct tx_isp_sensor_win_setting *wsize = &sc3336_win_sizes[0];

static struct regval_list sc3336_stream_on_mipi[] = {
	{0x0100,0x01},
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list sc3336_stream_off_mipi[] = {
	{0x0100,0x00},
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

//不修改
static int sc3336_write_array(unsigned int vinum, void *regval_list)
{
	uint32_t ret=0;
	struct regval_list *vals = (struct regval_list *)regval_list;
	while(vals->reg_num != SENSOR_REG_END)
	{
		if(vals->reg_num == SENSOR_REG_DELAY){
			printf("sc3336 send reg_delay:%d\n",vals->value);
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
	return 0;
}

static int sc3336_attr_set(struct tx_isp_sensor_win_setting *wise)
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
	/* unsigned long rate; */
	switch(default_boot){
	case 0:
		wsize = &sc3336_win_sizes[0];
		sc3336_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		sc3336_attr.again.value = -1;
		sc3336_attr.again.max = 365791;
		sc3336_attr.again.min = 0;
		sc3336_attr.again.apply_delay = 2;

		sc3336_attr.integration_time.value = -1;
		sc3336_attr.integration_time.min = 2;
		sc3336_attr.integration_time.apply_delay = 2;

		sc3336_attr.total_width = 1250;
		sc3336_attr.total_height = 1350; //30fps

		sc3336_attr.integration_time.max = sc3336_attr.total_height - 8;
		sc3336_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		sc3336_attr.hcg.base_gain = ;
		sc3336_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		sc3336_attr.again_short.value = ;
		sc3336_attr.again_short.max = ;
		sc3336_attr.again_short.min = ;
		sc3336_attr.again_short.apply_delay = ;

		sc3336_attr.integration_time_short.value = ;
		sc3336_attr.integration_time_short.max = ;
		sc3336_attr.integration_time_short.min = ;
		sc3336_attr.integration_time_short.apply_delay = ;

		sc3336_attr.wdr_cache = wdr_line * sc3336_attr.total_width;

#ifdef SENSOR_HCG
		sc3336_attr.hcg_short.base_gain = ;
		sc3336_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(sc3336_attr.mipi)), (void *)(&sc3336_mipi_linear), sizeof(sc3336_attr.mipi));
		break;
	case 1:
		wsize = &sc3336_win_sizes[1];
		sc3336_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		sc3336_attr.again.value = -1;
		sc3336_attr.again.max = 365791;
		sc3336_attr.again.min = 0;
		sc3336_attr.again.apply_delay = 2;

		sc3336_attr.integration_time.value = -1;
		sc3336_attr.integration_time.min = 2;
		sc3336_attr.integration_time.apply_delay = 2;

		sc3336_attr.total_width = 1250;
		sc3336_attr.total_height = 2720; //15fps
		/* sc3336_attr.total_height = 1360; //30fps */

		sc3336_attr.integration_time.max = sc3336_attr.total_height - 8;
		sc3336_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		sc3336_attr.hcg.base_gain = ;
		sc3336_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		sc3336_attr.again_short.value = ;
		sc3336_attr.again_short.max = ;
		sc3336_attr.again_short.min = ;
		sc3336_attr.again_short.apply_delay = ;

		sc3336_attr.integration_time_short.value = ;
		sc3336_attr.integration_time_short.max = ;
		sc3336_attr.integration_time_short.min = ;
		sc3336_attr.integration_time_short.apply_delay = ;

		sc3336_attr.wdr_cache = wdr_line * sc3336_attr.total_width;

#ifdef SENSOR_HCG
		sc3336_attr.hcg_short.base_gain = ;
		sc3336_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(sc3336_attr.mipi)), (void *)(&sc3336_mipi_linear), sizeof(sc3336_attr.mipi));
		sc3336_attr.mipi.clk = 510;
		break;
	case 2:
		wsize = &sc3336_win_sizes[2];
		sc3336_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		sc3336_attr.again.value = 65536;
		sc3336_attr.again.max = 365791;
		sc3336_attr.again.min = 0;
		sc3336_attr.again.apply_delay = 2;

		sc3336_attr.integration_time.value = 0xb60;
		sc3336_attr.integration_time.min = 2;
		sc3336_attr.integration_time.apply_delay = 2;

		sc3336_attr.total_width = 1250;
		/* sc3336_attr.total_height = 1012;//40fps */
		sc3336_attr.total_height = 675;//60fps
		sc3336_attr.integration_time.max = sc3336_attr.total_height - 8;

		sc3336_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		sc3336_attr.hcg.base_gain = ;
		sc3336_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		sc3336_attr.again_short.value = ;
		sc3336_attr.again_short.max = ;
		sc3336_attr.again_short.min = ;
		sc3336_attr.again_short.apply_delay = ;

		sc3336_attr.integration_time_short.value = ;
		sc3336_attr.integration_time_short.max = ;
		sc3336_attr.integration_time_short.min = ;
		sc3336_attr.integration_time_short.apply_delay = ;

		sc3336_attr.wdr_cache = wdr_line * sc3336_attr.total_width;

#ifdef SENSOR_HCG
		sc3336_attr.hcg_short.base_gain = ;
		sc3336_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(sc3336_attr.mipi)), (void *)(&sc3336_mipi_linear), sizeof(sc3336_attr.mipi));
		sc3336_attr.mipi.clk = 253;
		sc3336_attr.mipi.image_twidth = 1152;
		sc3336_attr.mipi.image_theight = 648;
		break;
    case 3:
        wsize = &sc3336_win_sizes[3];
        sc3336_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        sc3336_attr.again.value = 65536;
        sc3336_attr.again.max = 365791;
        sc3336_attr.again.min = 0;
        sc3336_attr.again.apply_delay = 2;

        sc3336_attr.integration_time.value = 0xb60;
        sc3336_attr.integration_time.max = 3960 - 8;
        sc3336_attr.integration_time.min = 2;
        sc3336_attr.integration_time.apply_delay = 2;

        sc3336_attr.total_width = 1250;
        sc3336_attr.total_height = 3960;

        sc3336_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
        sc3336_attr.hcg.base_gain = ;
        sc3336_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
        sc3336_attr.again_short.value = ;
        sc3336_attr.again_short.max = ;
        sc3336_attr.again_short.min = ;
        sc3336_attr.again_short.apply_delay = ;

        sc3336_attr.integration_time_short.value = ;
        sc3336_attr.integration_time_short.max = ;
        sc3336_attr.integration_time_short.min = ;
        sc3336_attr.integration_time_short.apply_delay = ;

        sc3336_attr.wdr_cache = wdr_line * sc3336_attr.total_width;

#ifdef SENSOR_HCG
        sc3336_attr.hcg_short.base_gain = ;
        sc3336_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

        memcpy((void *)(&(sc3336_attr.mipi)), (void *)(&sc3336_mipi_linear), sizeof(sc3336_attr.mipi));
        sc3336_attr.mipi.clk = 743;
        break;
    case 4:
        wsize = &sc3336_win_sizes[4];
        sc3336_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        sc3336_attr.again.value = 65536;
        sc3336_attr.again.max = 365791;
        sc3336_attr.again.min = 0;
        sc3336_attr.again.apply_delay = 2;

        sc3336_attr.integration_time.value = 0xb60;
        sc3336_attr.integration_time.max = 3960 - 8;
        sc3336_attr.integration_time.min = 2;
        sc3336_attr.integration_time.apply_delay = 2;

        sc3336_attr.total_width = 1250;
        sc3336_attr.total_height = 3960;

        sc3336_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
        sc3336_attr.hcg.base_gain = ;
        sc3336_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
        sc3336_attr.again_short.value = ;
        sc3336_attr.again_short.max = ;
        sc3336_attr.again_short.min = ;
        sc3336_attr.again_short.apply_delay = ;

        sc3336_attr.integration_time_short.value = ;
        sc3336_attr.integration_time_short.max = ;
        sc3336_attr.integration_time_short.min = ;
        sc3336_attr.integration_time_short.apply_delay = ;

        sc3336_attr.wdr_cache = wdr_line * sc3336_attr.total_width;

#ifdef SENSOR_HCG
        sc3336_attr.hcg_short.base_gain = ;
        sc3336_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

        memcpy((void *)(&(sc3336_attr.mipi)), (void *)(&sc3336_mipi_linear), sizeof(sc3336_attr.mipi));
        sc3336_attr.mipi.clk = 743;
        sc3336_attr.mipi.image_twidth = 2144;
        break;
	default:
		printf("Have no this Setting Source!!!\n");

	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		sc3336_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc3336_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		sc3336_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc3336_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		sc3336_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

	sc3336_attr_set(wsize);
	return 0;
}

int sc3336_set_integration_time(int value)
{
	int ret = 0;

	ret += actual_sensor_write(g_vinum,0x3e00, (unsigned char)((value >> 12) & 0xf));
	ret += actual_sensor_write(g_vinum,0x3e01, (unsigned char)((value >> 4) & 0xff));
	ret += actual_sensor_write(g_vinum,0x3e02, (unsigned char)((value & 0xf) << 4));
	if (ret < 0) {
		printf("sc3336_write error  %d\n" ,__LINE__ );
		return ret;
	}

	//int i3e00 = actual_sensor_read(g_vinum, 0x3e00);
	//int i3e01 = actual_sensor_read(g_vinum, 0x3e01);
	//int i3e02 = actual_sensor_read(g_vinum, 0x3e02);
	//printf("sc3336_set_integration_time %d read 3e00:0x%x 3e01:0x%x 3e02:0x%x \n", value, i3e00, i3e01, i3e02);
	return 0;
}

int sc3336_set_analog_gain(int value)
{
	int ret = ISP_SUCCESS;

	ret += actual_sensor_write(g_vinum,0x3e09, (unsigned char)((value >> 8) & 0xff));
	ret += actual_sensor_write(g_vinum,0x3e07, (unsigned char)(value & 0xff));

	//int i3e08 = actual_sensor_read(g_vinum, 0x3e08);
	//int i3e09 = actual_sensor_read(g_vinum, 0x3e09);
	//printf("sc3336_set_analog_gain 0x%x read 3e08:0x%x 3e09:0x%x\n", value, i3e08, i3e09);
	return ret;
}

static int sc3336_set_fps(int fps)
{
	printf("====>%s enter\n", __func__);
	//return 0;
	unsigned int sclk = 0;
	unsigned int hts = 0;
	unsigned int vts = 0;
	unsigned char val = 0;
	unsigned int newformat = 0; //the format is 24.8
	unsigned int max_fps = 0;
	int ret = ISP_SUCCESS;

	switch (g_default_boot) {
	case 0:
		sclk = 1250 * 1350 * 30;  /**< HTS * VTS * FPS */
		max_fps = 30;
		break;
	case 1:
		sclk = 1250 * 1360 * 30;  /**< HTS * VTS * FPS */
		max_fps = 30;
		break;
	case 2:
		sclk = 1250 * 675 * 60;  /**< HTS * VTS * FPS */
		max_fps = 60;
		break;
	default:
		ret = -1;
		printf("Now we do not support this framerate!!!\n");
	}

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
		printf("err: sc3336 read err\n");
		return ret;
	}

	vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

	actual_sensor_write(g_vinum, 0x320f, (unsigned char)(vts & 0xff));
	actual_sensor_write(g_vinum, 0x320e, (unsigned char)(vts >> 8));
	if (0 != ret) {
		printf("err: sc3336_write err\n");
		return ret;
	}

	videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
	/* Linear mode */
	sc3336_attr.total_height = vts;
	sc3336_attr.integration_time.max = vts - 8;
#else
	/* WDR mode */
	sc3336_attr.total_height = vts;
	sc3336_attr.integration_time.max = vts - xx;
	sc3336_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

	return ret;
}

void sc3336_stream_on()
{
	sc3336_write_array(g_vinum, sc3336_stream_on_mipi);
	return;
}

void sc3336_stream_off()
{
	sc3336_write_array(g_vinum, sc3336_stream_off_mipi);
	return;
}

static struct regval_list sc3336_init_regs_2144_1296_15fps_mipi_master[] = {
	//Cleaned_0x48_SC3336_MIPI_24Minput_2Lane_10bit_742.5Mbps_2144x1296_45fps_master_外供1.5V
	//VTS=1320.000000,HTS=2500.000000,SCLK=74.250000,PCLK=148.500000,MipiCLK=742.500000,Tline=16.835017us,TExp_step=1.0*Tline=16.835017us,TExp_offset=3.986532us
	{0x0103,0x01},
    {0x300a,0x24},
    /* {0x300a,0x20}, */
    {0x3032,0xa0},
	{0x36e9,0x80},
	{0x37f9,0x80},
	{0x300a,0x24},
    /* {0x300a,0x20}, */
	{0x301f,0x48},
	{0x3032,0xa0},
	{0x30b8,0x33},
	{0x3200,0x00},
	{0x3201,0x00},
	{0x3202,0x00},
	{0x3203,0x00},
	{0x3204,0x09},
	{0x3205,0x07},
	{0x3206,0x05},
	{0x3207,0x17},
	{0x3208,0x08},
	{0x3209,0x60},
	{0x320a,0x05},
	{0x320b,0x10},
	{0x320c,0x04},//hts = 0x4e2 = 1250
	{0x320d,0xe2},//
	{0x320e,0x0f},//45fps@vts=0x528=1320 15fps@vts=0xf78=3960
	{0x320f,0x78},//
	{0x3210,0x00},
	{0x3211,0x54},
	{0x3212,0x00},
	{0x3213,0x04},
	{0x3253,0x10},
	{0x325f,0x20},
	{0x3301,0x06},
	{0x3304,0x70},
	{0x3306,0x50},
	{0x3308,0x10},
	{0x3309,0xf8},
	{0x330a,0x00},
	{0x330b,0xd8},
	{0x330d,0x10},
	{0x3314,0x13},
	{0x331e,0x61},
	{0x331f,0xe9},
	{0x3333,0x10},
	{0x3334,0x40},
	{0x335e,0x06},
	{0x335f,0x0a},
	{0x3364,0x5e},
	{0x337c,0x02},
	{0x337d,0x0e},
	{0x3390,0x01},
	{0x3391,0x03},
	{0x3392,0x07},
	{0x3393,0x06},
	{0x3394,0x06},
	{0x3395,0x06},
	{0x3396,0x08},
	{0x3397,0x0b},
	{0x3398,0x1f},
	{0x3399,0x06},
	{0x339a,0x0c},
	{0x339b,0x3a},
	{0x339c,0x78},
	{0x33a2,0x04},
	{0x33ac,0x08},
	{0x33ad,0x1c},
	{0x33ae,0x28},
	{0x33af,0xa8},
	{0x33b1,0x80},
	{0x33b3,0x48},
	{0x33f9,0x60},
	{0x33fb,0x78},
	{0x33fc,0x4b},
	{0x33fd,0x5f},
	{0x349f,0x03},
	{0x34a6,0x4b},
	{0x34a7,0x5f},
	{0x34a8,0x20},
	{0x34a9,0x18},
	{0x34ab,0xe8},
	{0x34ac,0x01},
	{0x34ad,0x00},
	{0x34f8,0x5f},
	{0x34f9,0x18},
	{0x3630,0xc0},
	{0x3631,0x84},
	{0x3632,0x64},
	{0x3633,0x32},
	{0x363b,0x03},
	{0x363c,0xc8},
	{0x3641,0x08},
#if 1
    {0x3650,0x21},
    {0x3651,0x79},
#endif
	{0x3670,0x4e},
	{0x3674,0xc0},
	{0x3675,0xc0},
	{0x3676,0xc0},
	{0x3677,0x86},
	{0x3678,0x86},
	{0x3679,0x8d},
	{0x367c,0x48},
	{0x367d,0x49},
	{0x367e,0x4b},
	{0x367f,0x5f},
	{0x3690,0x32},
	{0x3691,0x33},
	{0x3692,0x33},
	{0x369c,0x4b},
	{0x369d,0x5f},
	{0x36b0,0x87},
	{0x36b1,0x90},
	{0x36b2,0xa1},
	{0x36b3,0xd8},
	{0x36b4,0x49},
	{0x36b5,0x4b},
	{0x36b6,0x4f},
	{0x36ea,0x4b},
	{0x36eb,0x0c},
	{0x36ec,0x0c},
	{0x36ed,0x26},
	{0x370f,0x01},
	{0x3722,0x09},
	{0x3724,0x41},
	{0x3725,0xc1},
	{0x3771,0x09},
	{0x3772,0x09},
	{0x3773,0x05},
	{0x377a,0x48},
	{0x377b,0x5f},
	{0x37fa,0x0b},
	{0x37fb,0x33},
	{0x37fc,0x11},
	{0x37fd,0x38},
	{0x3904,0x04},
	{0x3905,0x8c},
	{0x391d,0x04},
	{0x3921,0x20},
	{0x3926,0x21},
	{0x3933,0x80},
	{0x3934,0x0a},
	{0x3935,0x00},
	{0x3936,0x2a},
	{0x3937,0x6a},
	{0x3938,0x6a},
	{0x39dc,0x02},
	{0x3e00,0x00},//bit3~bit0
	{0x3e01,0xf7},//15fps@expo:2~3952=0x02~0xf70
	{0x3e02,0x00},//bit7~bi4
	{0x3e09,0x00},
	{0x440d,0x10},
	{0x440e,0x01},
	{0x4509,0x20},
	{0x4816,0x51},
	{0x4819,0x09},
	{0x481b,0x05},
	{0x481d,0x14},
	{0x481f,0x04},
	{0x4821,0x0a},
	{0x4823,0x05},
	{0x4825,0x04},
	{0x4827,0x05},
	{0x4829,0x08},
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
	{0x36e9,0x51},
	{0x37f9,0x53},
	/* {0x0100,0x01}, */
    {SENSOR_REG_END, 0x00},/* END MARKER */
};
void sc3336_to_large()
{
	sc3336_write_array(g_vinum, sc3336_init_regs_2144_1296_15fps_mipi_master);
	return;
}

void sc3336_set_deboot()
{
	g_default_boot = 4;
	sensor_attr_check(g_default_boot, 0);
	return;
}

static int sc3336_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor0(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("sc3336 init default boot:%d fps:0x%x(%dfps)\n", g_default_boot, sc3336_win_sizes[g_default_boot].fps, (sc3336_win_sizes[g_default_boot].fps>>16)/(sc3336_win_sizes[g_default_boot].fps&0xffff));
	sc3336_attr.dgain.min = 1024;
	sc3336_attr.dgain.max = 8192;

	sc3336_attr.sensor_ctrl.set_integration_time = sc3336_set_integration_time;
	sc3336_attr.sensor_ctrl.set_analog_gain = sc3336_set_analog_gain;
	sc3336_attr.sensor_ctrl.set_fps = sc3336_set_fps;

	sensor_attr_check(g_default_boot, vi_interface);
	//cbus type mipi clk相关参数
	/* sensor_attr_set(); */
	//copy sensor参数和函数指针
	/* sensor_param_set(); */
	sensor_common->set_intt_common = sc3336_set_integration_time;
	sensor_common->set_again_common = sc3336_set_analog_gain;
	sensor_common->array_func = sc3336_write_array;
	sensor_common->small_to_large_common = sc3336_to_large;
	sensor_common->set_deboot_common = sc3336_set_deboot;
	sensor_common->sensor_stream_on = sc3336_stream_on;
	sensor_common->sensor_stream_off = sc3336_stream_off;
	sensor_common->set_hvflip_common = sc3336_set_hvflip;

	return &videoin;
}
