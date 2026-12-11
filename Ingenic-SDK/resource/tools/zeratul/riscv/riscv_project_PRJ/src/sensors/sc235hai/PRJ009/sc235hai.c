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
	unsigned int value;
	unsigned int gain;
};

struct again_lut sc235hai_again_lut[] = {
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
	{0x0032, 1601},
	{0x0033, 1632},
	{0x0034, 1664},
	{0x0035, 1696},
	{0x0036, 1729},
	{0x0037, 1760},
	{0x0038, 1792},
	{0x0039, 1824},
	{0x003a, 1857},
	{0x003b, 1888},
	{0x003c, 1920},
	{0x003d, 1952},
	{0x003e, 1985},
	{0x003f, 2016},
	{0x0120, 2048},
	{0x0121, 2113},
	{0x0122, 2176},
	{0x0123, 2241},
	{0x0124, 2304},
	{0x0125, 2369},
	{0x0126, 2432},
	{0x0127, 2497},
	{0x0128, 2560},
	{0x0129, 2625},
	{0x012a, 2688},
	{0x012b, 2753},
	{0x012c, 2816},
	{0x012d, 2881},
	{0x012e, 2944},
	{0x012f, 3009},
	{0x0130, 3072},
	{0x0131, 3137},
	{0x0132, 3200},
	{0x0133, 3265},
	{0x0134, 3328},
	{0x0135, 3393},
	{0x0136, 3456},
	{0x0137, 3521},
	{0x0138, 3584},
	{0x0139, 3649},
	{0x013a, 3712},
	{0x013b, 3777},
	{0x8020, 3789},
	{0x8021, 3908},
	{0x8022, 4025},
	{0x8023, 4144},
	{0x8024, 4263},
	{0x8025, 4381},
	{0x8026, 4499},
	{0x8027, 4617},
	{0x8028, 4736},
	{0x8029, 4855},
	{0x802a, 4973},
	{0x802b, 5091},
	{0x802c, 5210},
	{0x802d, 5328},
	{0x802e, 5447},
	{0x802f, 5564},
	{0x8030, 5683},
	{0x8031, 5802},
	{0x8032, 5920},
	{0x8033, 6039},
	{0x8034, 6157},
	{0x8035, 6275},
	{0x8036, 6394},
	{0x8037, 6512},
	{0x8038, 6630},
	{0x8039, 6749},
	{0x803a, 6867},
	{0x803b, 6986},
	{0x803c, 7105},
	{0x803d, 7222},
	{0x803e, 7341},
	{0x803f, 7459},
	{0x8120, 7578},
	{0x8121, 7814},
	{0x8122, 8052},
	{0x8123, 8288},
	{0x8124, 8525},
	{0x8125, 8761},
	{0x8126, 8999},
	{0x8127, 9235},
	{0x8128, 9472},
	{0x8129, 9709},
	{0x812a, 9946},
	{0x812b, 10183},
	{0x812c, 10419},
	{0x812d, 10656},
	{0x812e, 10893},
	{0x812f, 11130},
	{0x8130, 11366},
	{0x8131, 11603},
	{0x8132, 11841},
	{0x8133, 12077},
	{0x8134, 12314},
	{0x8135, 12550},
	{0x8136, 12788},
	{0x8137, 13024},
	{0x8138, 13261},
	{0x8139, 13497},
	{0x813a, 13735},
	{0x813b, 13971},
	{0x813c, 14208},
	{0x813d, 14445},
	{0x813e, 14682},
	{0x813f, 14919},
	{0x8320, 15155},
	{0x8321, 15629},
	{0x8322, 16102},
	{0x8323, 16576},
	{0x8324, 17050},
	{0x8325, 17524},
	{0x8326, 17997},
	{0x8327, 18471},
	{0x8328, 18944},
	{0x8329, 19418},
	{0x832a, 19891},
	{0x832b, 20365},
	{0x832c, 20838},
	{0x832d, 21312},
	{0x832e, 21786},
	{0x832f, 22260},
	{0x8330, 22733},
	{0x8331, 23207},
	{0x8332, 23680},
	{0x8333, 24154},
	{0x8334, 24627},
	{0x8335, 25101},
	{0x8336, 25574},
	{0x8337, 26049},
	{0x8338, 26522},
	{0x8339, 26996},
	{0x833a, 27469},
	{0x833b, 27943},
	{0x833c, 28416},
	{0x833d, 28890},
	{0x833e, 29363},
	{0x833f, 29837},
	{0x8720, 30310},
	{0x8721, 31258},
	{0x8722, 32205},
	{0x8723, 33152},
	{0x8724, 34099},
	{0x8725, 35047},
	{0x8726, 35994},
	{0x8727, 36941},
	{0x8728, 37888},
	{0x8729, 38835},
	{0x872a, 39782},
	{0x872b, 40730},
	{0x872c, 41677},
	{0x872d, 42624},
	{0x872e, 43571},
	{0x872f, 44518},
	{0x8730, 45466},
	{0x8731, 46413},
	{0x8732, 47360},
	{0x8733, 48307},
	{0x8734, 49254},
	{0x8735, 50202},
	{0x8736, 51149},
	{0x8737, 52096},
	{0x8738, 53043},
	{0x8739, 53990},
	{0x873a, 54938},
	{0x873b, 55885},
	{0x873c, 56832},
	{0x873d, 57779},
	{0x873e, 58726},
	{0x873f, 59674},
	{0x8f20, 60621},
	{0x8f21, 62515},
	{0x8f22, 64410},
	{0x8f23, 66304},
	{0x8f24, 68198},
	{0x8f25, 70093},
	{0x8f26, 71987},
	{0x8f27, 73882},
	{0x8f28, 75776},
	{0x8f29, 77670},
	{0x8f2a, 79565},
	{0x8f2b, 81460},
	{0x8f2c, 83353},
	{0x8f2d, 85248},
	{0x8f2e, 87142},
	{0x8f2f, 89036},
	{0x8f30, 90931},
	{0x8f31, 92825},
	{0x8f32, 94720},
	{0x8f33, 96614},
	{0x8f34, 98509},
	{0x8f35, 100403},
	{0x8f36, 102297},
	{0x8f37, 104192},
	{0x8f38, 106087},
	{0x8f39, 107981},
	{0x8f3a, 109876},
	{0x8f3b, 111770},
	{0x8f3c, 113664},
	{0x8f3d, 115559},
	{0x8f3e, 117453},
	{0x8f3f, 119347},
};

