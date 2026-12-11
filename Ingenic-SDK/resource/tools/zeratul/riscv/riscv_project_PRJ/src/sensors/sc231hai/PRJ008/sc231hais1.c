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
static uint32_t g_vinum = 1;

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

struct again_lut sc231hais1_again_lut[] = {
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
	{0x0032, 42226},
	{0x0033, 44083},
	{0x0034, 45904},
	{0x0035, 47691},
	{0x0036, 49500},
	{0x0037, 51221},
	{0x0038, 52911},
	{0x0039, 54571},
	{0x003a, 56255},
	{0x003b, 57858},
	{0x003c, 59434},
	{0x003d, 60984},
	{0x003e, 62559},
	{0x003f, 64059},
	{0x0120, 65536},
	{0x0121, 68468},
	{0x0122, 71268},
	{0x0123, 74030},
	{0x0124, 76672},
	{0x0125, 79283},
	{0x0126, 81784},
	{0x0127, 84260},
	{0x0128, 86634},
	{0x0129, 88987},
	{0x012a, 91247},
	{0x012b, 93489},
	{0x012c, 95645},
	{0x012d, 97787},
	{0x012e, 99848},
	{0x012f, 101898},
	{0x0130, 103872},
	{0x0131, 105837},
	{0x0132, 107732},
	{0x0133, 109619},
	{0x0134, 111440},
	{0x0135, 113255},
	{0x0136, 115008},
	{0x0137, 116757},
	{0x0138, 118447},
	{0x0139, 120134},
	{0x013a, 121765},
	{0x013b, 123394},
	{0x8020, 123701},
	{0x8021, 126620},
	{0x8022, 129427},
	{0x8023, 132176},
	{0x8024, 134848},
	{0x8025, 137425},
	{0x8026, 139954},
	{0x8027, 142397},
	{0x8028, 144799},
	{0x8029, 147141},
	{0x802a, 149407},
	{0x802b, 151639},
	{0x802c, 153819},
	{0x802d, 155933},
	{0x802e, 158017},
	{0x802f, 160040},
	{0x8030, 162037},
	{0x8031, 163993},
	{0x8032, 165893},
	{0x8033, 167771},
	{0x8034, 169613},
	{0x8035, 171404},
	{0x8036, 173177},
	{0x8037, 174902},
	{0x8038, 176612},
	{0x8039, 178291},
	{0x803a, 179926},
	{0x803b, 181547},
	{0x803c, 183142},
	{0x803d, 184696},
	{0x803e, 186238},
	{0x803f, 187743},
	{0x8120, 189237},
	{0x8121, 192143},
	{0x8122, 194975},
	{0x8123, 197712},
	{0x8124, 200373},
	{0x8125, 202961},
	{0x8126, 205490},
	{0x8127, 207944},
	{0x8128, 210335},
	{0x8129, 212667},
	{0x812a, 214953},
	{0x812b, 217175},
	{0x812c, 219346},
	{0x812d, 221469},
	{0x812e, 223553},
	{0x812f, 225585},
	{0x8130, 227573},
	{0x8131, 229520},
	{0x8132, 231437},
	{0x8133, 233307},
	{0x8134, 235141},
	{0x8135, 236940},
	{0x8136, 238713},
	{0x8137, 240446},
	{0x8138, 242148},
	{0x8139, 243819},
	{0x813a, 245469},
	{0x813b, 247083},
	{0x813c, 248671},
	{0x813d, 250232},
	{0x813e, 251774},
	{0x813f, 253286},
	{0x8320, 254773},
	{0x8321, 257685},
	{0x8322, 260505},
	{0x8323, 263248},
	{0x8324, 265909},
	{0x8325, 268502},
	{0x8326, 271021},
	{0x8327, 273480},
	{0x8328, 275871},
	{0x8329, 278208},
	{0x832a, 280484},
	{0x832b, 282711},
	{0x832c, 284882},
	{0x832d, 287009},
	{0x832e, 289085},
	{0x832f, 291121},
	{0x8330, 293109},
	{0x8331, 295061},
	{0x8332, 296969},
	{0x8333, 298843},
	{0x8334, 300677},
	{0x8335, 302480},
	{0x8336, 304245},
	{0x8337, 305982},
	{0x8338, 307684},
	{0x8339, 309359},
	{0x833a, 311002},
	{0x833b, 312620},
	{0x833c, 314207},
	{0x833d, 315771},
	{0x833e, 317307},
	{0x833f, 318822},
	{0x8720, 320309},
	{0x8721, 323218},
	{0x8722, 326041},
	{0x8723, 328782},
	{0x8724, 331445},
	{0x8725, 334036},
	{0x8726, 336557},
	{0x8727, 339013},
	{0x8728, 341407},
	{0x8729, 343741},
	{0x872a, 346020},
	{0x872b, 348245},
	{0x872c, 350418},
	{0x872d, 352543},
	{0x872e, 354621},
	{0x872f, 356654},
	{0x8730, 358645},
	{0x8731, 360594},
	{0x8732, 362505},
	{0x8733, 364377},
	{0x8734, 366213},
	{0x8735, 368014},
	{0x8736, 369781},
	{0x8737, 371516},
	{0x8738, 373220},
	{0x8739, 374893},
	{0x873a, 376538},
	{0x873b, 378154},
	{0x873c, 379743},
	{0x873d, 381306},
	{0x873e, 382843},
	{0x873f, 384356},
	{0x8f20, 385845},
	{0x8f21, 388754},
	{0x8f22, 391577},
	{0x8f23, 394318},
	{0x8f24, 396981},
	{0x8f25, 399572},
	{0x8f26, 402093},
	{0x8f27, 404549},
	{0x8f28, 406943},
	{0x8f29, 409277},
	{0x8f2a, 411556},
	{0x8f2b, 413781},
	{0x8f2c, 415954},
	{0x8f2d, 418079},
	{0x8f2e, 420157},
	{0x8f2f, 422190},
	{0x8f30, 424181},
	{0x8f31, 426130},
	{0x8f32, 428041},
	{0x8f33, 429913},
	{0x8f34, 431749},
	{0x8f35, 433550},
	{0x8f36, 435317},
	{0x8f37, 437052},
	{0x8f38, 438756},
	{0x8f39, 440429},
	{0x8f3a, 442074},
	{0x8f3b, 443690},
	{0x8f3c, 445279},
	{0x8f3d, 446842},
	{0x8f3e, 448379},
	{0x8f3f, 449892},
};

