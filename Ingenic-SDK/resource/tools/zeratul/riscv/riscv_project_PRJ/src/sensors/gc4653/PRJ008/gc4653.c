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

#define SENSOR_I2C_REG_16BIT   /**< 选择Sensor寄存器地址位宽(8bit/16bit) */
#define SENSOR_AGAIN_TABLE    /**< 选择Sensor AGain匹配方式(AGain表/非AGain表) */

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

struct again_lut {
	unsigned int index;
    unsigned char reg2b3;
    unsigned char reg2b4;
    unsigned char reg2b8;
    unsigned char reg2b9;
    unsigned char reg515;
    unsigned char reg519;
    unsigned char reg2d9;
    unsigned int gain;
};

struct again_lut gc4653_again_lut[] = {
	{0x00, 0x00, 0x0, 0x01, 0x00, 0x30, 0x1e, 0x5c, 0},   // 1.000000
    {0x01, 0x20, 0x0, 0x01, 0x0b, 0x30, 0x1e, 0x5c, 14995},   // 1.171875
    {0x02, 0x01, 0x0, 0x01, 0x19, 0x30, 0x1d, 0x5b, 31177},   // 1.390625
    {0x03, 0x21, 0x0, 0x01, 0x2a, 0x30, 0x1e, 0x5c, 47704},   // 1.656250
    {0x04, 0x02, 0x0, 0x02, 0x00, 0x30, 0x1e, 0x5c, 65536},   // 2.000000
    {0x05, 0x22, 0x0, 0x02, 0x17, 0x30, 0x1d, 0x5b, 81159},   // 2.359375
    {0x06, 0x03, 0x0, 0x02, 0x33, 0x20, 0x16, 0x54, 97243},   // 2.796875
    {0x07, 0x23, 0x0, 0x03, 0x14, 0x20, 0x17, 0x55, 113240},   // 3.312500
    {0x08, 0x04, 0x0, 0x04, 0x00, 0x20, 0x17, 0x55, 131072},   // 4.000000
    {0x09, 0x24, 0x0, 0x04, 0x2f, 0x20, 0x19, 0x57, 147007},   // 4.734375
    {0x0a, 0x05, 0x0, 0x05, 0x26, 0x20, 0x19, 0x57, 162779},   // 5.593750
    {0x0b, 0x25, 0x0, 0x06, 0x28, 0x20, 0x1b, 0x59, 178776},   // 6.625000
    {0x0c, 0x0c, 0x0, 0x08, 0x00, 0x20, 0x1d, 0x5b, 196608},   // 8.000000
    {0x0d, 0x2c, 0x0, 0x09, 0x1e, 0x20, 0x1f, 0x5d, 212543},   // 9.468750
    {0x0e, 0x0d, 0x0, 0x0b, 0x0c, 0x20, 0x21, 0x5f, 228315},   // 11.187500
    {0x0f, 0x2d, 0x0, 0x0d, 0x11, 0x20, 0x24, 0x62, 244423},   // 13.265625
    {0x10, 0x1c, 0x0, 0x10, 0x00, 0x20, 0x26, 0x64, 262144},   // 16.000000
    {0x11, 0x3c, 0x0, 0x12, 0x3d, 0x18, 0x2a, 0x68, 278158},   // 18.953125
    {0x12, 0x5c, 0x0, 0x16, 0x19, 0x18, 0x2c, 0x6a, 293916},   // 22.390625
    {0x13, 0x7c, 0x0, 0x1a, 0x22, 0x18, 0x2e, 0x6c, 309959},   // 26.531250
    {0x14, 0x9c, 0x0, 0x20, 0x00, 0x18, 0x32, 0x70, 327680},   // 32.000000
    {0x15, 0xbc, 0x0, 0x25, 0x3a, 0x18, 0x35, 0x73, 343694},   // 37.906250
    {0x16, 0xdc, 0x0, 0x2c, 0x33, 0x10, 0x36, 0x74, 359485},   // 44.796875
    {0x17, 0xfc, 0x0, 0x35, 0x05, 0x10, 0x38, 0x76, 375523},   // 53.078125
    {0x18, 0x1c, 0x1, 0x40, 0x00, 0x10, 0x3c, 0x7a, 393216},   // 64.000000
    {0x19, 0x3c, 0x1, 0x4b, 0x35, 0x10, 0x42, 0x80, 409249},   // 75.828125
};

struct tx_isp_sensor_attribute gc4653_attr;

