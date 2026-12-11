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
struct again_lut {
	unsigned int value;
	unsigned int gain;
};

struct again_lut sc431hai_again_lut[] = {
    {0x0020, 1024},
	{0x0021, 1056},
	{0x0022, 1089},
	{0x0023, 1120},
	{0x0024, 1152},
	{0x0025, 1184},
	{0x0026, 1217},
	{0x0027, 1248},
	{0x0028, 1280},
	{0x0029, 1312},
	{0x002a, 1345},
	{0x002b, 1376},
	{0x002c, 1408},
	{0x002d, 1440},
	{0x002e, 1473},
	{0x002f, 1504},
	{0x0030, 1536},
	{0x0031, 1568},
	{0x8020, 1577},
	{0x8021, 1626},
	{0x8022, 1675},
	{0x8023, 1724},
	{0x8024, 1775},
	{0x8025, 1824},
	{0x8026, 1873},
	{0x8027, 1922},
	{0x8028, 1971},
	{0x8029, 2020},
	{0x802a, 2070},
	{0x802b, 2119},
	{0x802c, 2169},
	{0x802d, 2218},
	{0x802e, 2267},
	{0x802f, 2316},
	{0x8030, 2365},
	{0x8031, 2415},
	{0x8032, 2464},
	{0x8033, 2513},
	{0x8034, 2563},
	{0x8035, 2612},
	{0x8036, 2661},
	{0x8037, 2711},
	{0x8038, 2760},
	{0x8039, 2809},
	{0x803a, 2858},
	{0x803b, 2907},
	{0x803c, 2957},
	{0x803d, 3006},
	{0x803e, 3056},
	{0x803f, 3105},
	{0x8120, 3154},
	{0x8121, 3252},
	{0x8122, 3352},
	{0x8123, 3450},
	{0x8124, 3548},
	{0x8125, 3646},
	{0x8126, 3746},
	{0x8127, 3844},
	{0x8128, 3942},
	{0x8129, 4041},
	{0x812a, 4140},
	{0x812b, 4238},
	{0x812c, 4337},
	{0x812d, 4435},
	{0x812e, 4534},
	{0x812f, 4633},
	{0x8130, 4731},
	{0x8131, 4829},
	{0x8132, 4929},
	{0x8133, 5027},
	{0x8134, 5125},
	{0x8135, 5223},
	{0x8136, 5323},
	{0x8137, 5421},
	{0x8138, 5519},
	{0x8139, 5618},
	{0x813a, 5717},
	{0x813b, 5815},
	{0x813c, 5914},
	{0x813d, 6012},
	{0x813e, 6111},
	{0x813f, 6210},
	{0x8320, 6308},
	{0x8321, 6505},
	{0x8322, 6702},
	{0x8323, 6900},
	{0x8324, 7096},
	{0x8325, 7294},
	{0x8326, 7491},
	{0x8327, 7688},
	{0x8328, 7885},
	{0x8329, 8082},
	{0x832a, 8279},
	{0x832b, 8477},
	{0x832c, 8673},
	{0x832d, 8871},
	{0x832e, 9068},
	{0x832f, 9265},
	{0x8330, 9462},
	{0x8331, 9659},
	{0x8332, 9856},
	{0x8333, 10054},
	{0x8334, 10250},
	{0x8335, 10448},
	{0x8336, 10645},
	{0x8337, 10842},
	{0x8338, 11039},
	{0x8339, 11236},
	{0x833a, 11433},
	{0x833b, 11631},
	{0x833c, 11827},
	{0x833d, 12025},
	{0x833e, 12221},
	{0x833f, 12419},
	{0x8720, 12616},
	{0x8721, 13010},
	{0x8722, 13404},
	{0x8723, 13798},
	{0x8724, 14193},
	{0x8725, 14587},
	{0x8726, 14981},
	{0x8727, 15375},
	{0x8728, 15770},
	{0x8729, 16164},
	{0x872a, 16558},
	{0x872b, 16952},
	{0x872c, 17347},
	{0x872d, 17741},
	{0x872e, 18135},
	{0x872f, 18529},
	{0x8730, 18923},
	{0x8731, 19318},
	{0x8732, 19712},
	{0x8733, 20106},
	{0x8734, 20500},
	{0x8735, 20895},
	{0x8736, 21289},
	{0x8737, 21683},
	{0x8738, 22077},
	{0x8739, 22472},
	{0x873a, 22866},
	{0x873b, 23260},
	{0x873c, 23654},
	{0x873d, 24049},
	{0x873e, 24443},
	{0x873f, 24837},
	{0x8f20, 25231},
	{0x8f21, 26020},
	{0x8f22, 26808},
	{0x8f23, 27597},
	{0x8f24, 28385},
	{0x8f25, 29174},
	{0x8f26, 29962},
	{0x8f27, 30751},
	{0x8f28, 31539},
	{0x8f29, 32328},
	{0x8f2a, 33116},
	{0x8f2b, 33905},
	{0x8f2c, 34693},
	{0x8f2d, 35481},
	{0x8f2e, 36270},
	{0x8f2f, 37059},
	{0x8f30, 37847},
	{0x8f31, 38636},
	{0x8f32, 39424},
	{0x8f33, 40212},
	{0x8f34, 41001},
	{0x8f35, 41789},
	{0x8f36, 42578},
	{0x8f37, 43367},
	{0x8f38, 44155},
	{0x8f39, 44944},
	{0x8f3a, 45732},
	{0x8f3b, 46520},
	{0x8f3c, 47309},
	{0x8f3d, 48097},
	{0x8f3e, 48886},
	{0x8f3f, 49674},
};

