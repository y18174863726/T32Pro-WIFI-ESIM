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

static uint32_t g_default_boot = 0;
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
struct again_lut {
	unsigned int value;
	unsigned int gain;
};

struct again_lut sc431hai_again_lut[] = {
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

struct tx_isp_sensor_attribute sc431hai_attr;

unsigned int sc431hai_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
		struct again_lut *lut = sc431hai_again_lut;
    while (lut->gain <= sc431hai_attr.again.max) {
        if (isp_gain == 0) {
            *sensor_again = lut[0].value;
            return 0;
        } else if (isp_gain < lut->gain) {
            *sensor_again = (lut - 1)->value;
            return (lut - 1)->gain;
        } else {
            if ((lut->gain == sc431hai_attr.again.max) && (isp_gain >= lut->gain)) {
                *sensor_again = lut->value;
                return lut->gain;
            }
        }

        lut++;
    }

	return isp_gain;
}

unsigned int sc431hai_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus sc431hai_mipi_linear={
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

struct tx_isp_sensor_attribute sc431hai_attr={
	.name = "sc431hai",
	.chip_id = 0xcd2e,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x30,
	.sensor_ctrl.alloc_again = sc431hai_alloc_again,
	.sensor_ctrl.alloc_dgain = sc431hai_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = sc431hai_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
    .attr = &sc431hai_attr,
};

static struct tx_isp_sensor_win_setting sc431hai_win_sizes[] = {
   {
		.width          = 2560,
		.height         = 1440,
		.fps            = 30 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		.regs           = NULL,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &sc431hai_win_sizes[0];

static struct regval_list sc431hai_stream_on_mipi[] = {
	{0x0100, 0x01},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

static struct regval_list sc431hai_stream_off_mipi[] = {
	{0x0100, 0x00},
	{SENSOR_REG_END, 0x00}, /* END MARKER */
};

#define SENSOR_REG_DELAY    0xfffe
#define SENSOR_REG_END      0xffff
//不修改
static int sc431hai_write(unsigned int vinum, uint16_t reg, uint16_t val)
{
	return actual_sensor_write(vinum, reg, val);
}

static int sc431hai_read(unsigned int vinum, uint16_t reg, unsigned char *val)
{
	int ret = actual_sensor_read(vinum, reg);

	if (ret < 0)
		return ret;
	*val = ret & 0xff;
	return 0;
}

static int sc431hai_write_array(unsigned int vinum, void *regval_list)
{
	uint32_t ret=0;
	uint32_t i = 1;
	struct regval_list *vals = (struct regval_list *)regval_list;

    while(vals->reg_num != SENSOR_REG_END)
    {
		if(vals->reg_num == SENSOR_REG_DELAY){
            printf("send reg_delay:%d\n",vals->value);
            riscv_mdelay((uint32_t)vals->value);
        }else{
            //printf("send regnum[%d]:0x%x regval:0x%x\n",i++,vals->reg_num,vals->value);
            ret = sc431hai_write(g_vinum,vals->reg_num, vals->value );
            if(ret != 0){
                return -1;
            }
        }
        vals++;
    }
    return 0;
}

static int sc431hai_attr_set(struct tx_isp_sensor_win_setting *wise)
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
		wsize = &sc431hai_win_sizes[0];
		sc431hai_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		sc431hai_attr.again.value = 0;
		sc431hai_attr.again.max = 367015;
		sc431hai_attr.again.min = 0;
		sc431hai_attr.again.apply_delay = 2;

		sc431hai_attr.integration_time.value = 0xbad / 2;
		sc431hai_attr.integration_time.max = 1500 - 6;
		sc431hai_attr.integration_time.min = 2;
		sc431hai_attr.integration_time.apply_delay = 2;

		sc431hai_attr.total_width = 1400;
		sc431hai_attr.total_height = 1500;

		sc431hai_attr.expo_fs = 1;

#ifdef SENSOR_HCG
		sc431hai_attr.hcg.base_gain = ;
		sc431hai_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		sc431hai_attr.again_short.value = ;
		sc431hai_attr.again_short.max = ;
		sc431hai_attr.again_short.min = ;
		sc431hai_attr.again_short.apply_delay = ;

		sc431hai_attr.integration_time_short.value = ;
		sc431hai_attr.integration_time_short.max = ;
		sc431hai_attr.integration_time_short.min = ;
		sc431hai_attr.integration_time_short.apply_delay = ;

		sc431hai_attr.wdr_cache = wdr_line * sc431hai_attr.total_width;

#ifdef SENSOR_HCG
		sc431hai_attr.hcg_short.base_gain = ;
		sc431hai_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

		memcpy(&(sc431hai_attr.mipi), &sc431hai_mipi_linear, sizeof(sc431hai_mipi_linear));
		break;
	default:
		printf("Have no this Setting Source!!!\n");
	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		sc431hai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc431hai_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		sc431hai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc431hai_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		sc431hai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

    sc431hai_attr_set(wsize);
	return 0;
}

int sc431hai_set_integration_time(int value)
{
	int ret = 0;

	value = value << 1;
    ret += sc431hai_write(g_vinum, 0x3e00, (unsigned char)((value >> 12) & 0xf));
    ret += sc431hai_write(g_vinum,0x3e01, (unsigned char)((value >> 4) & 0xff));
    ret += sc431hai_write(g_vinum,0x3e02, (unsigned char)((value & 0xf) << 4));
	if (ret < 0) {
		printf("sc431hai_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

int sc431hai_set_analog_gain(int value)
{
	int ret = 0;
	ret += sc431hai_write(g_vinum, 0x3e08, (unsigned char)((value >> 8) & 0xff));
    ret += sc431hai_write(g_vinum, 0x3e09, (unsigned char)(value & 0xff));
	if (ret < 0) {
		printf("sc431hai_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

static int sc431hai_set_fps(int fps)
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
    sc431hai_read(g_vinum, 0x320c, &val);
    hts = val << 8;
    sc431hai_read(g_vinum, 0x320d, &val);
    hts |= val;
    if (0 != ret) {
        printf("err: sc431hai read err\n");
        return ret;
    }

    vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

    sc431hai_write(g_vinum, 0x320f, (unsigned char) (vts & 0xff));
    sc431hai_write(g_vinum, 0x320e, (unsigned char) (vts >> 8));
    if (0 != ret) {
        printf("err: sc431hai_write err\n");
        return ret;
    }

    videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
    /* Linear mode */
    sc431hai_attr.total_height = vts;
    sc431hai_attr.integration_time.max = vts - 4;
#else
    /* WDR mode */
    sc431hai_attr.total_height = vts;
    sc431hai_attr.integration_time.max = vts - xx;
    sc431hai_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

    return ret;
}

void sc431hai_stream_on()
{
	printf("sensor 0 stream on\n");
	sc431hai_write_array(g_vinum, sc431hai_stream_on_mipi);
	return;
}

void sc431hai_stream_off()
{
	printf("sensor 0 stream off\n");
	sc431hai_write_array(g_vinum, sc431hai_stream_off_mipi);
	return;
}

void sc431hai_to_large()
{
	/* sc431hai_write_array(g_vinum, sc431hai_init_regs_2880_1620_30fps_mipi); */
	return;
}

void sc431hai_set_deboot()
{
	g_default_boot = 1;
	sensor_attr_check(g_default_boot, g_vi_interface);
	return;
}

static int sc431hai_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
#ifdef SENSOR_MIR_FLIP
	struct tx_isp_video_in *video = g_ispcore->vin[vinum];
	int ret = ISP_SUCCESS;
	unsigned int mbus_code = wsize->mbus_code;
	unsigned char val = 0;

	par->drop_frame = 0;
	par->reset = 0;

	/* 2'b01:mirror,2'b10:filp */
	ret = sc431hai_read(vinum, 0x3221, &val);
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
	ret += sc431hai_write(vinum, 0x3221, val);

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
	g_vi_interface = vi_interface;
	printf("sc431hai init default boot:%d vi_interface:%d fps:0x%x(%dfps)\n", g_default_boot, g_vi_interface, sc431hai_win_sizes[g_default_boot].fps,
									(sc431hai_win_sizes[g_default_boot].fps>>16)/(sc431hai_win_sizes[g_default_boot].fps&0xffff));
	sc431hai_attr.dgain.max = 4096;
	sc431hai_attr.dgain.min = 1024;

	sc431hai_attr.sensor_ctrl.set_integration_time = sc431hai_set_integration_time;
	sc431hai_attr.sensor_ctrl.set_analog_gain = sc431hai_set_analog_gain;
	sc431hai_attr.sensor_ctrl.set_fps = sc431hai_set_fps;

    sensor_attr_check(default_boot, g_vi_interface);

    sensor_common->set_intt_common = sc431hai_set_integration_time;
    sensor_common->set_again_common = sc431hai_set_analog_gain;
    sensor_common->array_func = sc431hai_write_array;
	sensor_common->small_to_large_common = sc431hai_to_large;
	sensor_common->set_deboot_common = sc431hai_set_deboot;
	sensor_common->sensor_stream_on = sc431hai_stream_on;
	sensor_common->sensor_stream_off = sc431hai_stream_off;
	sensor_common->set_hvflip_common = sc431hai_set_hvflip;

    return &videoin;
}
