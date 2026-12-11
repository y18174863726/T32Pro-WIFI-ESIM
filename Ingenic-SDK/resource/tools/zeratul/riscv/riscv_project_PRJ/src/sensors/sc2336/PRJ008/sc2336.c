#include "riscv.h"
#include "sensor_common.h"
#include "riscv_sensor.h"
#include "tx-isp-common.h"

//#define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_OUTPUT_MIN_FPS 1
static uint32_t g_default_boot = 0;
static uint32_t g_vinum = 0;

/*
 * the part of driver maybe modify about different sensor and different board.
 */
struct again_lut {
	unsigned int value;
	unsigned int gain;
};

struct again_lut sc2336_again_lut[] = {
	//cnt_gain = 161 cnt_reg = 161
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
	{0xcc, 44082},
	{0xd0, 45904},
	{0xd4, 47690},
	{0xd8, 49500},
	{0xdc, 51220},
	{0xe0, 52910},
	{0xe4, 54571},
	{0xe8, 56254},
	{0xec, 57857},
	{0xf0, 59433},
	{0xf4, 60984},
	{0xf8, 62558},
	{0xfc, 64059},
	{0x880, 65536},
	{0x884, 68422},
	{0x888, 71312},
	{0x88c, 74030},
	{0x890, 76672},
	{0x894, 79242},
	{0x898, 81823},
	{0x89c, 84259},
	{0x8a0, 86633},
	{0x8a4, 88950},
	{0x8a8, 91282},
	{0x8ac, 93489},
	{0x8b0, 95645},
	{0x8b4, 97753},
	{0x8b8, 99881},
	{0x8bc, 101897},
	{0x8c0, 103872},
	{0x8c4, 105806},
	{0x8c8, 107762},
	{0x8cc, 109618},
	{0x8d0, 111440},
	{0x8d4, 113226},
	{0x8d8, 115036},
	{0x8dc, 116756},
	{0x8e0, 118446},
	{0x8e4, 120107},
	{0x8e8, 121790},
	{0x8ec, 123393},
	{0x8f0, 124969},
	{0x8f4, 126520},
	{0x8f8, 128094},
	{0x8fc, 129595},
	{0x980, 131072},
	{0x984, 133958},
	{0x988, 136848},
	{0x98c, 139566},
	{0x990, 142208},
	{0x994, 144778},
	{0x998, 147359},
	{0x99c, 149795},
	{0x9a0, 152169},
	{0x9a4, 154486},
	{0x9a8, 156818},
	{0x9ac, 159025},
	{0x9b0, 161181},
	{0x9b4, 163289},
	{0x9b8, 165417},
	{0x9bc, 167433},
	{0x9c0, 169408},
	{0x9c4, 171342},
	{0x9c8, 173298},
	{0x9cc, 175154},
	{0x9d0, 176976},
	{0x9d4, 178762},
	{0x9d8, 180572},
	{0x9dc, 182292},
	{0x9e0, 183982},
	{0x9e4, 185643},
	{0x9e8, 187326},
	{0x9ec, 188929},
	{0x9f0, 190505},
	{0x9f4, 192056},
	{0x9f8, 193630},
	{0x9fc, 195131},
	{0xb80, 196608},
	{0xb84, 199494},
	{0xb88, 202384},
	{0xb8c, 205102},
	{0xb90, 207744},
	{0xb94, 210314},
	{0xb98, 212895},
	{0xb9c, 215331},
	{0xba0, 217705},
	{0xba4, 220022},
	{0xba8, 222354},
	{0xbac, 224561},
	{0xbb0, 226717},
	{0xbb4, 228825},
	{0xbb8, 230953},
	{0xbbc, 232969},
	{0xbc0, 234944},
	{0xbc4, 236878},
	{0xbc8, 238834},
	{0xbcc, 240690},
	{0xbd0, 242512},
	{0xbd4, 244298},
	{0xbd8, 246108},
	{0xbdc, 247828},
	{0xbe0, 249518},
	{0xbe4, 251179},
	{0xbe8, 252862},
	{0xbec, 254465},
	{0xbf0, 256041},
	{0xbf4, 257592},
	{0xbf8, 259166},
	{0xbfc, 260667},
	{0xf80, 262144},
	{0xf84, 265030},
	{0xf88, 267920},
	{0xf8c, 270638},
	{0xf90, 273280},
	{0xf94, 275850},
	{0xf98, 278431},
	{0xf9c, 280867},
	{0xfa0, 283241},
	{0xfa4, 285558},
	{0xfa8, 287890},
	{0xfac, 290097},
	{0xfb0, 292253},
	{0xfb4, 294361},
	{0xfb8, 296489},
	{0xfbc, 298505},
	{0xfc0, 300480},
	{0xfc4, 302414},
	{0xfc8, 304370},
	{0xfcc, 306226},
	{0xfd0, 308048},
	{0xfd4, 309834},
	{0xfd8, 311644},
	{0xfdc, 313364},
	{0xfe0, 315054},
	{0xfe4, 316715},
	{0xfe8, 318398},
	{0xfec, 320001},
	{0xff0, 321577},
	{0xff4, 323128},
	{0xff8, 324702},
	{0xffc, 326203},
	{0x1f80, 327680},
};

