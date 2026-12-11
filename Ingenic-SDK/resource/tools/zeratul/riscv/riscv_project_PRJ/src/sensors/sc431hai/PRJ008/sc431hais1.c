#include "riscv.h"
#include "sensor_common.h"
#include "riscv_sensor.h"
#include "tx-isp-common.h"
#include "tx-isp-core.h"

//#define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MIR_FLIP /**< 镜像翻转功能开关 */
static uint32_t g_default_boot = 0;
static uint32_t g_vinum = 1;

/*
 * the part of driver maybe modify about different sensor and different board.
 */
struct again_lut {
	unsigned int value;
	unsigned int gain;
};

struct again_lut sc431hais1_again_lut[] = {
     {0x0020, 0},
    {0x0021, 2886},
    {0x0022, 5776},
    {0x0023, 8494},
    {0x0024, 11136},
    {0x0025, 13706},
    {0x0026, 16288},
    {0x0027, 18724},
    {0x0028, 21098},
    {0x0029, 23414},
    {0x002a, 25747},
    {0x002b, 27953},
    {0x002c, 30109},
    {0x002d, 32217},
    {0x002e, 34345},
    {0x002f, 36362},
    {0x0030, 38336},
    {0x0031, 40270},
    {0x8020, 40824},
    {0x8021, 43726},
    {0x8022, 46542},
    {0x8023, 49276},
    {0x8024, 51988},
    {0x8025, 54571},
    {0x8026, 57085},
    {0x8027, 59535},
    {0x8028, 61922},
    {0x8029, 64251},
    {0x802a, 66524},
    {0x802b, 68743},
    {0x802c, 70956},
    {0x802d, 73075},
    {0x802e, 75147},
    {0x802f, 77175},
    {0x8030, 79160},
    {0x8031, 81105},
    {0x8032, 83010},
    {0x8033, 84878},
    {0x8034, 86747},
    {0x8035, 88543},
    {0x8036, 90306},
    {0x8037, 92036},
    {0x8038, 93735},
    {0x8039, 95404},
    {0x803a, 97045},
    {0x803b, 98657},
    {0x803c, 100275},
    {0x803d, 101833},
    {0x803e, 103366},
    {0x803f, 104875},
    {0x8120, 106360},
    {0x8121, 109262},
    {0x8122, 112107},
    {0x8123, 114840},
    {0x8124, 117497},
    {0x8125, 120080},
    {0x8126, 122621},
    {0x8127, 125071},
    {0x8128, 127458},
    {0x8129, 129787},
    {0x812a, 132083},
    {0x812b, 134302},
    {0x812c, 136470},
    {0x812d, 138589},
    {0x812e, 140683},
    {0x812f, 142711},
    {0x8130, 144696},
    {0x8131, 146641},
    {0x8132, 148566},
    {0x8133, 150433},
    {0x8134, 152264},
    {0x8135, 154061},
    {0x8136, 155842},
    {0x8137, 157572},
    {0x8138, 159271},
    {0x8139, 160940},
    {0x813a, 162597},
    {0x813b, 164209},
    {0x813c, 165794},
    {0x813d, 167353},
    {0x813e, 168902},
    {0x813f, 170411},
    {0x8320, 171896},
    {0x8321, 174813},
    {0x8322, 177628},
    {0x8323, 180376},
    {0x8324, 183033},
    {0x8325, 185630},
    {0x8326, 188145},
    {0x8327, 190607},
    {0x8328, 192994},
    {0x8329, 195335},
    {0x832a, 197607},
    {0x832b, 199838},
    {0x832c, 202006},
    {0x832d, 204136},
    {0x832e, 206209},
    {0x832f, 208247},
    {0x8330, 210232},
    {0x8331, 212187},
    {0x8332, 214092},
    {0x8333, 215969},
    {0x8334, 217800},
    {0x8335, 219606},
    {0x8336, 221369},
    {0x8337, 223108},
    {0x8338, 224807},
    {0x8339, 226485},
    {0x833a, 228125},
    {0x833b, 229745},
    {0x833c, 231330},
    {0x833d, 232897},
    {0x833e, 234431},
    {0x833f, 235947},
    {0x8720, 237432},
    {0x8721, 240342},
    {0x8722, 243164},
    {0x8723, 245905},
    {0x8724, 248569},
    {0x8725, 251159},
    {0x8726, 253681},
    {0x8727, 256136},
    {0x8728, 258530},
    {0x8729, 260865},
    {0x872a, 263143},
    {0x872b, 265368},
    {0x872c, 267542},
    {0x872d, 269666},
    {0x872e, 271744},
    {0x872f, 273778},
    {0x8730, 275768},
    {0x8731, 277718},
    {0x8732, 279628},
    {0x8733, 281500},
    {0x8734, 283336},
    {0x8735, 285137},
    {0x8736, 286905},
    {0x8737, 288640},
    {0x8738, 290343},
    {0x8739, 292017},
    {0x873a, 293661},
    {0x873b, 295277},
    {0x873c, 296866},
    {0x873d, 298429},
    {0x873e, 299967},
    {0x873f, 301479},
    {0x8f20, 302968},
    {0x8f21, 305878},
    {0x8f22, 308700},
    {0x8f23, 311441},
    {0x8f24, 314105},
    {0x8f25, 316695},
    {0x8f26, 319217},
    {0x8f27, 321672},
    {0x8f28, 324066},
    {0x8f29, 326401},
    {0x8f2a, 328679},
    {0x8f2b, 330904},
    {0x8f2c, 333078},
    {0x8f2d, 335202},
    {0x8f2e, 337280},
    {0x8f2f, 339314},
    {0x8f30, 341304},
    {0x8f31, 343254},
    {0x8f32, 345164},
    {0x8f33, 347036},
    {0x8f34, 348872},
    {0x8f35, 350673},
    {0x8f36, 352441},
    {0x8f37, 354176},
    {0x8f38, 355879},
    {0x8f39, 357553},
    {0x8f3a, 359197},
    {0x8f3b, 360813},
    {0x8f3c, 362402},
    {0x8f3d, 363965},
    {0x8f3e, 365503},
    {0x8f3f, 367015},
};