struct tx_isp_sensor_attribute sc235hai_attr;

unsigned int sc235hai_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
		struct again_lut *lut = sc235hai_again_lut;
    while (lut->gain <= sc235hai_attr.again.max) {
        if (isp_gain == 0) {
            *sensor_again = lut[0].value;
            return 0;
        } else if (isp_gain < lut->gain) {
            *sensor_again = (lut - 1)->value;
            return (lut - 1)->gain;
        } else {
            if ((lut->gain == sc235hai_attr.again.max) && (isp_gain >= lut->gain)) {
                *sensor_again = lut->value;
                return lut->gain;
            }
        }

        lut++;
    }

	return isp_gain;
}

unsigned int sc235hai_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus sc235hai_mipi_linear={
	 .mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 792,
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

int sc235hai_set_integration_time(int value);
int sc235hai_set_analog_gain(int value);
struct tx_isp_sensor_attribute sc235hai_attr={
 .name = "sc235hai",
	.chip_id = 0xcb6a,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x30,
	.sensor_ctrl.alloc_again = sc235hai_alloc_again,
	.sensor_ctrl.alloc_dgain = sc235hai_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = sc235hai_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
    .attr = &sc235hai_attr,
};

//不修改
static int sc235hai_write(unsigned int vinum, uint16_t reg, uint16_t val)
{
	return actual_sensor_write(vinum, reg, val);
}

static int sc235hai_read(unsigned int vinum, uint16_t reg, unsigned char *val)
{
	int ret = actual_sensor_read(vinum, reg);

	if (ret < 0)
		return ret;
	*val = ret & 0xff;
	return 0;
}



static struct tx_isp_sensor_win_setting sc235hai_win_sizes[] = {
   {
        .width          = 1920,
        .height         = 1080,
        .fps            = 15 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        .regs           = NULL,
    },
};

static struct tx_isp_sensor_win_setting *wsize = &sc235hai_win_sizes[0];

#define SENSOR_REG_DELAY    0xfffe
#define SENSOR_REG_END      0xffff
static int sc235hai_write_array(unsigned int vinum, void *regval_list)
{
    uint32_t ret=0;
	uint32_t i = 1;
	struct regval_list *vals = (struct regval_list *)regval_list;

    while((uint8_t)vals->reg_num != (uint8_t)SENSOR_REG_END)
    {
		if((uint8_t)vals->reg_num == (uint8_t)SENSOR_REG_DELAY){
            printf("send reg_delay:%d\n",vals->value);
            riscv_mdelay((uint32_t)vals->value);
        }else{
           // printf("send regnum[%d]:0x%x regval:0x%x\n",i++,vals->reg_num,vals->value);
            ret = sc235hai_write(g_vinum,vals->reg_num, vals->value );
            if(ret != 0){
                return -1;
            }
        }
        vals++;
    }
    return 0;
}



static int sc235hai_attr_set(struct tx_isp_sensor_win_setting *wise)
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

int sc235hai_set_integration_time(int value)
{
	int ret = 0;

	 value = value << 1;
    ret += sc235hai_write(g_vinum, 0x3e00, (unsigned char)((value >> 12) & 0xf));
    ret += sc235hai_write(g_vinum,0x3e01, (unsigned char)((value >> 4) & 0xff));
    ret += sc235hai_write(g_vinum,0x3e02, (unsigned char)((value & 0xf) << 4));
	if (ret < 0) {
		printf("sc235hai_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

int sc235hai_set_analog_gain(int value)
{
	int ret = 0;
	ret += sc235hai_write(g_vinum, 0x3e08, (unsigned char)((value >> 8) & 0xff));
	ret += sc235hai_write(g_vinum, 0x3e09, (unsigned char)(value & 0xff));
	if (ret < 0) {
		printf("sc235hai_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}


static int sensor_attr_check(int32_t default_boot, int32_t vi_interface)
{
	int sensor_gpio_func = DVP_PA_LOW_10BIT;
	unsigned long rate;
	int ret;

	switch(default_boot){
	 case 0:
			wsize = &sc235hai_win_sizes[0];
			sc235hai_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

			sc235hai_attr.again.value = 1024;
			sc235hai_attr.again.max = 119347;
			sc235hai_attr.again.min = 1024;
			sc235hai_attr.again.apply_delay = 2;

			sc235hai_attr.integration_time.value = 0x954;
			sc235hai_attr.integration_time.max = 4800 - 6;
			sc235hai_attr.integration_time.min = 2;
			sc235hai_attr.integration_time.apply_delay = 2;

			sc235hai_attr.total_width = 2200;
			sc235hai_attr.total_height = 4800;

			sc235hai_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
			sc235hai_attr.hcg.base_gain = 0;
			sc235hai_attr.hcg.apply_delay = 0;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
			sc235hai_attr.again_short.value = 1024;
			sc235hai_attr.again_short.max = 1024;
			sc235hai_attr.again_short.min = 1024;
			sc235hai_attr.again_short.apply_delay = 0;

			sc235hai_attr.integration_time_short.value = 0;
			sc235hai_attr.integration_time_short.max = 0;
			sc235hai_attr.integration_time_short.min = 0;
			sc235hai_attr.integration_time_short.apply_delay = 0;

			sc235hai_attr.wdr_cache = wdr_line * sc235hai_attr.total_width;

#ifdef SENSOR_HCG
			sc235hai_attr.hcg_short.base_gain = 0;
			sc235hai_attr.hcg_short.apply_delay = 0;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */
		memcpy(&(sc235hai_attr.mipi), &sc235hai_mipi_linear, sizeof(sc235hai_mipi_linear));
		break;
	default:
		printf("Have no this Setting Source!!!\n");
	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		sc235hai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc235hai_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		sc235hai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc235hai_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		sc235hai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

    sc235hai_attr_set(wsize);
	return 0;
}

static struct regval_list sc235hai_stream_on_mipi[] = {
	  {0x0100, 0x01},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list sc235hai_stream_off_mipi[] = {
    {0x0100, 0x00},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

void sc235hai_stream_on()
{
	printf("sensor 0 stream on\n");
	sc235hai_write_array(g_vinum, sc235hai_stream_on_mipi);
	return;
}

void sc235hai_stream_off()
{
	printf("sensor 0 stream off\n");
	sc235hai_write_array(g_vinum, sc235hai_stream_off_mipi);
	return;
}

void sc235hai_to_large()
{
	/* sc235hai_write_array(g_vinum, sc235hai_init_regs_2880_1620_30fps_mipi); */
	return;
}

static int sc235hai_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
#ifdef SENSOR_MIR_FLIP
	struct tx_isp_video_in *video = g_ispcore->vin[vinum];
	int ret = ISP_SUCCESS;
	unsigned int mbus_code = wsize->mbus_code;
	unsigned char val = 0;

	par->drop_frame = 0;
	par->reset = 0;

	/* 2'b01:mirror,2'b10:filp */
	ret = sc235hai_read(vinum, 0x3221, &val);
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
	ret += sc235hai_write(vinum, 0x3221, val);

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
	printf("sc235hai init default boot:%d fps:0x%x(%dfps)\n", g_default_boot, sc235hai_win_sizes[g_default_boot].fps, (sc235hai_win_sizes[g_default_boot].fps>>16)/(sc235hai_win_sizes[g_default_boot].fps&0xffff));

	sc235hai_attr.dgain.max = 4096;
	sc235hai_attr.dgain.min = 1024;

	sc235hai_attr.sensor_ctrl.set_integration_time = sc235hai_set_integration_time;
	sc235hai_attr.sensor_ctrl.set_analog_gain = sc235hai_set_analog_gain;

    sensor_attr_check(default_boot, vi_interface);

    sensor_common->set_intt_common = sc235hai_set_integration_time;
    sensor_common->set_again_common = sc235hai_set_analog_gain;
    sensor_common->array_func = sc235hai_write_array;
	sensor_common->small_to_large_common = sc235hai_to_large;
	sensor_common->sensor_stream_on = sc235hai_stream_on;
	sensor_common->sensor_stream_off = sc235hai_stream_off;
	sensor_common->set_hvflip_common = sc235hai_set_hvflip;

    return &videoin;
}
