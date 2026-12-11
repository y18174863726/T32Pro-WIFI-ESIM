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
	{0x340, 1024},
	{0x341, 1040},
	{0x342, 1056},
	{0x343, 1072},
	{0x344, 1089},
	{0x345, 1104},
	{0x346, 1120},
	{0x347, 1136},
	{0x348, 1152},
	{0x349, 1168},
	{0x34a, 1184},
	{0x34b, 1200},
	{0x34c, 1216},
	{0x34d, 1232},
	{0x34e, 1248},
	{0x34f, 1264},
	{0x350, 1280},
	{0x351, 1296},
	{0x352, 1312},
	{0x353, 1328},
	{0x354, 1344},
	{0x355, 1360},
	{0x356, 1376},
	{0x357, 1392},
	{0x358, 1408},
	{0x359, 1424},
	{0x35a, 1440},
	{0x35b, 1456},
	{0x35c, 1473},
	{0x35d, 1488},
	{0x35e, 1504},
	{0x35f, 1520},
	{0x360, 1536},
	{0x2340, 1552},
	{0x2341, 1577},
	{0x2342, 1601},
	{0x2343, 1625},
	{0x2344, 1650},
	{0x2345, 1673},
	{0x2346, 1698},
	{0x2347, 1722},
	{0x2348, 1747},
	{0x2349, 1770},
	{0x234a, 1795},
	{0x234b, 1820},
	{0x234c, 1843},
	{0x234d, 1868},
	{0x234e, 1892},
	{0x234f, 1916},
	{0x2350, 1940},
	{0x2351, 1965},
	{0x2352, 1989},
	{0x2353, 2013},
	{0x2354, 2038},
	{0x2355, 2061},
	{0x2356, 2086},
	{0x2357, 2110},
	{0x2358, 2135},
	{0x2359, 2159},
	{0x235a, 2183},
	{0x235b, 2208},
	{0x235c, 2231},
	{0x235d, 2256},
	{0x235e, 2280},
	{0x235f, 2304},
	{0x2360, 2329},
	{0x2361, 2353},
	{0x2362, 2377},
	{0x2363, 2401},
	{0x2364, 2426},
	{0x2365, 2449},
	{0x2366, 2474},
	{0x2367, 2499},
	{0x2368, 2523},
	{0x2369, 2547},
	{0x236a, 2571},
	{0x236b, 2596},
	{0x236c, 2619},
	{0x236d, 2644},
	{0x236e, 2669},
	{0x236f, 2692},
	{0x2370, 2717},
	{0x2371, 2741},
	{0x2372, 2765},
	{0x2373, 2789},
	{0x2374, 2814},
	{0x2375, 2837},
	{0x2376, 2862},
	{0x2377, 2887},
	{0x2378, 2911},
	{0x2379, 2935},
	{0x237a, 2959},
	{0x237b, 2984},
	{0x237c, 3007},
	{0x237d, 3032},
	{0x237e, 3057},
	{0x237f, 3080},
	{0x2740, 3105},
	{0x2741, 3153},
	{0x2742, 3202},
	{0x2743, 3250},
	{0x2744, 3299},
	{0x2745, 3347},
	{0x2746, 3396},
	{0x2747, 3445},
	{0x2748, 3493},
	{0x2749, 3541},
	{0x274a, 3590},
	{0x274b, 3638},
	{0x274c, 3687},
	{0x274d, 3736},
	{0x274e, 3784},
	{0x274f, 3833},
	{0x2750, 3881},
	{0x2751, 3929},
	{0x2752, 3978},
	{0x2753, 4026},
	{0x2754, 4076},
	{0x2755, 4124},
	{0x2756, 4172},
	{0x2757, 4221},
	{0x2758, 4269},
	{0x2759, 4317},
	{0x275a, 4366},
	{0x275b, 4414},
	{0x275c, 4464},
	{0x275d, 4512},
	{0x275e, 4560},
	{0x275f, 4609},
	{0x2760, 4657},
	{0x2761, 4705},
	{0x2762, 4754},
	{0x2763, 4803},
	{0x2764, 4852},
	{0x2765, 4900},
	{0x2766, 4948},
	{0x2767, 4997},
	{0x2768, 5045},
	{0x2769, 5093},
	{0x276a, 5142},
	{0x276b, 5191},
	{0x276c, 5240},
	{0x276d, 5288},
	{0x276e, 5336},
	{0x276f, 5385},
	{0x2770, 5433},
	{0x2771, 5481},
	{0x2772, 5531},
	{0x2773, 5579},
	{0x2774, 5628},
	{0x2775, 5676},
	{0x2776, 5724},
	{0x2777, 5773},
	{0x2778, 5821},
	{0x2779, 5870},
	{0x277a, 5919},
	{0x277b, 5967},
	{0x277c, 6016},
	{0x277d, 6064},
	{0x277e, 6112},
	{0x277f, 6161},
	{0x2f40, 6210},
	{0x2f41, 6307},
	{0x2f42, 6404},
	{0x2f43, 6500},
	{0x2f44, 6598},
	{0x2f45, 6695},
	{0x2f46, 6792},
	{0x2f47, 6888},
	{0x2f48, 6986},
	{0x2f49, 7083},
	{0x2f4a, 7180},
	{0x2f4b, 7276},
	{0x2f4c, 7374},
	{0x2f4d, 7471},
	{0x2f4e, 7568},
	{0x2f4f, 7665},
	{0x2f50, 7762},
	{0x2f51, 7859},
	{0x2f52, 7956},
	{0x2f53, 8053},
	{0x2f54, 8150},
	{0x2f55, 8247},
	{0x2f56, 8345},
	{0x2f57, 8441},
	{0x2f58, 8538},
	{0x2f59, 8635},
	{0x2f5a, 8733},
	{0x2f5b, 8829},
	{0x2f5c, 8926},
	{0x2f5d, 9023},
	{0x2f5e, 9121},
	{0x2f5f, 9217},
	{0x2f60, 9314},
	{0x2f61, 9412},
	{0x2f62, 9509},
	{0x2f63, 9605},
	{0x2f64, 9702},
	{0x2f65, 9800},
	{0x2f66, 9897},
	{0x2f67, 9993},
	{0x2f68, 10090},
	{0x2f69, 10188},
	{0x2f6a, 10285},
	{0x2f6b, 10381},
	{0x2f6c, 10479},
	{0x2f6d, 10576},
	{0x2f6e, 10673},
	{0x2f6f, 10769},
	{0x2f70, 10867},
	{0x2f71, 10964},
	{0x2f72, 11061},
	{0x2f73, 11157},
	{0x2f74, 11255},
	{0x2f75, 11352},
	{0x2f76, 11449},
	{0x2f77, 11545},
	{0x2f78, 11643},
	{0x2f79, 11740},
	{0x2f7a, 11837},
	{0x2f7b, 11934},
	{0x2f7c, 12031},
	{0x2f7d, 12128},
	{0x2f7e, 12226},
	{0x2f7f, 12322},
	{0x3f40, 12419},
	{0x3f41, 12614},
	{0x3f42, 12807},
	{0x3f43, 13002},
	{0x3f44, 13195},
	{0x3f45, 13390},
	{0x3f46, 13583},
	{0x3f47, 13778},
	{0x3f48, 13971},
	{0x3f49, 14166},
	{0x3f4a, 14360},
	{0x3f4b, 14554},
	{0x3f4c, 14748},
	{0x3f4d, 14942},
	{0x3f4e, 15136},
	{0x3f4f, 15330},
	{0x3f50, 15524},
	{0x3f51, 15718},
	{0x3f52, 15912},
	{0x3f53, 16106},
	{0x3f54, 16300},
	{0x3f55, 16495},
	{0x3f56, 16688},
	{0x3f57, 16883},
	{0x3f58, 17076},
	{0x3f59, 17271},
	{0x3f5a, 17464},
	{0x3f5b, 17659},
	{0x3f5c, 17852},
	{0x3f5d, 18047},
	{0x3f5e, 18240},
	{0x3f5f, 18435},
	{0x3f60, 18629},
	{0x3f61, 18823},
	{0x3f62, 19017},
	{0x3f63, 19211},
	{0x3f64, 19405},
	{0x3f65, 19599},
	{0x3f66, 19793},
	{0x3f67, 19987},
	{0x3f68, 20181},
	{0x3f69, 20375},
	{0x3f6a, 20569},
	{0x3f6b, 20764},
	{0x3f6c, 20957},
	{0x3f6d, 21152},
	{0x3f6e, 21345},
	{0x3f6f, 21540},
	{0x3f70, 21733},
	{0x3f71, 21928},
	{0x3f72, 22121},
	{0x3f73, 22316},
	{0x3f74, 22509},
	{0x3f75, 22704},
	{0x3f76, 22898},
	{0x3f77, 23092},
	{0x3f78, 23286},
	{0x3f79, 23480},
	{0x3f7a, 23674},
	{0x3f7b, 23868},
	{0x3f7c, 24062},
	{0x3f7d, 24256},
	{0x3f7e, 24450},
	{0x3f7f, 24644},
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
            sc501ai_attr.again.max = 24644;
            sc501ai_attr.again.min = 1024;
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
            sc501ai_attr.again.max = 24644;
            sc501ai_attr.again.min = 1024;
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
			sc501ai_attr.again.max = 24644;
			sc501ai_attr.again.min = 1024;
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
			sc501ai_attr.again.max = 24644;
			sc501ai_attr.again.min = 1024;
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
