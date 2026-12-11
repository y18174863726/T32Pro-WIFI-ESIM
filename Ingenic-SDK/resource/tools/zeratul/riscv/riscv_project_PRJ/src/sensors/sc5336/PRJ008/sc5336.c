#include "riscv.h"
#include "sensor_common.h"
#include "tx-isp-common.h"
#include "tx-isp-core.h"
#include "riscv_sensor.h"
//#define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MIR_FLIP /**< 镜像翻转功能开关 */
uint32_t g_default_boot = 0;
static uint32_t g_vinum = 0;

/*
 * the part of driver maybe modify about different sensor and different board.
 */
struct again_lut {
    unsigned int value;
	unsigned int gain;
};

struct again_lut sc5336_again_lut[] = {
	{0x80,0},
	{0x84,2886},
	{0x88,5776},
	{0x8c,8494},
	{0x90,11136},
	{0x94,13706},
	{0x98,16287},
	{0x9c,18723},
	{0xa0,21097},
	{0xa4,23414},
	{0xa8,25746},
	{0xac,27953},
	{0xb0,30109},
	{0xb4,32217},
	{0xb8,34345},
	{0xbc,36361},
	{0xc0,38336},
	{0xc4,40270},
	{0xc8,42226},
	{0xcc,44082},
	{0xd0,45904},
	{0xd4,47690},
	{0xd8,49500},
	{0xdc,51220},
	{0xe0,52910},
	{0xe4,54571},
	{0xe8,56254},
	{0xec,57857},
	{0xf0,59433},
	{0xf4,60984},
	{0xf8,62558},
	{0xfc,64059},
	{0x880,65536},
	{0x884,68422},
	{0x888,71312},
	{0x88c,74030},
	{0x890,76672},
	{0x894,79242},
	{0x898,81823},
	{0x89c,84259},
	{0x8a0,86633},
	{0x8a4,88950},
	{0x8a8,91282},
	{0x8ac,93489},
	{0x8b0,95645},
	{0x8b4,97753},
	{0x8b8,99881},
	{0x8bc,101897},
	{0x8c0,103872},
	{0x8c4,105806},
	{0x8c8,107762},
	{0x8cc,109618},
	{0x8d0,111440},
	{0x8d4,113226},
	{0x8d8,115036},
	{0x8dc,116756},
	{0x8e0,118446},
	{0x8e4,120107},
	{0x8e8,121790},
	{0x8ec,123393},
	{0x8f0,124969},
	{0x8f4,126520},
	{0x8f8,128094},
	{0x8fc,129595},
	{0x980,131072},
	{0x984,133958},
	{0x988,136848},
	{0x98c,139566},
	{0x990,142208},
	{0x994,144778},
	{0x998,147359},
	{0x99c,149795},
	{0x9a0,152169},
	{0x9a4,154486},
	{0x9a8,156818},
	{0x9ac,159025},
	{0x9b0,161181},
	{0x9b4,163289},
	{0x9b8,165417},
	{0x9bc,167433},
	{0x9c0,169408},
	{0x9c4,171342},
	{0x9c8,173298},
	{0x9cc,175154},
	{0x9d0,176976},
	{0x9d4,178762},
	{0x9d8,180572},
	{0x9dc,182292},
	{0x9e0,183982},
	{0x9e4,185643},
	{0x9e8,187326},
	{0x9ec,188929},
	{0x9f0,190505},
	{0x9f4,192056},
	{0x9f8,193630},
	{0x9fc,195131},
	{0xb80,196608},
	{0xb84,199494},
	{0xb88,202384},
	{0xb8c,205102},
	{0xb90,207744},
	{0xb94,210314},
	{0xb98,212895},
	{0xb9c,215331},
	{0xba0,217705},
	{0xba4,220022},
	{0xba8,222354},
	{0xbac,224561},
	{0xbb0,226717},
	{0xbb4,228825},
	{0xbb8,230953},
	{0xbbc,232969},
	{0xbc0,234944},
	{0xbc4,236878},
	{0xbc8,238834},
	{0xbcc,240690},
	{0xbd0,242512},
	{0xbd4,244298},
	{0xbd8,246108},
	{0xbdc,247828},
	{0xbe0,249518},
	{0xbe4,251179},
	{0xbe8,252862},
	{0xbec,254465},
	{0xbf0,256041},
	{0xbf4,257592},
	{0xbf8,259166},
	{0xbfc,260667},
	{0xf80,262144},
	{0xf84,265030},
	{0xf88,267920},
	{0xf8c,270638},
	{0xf90,273280},
	{0xf94,275850},
	{0xf98,278431},
	{0xf9c,280867},
	{0xfa0,283241},
	{0xfa4,285558},
	{0xfa8,287890},
	{0xfac,290097},
	{0xfb0,292253},
	{0xfb4,294361},
	{0xfb8,296489},
	{0xfbc,298505},
	{0xfc0,300480},
	{0xfc4,302414},
	{0xfc8,304370},
	{0xfcc,306226},
	{0xfd0,308048},
	{0xfd4,309834},
	{0xfd8,311644},
	{0xfdc,313364},
	{0xfe0,315054},
	{0xfe4,316715},
	{0xfe8,318398},
	{0xfec,320001},
	{0xff0,321577},
	{0xff4,323128},
	{0xff8,324702},
	{0xffc,326203},
	{0x1f80,327680},
};