unsigned int gc4653_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = gc4653_again_lut;

	while(lut->gain <= gc4653_attr.again.max) {
		if(isp_gain == 0) {
			*sensor_again = lut[0].index;
			return lut[0].gain;
		} else if(isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->index;
			return (lut - 1)->gain;
		} else {
			if((lut->gain == gc4653_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->index;
				return lut->gain;
			}
		}

		lut++;
	}

	return isp_gain;
}

unsigned int gc4653_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus gc4653_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
    .clk = 864,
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

struct tx_isp_dvp_bus gc4653_dvp = {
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

struct tx_isp_sensor_attribute gc4653_attr = {
	.name = "gc4653",
    .chip_id = 0x4023,
    .cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
    .cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
    .cbus_device = 0x29,
    .sensor_ctrl.alloc_again = gc4653_alloc_again,
    .sensor_ctrl.alloc_dgain = gc4653_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
    .sensor_ctrl.alloc_again_short = gc4653_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

    .dgain = {0},
    .dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
	.attr = &gc4653_attr,
};

/*
 * the order of the gc4653_win_sizes is [full_resolution, preview_resolution].
 */
static struct tx_isp_sensor_win_setting gc4653_win_sizes[] = {
	 {
        .width          = 2560,
        .height         = 1440,
        .fps            = 30 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SGRBG10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        .regs           = NULL,
    },
};

static struct tx_isp_sensor_win_setting *wsize = &gc4653_win_sizes[0];

static struct regval_list gc4653_stream_on_mipi[] = {
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

static struct regval_list gc4653_stream_off_mipi[] = {
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

//不修改
static int gc4653_write(unsigned int vinum, uint16_t reg, uint16_t val)
{
	return actual_sensor_write(vinum, reg, val);
}

static int gc4653_write_array(unsigned int vinum, void *regval_list)
{
	uint32_t ret=0;
	/* uint32_t i = 1; */
	struct regval_list *vals = (struct regval_list *)regval_list;
#ifdef SENSOR_I2C_REG_8BIT
	while((uint8_t)vals->reg_num != SENSOR_REG_END)
	{
		/* if((uint8_t)vals->reg_num == SENSOR_REG_DELAY){ */
		/* 	printf("gc4653 send reg_delay:%d\n",vals->value); */
		/* 	riscv_mdelay((uint32_t)vals->value); */
		/* }else{ */
		/* printf("{0x%04x, 0x%02x}\n", vals->reg_num, vals->value); */
		ret = gc4653_write(g_vinum, vals->reg_num, vals->value);
		if(ret != 0){
			return -1;
		}
		/* } */
		vals++;
	}
#else
	 while(vals->reg_num != SENSOR_REG_END)
    {
		if(vals->reg_num == SENSOR_REG_DELAY){
            printf("gc4653 send reg_delay:%d\n",vals->value);
            riscv_mdelay((uint32_t)vals->value);
        }else{
            /* printf("send regnum[%d]:0x%x regval:0x%x\n",i++,vals->reg_num,vals->value); */ 
            ret = gc4653_write(g_vinum, vals->reg_num, vals->value );
            if(ret != 0){
                return -1;
            }
        }
        vals++;
    }
#endif
	return 0;
}

static int gc4653_attr_set(struct tx_isp_sensor_win_setting *wise)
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
        wsize = &gc4653_win_sizes[0];
        gc4653_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        gc4653_attr.again.value = 65536;
        gc4653_attr.again.max = 409249;
        gc4653_attr.again.min = 0;
        gc4653_attr.again.apply_delay = 2;

        gc4653_attr.integration_time.value = 0x5b8;
        gc4653_attr.integration_time.max = 1500 - 8;
        gc4653_attr.integration_time.min = 2;
        gc4653_attr.integration_time.apply_delay = 2;

        gc4653_attr.total_width = 1600;
        gc4653_attr.total_height = 1500;

        gc4653_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
        gc4653_attr.hcg.base_gain = ;
        gc4653_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
        gc4653_attr.again_short.value = ;
        gc4653_attr.again_short.max = ;
        gc4653_attr.again_short.min = ;
        gc4653_attr.again_short.apply_delay = ;

        gc4653_attr.integration_time_short.value = ;
        gc4653_attr.integration_time_short.max = ;
        gc4653_attr.integration_time_short.min = ;
        gc4653_attr.integration_time_short.apply_delay = ;

