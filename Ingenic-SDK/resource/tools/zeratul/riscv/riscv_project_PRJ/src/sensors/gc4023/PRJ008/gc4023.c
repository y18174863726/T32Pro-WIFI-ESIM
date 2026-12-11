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

/*
 * the part of driver maybe modify about different sensor and different board.
 */
struct again_lut {
    unsigned int index;
    unsigned char reg614;
    unsigned char reg615;
    unsigned char reg218;
    unsigned char reg1467;
    unsigned char reg1468;
    unsigned char regb8;
    unsigned char regb9;
    unsigned int gain;
};

struct again_lut gc4023_again_lut[] = {
     {0x00, 0x00,0x00,0x00,0x07,0x0f,0x01,0x00,     0 },
    {0x01, 0x80,0x02,0x00,0x07,0x0f,0x01,0x0B, 16208 },
    {0x02, 0x01,0x00,0x00,0x07,0x0f,0x01,0x19, 32217 },
    {0x03, 0x81,0x02,0x00,0x07,0x0f,0x01,0x2A, 47690 },
    {0x04, 0x02,0x00,0x00,0x08,0x10,0x02,0x00, 65536 },
    {0x05, 0x82,0x02,0x00,0x08,0x10,0x02,0x17, 81784 },
    {0x06, 0x03,0x00,0x00,0x08,0x10,0x02,0x33, 97213 },
    {0x07, 0x83,0x02,0x00,0x09,0x11,0x03,0x14,113226 },
    {0x08, 0x04,0x00,0x00,0x0A,0x12,0x04,0x00,131072 },
    {0x09, 0x80,0x02,0x20,0x0A,0x12,0x04,0x2F,147001 },
    {0x0A, 0x01,0x00,0x20,0x0B,0x13,0x05,0x26,162766 },
    {0x0B, 0x81,0x02,0x20,0x0C,0x14,0x06,0x28,178990 },
    {0x0C, 0x02,0x00,0x20,0x0D,0x15,0x08,0x00,196608 },
    {0x0D, 0x82,0x02,0x20,0x0D,0x15,0x09,0x1E,212696 },
    {0x0E, 0x03,0x00,0x20,0x0E,0x16,0x0B,0x0C,228446 },
    {0x0F, 0x83,0x02,0x20,0x0E,0x16,0x0D,0x11,244419 },
    {0x10, 0x04,0x00,0x20,0x0F,0x17,0x10,0x00,262144 },
    {0x11, 0x84,0x02,0x20,0x0F,0x17,0x12,0x3D,278158 },
    {0x12, 0x05,0x00,0x20,0x10,0x18,0x16,0x19,293982 },
    {0x13, 0x85,0x02,0x20,0x10,0x18,0x1A,0x22,310012 },
    {0x14, 0xb5,0x04,0x20,0x11,0x19,0x20,0x00,327680 },
    {0x15, 0x85,0x05,0x20,0x11,0x19,0x25,0x3A,343731 },
    {0x16, 0x05,0x08,0x20,0x12,0x1a,0x2C,0x33,359484 },
    {0x17, 0x45,0x09,0x20,0x15,0x1d,0x35,0x05,375550 },
    {0x18, 0x55,0x0a,0x20,0x16,0x1e,0x40,0x00,393216 },
};

struct tx_isp_sensor_attribute gc4023_attr;

unsigned int gc4023_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = gc4023_again_lut;

	while(lut->gain <= gc4023_attr.again.max) {
		if(isp_gain == 0) {
			*sensor_again = lut[0].index;
			return lut[0].gain;
		} else if(isp_gain < lut->gain) {
			*sensor_again = (lut - 1)->index;
			return (lut - 1)->gain;
		} else {
			if((lut->gain == gc4023_attr.again.max) && (isp_gain >= lut->gain)) {
				*sensor_again = lut->index;
				return lut->gain;
			}
		}

		lut++;
	}

	return isp_gain;
}