struct tx_isp_sensor_attribute sc431hai_attr;

unsigned int sc431hai_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
		struct again_lut *lut = sc431hai_again_lut;
    while (lut->gain <= sc431hai_attr.again.max) {
        if (isp_gain == 0) {
            *sensor_again = lut[0].value;
            return 0;
        } else if (isp_gain < lut->gain) {
            *sensor_again = (lut - 1)->value;
            return (lut - 1)->gain;
        } else {
            if ((lut->gain == sc431hai_attr.again.max) && (isp_gain >= lut->gain)) {
                *sensor_again = lut->value;
                return lut->gain;
            }
        }

        lut++;
    }

	return isp_gain;
}

unsigned int sc431hai_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus sc431hai_mipi_linear={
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

struct tx_isp_sensor_attribute sc431hai_attr={
	.name = "sc431hai",
	.chip_id = 0xcd2e,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x30,
	.sensor_ctrl.alloc_again = sc431hai_alloc_again,
	.sensor_ctrl.alloc_dgain = sc431hai_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = sc431hai_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
    .attr = &sc431hai_attr,
};

static struct tx_isp_sensor_win_setting sc431hai_win_sizes[] = {
  {
		.width = 2560,
		.height = 1440,
		.fps = 25 << 16 | 1,
		.mbus_code = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs = NULL,
	},
  {
		.width = 1280,
		.height = 720,
		.fps = 20 << 16 | 1,
		.mbus_code = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace = TISP_COLORSPACE_SRGB,
		.regs = NULL,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &sc431hai_win_sizes[0];

static struct regval_list sc431hai_stream_on_mipi[] = {
	{0x0100, 0x01},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

static struct regval_list sc431hai_stream_off_mipi[] = {
	{0x0100, 0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

#define SENSOR_REG_DELAY    0xfffe
#define SENSOR_REG_END      0xffff
//不修改
static int sc431hai_write(unsigned int vinum, uint16_t reg, uint16_t val)
{
	return actual_sensor_write(vinum, reg, val);
}

static int sc431hai_read(unsigned int vinum, uint16_t reg, unsigned char *val)
{
	int ret = actual_sensor_read(vinum, reg);

	if (ret < 0)
		return ret;
	*val = ret & 0xff;
	return 0;
}

static int sc431hai_write_array(unsigned int vinum, void *regval_list)
{
	uint32_t ret=0;
	uint32_t i = 1;
	struct regval_list *vals = (struct regval_list *)regval_list;

    while(vals->reg_num != SENSOR_REG_END)
    {
		if(vals->reg_num == SENSOR_REG_DELAY){
            printf("send reg_delay:%d\n",vals->value);
            riscv_mdelay((uint32_t)vals->value);
        }else{
            //printf("send regnum[%d]:0x%x regval:0x%x\n",i++,vals->reg_num,vals->value);
            ret = sc431hai_write(g_vinum,vals->reg_num, vals->value );
            if(ret != 0){
                return -1;
            }
        }
        vals++;
    }
    return 0;
}

static int sc431hai_attr_set(struct tx_isp_sensor_win_setting *wise)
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
			wsize = &sc431hai_win_sizes[0];
			sc431hai_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

			sc431hai_attr.again.value = 1024;
			sc431hai_attr.again.max = 49674;
			sc431hai_attr.again.min = 1024;
			sc431hai_attr.again.apply_delay = 2;
			sc431hai_attr.dgain.value = 1024;
			sc431hai_attr.dgain.max = 1024;
			sc431hai_attr.dgain.min = 1024;

			sc431hai_attr.integration_time.value = 0xbac;
			sc431hai_attr.integration_time.max = 1800 - 6;
			sc431hai_attr.integration_time.min = 2;
			sc431hai_attr.integration_time.apply_delay = 2;

			sc431hai_attr.total_width = 1400;
			sc431hai_attr.total_height = 1800;

			sc431hai_attr.expo_fs = 1;

#ifdef SENSOR_HCG
			sc431hai_attr.hcg.base_gain = ;
			sc431hai_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
			sc431hai_attr.again_short.value = ;
			sc431hai_attr.again_short.max = ;
			sc431hai_attr.again_short.min = ;
			sc431hai_attr.again_short.apply_delay = ;

			sc431hai_attr.integration_time_short.value = ;
			sc431hai_attr.integration_time_short.max = ;
			sc431hai_attr.integration_time_short.min = ;
			sc431hai_attr.integration_time_short.apply_delay = ;

			sc431hai_attr.wdr_cache = wdr_line * sc431hai_attr.total_width;

#ifdef SENSOR_HCG
			sc431hai_attr.hcg_short.base_gain = ;
			sc431hai_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy(&(sc431hai_attr.mipi), &sc431hai_mipi_linear, sizeof(sc431hai_mipi_linear));
		break;
	case 1:
			wsize = &sc431hai_win_sizes[1];
			sc431hai_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

			sc431hai_attr.again.value = 1024;
			sc431hai_attr.again.max = 49674;
			sc431hai_attr.again.min = 1024;
			sc431hai_attr.again.apply_delay = 2;
			sc431hai_attr.dgain.value = 1024;
			sc431hai_attr.dgain.max = 1024;
			sc431hai_attr.dgain.min = 1024;

			sc431hai_attr.integration_time.value = 0x5d0;
			sc431hai_attr.integration_time.max = 4200 - 6;
			sc431hai_attr.integration_time.min = 2;
			sc431hai_attr.integration_time.apply_delay = 2;

			sc431hai_attr.total_width = 1500;
			sc431hai_attr.total_height = 4200;

			sc431hai_attr.expo_fs = 1;

#ifdef SENSOR_HCG
			sc431hai_attr.hcg.base_gain = ;
			sc431hai_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
			sc431hai_attr.again_short.value = ;
			sc431hai_attr.again_short.max = ;
			sc431hai_attr.again_short.min = ;
			sc431hai_attr.again_short.apply_delay = ;

			sc431hai_attr.integration_time_short.value = ;
			sc431hai_attr.integration_time_short.max = ;
			sc431hai_attr.integration_time_short.min = ;
			sc431hai_attr.integration_time_short.apply_delay = ;

			sc431hai_attr.wdr_cache = wdr_line * sc431hai_attr.total_width;

#ifdef SENSOR_HCG
			sc431hai_attr.hcg_short.base_gain = ;
			sc431hai_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy(&(sc431hai_attr.mipi), &sc431hai_mipi_linear, sizeof(sc431hai_mipi_linear));
		sc431hai_attr.mipi.image_twidth = 1280;
		sc431hai_attr.mipi.image_theight = 720;
		break;
	default:
		printf("Have no this Setting Source!!!\n");
	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		sc431hai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc431hai_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		sc431hai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc431hai_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		sc431hai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

    sc431hai_attr_set(wsize);
	return 0;
}

int sc431hai_set_integration_time(int value)
{
	int ret = 0;

	value = value << 1;
    ret += sc431hai_write(g_vinum, 0x3e00, (unsigned char)((value >> 12) & 0xf));
    ret += sc431hai_write(g_vinum,0x3e01, (unsigned char)((value >> 4) & 0xff));
    ret += sc431hai_write(g_vinum,0x3e02, (unsigned char)((value & 0xf) << 4));
	if (ret < 0) {
		printf("sc431hai_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

int sc431hai_set_analog_gain(int value)
{
	int ret = 0;
	ret += sc431hai_write(g_vinum, 0x3e08, (unsigned char)((value >> 8) & 0xff));
    ret += sc431hai_write(g_vinum, 0x3e09, (unsigned char)(value & 0xff));
	if (ret < 0) {
		printf("sc431hai_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

static int sc431hai_set_fps(int fps)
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
			sclk = 1400 * 1800 * 25; /**< HTS * VTS * FPS */
			max_fps = wsize->fps;
			break;
	case 1:
			sclk = 1500 * 4200 * 20; /**< HTS * VTS * FPS */
			max_fps = wsize->fps;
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
    sc431hai_read(g_vinum, 0x320c, &val);
    hts = val << 8;
    sc431hai_read(g_vinum, 0x320d, &val);
    hts |= val;
    if (0 != ret) {
        printf("err: sc431hai read err\n");
        return ret;
    }

    vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

    sc431hai_write(g_vinum, 0x320f, (unsigned char) (vts & 0xff));
    sc431hai_write(g_vinum, 0x320e, (unsigned char) (vts >> 8));
    if (0 != ret) {
        printf("err: sc431hai_write err\n");
        return ret;
    }

    videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
    /* Linear mode */
    sc431hai_attr.total_height = vts;
    sc431hai_attr.integration_time.max = vts - 4;
#else
    /* WDR mode */
    sc431hai_attr.total_height = vts;
    sc431hai_attr.integration_time.max = vts - xx;
    sc431hai_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

    return ret;
}

void sc431hai_stream_on()
{
	printf("sensor 0 stream on\n");
	sc431hai_write_array(g_vinum, sc431hai_stream_on_mipi);
	return;
}

void sc431hai_stream_off()
{
	printf("sensor 0 stream off\n");
	sc431hai_write_array(g_vinum, sc431hai_stream_off_mipi);
	return;
}

void sc431hai_to_large()
{
	/* sc431hai_write_array(g_vinum, sc431hai_init_regs_2880_1620_30fps_mipi); */
	return;
}

void sc431hai_set_deboot()
{
	g_default_boot = 1;
	sensor_attr_check(g_default_boot, g_vi_interface);
	return;
}

static int sc431hai_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
#ifdef SENSOR_MIR_FLIP
	struct tx_isp_video_in *video = g_ispcore->vin[vinum];
	int ret = ISP_SUCCESS;
	unsigned int mbus_code = wsize->mbus_code;
	unsigned char val = 0;

	par->drop_frame = 0;
	par->reset = 0;

	/* 2'b01:mirror,2'b10:filp */
	ret = sc431hai_read(vinum, 0x3221, &val);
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
	ret += sc431hai_write(vinum, 0x3221, val);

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
	printf("sc431hai init default boot:%d vi_interface:%d fps:0x%x(%dfps)\n", g_default_boot, g_vi_interface, sc431hai_win_sizes[g_default_boot].fps,
									(sc431hai_win_sizes[g_default_boot].fps>>16)/(sc431hai_win_sizes[g_default_boot].fps&0xffff));
	sc431hai_attr.dgain.max = 4096;
	sc431hai_attr.dgain.min = 1024;

	sc431hai_attr.sensor_ctrl.set_integration_time = sc431hai_set_integration_time;
	sc431hai_attr.sensor_ctrl.set_analog_gain = sc431hai_set_analog_gain;
	sc431hai_attr.sensor_ctrl.set_fps = sc431hai_set_fps;

    sensor_attr_check(default_boot, g_vi_interface);
    set_actual_deboot(g_vinum, (uint8_t)g_default_boot);

    sensor_common->set_intt_common = sc431hai_set_integration_time;
    sensor_common->set_again_common = sc431hai_set_analog_gain;
    sensor_common->array_func = sc431hai_write_array;
	sensor_common->small_to_large_common = sc431hai_to_large;
	sensor_common->set_deboot_common = sc431hai_set_deboot;
	sensor_common->sensor_stream_on = sc431hai_stream_on;
	sensor_common->sensor_stream_off = sc431hai_stream_off;
	sensor_common->set_hvflip_common = sc431hai_set_hvflip;

    return &videoin;
}