struct tx_isp_sensor_attribute sc5336_attr;
unsigned int sc5336_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = sc5336_again_lut;
    while (lut->gain <= sc5336_attr.again.max) {
        if (isp_gain == 0) {
            *sensor_again = lut[0].value;
            return 0;
        } else if (isp_gain < lut->gain) {
            *sensor_again = (lut - 1)->value;
            return (lut - 1)->gain;
        } else {
            if ((lut->gain == sc5336_attr.again.max) && (isp_gain >= lut->gain)) {
                *sensor_again = lut->value;
                return lut->gain;
            }
        }

        lut++;
    }

	return isp_gain;
}

unsigned int sc5336_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus sc5336_mipi_linear_sboot0 = {
    .mode = SENSOR_MIPI_OTHER_MODE,
    .clk = 720,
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

struct tx_isp_mipi_bus sc5336_mipi_linear_sboot1 = {
    .mode = SENSOR_MIPI_OTHER_MODE,
    .clk = 720,
    .lans = 2,
    .image_twidth = 2592,
    .image_theight = 1520,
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

struct tx_isp_mipi_bus sc5336_mipi_linear_sboot2 = {
    .mode = SENSOR_MIPI_OTHER_MODE,
    .clk = 720,
    .lans = 2,
    .image_twidth = 2688,
    .image_theight = 1520,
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

struct tx_isp_mipi_bus sc5336_mipi_linear_sboot3 = {
    .mode = SENSOR_MIPI_OTHER_MODE,
    .clk = 720,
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

int sc5336_set_integration_time(int value);
int sc5336_set_analog_gain(int value);
struct tx_isp_sensor_attribute sc5336_attr={
	 .name = "sc5336",
    .chip_id = 0xce50,
    .cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
    .cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
    .cbus_device = 0x30,
    .sensor_ctrl.alloc_again = sc5336_alloc_again,
    .sensor_ctrl.alloc_dgain = sc5336_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
    .sensor_ctrl.alloc_again_short = sc5336_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

    .dgain = {0},
    .dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
    .attr = &sc5336_attr,
};

int sc5336_set_integration_time(int value)
{
	int ret = 0;

    value = value << 1;
    ret += actual_sensor_write(g_vinum,0x3e00, (unsigned char)((value >> 12) & 0xf));
    ret += actual_sensor_write(g_vinum,0x3e01, (unsigned char)((value >> 4) & 0xff));
    ret += actual_sensor_write(g_vinum,0x3e02, (unsigned char)((value & 0xf) << 4));
	if (ret < 0) {
		printf("sc5336_write error  %d\n" ,__LINE__ );
		return ret;
	}

	printf("sc5336_set_integration_time %d\n", value);
	return 0;
}

int sc5336_set_analog_gain(int value)
{
	  int ret = ISP_SUCCESS;

    ret += actual_sensor_write(g_vinum,0x3e07, (unsigned char)(value & 0xff));
    ret += actual_sensor_write(g_vinum,0x3e09, (unsigned char)((value &0xff00)>> 8));
	printf("sc5336_set_analog_gain %d\n", value);
    return ret;
}

static struct tx_isp_sensor_win_setting sc5336_win_sizes[] = {
    {
   .width          = 2880,
        .height         = 1620,
        .fps            = 20 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        .regs           = NULL,
    },
    {
        .width          = 2592,
        .height         = 1520,
        .fps            = 30 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        .regs           = NULL,
    },
    {
        .width          = 2688,
        .height         = 1520,
        .fps            = 30 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        .regs           = NULL,
    },
    {
        .width          = 1280,
        .height         = 720,
        /* .fps            = 60 << 16 | 1, */
        .fps            = 120 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        .regs           = NULL,
    },
};

static struct tx_isp_sensor_win_setting *wsize = &sc5336_win_sizes[0];

#define SENSOR_REG_DELAY    0xfffe
#define SENSOR_REG_END      0xffff
//不修改
static int sc5336_write_array(unsigned int vinum,struct regval_list *vals)
{
    uint32_t ret=0;
	uint32_t i = 1;
    while(vals->reg_num != SENSOR_REG_END)
    {
		if(vals->reg_num == SENSOR_REG_DELAY){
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

static int sc5336_attr_set(struct tx_isp_sensor_win_setting *wise)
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
	unsigned long rate;
	int ret;

	switch(default_boot){
	 case 0:
        wsize = &sc5336_win_sizes[0];
        sc5336_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        sc5336_attr.again.value = 0;
        sc5336_attr.again.max = 327680;
        sc5336_attr.again.min = 0;
        sc5336_attr.again.apply_delay = 2;

        sc5336_attr.integration_time.value = 1645;
        sc5336_attr.integration_time.max = 1650 - 5;
        sc5336_attr.integration_time.min = 2;
        sc5336_attr.integration_time.apply_delay = 2;

        sc5336_attr.total_width = 1600;
        sc5336_attr.total_height = 1650;

        sc5336_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
        sc5336_attr.hcg.base_gain = ;
        sc5336_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
        sc5336_attr.again_short.value = ;
        sc5336_attr.again_short.max = ;
        sc5336_attr.again_short.min = ;
        sc5336_attr.again_short.apply_delay = ;

        sc5336_attr.integration_time_short.value = ;
        sc5336_attr.integration_time_short.max = ;
        sc5336_attr.integration_time_short.min = ;
        sc5336_attr.integration_time_short.apply_delay = ;

        sc5336_attr.wdr_cache = wdr_line * sc5336_attr.total_width;

#ifdef SENSOR_HCG
        sc5336_attr.hcg_short.base_gain = ;
        sc5336_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

      //  memcpy((void *)(&(sc5336_attr.mipi)), (void *)(&sc5336_mipi_linear), sizeof(sc5336_attr.mipi));

        memcpy((void *)(&(sc5336_attr.mipi)), (void *)(&sc5336_mipi_linear_sboot0), sizeof(sc5336_attr.mipi));
        break;
    case 1:
        wsize = &sc5336_win_sizes[1];
        sc5336_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        sc5336_attr.again.value = 0;
        sc5336_attr.again.max = 387934;
        sc5336_attr.again.min = 0;
        sc5336_attr.again.apply_delay = 2;

        sc5336_attr.integration_time.value = 0x9c;
        sc5336_attr.integration_time.max = 1560 - 4;
        sc5336_attr.integration_time.min = 1;
        sc5336_attr.integration_time.apply_delay = 2;

        sc5336_attr.total_width = 750;
        sc5336_attr.total_height = 1560;

        sc5336_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
        sc5336_attr.hcg.base_gain = ;
        sc5336_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
        sc5336_attr.again_short.value = ;
        sc5336_attr.again_short.max = ;
        sc5336_attr.again_short.min = ;
        sc5336_attr.again_short.apply_delay = ;

        sc5336_attr.integration_time_short.value = ;
        sc5336_attr.integration_time_short.max = ;
        sc5336_attr.integration_time_short.min = ;
        sc5336_attr.integration_time_short.apply_delay = ;

        sc5336_attr.wdr_cache = wdr_line * sc5336_attr.total_width;

#ifdef SENSOR_HCG
        sc5336_attr.hcg_short.base_gain = ;
        sc5336_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

        memcpy((void *)(&(sc5336_attr.mipi)), (void *)(&sc5336_mipi_linear_sboot1), sizeof(sc5336_attr.mipi));
        break;
    case 2:
        wsize = &sc5336_win_sizes[2];
        sc5336_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        sc5336_attr.again.value = 0;
        sc5336_attr.again.max = 387934;
        sc5336_attr.again.min = 0;
        sc5336_attr.again.apply_delay = 2;

        sc5336_attr.integration_time.value = 0x9c;
        sc5336_attr.integration_time.max = 1560 - 4;
        sc5336_attr.integration_time.min = 1;
        sc5336_attr.integration_time.apply_delay = 2;

        sc5336_attr.total_width = 750;
        sc5336_attr.total_height = 1560;

        sc5336_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
        sc5336_attr.hcg.base_gain = ;
        sc5336_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
        sc5336_attr.again_short.value = ;
        sc5336_attr.again_short.max = ;
        sc5336_attr.again_short.min = ;
        sc5336_attr.again_short.apply_delay = ;

        sc5336_attr.integration_time_short.value = ;
        sc5336_attr.integration_time_short.max = ;
        sc5336_attr.integration_time_short.min = ;
        sc5336_attr.integration_time_short.apply_delay = ;

        sc5336_attr.wdr_cache = wdr_line * sc5336_attr.total_width;

#ifdef SENSOR_HCG
        sc5336_attr.hcg_short.base_gain = ;
        sc5336_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

        memcpy((void *)(&(sc5336_attr.mipi)), (void *)(&sc5336_mipi_linear_sboot2), sizeof(sc5336_attr.mipi));
        break;
    case 3:
        wsize = &sc5336_win_sizes[3];
        sc5336_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        sc5336_attr.again.value = 0;
        sc5336_attr.again.max = 387934;
        sc5336_attr.again.min = 0;
        sc5336_attr.again.apply_delay = 2;

        sc5336_attr.integration_time.value = 0x9c;
        /* sc5336_attr.integration_time.max = 1560 - 4; */
        sc5336_attr.integration_time.max = 780 - 4;
        sc5336_attr.integration_time.min = 1;
        sc5336_attr.integration_time.apply_delay = 2;

        sc5336_attr.total_width = 936;
        /* sc5336_attr.total_height = 1560; */
        sc5336_attr.total_height = 780;

        sc5336_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
        sc5336_attr.hcg.base_gain = ;
        sc5336_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
        sc5336_attr.again_short.value = ;
        sc5336_attr.again_short.max = ;
        sc5336_attr.again_short.min = ;
        sc5336_attr.again_short.apply_delay = ;

        sc5336_attr.integration_time_short.value = ;
        sc5336_attr.integration_time_short.max = ;
        sc5336_attr.integration_time_short.min = ;
        sc5336_attr.integration_time_short.apply_delay = ;

        sc5336_attr.wdr_cache = wdr_line * sc5336_attr.total_width;

#ifdef SENSOR_HCG
        sc5336_attr.hcg_short.base_gain = ;
        sc5336_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

        memcpy((void *)(&(sc5336_attr.mipi)), (void *)(&sc5336_mipi_linear_sboot3), sizeof(sc5336_attr.mipi));
        break;
    default:
        printf("Have no this Setting Source!!!\n");

	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		sc5336_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc5336_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		sc5336_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc5336_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		sc5336_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

    sc5336_attr_set(wsize);
	return 0;
}

static int sc5336_set_fps(int fps)
{
    unsigned int sclk = 0;
    unsigned int hts = 0;
    unsigned int vts = 0;
    unsigned char val = 0;
    unsigned int newformat = 0; //the format is 24.8
    unsigned int max_fps = 0;
    int ret = ISP_SUCCESS;

    switch (g_default_boot) {
    case 0:
        sclk = 900 * 1600 * 30;  /**< HTS * VTS * FPS */
        max_fps = 30;
        break;
    case 1:
        sclk = 750 * 1560 * 30;  /**< HTS * VTS * FPS */
        max_fps = 30;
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
    val = actual_sensor_read(g_vinum,0x320c);
    hts = val << 8;
    val = actual_sensor_read(g_vinum,0x320d);
    hts |= val;
    if (0 != ret) {
        printf("err: sc5336 read err\n");
        return ret;
    }

    vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

    actual_sensor_write(g_vinum,0x320f, (unsigned char) (vts & 0xff));
    actual_sensor_write(g_vinum,0x320e, (unsigned char) (vts >> 8));
    if (0 != ret) {
        printf("err: sc5336_write err\n");
        return ret;
    }

    videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
    /* Linear mode */
    sc5336_attr.total_height = vts;
    sc5336_attr.integration_time.max = vts - 4;
#else
    /* WDR mode */
    sc5336_attr.total_height = vts;
    sc5336_attr.integration_time.max = vts - xx;
    sc5336_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

    return ret;
}

static struct regval_list sc5336_stream_on_mipi[] = {
	{0x0100,0x01},
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list sc5336_stream_off_mipi[] = {
	{0x0100, 0x00},
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

void sc5336_stream_on()
{
	sc5336_write_array(g_vinum,sc5336_stream_on_mipi);
	return;
}

void sc5336_stream_off()
{
	sc5336_write_array(g_vinum,sc5336_stream_off_mipi);
	return;
}

static struct regval_list sc5336_init_regs_2560_1440_30fps_mipi[] = {
	{0x0103,0x01},
	{0x36e9,0x80},
	{0x37f9,0x80},
	{0x301f,0x1a},
	{0x320e,0x07},
	{0x320f,0x08},
	{0x3213,0x04},
	{0x3241,0x00},
	{0x3243,0x01},
	{0x3248,0x02},
	{0x3249,0x0b},
	{0x3253,0x10},
	{0x3258,0x0c},
	{0x3301,0x0a},
	{0x3305,0x00},
	{0x3306,0x58},
	{0x3308,0x08},
	{0x3309,0xb0},
	{0x330a,0x00},
	{0x330b,0xc8},
	{0x3314,0x14},
	{0x331f,0xa1},
	{0x3321,0x10},
	{0x3327,0x14},
	{0x3328,0x0b},
	{0x3329,0x0e},
	{0x3333,0x10},
	{0x3334,0x40},
	{0x3356,0x10},
	{0x3364,0x5e},
	{0x338f,0x80},
	{0x3390,0x09},
	{0x3391,0x0b},
	{0x3392,0x0f},
	{0x3393,0x10},
	{0x3394,0x16},
	{0x3395,0x98},
	{0x3396,0x08},
	{0x3397,0x09},
	{0x3398,0x0f},
	{0x3399,0x0a},
	{0x339a,0x18},
	{0x339b,0x60},
	{0x339c,0xff},
	{0x33ad,0x0c},
	{0x33ae,0x5c},
	{0x33af,0x52},
	{0x33b1,0xa0},
	{0x33b2,0x38},
	{0x33b3,0x18},
	{0x33f8,0x00},
	{0x33f9,0x60},
	{0x33fa,0x00},
	{0x33fb,0x80},
	{0x33fc,0x0b},
	{0x33fd,0x1f},
	{0x349f,0x03},
	{0x34a6,0x0b},
	{0x34a7,0x1f},
	{0x34a8,0x08},
	{0x34a9,0x08},
	{0x34aa,0x00},
	{0x34ab,0xd0},
	{0x34ac,0x00},
	{0x34ad,0xf0},
	{0x34f8,0x3f},
	{0x34f9,0x08},
	{0x3630,0xc0},
	{0x3631,0x83},
	{0x3632,0x54},
	{0x3633,0x33},
	{0x3638,0xcf},
	{0x363f,0xc0},
	{0x3641,0x38},
	{0x3670,0x56},
	{0x3674,0xc0},
	{0x3675,0xa0},
	{0x3676,0xa0},
	{0x3677,0x83},
	{0x3678,0x86},
	{0x3679,0x8a},
	{0x367c,0x08},
	{0x367d,0x0f},
	{0x367e,0x08},
	{0x367f,0x0f},
	{0x3696,0x23},
	{0x3697,0x33},
	{0x3698,0x34},
	{0x36a0,0x09},
	{0x36a1,0x0f},
	{0x36b0,0x85},
	{0x36b1,0x8a},
	{0x36b2,0x95},
	{0x36b3,0xa6},
	{0x36b4,0x09},
	{0x36b5,0x0b},
	{0x36b6,0x0f},
	{0x36ea,0x0c},
	{0x36eb,0x0c},
	{0x36ec,0x0c},
	{0x36ed,0xb6},
	{0x370f,0x01},
	{0x3721,0x6c},
	{0x3722,0x89},
	{0x3724,0x21},
	{0x3725,0xb4},
	{0x3727,0x14},
	{0x3771,0x89},
	{0x3772,0x89},
	{0x3773,0xc5},
	{0x377a,0x0b},
	{0x377b,0x1f},
	{0x37fa,0x0c},
	{0x37fb,0x24},
	{0x37fc,0x01},
	{0x37fd,0x36},
	{0x3900,0x0d},
	{0x3901,0x00},
	{0x3904,0x04},
	{0x3905,0x8c},
	{0x391d,0x04},
	{0x391f,0x49},
	{0x3926,0x21},
	{0x3933,0x80},
	{0x3934,0x0a},
	{0x3935,0x00},
	{0x3936,0xff},
	{0x3937,0x75},
	{0x3938,0x74},
	{0x393c,0x1e},
	{0x39dc,0x02},
	{0x3e00,0x00},
	{0x3e01,0x70},
	{0x3e02,0x00},
	{0x3e09,0x00},
	{0x440d,0x10},
	{0x440e,0x02},
	{0x450d,0x18},
	{0x4819,0x0b},
	{0x481b,0x06},
	{0x481d,0x17},
	{0x481f,0x05},
	{0x4821,0x0b},
	{0x4823,0x06},
	{0x4825,0x05},
	{0x4827,0x05},
	{0x4829,0x09},
	{0x5780,0x66},
	{0x5787,0x08},
	{0x5788,0x03},
	{0x5789,0x00},
	{0x578a,0x08},
	{0x578b,0x03},
	{0x578c,0x00},
	{0x578d,0x40},
	{0x5790,0x08},
	{0x5791,0x04},
	{0x5792,0x01},
	{0x5793,0x08},
	{0x5794,0x04},
	{0x5795,0x01},
	{0x5799,0x46},
	{0x57aa,0x2a},
	{0x5ae0,0xfe},
	{0x5ae1,0x40},
	{0x5ae2,0x38},
	{0x5ae3,0x30},
	{0x5ae4,0x0c},
	{0x5ae5,0x38},
	{0x5ae6,0x30},
	{0x5ae7,0x28},
	{0x5ae8,0x3f},
	{0x5ae9,0x34},
	{0x5aea,0x2c},
	{0x5aeb,0x3f},
	{0x5aec,0x34},
	{0x5aed,0x2c},
	{0x320c,0x09},//20fps
	{0x320d,0x06},
	{0x36e9,0x20},
	{0x37f9,0x20},
	{0x0100,0x01},
	{SENSOR_REG_END, 0x00},/* END MARKER */
};

void sc5336_to_large()
{
	sc5336_write_array(g_vinum,sc5336_init_regs_2560_1440_30fps_mipi);
	return;
}

void sc5336_set_deboot()
{
	g_default_boot = 4;
	sensor_attr_check(g_default_boot, 0);
	return;
}

static int sc5336_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor0(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("sc5336 init default boot:%d\n", g_default_boot);
	sc5336_attr.dgain.min = 1024;
	sc5336_attr.dgain.max = 4096;

	sc5336_attr.sensor_ctrl.set_integration_time = sc5336_set_integration_time;
	sc5336_attr.sensor_ctrl.set_analog_gain = sc5336_set_analog_gain;
	sc5336_attr.sensor_ctrl.set_fps = sc5336_set_fps;

    sensor_attr_check(g_default_boot, vi_interface);
	sensor_common->set_intt_common = sc5336_set_integration_time;
	sensor_common->set_again_common = sc5336_set_analog_gain;
	sensor_common->array_func = sc5336_write_array;
	sensor_common->small_to_large_common = sc5336_to_large;
	sensor_common->set_deboot_common = sc5336_set_deboot;
	sensor_common->sensor_stream_on = sc5336_stream_on;
	sensor_common->sensor_stream_off = sc5336_stream_off;
	sensor_common->set_hvflip_common = sc5336_set_hvflip;

    return &videoin;
}

