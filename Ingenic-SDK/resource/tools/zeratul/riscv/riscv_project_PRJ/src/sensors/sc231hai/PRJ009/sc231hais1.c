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
static int sc231hais1_write_array(unsigned int  vinum,unsigned int index, void *regval_list)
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
        sc231hais1_attr.again.max = 119347;
        sc231hais1_attr.again.min = 1024;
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
	actual_sensor_write(g_vinum, 0x100, 0x01);
	actual_sensor_write(g_vinum, 0xffff, 0x00);
	return;
}

void sensor1_stream_off()
{
	printf("sensor 1 stream off\n");
	actual_sensor_write(g_vinum, 0x100, 0x00);
	actual_sensor_write(g_vinum, 0xffff, 0x00);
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