struct tx_isp_sensor_attribute sc231hais1_attr;

unsigned int sc231hais1_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
		struct again_lut *lut = sc231hais1_again_lut;
    while (lut->gain <= sc231hais1_attr.again.max) {
        if (isp_gain == 0) {
            *sensor_again = lut[0].value;
            return 0;
        } else if (isp_gain < lut->gain) {
            *sensor_again = (lut - 1)->value;
            return (lut - 1)->gain;
        } else {
            if ((lut->gain == sc231hais1_attr.again.max) && (isp_gain >= lut->gain)) {
                *sensor_again = lut->value;
                return lut->gain;
            }
        }

        lut++;
    }

	return isp_gain;
}

unsigned int sc231hais1_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus sc231hais1_mipi_linear={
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

struct tx_isp_sensor_attribute sc231hais1_attr={
 .name = "sc231hais1",
    .chip_id = 0xcb6a,
    .cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
    .cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
    .cbus_device = 0x30,
    .sensor_ctrl.alloc_again = sc231hais1_alloc_again,
    .sensor_ctrl.alloc_dgain = sc231hais1_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
    .sensor_ctrl.alloc_again_short = sc231hais1_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

    .dgain = {0},
    .dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
    .attr = &sc231hais1_attr,
};

static struct tx_isp_sensor_win_setting sc231hais1_win_sizes[] = {
   {
        .width          = 1920,
        .height         = 1080,
        .fps            = 30 << 16 | 1,
        .mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
        .colorspace     = TISP_COLORSPACE_SRGB,
        .regs           = NULL,
    },
};

static struct tx_isp_sensor_win_setting *wsize = &sc231hais1_win_sizes[0];

static struct regval_list sc231hais1_stream_on_mipi[] = {
	  {0x0100, 0x01},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list sc231hais1_stream_off_mipi[] = {
    {0x0100, 0x00},
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

//不修改
static int sc231hais1_write_array(unsigned int  vinum, void *regval_list)
{
    uint32_t ret=0;
	struct regval_list *vals = (struct regval_list *)regval_list;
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

static int sc231hais1_attr_set(struct tx_isp_sensor_win_setting *wise)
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
        wsize = &sc231hais1_win_sizes[0];
        sc231hais1_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

        sc231hais1_attr.again.value = 65536;
        sc231hais1_attr.again.max = 449892;
        sc231hais1_attr.again.min = 0;
        sc231hais1_attr.again.apply_delay = 2;

        sc231hais1_attr.integration_time.value = 1194;
        sc231hais1_attr.integration_time.max = 1200 - 6;
        sc231hais1_attr.integration_time.min = 2;
        sc231hais1_attr.integration_time.apply_delay = 2;

        sc231hais1_attr.total_width = 2200;
        sc231hais1_attr.total_height = 1200;

        sc231hais1_attr.expo_fs = TX_SENSOR_EXPO_FRAME_START;

#ifdef SENSOR_HCG
        sc231hais1_attr.hcg.base_gain = ;
        sc231hais1_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
        sc231hais1_attr.again_short.value = ;
        sc231hais1_attr.again_short.max = ;
        sc231hais1_attr.again_short.min = ;
        sc231hais1_attr.again_short.apply_delay = ;

        sc231hais1_attr.integration_time_short.value = ;
        sc231hais1_attr.integration_time_short.max = ;
        sc231hais1_attr.integration_time_short.min = ;
        sc231hais1_attr.integration_time_short.apply_delay = ;

        sc231hais1_attr.wdr_cache = wdr_line * sc231hais1_attr.total_width;

#ifdef SENSOR_HCG
        sc231hais1_attr.hcg_short.base_gain = ;
        sc231hais1_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */
		memcpy(&(sc231hais1_attr.mipi), &sc231hais1_mipi_linear, sizeof(sc231hais1_mipi_linear));
		break;
	default:
		printf("Have no this Setting Source!!!\n");
	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		sc231hais1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc231hais1_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		sc231hais1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc231hais1_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		sc231hais1_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

	sc231hais1_attr_set(wsize);
	return 0;
}

int sc231hais1_set_integration_time(int value)
{
	int ret = 0;

	value = value << 1;
	ret += actual_sensor_write(g_vinum, 0x3e00, (unsigned char)((value >> 12) & 0xf));
	ret += actual_sensor_write(g_vinum,0x3e01, (unsigned char)((value >> 4) & 0xff));
	ret += actual_sensor_write(g_vinum,0x3e02, (unsigned char)((value & 0xf) << 4));
	if (ret < 0) {
		printf("sc231hais1_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

int sc231hais1_set_analog_gain(int value)
{
	int ret = 0;
	ret += actual_sensor_write(g_vinum, 0x3e08, (unsigned char)((value >> 8) & 0xff));
	ret += actual_sensor_write(g_vinum, 0x3e09, (unsigned char)(value & 0xff));
	if (ret < 0) {
		printf("sc231hais1_write error  %d\n" ,__LINE__ );
		return ret;
	}

	return 0;
}

static int  sc231hais1_set_fps(int fps)
{
	printf("====>%s enter\n", __func__);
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
        sclk = 2200 * 1200 * 30;  /**< HTS * VTS * FPS */
        max_fps = 30;
        break;
    case 1:
        sclk = 1082 * 555 * 60;  /**< HTS * VTS * FPS */
        max_fps = 60;
        break;
    case 2:
        sclk = 1082 * 343 * 100;  /**< HTS * VTS * FPS */
        max_fps = 100;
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
        printf("err:  sc231hais1 read err\n");
        return ret;
    }

    vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);
    actual_sensor_write(g_vinum, 0x320f, (unsigned char)(vts& 0xff));
    actual_sensor_write(g_vinum, 0x320e, (unsigned char)(vts>> 8));
    if (0 != ret) {
        printf("err:  sc231hais1_write err\n");
        return ret;
    }

    videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
    /* Linear mode */
     sc231hais1_attr.total_height = vts;
     sc231hais1_attr.integration_time.max = vts - 6;
#else
    /* WDR mode */
     sc231hais1_attr.total_height = vts;
     sc231hais1_attr.integration_time.max = vts - xx;
     sc231hais1_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

    return ret;
}

void sensor1_stream_on()
{
	printf("sensor 1 stream on\n");
	sc231hais1_write_array(g_vinum, sc231hais1_stream_on_mipi);
	return;
}

void sensor1_stream_off()
{
	printf("sensor 1 stream off\n");
	sc231hais1_write_array(g_vinum, sc231hais1_stream_off_mipi);
	return;
}

void sc231hais1_to_large()
{
	/* sc231hais1_write_array(0, g_sensor1_i2c_index, sc231hais1_init_regs_2880_1620_30fps_mipi); */
	return;
}

void sc231hais1_set_deboot()
{
	g_default_boot = 1;
	sensor_attr_check(g_default_boot, g_vi_interface);
	return;
}

static int sc231hais1_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor1(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	g_vi_interface = vi_interface;
	printf(" sc231hais1 init default boot:%d vi_interface:%d fps:0x%x(%dfps)\n", g_default_boot, g_vi_interface, sc231hais1_win_sizes[g_default_boot].fps,
		   (sc231hais1_win_sizes[g_default_boot].fps>>16)/( sc231hais1_win_sizes[g_default_boot].fps&0xffff));
	sc231hais1_attr.dgain.min = 1024;
	sc231hais1_attr.dgain.max = 4096;

	sc231hais1_attr.sensor_ctrl.set_integration_time =  sc231hais1_set_integration_time;
	sc231hais1_attr.sensor_ctrl.set_analog_gain =  sc231hais1_set_analog_gain;
	sc231hais1_attr.sensor_ctrl.set_fps =  sc231hais1_set_fps;

	sensor_attr_check(g_default_boot, g_vi_interface);

	sensor_common->set_intt_common =  sc231hais1_set_integration_time;
	sensor_common->set_again_common =  sc231hais1_set_analog_gain;
	sensor_common->array_func =  sc231hais1_write_array;
	sensor_common->small_to_large_common =  sc231hais1_to_large;
	sensor_common->set_deboot_common = sc231hais1_set_deboot;
	sensor_common->sensor_stream_on = sensor1_stream_on;
	sensor_common->sensor_stream_off = sensor1_stream_off;
	sensor_common->set_hvflip_common = sc231hais1_set_hvflip;

	return &videoin;
}