struct tx_isp_sensor_attribute sc431hais1_attr;

unsigned int sc431hais1_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
		struct again_lut *lut = sc431hais1_again_lut;
    while (lut->gain <= sc431hais1_attr.again.max) {
        if (isp_gain == 0) {
            *sensor_again = lut[0].value;
            return 0;
        } else if (isp_gain < lut->gain) {
            *sensor_again = (lut - 1)->value;
            return (lut - 1)->gain;
        } else {
            if ((lut->gain == sc431hais1_attr.again.max) && (isp_gain >= lut->gain)) {
                *sensor_again = lut->value;
                return lut->gain;
            }
        }

        lut++;
    }

	return isp_gain;
}

unsigned int sc431hais1_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus sc431hais1_mipi_linear={
	.mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 630,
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

int sc431hais1_set_integration_time(int value);
int sc431hais1_set_analog_gain(int value);
struct tx_isp_sensor_attribute sc431hais1_attr={
	.name = "sc431hais1",
	.chip_id = 0xcd2e,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x30,
	.sensor_ctrl.alloc_again = sc431hais1_alloc_again,
	.sensor_ctrl.alloc_dgain = sc431hais1_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = sc431hais1_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
    .attr = &sc431hais1_attr,
};

int sc431hais1_set_integration_time(int value)
{
	int ret = 0;

	 value = value << 1;
    ret += actual_sensor_write(g_vinum, 0x3e00, (unsigned char)((value >> 12) & 0xf));
    ret += actual_sensor_write(g_vinum,0x3e01, (unsigned char)((value >> 4) & 0xff));
    ret += actual_sensor_write(g_vinum,0x3e02, (unsigned char)((value & 0xf) << 4));
	if (ret < 0) {
		printf("sc431hais1_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

int sc431hais1_set_analog_gain(int value)
{
	int ret = 0;
	ret += actual_sensor_write(g_vinum, 0x3e08, (unsigned char)((value >> 8) & 0xff));
	ret += actual_sensor_write(g_vinum, 0x3e09, (unsigned char)(value & 0xff));
	if (ret < 0) {
		printf("sc431hais1_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

static struct tx_isp_sensor_win_setting sc431hais1_win_sizes[] = {
   {
		.width          = 2560,
		.height         = 1440,
		.fps            = 30 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		.regs           = NULL,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &sc431hais1_win_sizes[0];

#define SENSOR_REG_DELAY    0xfffe
#define SENSOR_REG_END      0xffff
//不修改
static int sc431hais1_write_array(unsigned int  vinum, struct regval_list *vals)
{
    uint32_t ret=0;
	uint32_t i = 1;
    while((uint8_t)vals->reg_num != (uint8_t)SENSOR_REG_END)
    {
		if((uint8_t)vals->reg_num == (uint8_t)SENSOR_REG_DELAY){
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

static int sc431hais1_attr_set(struct tx_isp_sensor_win_setting *wise)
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
		wsize = &sc431hais1_win_sizes[0];
		sc431hais1_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		sc431hais1_attr.again.value = 0;
		sc431hais1_attr.again.max = 367015;
		sc431hais1_attr.again.min = 0;
		sc431hais1_attr.again.apply_delay = 2;

		sc431hais1_attr.integration_time.value = 0xbad / 2;
		sc431hais1_attr.integration_time.max = 1500 - 6;
		sc431hais1_attr.integration_time.min = 2;
		sc431hais1_attr.integration_time.apply_delay = 2;

		sc431hais1_attr.total_width = 1400;
		sc431hais1_attr.total_height = 1500;

		sc431hais1_attr.expo_fs = 1;

#ifdef SENSOR_HCG
		sc431hais1_attr.hcg.base_gain = ;
		sc431hais1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		sc431hais1_attr.again_short.value = ;
		sc431hais1_attr.again_short.max = ;
		sc431hais1_attr.again_short.min = ;
		sc431hais1_attr.again_short.apply_delay = ;

		sc431hais1_attr.integration_time_short.value = ;
		sc431hais1_attr.integration_time_short.max = ;
		sc431hais1_attr.integration_time_short.min = ;
		sc431hais1_attr.integration_time_short.apply_delay = ;

		sc431hais1_attr.wdr_cache = wdr_line * sc431hais1_attr.total_width;

#ifdef SENSOR_HCG
		sc431hais1_attr.hcg_short.base_gain = ;
		sc431hais1_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy(&(sc431hais1_attr.mipi), &sc431hais1_mipi_linear, sizeof(sc431hais1_mipi_linear));
		break;
	default:
		printf("Have no this Setting Source!!!\n");
	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		sc431hais1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc431hais1_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		sc431hais1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc431hais1_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		sc431hais1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

    sc431hais1_attr_set(wsize);
	return 0;
}

static struct regval_list sc431hais1_stream_on_mipi[] = {
		{0x0100, 0x01},
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list sc431hais1_stream_off_mipi[] = {
{0x0100, 0x00},
	{ SENSOR_REG_END, 0x00 }, /* END MARKER */
};

void sc431hais1_stream_on()
{
	printf("sensor 0 stream on\n");
	sc431hais1_write_array(g_vinum, sc431hais1_stream_on_mipi);
	return;
}

void sc431hais1_stream_off()
{
	printf("sensor 0 stream off\n");
	sc431hais1_write_array(g_vinum, sc431hais1_stream_off_mipi);
	return;
}

void sc431hais1_to_large()
{
	/* sc431hais1_write_array(g_vinum, sc431hais1_init_regs_2880_1620_30fps_mipi); */
	return;
}

static int sc431hais1_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor1(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("sc431hais1 init default boot:%d fps:0x%x(%dfps)\n", g_default_boot, sc431hais1_win_sizes[g_default_boot].fps, (sc431hais1_win_sizes[g_default_boot].fps>>16)/(sc431hais1_win_sizes[g_default_boot].fps&0xffff));

	sc431hais1_attr.dgain.max = 4096;
	sc431hais1_attr.dgain.min = 1024;

	sc431hais1_attr.sensor_ctrl.set_integration_time = sc431hais1_set_integration_time;
	sc431hais1_attr.sensor_ctrl.set_analog_gain = sc431hais1_set_analog_gain;

    sensor_attr_check(default_boot, vi_interface);

    sensor_common->set_intt_common = sc431hais1_set_integration_time;
    sensor_common->set_again_common = sc431hais1_set_analog_gain;
    sensor_common->array_func = sc431hais1_write_array;
	sensor_common->small_to_large_common = sc431hais1_to_large;
	sensor_common->sensor_stream_on = sc431hais1_stream_on;
	sensor_common->sensor_stream_off = sc431hais1_stream_off;
	sensor_common->set_hvflip_common = sc431hais1_set_hvflip;

    return &videoin;
}
