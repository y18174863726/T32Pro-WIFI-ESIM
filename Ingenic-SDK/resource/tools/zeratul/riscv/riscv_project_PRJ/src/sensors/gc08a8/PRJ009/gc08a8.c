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

static uint32_t g_default_boot = 1;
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
#ifdef SENSOR_AGAIN_TABLE
struct again_lut {
    unsigned int value;
    unsigned int gain;
};

struct again_lut gc08a8_again_lut[] = {
	{0x400,1024},
	{0x440,1088},
	{0x480,1152},
	{0x4C0,1216},
	{0x500,1280},
	{0x540,1344},
	{0x580,1408},
	{0x5C0,1472},
	{0x600,1536},
	{0x640,1600},
	{0x680,1664},
	{0x6C0,1728},
	{0x700,1792},
	{0x740,1856},
	{0x780,1920},
	{0x7C0,1984},
	{0x800,2048},
	{0x840,2112},
	{0x880,2176},
	{0x8C0,2240},
	{0x900,2304},
	{0x940,2368},
	{0x980,2432},
	{0x9C0,2496},
	{0xA00,2560},
	{0xA40,2624},
	{0xA80,2688},
	{0xAC0,2752},
	{0xB00,2816},
	{0xB40,2880},
	{0xB80,2944},
	{0xBC0,3008},
	{0xC00,3072},
	{0xC40,3136},
	{0xC80,3200},
	{0xCC0,3264},
	{0xD00,3328},
	{0xD40,3392},
	{0xD80,3456},
	{0xDC0,3520},
	{0xE00,3584},
	{0xE40,3648},
	{0xE80,3712},
	{0xEC0,3776},
	{0xF00,3840},
	{0xF40,3904},
	{0xF80,3968},
	{0xFC0,4032},
	{0x1000,4096},
	{0x1040,4160},
	{0x1080,4224},
	{0x10C0,4288},
	{0x1100,4352},
	{0x1140,4416},
	{0x1180,4480},
	{0x11C0,4544},
	{0x1200,4608},
	{0x1240,4672},
	{0x1280,4736},
	{0x12C0,4800},
	{0x1300,4864},
	{0x1340,4928},
	{0x1380,4992},
	{0x13C0,5056},
	{0x1400,5120},
	{0x1440,5184},
	{0x1480,5248},
	{0x14C0,5312},
	{0x1500,5376},
	{0x1540,5440},
	{0x1580,5504},
	{0x15C0,5568},
	{0x1600,5632},
	{0x1640,5696},
	{0x1680,5760},
	{0x16C0,5824},
	{0x1700,5888},
	{0x1740,5952},
	{0x1780,6016},
	{0x17C0,6080},
	{0x1800,6144},
	{0x1840,6208},
	{0x1880,6272},
	{0x18C0,6336},
	{0x1900,6400},
	{0x1940,6464},
	{0x1980,6528},
	{0x19C0,6592},
	{0x1A00,6656},
	{0x1A40,6720},
	{0x1A80,6784},
	{0x1AC0,6848},
	{0x1B00,6912},
	{0x1B40,6976},
	{0x1B80,7040},
	{0x1BC0,7104},
	{0x1C00,7168},
	{0x1C40,7232},
	{0x1C80,7296},
	{0x1CC0,7360},
	{0x1D00,7424},
	{0x1D40,7488},
	{0x1D80,7552},
	{0x1DC0,7616},
	{0x1E00,7680},
	{0x1E40,7744},
	{0x1E80,7808},
	{0x1EC0,7872},
	{0x1F00,7936},
	{0x1F40,8000},
	{0x1F80,8064},
	{0x1FC0,8128},
	{0x2000,8192},
	{0x2040,8256},
	{0x2080,8320},
	{0x20C0,8384},
	{0x2100,8448},
	{0x2140,8512},
	{0x2180,8576},
	{0x21C0,8640},
	{0x2200,8704},
	{0x2240,8768},
	{0x2280,8832},
	{0x22C0,8896},
	{0x2300,8960},
	{0x2340,9024},
	{0x2380,9088},
	{0x23C0,9152},
	{0x2400,9216},
	{0x2440,9280},
	{0x2480,9344},
	{0x24C0,9408},
	{0x2500,9472},
	{0x2540,9536},
	{0x2580,9600},
	{0x25C0,9664},
	{0x2600,9728},
	{0x2640,9792},
	{0x2680,9856},
	{0x26C0,9920},
	{0x2700,9984},
	{0x2740,10048},
	{0x2780,10112},
	{0x27C0,10176},
	{0x2800,10240},
	{0x2840,10304},
	{0x2880,10368},
	{0x28C0,10432},
	{0x2900,10496},
	{0x2940,10560},
	{0x2980,10624},
	{0x29C0,10688},
	{0x2A00,10752},
	{0x2A40,10816},
	{0x2A80,10880},
	{0x2AC0,10944},
	{0x2B00,11008},
	{0x2B40,11072},
	{0x2B80,11136},
	{0x2BC0,11200},
	{0x2C00,11264},
	{0x2C40,11328},
	{0x2C80,11392},
	{0x2CC0,11456},
	{0x2D00,11520},
	{0x2D40,11584},
	{0x2D80,11648},
	{0x2DC0,11712},
	{0x2E00,11776},
	{0x2E40,11840},
	{0x2E80,11904},
	{0x2EC0,11968},
	{0x2F00,12032},
	{0x2F40,12096},
	{0x2F80,12160},
	{0x2FC0,12224},
	{0x3000,12288},
	{0x3040,12352},
	{0x3080,12416},
	{0x30C0,12480},
	{0x3100,12544},
	{0x3140,12608},
	{0x3180,12672},
	{0x31C0,12736},
	{0x3200,12800},
	{0x3240,12864},
	{0x3280,12928},
	{0x32C0,12992},
	{0x3300,13056},
	{0x3340,13120},
	{0x3380,13184},
	{0x33C0,13248},
	{0x3400,13312},
	{0x3440,13376},
	{0x3480,13440},
	{0x34C0,13504},
	{0x3500,13568},
	{0x3540,13632},
	{0x3580,13696},
	{0x35C0,13760},
	{0x3600,13824},
	{0x3640,13888},
	{0x3680,13952},
	{0x36C0,14016},
	{0x3700,14080},
	{0x3740,14144},
	{0x3780,14208},
	{0x37C0,14272},
	{0x3800,14336},
	{0x3840,14400},
	{0x3880,14464},
	{0x38C0,14528},
	{0x3900,14592},
	{0x3940,14656},
	{0x3980,14720},
	{0x39C0,14784},
	{0x3A00,14848},
	{0x3A40,14912},
	{0x3A80,14976},
	{0x3AC0,15040},
	{0x3B00,15104},
	{0x3B40,15168},
	{0x3B80,15232},
	{0x3BC0,15296},
	{0x3C00,15360},
	{0x3C40,15424},
	{0x3C80,15488},
	{0x3CC0,15552},
	{0x3D00,15616},
	{0x3D40,15680},
	{0x3D80,15744},
	{0x3DC0,15808},
	{0x3E00,15872},
	{0x3E40,15936},
	{0x3E80,16000},
	{0x3EC0,16064},
	{0x3F00,16128},
	{0x3F40,16192},
	{0x3F80,16256},
	{0x3FC0,16320},
	{0x4000,16384},
};

