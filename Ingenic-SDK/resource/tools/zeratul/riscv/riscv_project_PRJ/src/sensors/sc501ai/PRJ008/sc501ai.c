#include "riscv.h"
#include "sensor_common.h"
#include "riscv_sensor.h"
#include "tx-isp-common.h"
#include "tx-isp-core.h"

//#define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MIR_FLIP /**< 镜像翻转功能开关 */
static uint32_t g_default_boot = 0;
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

struct again_lut sc501ai_again_lut[] = {
	{0x340, 0},
	{0x341, 1500},
	{0x342, 2886},
	{0x343, 4342},
	{0x344, 5776},
	{0x345, 7101},
	{0x346, 8494},
	{0x347, 9781},
	{0x348, 11136},
	{0x349, 12471},
	{0x34a, 13706},
	{0x34b, 15005},
	{0x34c, 16287},
	{0x34d, 17474},
	{0x34e, 18723},
	{0x34f, 19879},
	{0x350, 21097},
	{0x351, 22300},
	{0x352, 23414},
	{0x353, 24587},
	{0x354, 25746},
	{0x355, 26820},
	{0x356, 27953},
	{0x357, 29002},
	{0x358, 30109},
	{0x359, 31203},
	{0x35a, 32217},
	{0x35b, 33287},
	{0x35c, 34345},
	{0x35d, 35326},
	{0x35e, 36361},
	{0x35f, 37322},
	{0x360, 38336},
	{0x2340, 39339},
	{0x2341, 40824},
	{0x2342, 42226},
	{0x2343, 43666},
	{0x2344, 45085},
	{0x2345, 46426},
	{0x2346, 47804},
	{0x2347, 49163},
	{0x2348, 50503},
	{0x2349, 51769},
	{0x234a, 53072},
	{0x234b, 54358},
	{0x234c, 55574},
	{0x234d, 56826},
	{0x234e, 58062},
	{0x234f, 59232},
	{0x2350, 60437},
	{0x2351, 61627},
	{0x2352, 62753},
	{0x2353, 63914},
	{0x2354, 65062},
	{0x2355, 66148},
	{0x2356, 67269},
	{0x2357, 68376},
	{0x2358, 69471},
	{0x2359, 70508},
	{0x235a, 71578},
	{0x235b, 72637},
	{0x235c, 73640},
	{0x235d, 74676},
	{0x235e, 75700},
	{0x235f, 76672},
	{0x2360, 77675},
	{0x2361, 78668},
	{0x2362, 79609},
	{0x2363, 80582},
	{0x2364, 81545},
	{0x2365, 82458},
	{0x2366, 83402},
	{0x2367, 84337},
	{0x2368, 85262},
	{0x2369, 86140},
	{0x236a, 87048},
	{0x236b, 87948},
	{0x236c, 88802},
	{0x236d, 89685},
	{0x236e, 90560},
	{0x236f, 91390},
	{0x2370, 92250},
	{0x2371, 93101},
	{0x2372, 93910},
	{0x2373, 94747},
	{0x2374, 95576},
	{0x2375, 96364},
	{0x2376, 97179},
	{0x2377, 97988},
	{0x2378, 98789},
	{0x2379, 99551},
	{0x237a, 100340},
	{0x237b, 101122},
	{0x237c, 101865},
	{0x237d, 102634},
	{0x237e, 103398},
	{0x237f, 104123},
	{0x2740, 104875},
	{0x2741, 106329},
	{0x2742, 107792},
	{0x2743, 109202},
	{0x2744, 110621},
	{0x2745, 111991},
	{0x2746, 113340},
	{0x2747, 114699},
	{0x2748, 116011},
	{0x2749, 117305},
	{0x274a, 118608},
	{0x274b, 119867},
	{0x274c, 121136},
	{0x274d, 122362},
	{0x274e, 123573},
	{0x274f, 124793},
	{0x2750, 125973},
	{0x2751, 127138},
	{0x2752, 128313},
	{0x2753, 129450},
	{0x2754, 130598},
	{0x2755, 131708},
	{0x2756, 132805},
	{0x2757, 133912},
	{0x2758, 134984},
	{0x2759, 136044},
	{0x275a, 137114},
	{0x275b, 138151},
	{0x275c, 139198},
	{0x275d, 140212},
	{0x275e, 141215},
	{0x275f, 142229},
	{0x2760, 143211},
	{0x2761, 144183},
	{0x2762, 145166},
	{0x2763, 146118},
	{0x2764, 147081},
	{0x2765, 148014},
	{0x2766, 148938},
	{0x2767, 149873},
	{0x2768, 150779},
	{0x2769, 151676},
	{0x276a, 152584},
	{0x276b, 153465},
	{0x276c, 154356},
	{0x276d, 155221},
	{0x276e, 156077},
	{0x276f, 156944},
	{0x2770, 157786},
	{0x2771, 158619},
	{0x2772, 159463},
	{0x2773, 160283},
	{0x2774, 161112},
	{0x2775, 161917},
	{0x2776, 162715},
	{0x2777, 163524},
	{0x2778, 164309},
	{0x2779, 165087},
	{0x277a, 165876},
	{0x277b, 166641},
	{0x277c, 167417},
	{0x277d, 168170},
	{0x277e, 168918},
	{0x277f, 169675},
	{0x2f40, 170411},
	{0x2f41, 171881},
	{0x2f42, 173328},
	{0x2f43, 174738},
	{0x2f44, 176143},
	{0x2f45, 177527},
	{0x2f46, 178891},
	{0x2f47, 180221},
	{0x2f48, 181547},
	{0x2f49, 182855},
	{0x2f4a, 184144},
	{0x2f4b, 185403},
	{0x2f4c, 186659},
	{0x2f4d, 187898},
	{0x2f4e, 189121},
	{0x2f4f, 190316},
	{0x2f50, 191509},
	{0x2f51, 192686},
	{0x2f52, 193849},
	{0x2f53, 194986},
	{0x2f54, 196122},
	{0x2f55, 197244},
	{0x2f56, 198352},
	{0x2f57, 199437},
	{0x2f58, 200520},
	{0x2f59, 201591},
	{0x2f5a, 202650},
	{0x2f5b, 203687},
	{0x2f5c, 204723},
	{0x2f5d, 205748},
	{0x2f5e, 206762},
	{0x2f5f, 207754},
	{0x2f60, 208747},
	{0x2f61, 209729},
	{0x2f62, 210702},
	{0x2f63, 211654},
	{0x2f64, 212607},
	{0x2f65, 213550},
	{0x2f66, 214484},
	{0x2f67, 215399},
	{0x2f68, 216315},
	{0x2f69, 217222},
	{0x2f6a, 218120},
	{0x2f6b, 219001},
	{0x2f6c, 219883},
	{0x2f6d, 220757},
	{0x2f6e, 221623},
	{0x2f6f, 222471},
	{0x2f70, 223322},
	{0x2f71, 224164},
	{0x2f72, 224999},
	{0x2f73, 225819},
	{0x2f74, 226639},
	{0x2f75, 227453},
	{0x2f76, 228260},
	{0x2f77, 229051},
	{0x2f78, 229845},
	{0x2f79, 230631},
	{0x2f7a, 231412},
	{0x2f7b, 232177},
	{0x2f7c, 232945},
	{0x2f7d, 233706},
	{0x2f7e, 234462},
	{0x2f7f, 235203},
	{0x3f40, 235947},
	{0x3f41, 237417},
	{0x3f42, 238856},
	{0x3f43, 240282},
	{0x3f44, 241679},
	{0x3f45, 243063},
	{0x3f46, 244419},
	{0x3f47, 245764},
	{0x3f48, 247083},
	{0x3f49, 248391},
	{0x3f4a, 249674},
	{0x3f4b, 250946},
	{0x3f4c, 252195},
	{0x3f4d, 253434},
	{0x3f4e, 254651},
	{0x3f4f, 255859},
	{0x3f50, 257045},
	{0x3f51, 258222},
	{0x3f52, 259379},
	{0x3f53, 260528},
	{0x3f54, 261658},
	{0x3f55, 262780},
	{0x3f56, 263882},
	{0x3f57, 264978},
	{0x3f58, 266056},
	{0x3f59, 267127},
	{0x3f5a, 268181},
	{0x3f5b, 269228},
	{0x3f5c, 270259},
	{0x3f5d, 271284},
	{0x3f5e, 272292},
	{0x3f5f, 273295},
	{0x3f60, 274283},
	{0x3f61, 275265},
	{0x3f62, 276232},
	{0x3f63, 277195},
	{0x3f64, 278143},
	{0x3f65, 279086},
	{0x3f66, 280015},
	{0x3f67, 280940},
	{0x3f68, 281851},
	{0x3f69, 282758},
	{0x3f6a, 283652},
	{0x3f6b, 284542},
	{0x3f6c, 285419},
	{0x3f6d, 286293},
	{0x3f6e, 287154},
	{0x3f6f, 288012},
	{0x3f70, 288858},
	{0x3f71, 289700},
	{0x3f72, 290531},
	{0x3f73, 291359},
	{0x3f74, 292175},
	{0x3f75, 292989},
	{0x3f76, 293792},
	{0x3f77, 294592},
	{0x3f78, 295381},
	{0x3f79, 296167},
	{0x3f7a, 296944},
	{0x3f7b, 297717},
	{0x3f7c, 298481},
	{0x3f7d, 299242},
	{0x3f7e, 299994},
	{0x3f7f, 300743},
};