        gc4653_attr.wdr_cache = wdr_line * gc4653_attr.total_width;

#ifdef SENSOR_HCG
        gc4653_attr.hcg_short.base_gain = ;
        gc4653_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(gc4653_attr.mipi)), (void *)(&gc4653_mipi_linear), sizeof(gc4653_attr.mipi));
		break;
	case 1:
		wsize = &gc4653_win_sizes[1];
		gc4653_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		gc4653_attr.again.value = 65536;
		gc4653_attr.again.max = 444864;
		gc4653_attr.again.min = 0;
		gc4653_attr.again.apply_delay = 2;

		gc4653_attr.integration_time.value = 0x460;
		gc4653_attr.integration_time.max = 1125 - 1;
		gc4653_attr.integration_time.min = 1;
		gc4653_attr.integration_time.apply_delay = 2;

		gc4653_attr.total_width = 1100;
		gc4653_attr.total_height = 1125;

		gc4653_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
		gc4653_attr.hcg.base_gain = ;
		gc4653_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		gc4653_attr.again_short.value = ;
		gc4653_attr.again_short.max = ;
		gc4653_attr.again_short.min = ;
		gc4653_attr.again_short.apply_delay = ;

		gc4653_attr.integration_time_short.value = ;
		gc4653_attr.integration_time_short.max = ;
		gc4653_attr.integration_time_short.min = ;
		gc4653_attr.integration_time_short.apply_delay = ;

		gc4653_attr.wdr_cache = wdr_line * gc4653_attr.total_width;

#ifdef SENSOR_HCG
		gc4653_attr.hcg_short.base_gain = ;
		gc4653_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy((void *)(&(gc4653_attr.mipi)), (void *)(&gc4653_mipi_linear), sizeof(gc4653_attr.mipi));
		gc4653_attr.mipi.clk = 297;
		break;
	default:
		printf("Have no this Setting Source!!!\n");
	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		gc4653_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		gc4653_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		gc4653_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		gc4653_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		gc4653_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

	gc4653_attr_set(wsize);
	return 0;
}

