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
	{0xcc, 1632},
	{0xd0, 1664},
	{0xd4, 1696},
	{0xd8, 1729},
	{0xdc, 1760},
	{0xe0, 1792},
	{0xe4, 1824},
	{0xe8, 1856},
	{0xec, 1888},
	{0xf0, 1920},
	{0xf4, 1952},
	{0xf8, 1984},
	{0xfc, 2016},
	{0x880, 2048},
	{0x884, 2111},
	{0x888, 2177},
	{0x88c, 2241},
	{0x890, 2304},
	{0x894, 2367},
	{0x898, 2433},
	{0x89c, 2496},
	{0x8a0, 2560},
	{0x8a4, 2623},
	{0x8a8, 2689},
	{0x8ac, 2753},
	{0x8b0, 2816},
	{0x8b4, 2879},
	{0x8b8, 2945},
	{0x8bc, 3008},
	{0x8c0, 3072},
	{0x8c4, 3135},
	{0x8c8, 3201},
	{0x8cc, 3264},
	{0x8d0, 3328},
	{0x8d4, 3391},
	{0x8d8, 3457},
	{0x8dc, 3520},
	{0x8e0, 3584},
	{0x8e4, 3647},
	{0x8e8, 3713},
	{0x8ec, 3776},
	{0x8f0, 3840},
	{0x8f4, 3903},
	{0x8f8, 3969},
	{0x8fc, 4033},
	{0x980, 4096},
	{0x984, 4223},
	{0x988, 4354},
	{0x98c, 4481},
	{0x990, 4608},
	{0x994, 4735},
	{0x998, 4866},
	{0x99c, 4993},
	{0x9a0, 5120},
	{0x9a4, 5247},
	{0x9a8, 5378},
	{0x9ac, 5505},
	{0x9b0, 5632},
	{0x9b4, 5759},
	{0x9b8, 5890},
	{0x9bc, 6017},
	{0x9c0, 6144},
	{0x9c4, 6271},
	{0x9c8, 6402},
	{0x9cc, 6529},
	{0x9d0, 6656},
	{0x9d4, 6783},
	{0x9d8, 6914},
	{0x9dc, 7041},
	{0x9e0, 7168},
	{0x9e4, 7295},
	{0x9e8, 7426},
	{0x9ec, 7553},
	{0x9f0, 7680},
	{0x9f4, 7807},
	{0x9f8, 7938},
	{0x9fc, 8065},
	{0xb80, 8192},
	{0xb84, 8446},
	{0xb88, 8708},
	{0xb8c, 8962},
	{0xb90, 9216},
	{0xb94, 9470},
	{0xb98, 9732},
	{0xb9c, 9986},
	{0xba0, 10240},
	{0xba4, 10494},
	{0xba8, 10756},
	{0xbac, 11010},
	{0xbb0, 11264},
	{0xbb4, 11518},
	{0xbb8, 11780},
	{0xbbc, 12034},
	{0xbc0, 12288},
	{0xbc4, 12542},
	{0xbc8, 12804},
	{0xbcc, 13058},
	{0xbd0, 13312},
	{0xbd4, 13566},
	{0xbd8, 13828},
	{0xbdc, 14082},
	{0xbe0, 14336},
	{0xbe4, 14590},
	{0xbe8, 14852},
	{0xbec, 15106},
	{0xbf0, 15360},
	{0xbf4, 15614},
	{0xbf8, 15876},
	{0xbfc, 16130},
	{0xf80, 16384},
	{0xf84, 16892},
	{0xf88, 17416},
	{0xf8c, 17924},
	{0xf90, 18432},
	{0xf94, 18940},
	{0xf98, 19464},
	{0xf9c, 19972},
	{0xfa0, 20480},
	{0xfa4, 20988},
	{0xfa8, 21512},
	{0xfac, 22020},
	{0xfb0, 22528},
	{0xfb4, 23036},
	{0xfb8, 23560},
	{0xfbc, 24068},
	{0xfc0, 24576},
	{0xfc4, 25084},
	{0xfc8, 25608},
	{0xfcc, 26116},
	{0xfd0, 26624},
	{0xfd4, 27132},
	{0xfd8, 27656},
	{0xfdc, 28164},
	{0xfe0, 28672},
	{0xfe4, 29180},
	{0xfe8, 29704},
	{0xfec, 30212},
	{0xff0, 30720},
	{0xff4, 31228},
	{0xff8, 31752},
	{0xffc, 32260},
	{0x1f80, 32768},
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
		sc2336_attr.again.max = 32768;
		sc2336_attr.again.min = 1024;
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
