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
	{0x400,0},
	{0x440,5732},
	{0x480,11136},
	{0x4C0,16248},
	{0x500,21098},
	{0x540,25711},
	{0x580,30109},
	{0x5C0,34312},
	{0x600,38336},
	{0x640,42196},
	{0x680,45904},
	{0x6C0,49472},
	{0x700,52911},
	{0x740,56229},
	{0x780,59434},
	{0x7C0,62534},
	{0x800,65536},
	{0x840,68445},
	{0x880,71268},
	{0x8C0,74009},
	{0x900,76672},
	{0x940,79263},
	{0x980,81784},
	{0x9C0,84240},
	{0xA00,86634},
	{0xA40,88969},
	{0xA80,91247},
	{0xAC0,93472},
	{0xB00,95645},
	{0xB40,97770},
	{0xB80,99848},
	{0xBC0,101882},
	{0xC00,103872},
	{0xC40,105822},
	{0xC80,107732},
	{0xCC0,109604},
	{0xD00,111440},
	{0xD40,113241},
	{0xD80,115008},
	{0xDC0,116743},
	{0xE00,118447},
	{0xE40,120120},
	{0xE80,121765},
	{0xEC0,123381},
	{0xF00,124970},
	{0xF40,126533},
	{0xF80,128070},
	{0xFC0,129583},
	{0x1000,131072},
	{0x1040,132538},
	{0x1080,133981},
	{0x10C0,135403},
	{0x1100,136804},
	{0x1140,138184},
	{0x1180,139545},
	{0x11C0,140886},
	{0x1200,142208},
	{0x1240,143512},
	{0x1280,144799},
	{0x12C0,146068},
	{0x1300,147320},
	{0x1340,148556},
	{0x1380,149776},
	{0x13C0,150981},
	{0x1400,152170},
	{0x1440,153344},
	{0x1480,154505},
	{0x14C0,155651},
	{0x1500,156783},
	{0x1540,157902},
	{0x1580,159008},
	{0x15C0,160101},
	{0x1600,161181},
	{0x1640,162250},
	{0x1680,163306},
	{0x16C0,164351},
	{0x1700,165384},
	{0x1740,166406},
	{0x1780,167418},
	{0x17C0,168418},
	{0x1800,169408},
	{0x1840,170388},
	{0x1880,171358},
	{0x18C0,172318},
	{0x1900,173268},
	{0x1940,174209},
	{0x1980,175140},
	{0x19C0,176062},
	{0x1A00,176976},
	{0x1A40,177881},
	{0x1A80,178777},
	{0x1AC0,179665},
	{0x1B00,180544},
	{0x1B40,181416},
	{0x1B80,182279},
	{0x1BC0,183135},
	{0x1C00,183983},
	{0x1C40,184823},
	{0x1C80,185656},
	{0x1CC0,186482},
	{0x1D00,187301},
	{0x1D40,188112},
	{0x1D80,188917},
	{0x1DC0,189715},
	{0x1E00,190506},
	{0x1E40,191291},
	{0x1E80,192069},
	{0x1EC0,192841},
	{0x1F00,193606},
	{0x1F40,194366},
	{0x1F80,195119},
	{0x1FC0,195866},
	{0x2000,196608},
	{0x2040,197344},
	{0x2080,198074},
	{0x20C0,198798},
	{0x2100,199517},
	{0x2140,200231},
	{0x2180,200939},
	{0x21C0,201642},
	{0x2200,202340},
	{0x2240,203033},
	{0x2280,203720},
	{0x22C0,204403},
	{0x2300,205081},
	{0x2340,205754},
	{0x2380,206422},
	{0x23C0,207085},
	{0x2400,207744},
	{0x2440,208399},
	{0x2480,209048},
	{0x24C0,209694},
	{0x2500,210335},
	{0x2540,210971},
	{0x2580,211604},
	{0x25C0,212232},
	{0x2600,212856},
	{0x2640,213476},
	{0x2680,214092},
	{0x26C0,214704},
	{0x2700,215312},
	{0x2740,215916},
	{0x2780,216517},
	{0x27C0,217113},
	{0x2800,217706},
	{0x2840,218295},
	{0x2880,218880},
	{0x28C0,219462},
	{0x2900,220041},
	{0x2940,220615},
	{0x2980,221187},
	{0x29C0,221754},
	{0x2A00,222319},
	{0x2A40,222880},
	{0x2A80,223438},
	{0x2AC0,223992},
	{0x2B00,224544},
	{0x2B40,225092},
	{0x2B80,225637},
	{0x2BC0,226179},
	{0x2C00,226717},
	{0x2C40,227253},
	{0x2C80,227786},
	{0x2CC0,228315},
	{0x2D00,228842},
	{0x2D40,229366},
	{0x2D80,229887},
	{0x2DC0,230405},
	{0x2E00,230920},
	{0x2E40,231433},
	{0x2E80,231942},
	{0x2EC0,232449},
	{0x2F00,232954},
	{0x2F40,233455},
	{0x2F80,233954},
	{0x2FC0,234450},
	{0x3000,234944},
	{0x3040,235435},
	{0x3080,235924},
	{0x30C0,236410},
	{0x3100,236894},
	{0x3140,237375},
	{0x3180,237854},
	{0x31C0,238330},
	{0x3200,238804},
	{0x3240,239275},
	{0x3280,239745},
	{0x32C0,240211},
	{0x3300,240676},
	{0x3340,241138},
	{0x3380,241598},
	{0x33C0,242056},
	{0x3400,242512},
	{0x3440,242965},
	{0x3480,243417},
	{0x34C0,243866},
	{0x3500,244313},
	{0x3540,244758},
	{0x3580,245201},
	{0x35C0,245642},
	{0x3600,246080},
	{0x3640,246517},
	{0x3680,246952},
	{0x36C0,247384},
	{0x3700,247815},
	{0x3740,248244},
	{0x3780,248671},
	{0x37C0,249096},
	{0x3800,249519},
	{0x3840,249940},
	{0x3880,250359},
	{0x38C0,250777},
	{0x3900,251192},
	{0x3940,251606},
	{0x3980,252018},
	{0x39C0,252428},
	{0x3A00,252837},
	{0x3A40,253243},
	{0x3A80,253648},
	{0x3AC0,254051},
	{0x3B00,254453},
	{0x3B40,254853},
	{0x3B80,255251},
	{0x3BC0,255647},
	{0x3C00,256042},
	{0x3C40,256435},
	{0x3C80,256827},
	{0x3CC0,257217},
	{0x3D00,257605},
	{0x3D40,257992},
	{0x3D80,258377},
	{0x3DC0,258760},
	{0x3E00,259142},
	{0x3E40,259523},
	{0x3E80,259902},
	{0x3EC0,260279},
	{0x3F00,260655},
	{0x3F40,261029},
	{0x3F80,261402},
	{0x3FC0,261774},
	{0x4000,262144},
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
			gc08a8_attr.again.max = 262144;
			gc08a8_attr.again.min = 0;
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
			gc08a8_attr.again.max = 262144;
			gc08a8_attr.again.min = 0;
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
			gc08a8_attr.again.max = 262144;
			gc08a8_attr.again.min = 0;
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