struct tx_isp_sensor_attribute sc501ai_attr;
unsigned int sc501ai_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = sc501ai_again_lut;
    while (lut->gain <= sc501ai_attr.again.max) {
        if (isp_gain == 0) {
            *sensor_again = lut[0].value;
            return 0;
        } else if (isp_gain < lut->gain) {
            *sensor_again = (lut - 1)->value;
            return (lut - 1)->gain;
        } else {
            if ((lut->gain == sc501ai_attr.again.max) && (isp_gain >= lut->gain)) {
                *sensor_again = lut->value;
                return lut->gain;
            }
        }

        lut++;
    }

	return isp_gain;
}

unsigned int sc501ai_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus sc501ai_mipi_linear = {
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

struct tx_isp_dvp_bus sc501ai_dvp = {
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

struct tx_isp_sensor_attribute sc501ai_attr = {
	.name = "sc501ai",
	.chip_id = 0xce1f,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x32,
	.sensor_ctrl.alloc_again = sc501ai_alloc_again,
	.sensor_ctrl.alloc_dgain = sc501ai_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = sc501ai_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
    .attr = &sc501ai_attr,
};

int sc501ai_set_integration_time(int value)
{
	int ret = 0;

    value = (value << 1) - 1;
    ret += actual_sensor_write(g_vinum,0x3e00, (unsigned char)((value >> 12) & 0xf));
    ret += actual_sensor_write(g_vinum,0x3e01, (unsigned char)((value >> 4) & 0xff));
    ret += actual_sensor_write(g_vinum,0x3e02, (unsigned char)((value & 0xf) << 4));
	if (ret < 0) {
		printf("sc501ai_write error  %d\n" ,__LINE__ );
		return ret;
	}
	//int i3e00 = actual_sensor_read(g_vinum, 0x3e00);
	//int i3e01 = actual_sensor_read(g_vinum, 0x3e01);
	//int i3e02 = actual_sensor_read(g_vinum, 0x3e02);
	//printf("sc501ai_set_integration_time %d read 3e00:0x%x 3e01:0x%x 3e02:0x%x \n", value, i3e00, i3e01, i3e02);
	return 0;
}

int sc501ai_set_analog_gain(int value)
{
	int ret = ISP_SUCCESS;

    ret += actual_sensor_write(g_vinum,0x3e08, (unsigned char)((value >> 8) & 0xff));
    ret += actual_sensor_write(g_vinum,0x3e09, (unsigned char)(value & 0xff));

	//int i3e08 = actual_sensor_read(g_vinum, 0x3e08);
	//int i3e09 = actual_sensor_read(g_vinum, 0x3e09);
	//printf("sc501ai_set_analog_gain 0x%x read 3e08:0x%x 3e09:0x%x\n", value, i3e08, i3e09);
    return ret;
}

static struct tx_isp_sensor_win_setting sc501ai_win_sizes[] = {
	{
		.width          = 2880,
		.height         = 1620,
		.fps            = 30 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		.regs           = NULL,
	},
	{
		.width          = 1440,
		.height         = 810,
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
		.width          = 896,
		.height         = 504,
		.fps            = 100 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		.regs           = NULL,
	},
	{
		.width          = 2496,
		.height         = 1616,
		.fps            = 15 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		/* .regs           = sc501ai_init_regs_2496_1616_15fps_mipi_slave, */
		.regs           = NULL,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &sc501ai_win_sizes[0];

static struct regval_list sc501ai_stream_on_mipi[] = {
	{0x0100,0x01},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list sc501ai_stream_off_mipi[] = {
	{0x0100,0x00},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

//不修改
static int sc501ai_write_array(unsigned int vinum, void *regval_list)
{
    uint32_t ret=0;
	struct regval_list *vals = (struct regval_list *)regval_list;
    while(vals->reg_num != SENSOR_REG_END)
    {
		if(vals->reg_num == SENSOR_REG_DELAY){
            printf("sc501ai send reg_delay:%d\n",vals->value);
            riscv_mdelay((uint32_t)vals->value);
        }else{
            /* printf("{0x%04x, 0x%02x}\n", vals->reg_num, vals->value); */
            ret = actual_sensor_write(vinum, vals->reg_num, vals->value);
            if(ret != 0){
                return -1;
            }
        }
        vals++;
    }
    return 0;
}

static int sc501ai_attr_set(struct tx_isp_sensor_win_setting *wise)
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
            wsize = &sc501ai_win_sizes[0];
            sc501ai_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

            sc501ai_attr.again.value = 0;
            sc501ai_attr.again.max = 300743;
            sc501ai_attr.again.min = 0;
            sc501ai_attr.again.apply_delay = 2;

            sc501ai_attr.integration_time.value = -1;
            sc501ai_attr.integration_time.min = 2;
            sc501ai_attr.integration_time.apply_delay = 2;

            sc501ai_attr.total_width = 1600;
            sc501ai_attr.total_height = 1650;
            /* sc501ai_attr.total_height = 3300; */
            sc501ai_attr.integration_time.max = sc501ai_attr.total_height - 5;

            sc501ai_attr.expo_fs = 1;

#ifdef SENSOR_HCG
            sc501ai_attr.hcg.base_gain = ;
            sc501ai_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
            sc501ai_attr.again_short.value = ;
            sc501ai_attr.again_short.max = ;
            sc501ai_attr.again_short.min = ;
            sc501ai_attr.again_short.apply_delay = ;

            sc501ai_attr.integration_time_short.value = ;
            sc501ai_attr.integration_time_short.max = ;
            sc501ai_attr.integration_time_short.min = ;
            sc501ai_attr.integration_time_short.apply_delay = ;

            sc501ai_attr.wdr_cache = wdr_line * sc501ai_attr.total_width;

#ifdef SENSOR_HCG
            sc501ai_attr.hcg_short.base_gain = ;
            sc501ai_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

            memcpy((void *)(&(sc501ai_attr.mipi)), (void *)(&sc501ai_mipi_linear), sizeof(sc501ai_attr.mipi));
            break;
        case 1:
            wsize = &sc501ai_win_sizes[1];
            sc501ai_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

            sc501ai_attr.again.value = 0;
            sc501ai_attr.again.max = 300743;
            sc501ai_attr.again.min = 0;
            sc501ai_attr.again.apply_delay = 2;

            sc501ai_attr.integration_time.value = -1;
            sc501ai_attr.integration_time.min = 2;
            sc501ai_attr.integration_time.apply_delay = 2;

            sc501ai_attr.total_width = 1600;
            /* sc501ai_attr.total_height = 3600; //15fps */
            /* sc501ai_attr.total_height = 1800; //30fps */
            /* sc501ai_attr.total_height = 1542; //35fps */
            /* sc501ai_attr.total_height = 1350; //40fps */
            /* sc501ai_attr.total_height = 1200; //45fps */
            /* sc501ai_attr.total_height = 1080; //50fps */
            sc501ai_attr.total_height = 900; //60fps
            sc501ai_attr.integration_time.max = sc501ai_attr.total_height - 5;

            sc501ai_attr.expo_fs = 1;

#ifdef SENSOR_HCG
            sc501ai_attr.hcg.base_gain = ;
            sc501ai_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
            sc501ai_attr.again_short.value = ;
            sc501ai_attr.again_short.max = ;
            sc501ai_attr.again_short.min = ;
            sc501ai_attr.again_short.apply_delay = ;

            sc501ai_attr.integration_time_short.value = ;
            sc501ai_attr.integration_time_short.max = ;
            sc501ai_attr.integration_time_short.min = ;
            sc501ai_attr.integration_time_short.apply_delay = ;

            sc501ai_attr.wdr_cache = wdr_line * sc501ai_attr.total_width;

#ifdef SENSOR_HCG
            sc501ai_attr.hcg_short.base_gain = ;
            sc501ai_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

            memcpy((void *)(&(sc501ai_attr.mipi)), (void *)(&sc501ai_mipi_linear), sizeof(sc501ai_attr.mipi));
            sc501ai_attr.mipi.clk = 432;
            sc501ai_attr.mipi.image_twidth = 1440;
            sc501ai_attr.mipi.image_theight = 810;
            break;
		case 2:
			wsize = &sc501ai_win_sizes[2];
			sc501ai_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

			sc501ai_attr.again.value = 0;
			sc501ai_attr.again.max = 300743;
			sc501ai_attr.again.min = 0;
			sc501ai_attr.again.apply_delay = 2;

			sc501ai_attr.integration_time.value = 164;
			sc501ai_attr.integration_time.max = 540 - 5;
			sc501ai_attr.integration_time.min = 2;
			sc501ai_attr.integration_time.apply_delay = 2;

			sc501ai_attr.total_width = 1600;
			sc501ai_attr.total_height = 540;

			sc501ai_attr.expo_fs = 1;

#ifdef SENSOR_HCG
			sc501ai_attr.hcg.base_gain = ;
			sc501ai_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
			sc501ai_attr.again_short.value = ;
			sc501ai_attr.again_short.max = ;
			sc501ai_attr.again_short.min = ;
			sc501ai_attr.again_short.apply_delay = ;

			sc501ai_attr.integration_time_short.value = ;
			sc501ai_attr.integration_time_short.max = ;
			sc501ai_attr.integration_time_short.min = ;
			sc501ai_attr.integration_time_short.apply_delay = ;

			sc501ai_attr.wdr_cache = wdr_line * sc501ai_attr.total_width;

#ifdef SENSOR_HCG
			sc501ai_attr.hcg_short.base_gain = ;
			sc501ai_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

			memcpy((void *)(&(sc501ai_attr.mipi)), (void *)(&sc501ai_mipi_linear), sizeof(sc501ai_attr.mipi));
			sc501ai_attr.mipi.clk = 432;
			sc501ai_attr.mipi.image_twidth = 896;
			sc501ai_attr.mipi.image_theight = 504;
			break;
		case 3:
			wsize = &sc501ai_win_sizes[3];
			sc501ai_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

			sc501ai_attr.again.value = 0;
			sc501ai_attr.again.max = 300743;
			sc501ai_attr.again.min = 0;
			sc501ai_attr.again.apply_delay = 2;

			sc501ai_attr.integration_time.value = 1645;
			sc501ai_attr.integration_time.max = 3298 - 5;
			sc501ai_attr.integration_time.min = 2;
			sc501ai_attr.integration_time.apply_delay = 2;

			sc501ai_attr.total_width = 1600;
			sc501ai_attr.total_height = 3298;

			sc501ai_attr.expo_fs = 1;

#ifdef SENSOR_HCG
			sc501ai_attr.hcg.base_gain = ;
			sc501ai_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
			sc501ai_attr.again_short.value = ;
			sc501ai_attr.again_short.max = ;
			sc501ai_attr.again_short.min = ;
			sc501ai_attr.again_short.apply_delay = ;

			sc501ai_attr.integration_time_short.value = ;
			sc501ai_attr.integration_time_short.max = ;
			sc501ai_attr.integration_time_short.min = ;
			sc501ai_attr.integration_time_short.apply_delay = ;

		sc501ai_attr.wdr_cache = wdr_line * sc501ai_attr.total_width;

#ifdef SENSOR_HCG
		sc501ai_attr.hcg_short.base_gain = ;
		sc501ai_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(sc501ai_attr.mipi)), (void *)(&sc501ai_mipi_linear), sizeof(sc501ai_attr.mipi));
        sc501ai_attr.mipi.clk = 792;
        /* sc501ai_attr.mipi.clk = 900; */
        sc501ai_attr.mipi.image_twidth = 2496;
        sc501ai_attr.mipi.image_theight = 1616;
		break;
    default:
        printf("Have no this Setting Source!!!\n");

	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		sc501ai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc501ai_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		sc501ai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc501ai_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		sc501ai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

    sc501ai_attr_set(wsize);
	return 0;
}

static int sc501ai_set_fps(int fps)
{
	printf("====>%s enter\n", __func__);
	/* return 0; */
    unsigned int sclk = 0;
    unsigned int hts = 0;
    unsigned int vts = 0;
    unsigned char val = 0;
    unsigned int newformat = 0; //the format is 24.8
    unsigned int max_fps = 0;
    int ret = ISP_SUCCESS;

    switch (g_default_boot) {
	case 0:
		sclk = 1600 * 1650 * 30;  /**< HTS * VTS * FPS */
		max_fps = wsize->fps;
		break;
	case 1:
		sclk = 1600 * 900 * 60;  /**< HTS * VTS * FPS */
		max_fps = wsize->fps;
		break;
	case 2:
		sclk = 1600 * 540 * 100;  /**< HTS * VTS * FPS */
		max_fps = wsize->fps;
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
        printf("err: sc501ai read err\n");
        return ret;
    }

    vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

    actual_sensor_write(g_vinum, 0x320f, (unsigned char)(vts & 0xff));
    actual_sensor_write(g_vinum, 0x320e, (unsigned char)(vts >> 8));
    if (0 != ret) {
        printf("err: sc501ai_write err\n");
        return ret;
    }

    videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
    /* Linear mode */
    sc501ai_attr.total_height = vts;
    sc501ai_attr.integration_time.max = vts - 4;
#else
    /* WDR mode */
    sc501ai_attr.total_height = vts;
    sc501ai_attr.integration_time.max = vts - xx;
    sc501ai_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

    return ret;
}

void sc501ai_stream_on()
{
	sc501ai_write_array(g_vinum, sc501ai_stream_on_mipi);
	return;
}

void sc501ai_stream_off()
{
	sc501ai_write_array(g_vinum, sc501ai_stream_off_mipi);
	return;
}

static struct regval_list sc501ai_init_regs_2496_1616_15fps_mipi_slave[] = {
    {0x36f9,0x80},
    {0x3000,0x01},
    {0x300a,0x24},
    {0x3018,0x32},
    {0x3019,0x0c},
    {0x301f,0x6c},
    {0x3200,0x00},
    {0x3201,0xc0},
    {0x3202,0x00},
    {0x3203,0x02},
    {0x3204,0x0a},
    {0x3205,0x87},
    {0x3206,0x06},
    {0x3207,0x59},
    {0x3208,0x09},
    {0x3209,0xc0},
    {0x320a,0x06},
    {0x320b,0x50},
    {0x3210,0x00},
    {0x3211,0x04},
    {0x3212,0x00},
    {0x3213,0x04},
    {0x3222,0x02},
    {0x3224,0x82},
    {0x3225,0x10},
    {0x3230,0x00},
    {0x3231,0x04},
    {0x3253,0x0a},
    {0x3301,0x0a},
    {0x3302,0x18},
    {0x3303,0x10},
    {0x3304,0x60},
    {0x3306,0x60},
    {0x3308,0x10},
    {0x3309,0x70},
    {0x330a,0x00},
    {0x330b,0xf0},
    {0x330d,0x18},
    {0x330e,0x20},
    {0x330f,0x02},
    {0x3310,0x02},
    {0x331c,0x04},
    {0x331e,0x51},
    {0x331f,0x61},
    {0x3320,0x09},
    {0x3333,0x10},
    {0x334c,0x08},
    {0x3356,0x09},
    {0x3364,0x17},
    {0x336d,0x03},
    {0x3390,0x08},
    {0x3391,0x18},
    {0x3392,0x38},
    {0x3393,0x0a},
    {0x3394,0x20},
    {0x3395,0x20},
    {0x3396,0x08},
    {0x3397,0x18},
    {0x3398,0x38},
    {0x3399,0x0a},
    {0x339a,0x20},
    {0x339b,0x20},
    {0x339c,0x20},
    {0x33ac,0x10},
    {0x33ae,0x10},
    {0x33af,0x19},
    {0x360f,0x01},
    {0x3622,0x03},
    {0x363a,0x1f},
    {0x363c,0x40},
#if 0
	{0x3651,0x7d},
#else
    {0x3650,0x21},
    {0x3651,0x79},
    /* {0x3650,0x11}, */
    /* {0x3651,0x74}, */
#endif
    {0x3670,0x0a},
    {0x3671,0x07},
    {0x3672,0x17},
    {0x3673,0x1e},
    {0x3674,0x82},
    {0x3675,0x64},
    {0x3676,0x66},
    {0x367a,0x48},
    {0x367b,0x78},
    {0x367c,0x58},
    {0x367d,0x78},
    {0x3690,0x34},
    {0x3691,0x34},
    {0x3692,0x54},
    {0x369c,0x48},
    {0x369d,0x78},
    {0x36ea,0x35},
    {0x36eb,0x0c},
    {0x36ec,0x0a},
    {0x36ed,0x34},
    {0x36fa,0xf5},
    {0x36fb,0x35},
    {0x36fc,0x10},
    {0x36fd,0x04},
    {0x3904,0x04},
    {0x3908,0x41},
    {0x391d,0x04},
    {0x39c2,0x30},
    {0x3e01,0xcd},
    {0x3e02,0xc0},
    {0x3e16,0x00},
    {0x3e17,0x80},
    {0x4500,0x88},
    {0x4509,0x20},
    {0x4837,0x14},
    {0x5799,0x00},
    {0x59e0,0x60},
    {0x59e1,0x08},
    {0x59e2,0x3f},
    {0x59e3,0x18},
    {0x59e4,0x18},
    {0x59e5,0x3f},
    {0x59e7,0x02},
    {0x59e8,0x38},
    {0x59e9,0x20},
    {0x59ea,0x0c},
    {0x59ec,0x08},
    {0x59ed,0x02},
    {0x59ee,0xa0},
    {0x59ef,0x08},
    {0x59f4,0x18},
    {0x59f5,0x10},
    {0x59f6,0x0c},
    {0x59f9,0x02},
    {0x59fa,0x18},
    {0x59fb,0x10},
    {0x59fc,0x0c},
    {0x59ff,0x02},
    //15fps
    {0x320e,0x0c},
    {0x320f,0xe2},

    {0x36e9,0x20},
    {0x36f9,0x23},

    {0x3230,0x06},
    {0x3231,0x20},
    /* {0x0100,0x01},  */
    {SENSOR_REG_END, 0x00},/* END MARKER */
};

static struct regval_list sc501ai_init_regs_2496_1616_15fps_mipi_900m_slave[] = {
#if 1
	{0x0103,0x01},
	{0x0100,0x00},
	{0x36e9,0x80},
	{0x36f9,0x80},
	{0x3000,0x01},
	{0x3018,0x32},
	{0x3019,0x0c},
	{0x301f,0xf2},
	{0x3106,0x01},
	{0x3200,0x00},
	{0x3201,0xc0},
	{0x3202,0x00},
	{0x3203,0x02},
	{0x3204,0x0a},
	{0x3205,0x87},
	{0x3206,0x06},
	{0x3207,0x59},
	{0x3208,0x09},
	{0x3209,0xc0},
	{0x320a,0x06},
	{0x320b,0x50},
	{0x3210,0x00},
	{0x3211,0x04},
	{0x3212,0x00},
	{0x3213,0x04},
	{0x3222,0x02},
	{0x3224,0x82},
	{0x3230,0x00},
	{0x3231,0x04},
	{0x3253,0x0a},
	{0x3301,0x0a},
	{0x3302,0x18},
	{0x3303,0x10},
	{0x3304,0x60},
	{0x3306,0x40},
	{0x3308,0x10},
	{0x3309,0x70},
	{0x330a,0x00},
	{0x330b,0xb0},
	{0x330d,0x18},
	{0x330e,0x20},
	{0x330f,0x02},
	{0x3310,0x02},
	{0x331c,0x04},
	{0x331e,0x51},
	{0x331f,0x61},
	{0x3320,0x09},
	{0x3333,0x10},
	{0x334c,0x08},
	{0x3356,0x09},
	{0x3364,0x17},
	{0x336d,0x03},
	{0x3390,0x08},
	{0x3391,0x18},
	{0x3392,0x38},
	{0x3393,0x0a},
	{0x3394,0x20},
	{0x3395,0x20},
	{0x3396,0x08},
	{0x3397,0x18},
	{0x3398,0x38},
	{0x3399,0x0a},
	{0x339a,0x20},
	{0x339b,0x20},
	{0x339c,0x20},
	{0x33ac,0x10},
	{0x33ae,0x10},
	{0x33af,0x19},
	{0x360f,0x01},
	{0x3622,0x03},
	{0x363a,0x1f},
	{0x363c,0x40},
#if 0
	{0x3651,0x7d},
#else
	{0x3650,0x21},
    {0x3651,0x79},
#endif
	{0x3670,0x0a},
	{0x3671,0x07},
	{0x3672,0x17},
	{0x3673,0x1e},
	{0x3674,0x82},
	{0x3675,0x64},
	{0x3676,0x66},
	{0x367a,0x48},
	{0x367b,0x78},
	{0x367c,0x58},
	{0x367d,0x78},
	{0x3690,0x34},
	{0x3691,0x34},
	{0x3692,0x54},
	{0x369c,0x48},
	{0x369d,0x78},
	{0x36ea,0x31},
	{0x36eb,0x0c},
	{0x36ec,0x0a},
	{0x36ed,0x24},
	{0x36fa,0x35},
	{0x36fb,0x14},
	{0x36fc,0x00},
	{0x36fd,0x14},
	{0x3904,0x04},
	{0x3908,0x41},
	{0x391d,0x04},
	{0x39c2,0x30},
	{0x3e01,0xcd},
	{0x3e02,0xc0},
	{0x3e16,0x00},
	{0x3e17,0x80},
	{0x4500,0x88},
	{0x4509,0x20},
	{0x4837,0x12},
	{0x5799,0x00},
	{0x59e0,0x60},
	{0x59e1,0x08},
	{0x59e2,0x3f},
	{0x59e3,0x18},
	{0x59e4,0x18},
	{0x59e5,0x3f},
	{0x59e7,0x02},
	{0x59e8,0x38},
	{0x59e9,0x20},
	{0x59ea,0x0c},
	{0x59ec,0x08},
	{0x59ed,0x02},
	{0x59ee,0xa0},
	{0x59ef,0x08},
	{0x59f4,0x18},
	{0x59f5,0x10},
	{0x59f6,0x0c},
	{0x59f9,0x02},
	{0x59fa,0x18},
	{0x59fb,0x10},
	{0x59fc,0x0c},
	{0x59ff,0x02},
    //15fps
	{0x320e,0x0c},
	{0x320f,0xe2},

	{0x3230,0x06},
	{0x3231,0x20},

	{0x36e9,0x54},
	{0x36f9,0x53},
	/* {0x0100,0x01}, */
#endif
	{SENSOR_REG_END, 0x00},/* END MARKER */
};
void sc501ai_to_large()
{
	sc501ai_write_array(g_vinum, sc501ai_init_regs_2496_1616_15fps_mipi_slave);
	/* sc501ai_write_array(g_vinum, sc501ai_init_regs_2496_1616_15fps_mipi_900m_slave); */
	return;
}

void sc501ai_set_deboot()
{
	g_default_boot = 3;
	sensor_attr_check(g_default_boot, 0);
	return;
}

static int sc501ai_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor0(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("sc501ai init default boot:%d fps:0x%x(%dfps)\n", g_default_boot, sc501ai_win_sizes[g_default_boot].fps, (sc501ai_win_sizes[g_default_boot].fps>>16)/(sc501ai_win_sizes[g_default_boot].fps&0xffff));
	sc501ai_attr.dgain.min = 1024;
	sc501ai_attr.dgain.max = 32768;

	sc501ai_attr.sensor_ctrl.set_integration_time = sc501ai_set_integration_time;
	sc501ai_attr.sensor_ctrl.set_analog_gain = sc501ai_set_analog_gain;
	sc501ai_attr.sensor_ctrl.set_fps = sc501ai_set_fps;

    sensor_attr_check(g_default_boot, vi_interface);
    //cbus type mipi clk相关参数
    /* sensor_attr_set(); */
    //copy sensor参数和函数指针
    /* sensor_param_set(); */
    sensor_common->set_intt_common = sc501ai_set_integration_time;
    sensor_common->set_again_common = sc501ai_set_analog_gain;
    sensor_common->array_func = sc501ai_write_array;
	sensor_common->small_to_large_common = sc501ai_to_large;
	sensor_common->set_deboot_common = sc501ai_set_deboot;
	sensor_common->sensor_stream_on = sc501ai_stream_on;
	sensor_common->sensor_stream_off = sc501ai_stream_off;
	sensor_common->set_hvflip_common = sc501ai_set_hvflip;

    return &videoin;
}