#endif /* SENSOR_AGAIN_TABLE */

struct tx_isp_sensor_attribute gc08a8_attr;

unsigned int gc08a8_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
#ifndef SENSOR_TEST
#ifdef SENSOR_AGAIN_TABLE
    /* Analog gain table */
    struct again_lut *lut = gc08a8_again_lut;
    while (lut->gain <= gc08a8_attr.again.max) {
        if (isp_gain == 0) {
            *sensor_again = lut[0].value;
            return 0;
        } else if (isp_gain < lut->gain) {
            *sensor_again = (lut - 1)->value;
            return (lut - 1)->gain;
        } else {
            if ((lut->gain == gc08a8_attr.again.max) && (isp_gain >= lut->gain)) {
                *sensor_again = lut->value;
                return lut->gain;
            }
        }

        lut++;
    }

#else
    /* Non analog gain table */
    ...;
#endif  /* SENSOR_AGAIN_TABLE */
#endif /* SENSOR_TEST */

    return isp_gain;
}

unsigned int gc08a8_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
    return 0;
}

struct tx_isp_mipi_bus gc08a8_mipi_linear = {
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 1344,
	.lans = 2,
	.image_twidth = 3264,
	.image_theight = 2448,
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

struct tx_isp_dvp_bus gc08a8_dvp = {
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

struct tx_isp_sensor_attribute gc08a8_attr = {
    .name = "gc08a8",
    .chip_id = 0x5002,
    .cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
    .cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
    .cbus_device = 0x35,
    .sensor_ctrl.alloc_again = gc08a8_alloc_again,
    .sensor_ctrl.alloc_dgain = gc08a8_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
    .sensor_ctrl.alloc_again_short = gc08a8_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