struct tx_isp_sensor_attribute sc2336_attr;

unsigned int sc2336_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
		struct again_lut *lut = sc2336_again_lut;
    while (lut->gain <= sc2336_attr.again.max) {
        if (isp_gain == 0) {
            *sensor_again = lut[0].value;
            return 0;
        } else if (isp_gain < lut->gain) {
            *sensor_again = (lut - 1)->value;
            return (lut - 1)->gain;
        } else {
            if ((lut->gain == sc2336_attr.again.max) && (isp_gain >= lut->gain)) {
                *sensor_again = lut->value;
                return lut->gain;
            }
        }

        lut++;
    }

	return isp_gain;
}

unsigned int sc2336_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus sc2336_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 396,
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

struct tx_isp_dvp_bus sc2336_dvp = {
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

struct tx_isp_sensor_attribute sc2336_attr = {
	.name = "sc2336",
	.chip_id = 0x9b3a,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x30,
	.sensor_ctrl.alloc_again = sc2336_alloc_again,
	.sensor_ctrl.alloc_dgain = sc2336_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = sc2336_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
    .attr = &sc2336_attr,
};

int sc2336_set_integration_time(int value)
{
	int ret = 0;

    ret += actual_sensor_write(g_vinum, 0x3e00, (unsigned char)((value >> 12) & 0xf));
    ret += actual_sensor_write(g_vinum, 0x3e01, (unsigned char)((value >> 4) & 0xff));
    ret += actual_sensor_write(g_vinum, 0x3e02, (unsigned char)((value & 0xf) << 4));
	if (ret < 0) {
		printf("sc2336_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

int sc2336_set_analog_gain(int value)
{
	int ret = 0;
	//sensor analog gain
	ret += actual_sensor_write(g_vinum, 0x3e09, (unsigned char)(((value >> 8) & 0xff)));
	//sensor dig fine gain
	ret += actual_sensor_write(g_vinum, 0x3e07, (unsigned char)(value & 0xff));
	if (ret < 0) {
		printf("sc2336_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

static struct tx_isp_sensor_win_setting sc2336_win_sizes[] = {
   {
	   .width		   = 1920,
	   .height		   = 1080,
	   .fps 		   = 30 << 16 | 1,
	   .mbus_code	   = TISP_VI_FMT_SBGGR10_1X10,
	   .colorspace	   = TISP_COLORSPACE_SRGB,
	   .regs		   = NULL,
   },

};

static struct tx_isp_sensor_win_setting *wsize = &sc2336_win_sizes[0];

#define SENSOR_REG_DELAY    0xfffe
#define SENSOR_REG_END      0xffff
//不修改
static int sc2336_write_array(unsigned int vinum, void *regval_list)
{
    uint32_t ret=0;
	uint32_t i = 1;
	struct regval_list *vals = (struct regval_list *)regval_list;

    while((uint16_t)vals->reg_num != (uint16_t)SENSOR_REG_END)
    {
		if((uint16_t)vals->reg_num == (uint16_t)SENSOR_REG_DELAY){
            printf("send reg_delay:%d\n",vals->value);
            riscv_mdelay((uint32_t)vals->value);
        }else{
            //printf("send regnum[%d]:0x%x regval:0x%x\n",i++,vals->reg_num,vals->value);
            ret = actual_sensor_write(g_vinum,vals->reg_num, vals->value );
            if(ret != 0){
                return -1;
            }
        }
        vals++;
    }
    return 0;
}

static int sc2336_attr_set(struct tx_isp_sensor_win_setting *wise)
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
	int sensor_gpio_func = DVP_PA_LOW_10BIT;
	unsigned long rate;
	int ret;

	switch(default_boot){
	case 0:
		wsize = &sc2336_win_sizes[0];
		sc2336_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		sc2336_attr.again.value = 0;
		sc2336_attr.again.max = 391733;
		sc2336_attr.again.min = 0;
		sc2336_attr.again.apply_delay = 2;

		sc2336_attr.integration_time.value = 0x59a;
		sc2336_attr.integration_time.max = 0x5a0 - 6;
		sc2336_attr.integration_time.min = 1;
		sc2336_attr.integration_time.apply_delay = 2;

		sc2336_attr.total_width = 2200;
		sc2336_attr.total_height = 0x5a0;

		sc2336_attr.expo_fs = 1;

#ifdef SENSOR_HCG
		sc2336_attr.hcg.base_gain = ;
		sc2336_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		sc2336_attr.again_short.value = ;
		sc2336_attr.again_short.max = ;
		sc2336_attr.again_short.min = ;
		sc2336_attr.again_short.apply_delay = ;

		sc2336_attr.integration_time_short.value = ;
		sc2336_attr.integration_time_short.max = ;
		sc2336_attr.integration_time_short.min = ;
		sc2336_attr.integration_time_short.apply_delay = ;

		sc2336_attr.wdr_cache = wdr_line * sc2336_attr.total_width;

#ifdef SENSOR_HCG
		sc2336_attr.hcg_short.base_gain = ;
		sc2336_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(sc2336_attr.mipi)), (void *)(&sc2336_mipi_linear), sizeof(sc2336_attr.mipi));
		break;
	default:
		printf("Have no this Setting Source!!!\n");
	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		sc2336_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc2336_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		sc2336_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc2336_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		sc2336_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

    sc2336_attr_set(wsize);
	return 0;
}

static struct regval_list sc2336_stream_on_mipi[] = {
	  {0x0100, 0x01},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list sc2336_stream_off_mipi[] = {
    {0x0100, 0x00},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

void sc2336_stream_on()
{
	printf("sensor 0 stream on\n");
	sc2336_write_array(g_vinum, sc2336_stream_on_mipi);
	return;
}

void sc2336_stream_off()
{
	printf("sensor 0 stream off\n");
	sc2336_write_array(g_vinum, sc2336_stream_off_mipi);
	return;
}

void sc2336_to_large()
{
	/* sc2336_write_array(g_vinum, sc2336_init_regs_2880_1620_30fps_mipi); */
	return;
}

static int sc2336_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor0(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("sc2336 init default boot:%d fps:0x%x(%dfps)\n", g_default_boot, sc2336_win_sizes[g_default_boot].fps, (sc2336_win_sizes[g_default_boot].fps>>16)/(sc2336_win_sizes[g_default_boot].fps&0xffff));

	sc2336_attr.dgain.max = 4096;
	sc2336_attr.dgain.min = 1024;

	sc2336_attr.sensor_ctrl.set_integration_time = sc2336_set_integration_time;
	sc2336_attr.sensor_ctrl.set_analog_gain = sc2336_set_analog_gain;

    sensor_attr_check(default_boot, vi_interface);

    sensor_common->set_intt_common = sc2336_set_integration_time;
    sensor_common->set_again_common = sc2336_set_analog_gain;
    sensor_common->array_func = sc2336_write_array;
	sensor_common->small_to_large_common = sc2336_to_large;
	sensor_common->sensor_stream_on = sc2336_stream_on;
	sensor_common->sensor_stream_off = sc2336_stream_off;
	sensor_common->set_hvflip_common = sc2336_set_hvflip;

    return &videoin;
}