int gc4653_set_integration_time(int value)
{
	int ret = 0;

	ret = gc4653_write(g_vinum, 0x0203, value&0xff);
	ret += gc4653_write(g_vinum, 0x0202, (value>>8));
	if (ret < 0) {
		printf("gc4653_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

int gc4653_set_analog_gain(int value)
{
	int ret = 0;
	struct again_lut *val_lut = gc4653_again_lut;
	ret = gc4653_write(g_vinum,0x02b3, val_lut[value].reg2b3);
    ret = gc4653_write(g_vinum, 0x02b4, val_lut[value].reg2b4);
    ret = gc4653_write(g_vinum,0x02b8, val_lut[value].reg2b8);
    ret =gc4653_write(g_vinum,0x02b9, val_lut[value].reg2b9);
    ret =gc4653_write(g_vinum, 0x0515, val_lut[value].reg515);
    ret = gc4653_write(g_vinum, 0x0519, val_lut[value].reg519);
    ret = gc4653_write(g_vinum, 0x02d9, val_lut[value].reg2d9);
	if (ret < 0) {
		printf("gc4653_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

static int gc4653_set_fps(int fps)
{
	int ret = 0;
	printf("====>%s enter\n", __func__);
	return ret;
}

void gc4653_stream_on()
{
	printf("sensor 0 stream on\n");
	gc4653_write_array(g_vinum, gc4653_stream_on_mipi);
	return;
}

void gc4653_stream_off()
{
	printf("sensor 0 stream off\n");
	gc4653_write_array(g_vinum, gc4653_stream_off_mipi);
	return;
}

void gc4653_to_large()
{
	/* gc4653_write_array(g_vinum, gc4653_init_regs_2880_1620_30fps_mipi); */
	return;
}

void gc4653_set_deboot()
{
	g_default_boot = 4;
	sensor_attr_check(g_default_boot, 0);
	return;
}

static int gc4653_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
#ifdef SENSOR_MIR_FLIP
	struct tx_isp_video_in *video = g_ispcore->vin[vinum];
	int ret = ISP_SUCCESS;
	unsigned int mbus_code = wsize->mbus_code;

	par->drop_frame = 0;
	par->reset = 0;

	/* 2'b01:mirror,2'b10:filp */
	ret = gc4653_write(vinum, 0x031d, 0x2d);
	ret = gc4653_write(vinum, 0x008e, 0x00);
	switch (par->hvflip) {
		case TX_ISP_SENSOR_HVFLIP_NOMAL:
			ret = gc4653_write(vinum, 0x0101, 0x00);
			ret = gc4653_write(vinum, 0x0a73, 0x60);
			ret = gc4653_write(vinum, 0x0101, 0x00);
			ret = gc4653_write(vinum, 0x0347, 0x02);
			ret = gc4653_write(vinum, 0x0352, 0x08);
			ret = gc4653_write(vinum, 0x0354, 0x08);
			ret = gc4653_write(vinum, 0x0a73, 0x60);
			break;
		case TX_ISP_SENSOR_HVFLIP_HFLIP:
			ret = gc4653_write(vinum, 0x0101, 0x01);
			ret = gc4653_write(vinum, 0x0a73, 0x61);
			ret = gc4653_write(vinum, 0x0101, 0x01);
			ret = gc4653_write(vinum, 0x0347, 0x03);
			ret = gc4653_write(vinum, 0x0352, 0x09);
			ret = gc4653_write(vinum, 0x0354, 0x09);
			ret = gc4653_write(vinum, 0x0a73, 0x61);
			break;
		case TX_ISP_SENSOR_HVFLIP_VFLIP:
			ret = gc4653_write(vinum, 0x0101, 0x02);
			ret = gc4653_write(vinum, 0x0a73, 0x62);
			ret = gc4653_write(vinum, 0x0101, 0x02);
			ret = gc4653_write(vinum, 0x0347, 0x02);
			ret = gc4653_write(vinum, 0x0352, 0x09);
			ret = gc4653_write(vinum, 0x0354, 0x08);
			ret = gc4653_write(vinum, 0x0a73, 0x62);
			break;
		case TX_ISP_SENSOR_HVFLIP_HVFLIP:
			ret = gc4653_write(vinum, 0x0101, 0x03);
			ret = gc4653_write(vinum, 0x0a73, 0x63);
			ret = gc4653_write(vinum, 0x0101, 0x03);
			ret = gc4653_write(vinum, 0x0347, 0x03);
			ret = gc4653_write(vinum, 0x0352, 0x08);
			ret = gc4653_write(vinum, 0x0354, 0x09);
			ret = gc4653_write(vinum, 0x0a73, 0x63);
			break;
	}
	ret = gc4653_write(vinum, 0x0080, 0x02);
	ret = gc4653_write(vinum, 0x0097, 0x0a);
	ret = gc4653_write(vinum, 0x0098, 0x10);
	ret = gc4653_write(vinum, 0x0099, 0x05);
	ret = gc4653_write(vinum, 0x009a, 0xb0);
	ret = gc4653_write(vinum, 0x0317, 0x08);
	ret = gc4653_write(vinum, 0x0a67, 0x80);
	ret = gc4653_write(vinum, 0x0a70, 0x03);
	ret = gc4653_write(vinum, 0x0a82, 0x00);
	ret = gc4653_write(vinum, 0x0a83, 0x10);
	ret = gc4653_write(vinum, 0x0a80, 0x2b);
	ret = gc4653_write(vinum, 0x05be, 0x00);
	ret = gc4653_write(vinum, 0x05a9, 0x01);
	ret = gc4653_write(vinum, 0x0313, 0x80);
	ret = gc4653_write(vinum, 0x05be, 0x01);
	ret = gc4653_write(vinum, 0x0317, 0x00);
	ret = gc4653_write(vinum, 0x0a67, 0x00);
	ret = gc4653_write(vinum, 0x031d, 0x28);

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
	printf("gc4653 init default boot:%d fps:0x%x(%dfps)\n", g_default_boot, gc4653_win_sizes[g_default_boot].fps, (gc4653_win_sizes[g_default_boot].fps>>16)/(gc4653_win_sizes[g_default_boot].fps&0xffff));

	gc4653_attr.dgain.max = 4096;
	gc4653_attr.dgain.min = 1024;

	gc4653_attr.sensor_ctrl.set_integration_time = gc4653_set_integration_time;
	gc4653_attr.sensor_ctrl.set_analog_gain = gc4653_set_analog_gain;
	gc4653_attr.sensor_ctrl.set_fps = gc4653_set_fps;

	sensor_attr_check(default_boot, vi_interface);

	sensor_common->set_intt_common = gc4653_set_integration_time;
	sensor_common->set_again_common = gc4653_set_analog_gain;
	sensor_common->array_func = gc4653_write_array;
	sensor_common->small_to_large_common = gc4653_to_large;
	sensor_common->set_deboot_common = gc4653_set_deboot;
	sensor_common->sensor_stream_on = gc4653_stream_on;
	sensor_common->sensor_stream_off = gc4653_stream_off;
	sensor_common->set_hvflip_common = gc4653_set_hvflip;

	return &videoin;
}