    .dgain = {0},
    .dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
    .attr = &gc08a8_attr,
};

static struct tx_isp_sensor_win_setting gc08a8_win_sizes[] = {
	{
		.width          = 3264,
		.height         = 2160,
		.fps            = 30 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SRGGB10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		.regs           = NULL,//gc08a8_init_regs_3264_2448_30fps_mipi,
	},
	{
		.width          = 1920,
		.height         = 1080,
		.fps            = 30 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SRGGB10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		.regs           = NULL,//gc08a8_init_regs_1920_1080_30fps_mipi,
	},
	{
		.width          = 2560,
		.height         = 1440,
		.fps            = 30 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SRGGB10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		.regs           = NULL,//gc08a8_init_regs_2560_1440_30fps_mipi,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &gc08a8_win_sizes[0];

static struct regval_list gc08a8_stream_on_mipi[] = {
    {0x0100, 0x01},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list gc08a8_stream_off_mipi[] = {
    {0x0100, 0x00},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

//不修改
static int gc08a8_write_array(unsigned int vinum, void *regval_list)
{
    uint32_t ret=0;
	uint32_t i = 1;
	struct regval_list *vals = (struct regval_list *)regval_list;
#ifdef SENSOR_I2C_REG_8BIT
	while((uint8_t)vals->reg_num != SENSOR_REG_END)
	{
		if((uint8_t)vals->reg_num == SENSOR_REG_DELAY){
			printf("gc08a8 send reg_delay:%d\n",vals->value);
			riscv_mdelay((uint32_t)vals->value);
		}else{
			/* printf("REG_8BIT  {0x%04x, 0x%02x}\n", vals->reg_num, vals->value); */
			ret = actual_sensor_write(g_vinum, vals->reg_num, vals->value);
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
            printf("gc08a8 send reg_delay:%d\n",vals->value);
            riscv_mdelay((uint32_t)vals->value);
        }else{
            /* printf("REG_16BIT {0x%x, 0x%x}\n",vals->reg_num,vals->value); */ 
            ret = actual_sensor_write(g_vinum, vals->reg_num, vals->value );
            if(ret != 0){
                return -1;
            }
        }
        vals++;
    }
#endif
    return 0;
}

static int gc08a8_attr_set(struct tx_isp_sensor_win_setting *wise)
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
			wsize = &gc08a8_win_sizes[0];
			gc08a8_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
	
			gc08a8_attr.again.value = 65536;
			gc08a8_attr.again.max = 16384;
			gc08a8_attr.again.min = 1024;
			gc08a8_attr.again.apply_delay = 2;
	
			gc08a8_attr.integration_time.value = 0x5b8;
			gc08a8_attr.integration_time.max = 0x09f4 - 16;
			gc08a8_attr.integration_time.min = 2;
			gc08a8_attr.integration_time.apply_delay = 2;
	
			gc08a8_attr.total_width = 0x071c * 2;
			gc08a8_attr.total_height = 0x09f4;
	
			gc08a8_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;
	
#ifdef SENSOR_HCG
			gc08a8_attr.hcg.base_gain = ;
			gc08a8_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */
	
#ifdef SENSOR_WDR_2_FRAME
			gc08a8_attr.again_short.value = ;
			gc08a8_attr.again_short.max = ;
			gc08a8_attr.again_short.min = ;
			gc08a8_attr.again_short.apply_delay = ;
	
			gc08a8_attr.integration_time_short.value = ;
			gc08a8_attr.integration_time_short.max = ;
			gc08a8_attr.integration_time_short.min = ;
			gc08a8_attr.integration_time_short.apply_delay = ;
	
			gc08a8_attr.wdr_cache = wdr_line * gc08a8_attr.total_width;
	
#ifdef SENSOR_HCG
			gc08a8_attr.hcg_short.base_gain = ;
			gc08a8_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */
	
			memcpy((void *)(&(gc08a8_attr.mipi)), (void *)(&gc08a8_mipi_linear), sizeof(gc08a8_attr.mipi));
		case 1:
			wsize = &gc08a8_win_sizes[1];
			gc08a8_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
	
			gc08a8_attr.again.value = 65536;
			gc08a8_attr.again.max = 16384;
			gc08a8_attr.again.min = 1024;
			gc08a8_attr.again.apply_delay = 2;
	
			gc08a8_attr.integration_time.value = 0x5b8;
			gc08a8_attr.integration_time.max = 2552 - 16;
			gc08a8_attr.integration_time.min = 2;
			gc08a8_attr.integration_time.apply_delay = 2;
	
			gc08a8_attr.total_width = 0x071c * 2;
			gc08a8_attr.total_height = 2552;
	
			gc08a8_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;
	
#ifdef SENSOR_HCG
			gc08a8_attr.hcg.base_gain = ;
			gc08a8_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */
	
#ifdef SENSOR_WDR_2_FRAME
			gc08a8_attr.again_short.value = ;
			gc08a8_attr.again_short.max = ;
			gc08a8_attr.again_short.min = ;
			gc08a8_attr.again_short.apply_delay = ;
	
			gc08a8_attr.integration_time_short.value = ;
			gc08a8_attr.integration_time_short.max = ;
			gc08a8_attr.integration_time_short.min = ;
			gc08a8_attr.integration_time_short.apply_delay = ;
	
			gc08a8_attr.wdr_cache = wdr_line * gc08a8_attr.total_width;
	
#ifdef SENSOR_HCG
			gc08a8_attr.hcg_short.base_gain = ;
			gc08a8_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */
	
			memcpy((void *)(&(gc08a8_attr.mipi)), (void *)(&gc08a8_mipi_linear), sizeof(gc08a8_attr.mipi));
			gc08a8_attr.mipi.clk = 828;
			gc08a8_attr.mipi.image_twidth = 1920;
			gc08a8_attr.mipi.image_theight = 1080;
			break;
		case 2:
			wsize = &gc08a8_win_sizes[2];
			gc08a8_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;
	
			gc08a8_attr.again.value = 65536;
			gc08a8_attr.again.max = 16384;
			gc08a8_attr.again.min = 1024;
			gc08a8_attr.again.apply_delay = 2;
	
			gc08a8_attr.integration_time.value = 0x5b8;
			gc08a8_attr.integration_time.max = 0x09f4 - 16;
			gc08a8_attr.integration_time.min = 2;
			gc08a8_attr.integration_time.apply_delay = 2;
	
			gc08a8_attr.total_width = 0x071c * 2;
			gc08a8_attr.total_height = 0x09f4;
	
			gc08a8_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;
	
#ifdef SENSOR_HCG
			gc08a8_attr.hcg.base_gain = ;
			gc08a8_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */
	
#ifdef SENSOR_WDR_2_FRAME
			gc08a8_attr.again_short.value = ;
			gc08a8_attr.again_short.max = ;
			gc08a8_attr.again_short.min = ;
			gc08a8_attr.again_short.apply_delay = ;
	
			gc08a8_attr.integration_time_short.value = ;
			gc08a8_attr.integration_time_short.max = ;
			gc08a8_attr.integration_time_short.min = ;
			gc08a8_attr.integration_time_short.apply_delay = ;
	
			gc08a8_attr.wdr_cache = wdr_line * gc08a8_attr.total_width;
	
#ifdef SENSOR_HCG
			gc08a8_attr.hcg_short.base_gain = ;
			gc08a8_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */
	
			memcpy((void *)(&(gc08a8_attr.mipi)), (void *)(&gc08a8_mipi_linear), sizeof(gc08a8_attr.mipi));
			gc08a8_attr.mipi.image_twidth = 2560;
			gc08a8_attr.mipi.image_theight = 1440;
	default:
		printf("Have no this Setting Source!!!\n");
	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		gc08a8_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		gc08a8_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		gc08a8_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		gc08a8_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		gc08a8_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

    gc08a8_attr_set(wsize);
	return 0;
}

int gc08a8_set_integration_time(int value)
{
	int ret = 0;
    int it = value;
    /*set integration time*/
	ret += actual_sensor_write(g_vinum, 0x0202, (unsigned char)((it >> 8) & 0xff)); 
	ret += actual_sensor_write(g_vinum, 0x0203, (unsigned char)(it & 0xff));  
	if (ret < 0) {
		printf("gc08a8_write error  %d\n" ,__LINE__ );
		return ret;
	}
	
	return 0;
}

int gc08a8_set_analog_gain(int value)
{
	int ret = 0;
	int again = value;

    /*set sensor analog gain*/
	ret += actual_sensor_write(g_vinum, 0x0204, (unsigned char)((again >> 8) & 0xff));
	ret += actual_sensor_write(g_vinum, 0x0205, (unsigned char)(again & 0xff));
	if (ret < 0) {
		printf("gc08a8_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

static int gc08a8_set_fps(int fps)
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
    val = actual_sensor_read(g_vinum, 0x320c);
    hts = val << 8;
    val = actual_sensor_read(g_vinum, 0x320d);
    hts |= val;
    if (0 != ret) {
        printf("err: gc08a8 read err\n");
        return ret;
    }

    vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

    actual_sensor_write(g_vinum, 0x320f, (unsigned char) (vts & 0xff));
    actual_sensor_write(g_vinum, 0x320e, (unsigned char) (vts >> 8));
    if (0 != ret) {
        printf("err: gc08a8_write err\n");
        return ret;
    }

    videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
    /* Linear mode */
    gc08a8_attr.total_height = vts;
    gc08a8_attr.integration_time.max = vts - 4;
#else
    /* WDR mode */
    gc08a8_attr.total_height = vts;
    gc08a8_attr.integration_time.max = vts - xx;
    gc08a8_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

    return ret;
}

void gc08a8_stream_on()
{
	gc08a8_write_array(g_vinum, gc08a8_stream_on_mipi);
	return;
}

void gc08a8_stream_off()
{
	gc08a8_write_array(g_vinum, gc08a8_stream_off_mipi);
	return;
}

void gc08a8_to_large()
{
	/* gc08a8_write_array(g_vinum, gc08a8_init_regs_2560_1440_30fps_mipi); */
	return;
}

void gc08a8_set_deboot()
{
	g_default_boot = 1;
	sensor_attr_check(g_default_boot, g_vi_interface);
	return;
}

static int gc08a8_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor0(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	g_vi_interface = vi_interface;
	printf("gc08a8 init default boot:%d vi_interface:%d\n", g_default_boot, g_vi_interface);
	gc08a8_attr.dgain.min = 1024;
	gc08a8_attr.dgain.max = 4096;

	gc08a8_attr.sensor_ctrl.set_integration_time = gc08a8_set_integration_time;
	gc08a8_attr.sensor_ctrl.set_analog_gain = gc08a8_set_analog_gain;
	gc08a8_attr.sensor_ctrl.set_fps = gc08a8_set_fps;

    sensor_attr_check(g_default_boot, g_vi_interface);

    sensor_common->set_intt_common = gc08a8_set_integration_time;
    sensor_common->set_again_common = gc08a8_set_analog_gain;
    sensor_common->array_func = gc08a8_write_array;
	sensor_common->small_to_large_common = gc08a8_to_large;
	sensor_common->set_deboot_common = gc08a8_set_deboot;
	sensor_common->sensor_stream_on = gc08a8_stream_on;
	sensor_common->sensor_stream_off = gc08a8_stream_off;
	sensor_common->set_hvflip_common = gc08a8_set_hvflip;

    return &videoin;
}