unsigned int gc4023_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus gc4023_mipi_linear={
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

int gc4023_set_integration_time(int value);
int gc4023_set_analog_gain(int value);
struct tx_isp_sensor_attribute gc4023_attr={
	  .name = "gc4023",
    .chip_id = 0x4023,
    .cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
    .cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
    .cbus_device = 0x29,
    .sensor_ctrl.alloc_again = gc4023_alloc_again,
    .sensor_ctrl.alloc_dgain = gc4023_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
    .sensor_ctrl.alloc_again_short = gc4023_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

    .dgain = {0},
    .dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
    .attr = &gc4023_attr,
};

int gc4023_set_integration_time(int value)
{
	int ret = 0;
/*
	ret =  actual_sensor_write(g_vinum, 0xfe, 0x00);
	ret += actual_sensor_write(g_vinum, 0x04, value&0xff);
	ret += actual_sensor_write(g_vinum, 0x03, (value&0x3f00)>>8);
*/
      ret = actual_sensor_write(g_vinum,0x0203, value & 0xff);
    ret += actual_sensor_write(g_vinum, 0x0202, value >> 8);
	if (ret < 0) {
		printf("gc4023_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

int gc4023_set_analog_gain(int value)
{
	int ret = 0;
	struct again_lut *val_lut = gc4023_again_lut;

	ret = actual_sensor_write(g_vinum,0x0614, val_lut[value].reg614);
    ret = actual_sensor_write(g_vinum, 0x0615, val_lut[value].reg615);
    ret = actual_sensor_write(g_vinum, 0x0218, val_lut[value].reg218);
    ret = actual_sensor_write(g_vinum,0x1467, val_lut[value].reg1467);
    ret = actual_sensor_write(g_vinum,0x1468, val_lut[value].reg1468);
    ret = actual_sensor_write(g_vinum,0x00b8, val_lut[value].regb8);
    ret = actual_sensor_write(g_vinum,0x00b9, val_lut[value].regb9);

	if (ret < 0) {
		printf("gc4023_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

static struct tx_isp_sensor_win_setting gc4023_win_sizes[] = {
    {
        .width          = 2560,
        .height         = 1440,
        .fps            = 30 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SRGGB10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        .regs           = NULL,
    },
};

static struct tx_isp_sensor_win_setting *wsize = &gc4023_win_sizes[0];

#define SENSOR_REG_END    0xffff
#define SENSOR_REG_DELAY  0xfffe
//不修改
static int gc4023_write_array(unsigned int vinum, void *regval_list)
{
    uint32_t ret=0;
	/* uint32_t i = 1; */
	struct regval_list *vals = (struct regval_list *)regval_list;

    while((uint16_t)vals->reg_num != (uint16_t)SENSOR_REG_END)
    {
        
		if((uint16_t)vals->reg_num == (uint16_t)SENSOR_REG_DELAY){
            printf("send reg_delay:%d\n",(vals->value)&0xff);
            riscv_mdelay(vals->value);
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

static int gc4023_attr_set(struct tx_isp_sensor_win_setting *wise)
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
        wsize = &gc4023_win_sizes[0];
        gc4023_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        gc4023_attr.again.value = 65536;
        gc4023_attr.again.max = 393216;
        gc4023_attr.again.min = 0;
        gc4023_attr.again.apply_delay = 2;

        gc4023_attr.integration_time.value = 0x5b8;
        gc4023_attr.integration_time.max = 1500 - 8;
        gc4023_attr.integration_time.min = 2;
        gc4023_attr.integration_time.apply_delay = 2;

        gc4023_attr.total_width = 1200;
        gc4023_attr.total_height = 1500;

        gc4023_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
        gc4023_attr.hcg.base_gain = ;
        gc4023_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
        gc4023_attr.again_short.value = ;
        gc4023_attr.again_short.max = ;
        gc4023_attr.again_short.min = ;
        gc4023_attr.again_short.apply_delay = ;

        gc4023_attr.integration_time_short.value = ;
        gc4023_attr.integration_time_short.max = ;
        gc4023_attr.integration_time_short.min = ;
        gc4023_attr.integration_time_short.apply_delay = ;

        gc4023_attr.wdr_cache = wdr_line * gc4023_attr.total_width;

#ifdef SENSOR_HCG
        gc4023_attr.hcg_short.base_gain = ;
        gc4023_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

        memcpy((void *)(&(gc4023_attr.mipi)), (void *)(&gc4023_mipi_linear), sizeof(gc4023_attr.mipi));

		//memcpy(&(gc4023_attr.mipi), &gc4023_mipi_linear, sizeof(gc4023_mipi_linear));
		break;
	default:
		printf("Have no this Setting Source!!!\n");
	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		gc4023_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		gc4023_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		gc4023_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		gc4023_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		gc4023_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

    gc4023_attr_set(wsize);
	return 0;
}

static struct regval_list gc4023_stream_on_mipi[] = {
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list gc4023_stream_off_mipi[] = {
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

void gc4023_stream_on()
{
	printf("sensor 0 stream on\n");
	gc4023_write_array(g_vinum, gc4023_stream_on_mipi);
	return;
}

void gc4023_stream_off()
{
	printf("sensor 0 stream off\n");
	gc4023_write_array(g_vinum, gc4023_stream_off_mipi);
	return;
}

void gc4023_to_large()
{
	/* gc4023_write_array(g_vinum, gc4023_init_regs_2880_1620_30fps_mipi); */
	return;
}

static int gc4023_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor0(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("gc4023 init default boot:%d fps:0x%x(%dfps)\n", g_default_boot, gc4023_win_sizes[g_default_boot].fps, (gc4023_win_sizes[g_default_boot].fps>>16)/(gc4023_win_sizes[g_default_boot].fps&0xffff));

	gc4023_attr.dgain.max = 4096;
	gc4023_attr.dgain.min = 1024;

	gc4023_attr.sensor_ctrl.set_integration_time = gc4023_set_integration_time;
	gc4023_attr.sensor_ctrl.set_analog_gain = gc4023_set_analog_gain;

    sensor_attr_check(default_boot, vi_interface);

    sensor_common->set_intt_common = gc4023_set_integration_time;
    sensor_common->set_again_common = gc4023_set_analog_gain;
    sensor_common->array_func = gc4023_write_array;
	sensor_common->small_to_large_common = gc4023_to_large;
	sensor_common->sensor_stream_on = gc4023_stream_on;
	sensor_common->sensor_stream_off = gc4023_stream_off;
	sensor_common->set_hvflip_common = gc4023_set_hvflip;

    return &videoin;
}
