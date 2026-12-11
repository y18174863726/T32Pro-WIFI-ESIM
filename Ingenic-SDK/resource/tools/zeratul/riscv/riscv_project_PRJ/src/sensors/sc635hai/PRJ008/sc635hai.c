#include "riscv.h"
#include "sensor_common.h"
#include "tx-isp-common.h"
#include "tx-isp-core.h"
#include "riscv_sensor.h"
//#define SENSOR_WDR_2_FRAME    /**< WDR两帧融合 */
#define SENSOR_OUTPUT_MIN_FPS 1
#define SENSOR_MIR_FLIP /**< 镜像翻转功能开关 */
uint32_t g_default_boot = 1;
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

struct again_lut sc635hai_again_lut[] = {
	{0x20, 0},
	{0x21, 2886},
	{0x22, 5776},
	{0x23, 8494},
	{0x24, 11136},
	{0x25, 13706},
	{0x26, 16287},
	{0x27, 18723},
	{0x28, 21097},
	{0x29, 23413},
	{0x2a, 25746},
	{0x2b, 27952},
	{0x2c, 30108},
	{0x2d, 32216},
	{0x2e, 34344},
	{0x2f, 36361},
	{0x30, 38335},
	{0x31, 40269},
	{0x32, 42225},
	{0x33, 44082},
	{0x34, 45903},
	{0x35, 47689},
	{0x36, 49499},
	{0x37, 51220},
	{0x38, 52910},
	{0x39, 54570},
	{0x3a, 56253},
	{0x3b, 57856},
	{0x3c, 59433},
	{0x3d, 60983},
	{0x3e, 62557},
	{0x3f, 64058},
	{0x120, 65535},
	{0x121, 68467},
	{0x122, 71266},
	{0x123, 74029},
	{0x124, 76671},
	{0x125, 79281},
	{0x126, 81782},
	{0x127, 84258},
	{0x128, 86632},
	{0x129, 88985},
	{0x12a, 91245},
	{0x8020, 92497},
	{0x8021, 95402},
	{0x8022, 98221},
	{0x8023, 100958},
	{0x8024, 103649},
	{0x8025, 106235},
	{0x8026, 108753},
	{0x8027, 111205},
	{0x8028, 113595},
	{0x8029, 115926},
	{0x802a, 118201},
	{0x802b, 120423},
	{0x802c, 122619},
	{0x802d, 124740},
	{0x802e, 126815},
	{0x802f, 128845},
	{0x8030, 130833},
	{0x8031, 132779},
	{0x8032, 134687},
	{0x8033, 136556},
	{0x8034, 138412},
	{0x8035, 140210},
	{0x8036, 141974},
	{0x8037, 143706},
	{0x8038, 145407},
	{0x8039, 147078},
	{0x803a, 148720},
	{0x803b, 150334},
	{0x803c, 151940},
	{0x803d, 153500},
	{0x803e, 155035},
	{0x803f, 156546},
	{0x8120, 158032},
	{0x8121, 160937},
	{0x8122, 163773},
	{0x8123, 166509},
	{0x8124, 169168},
	{0x8125, 171755},
	{0x8126, 174288},
	{0x8127, 176740},
	{0x8128, 179130},
	{0x8129, 181461},
	{0x812a, 183750},
	{0x812b, 185971},
	{0x812c, 188141},
	{0x812d, 190263},
	{0x812e, 192350},
	{0x812f, 194380},
	{0x8130, 196368},
	{0x8131, 198314},
	{0x8132, 200233},
	{0x8133, 202103},
	{0x8134, 203936},
	{0x8135, 205734},
	{0x8136, 207509},
	{0x8137, 209241},
	{0x8138, 210942},
	{0x8139, 212613},
	{0x813a, 214265},
	{0x813b, 215879},
	{0x813c, 217465},
	{0x813d, 219026},
	{0x813e, 220570},
	{0x813f, 222081},
	{0x8320, 223567},
	{0x8321, 226481},
	{0x8322, 229299},
	{0x8323, 232044},
	{0x8324, 234703},
	{0x8325, 237298},
	{0x8326, 239815},
	{0x8327, 242275},
	{0x8328, 244665},
	{0x8329, 247003},
	{0x832a, 249278},
	{0x832b, 251506},
	{0x832c, 253676},
	{0x832d, 255804},
	{0x832e, 257879},
	{0x832f, 259915},
	{0x8330, 261903},
	{0x8331, 263855},
	{0x8332, 265762},
	{0x8333, 267638},
	{0x8334, 269471},
	{0x8335, 271274},
	{0x8336, 273039},
	{0x8337, 274776},
	{0x8338, 276477},
	{0x8339, 278153},
	{0x833a, 279795},
	{0x833b, 281414},
	{0x833c, 283000},
	{0x833d, 284566},
	{0x833e, 286101},
	{0x833f, 287616},
	{0x8720, 289102},
	{0x8721, 292012},
	{0x8722, 294834},
	{0x8723, 297575},
	{0x8724, 300238},
	{0x8725, 302829},
	{0x8726, 305350},
	{0x8727, 307806},
	{0x8728, 310200},
	{0x8729, 312534},
	{0x872a, 314813},
	{0x872b, 317038},
	{0x872c, 319211},
	{0x872d, 321336},
	{0x872e, 323414},
	{0x872f, 325447},
	{0x8730, 327438},
	{0x8731, 329387},
	{0x8732, 331297},
	{0x8733, 333170},
	{0x8734, 335006},
	{0x8735, 336807},
	{0x8736, 338574},
	{0x8737, 340309},
	{0x8738, 342012},
	{0x8739, 343686},
	{0x873a, 345330},
	{0x873b, 346946},
	{0x873c, 348535},
	{0x873d, 350098},
	{0x873e, 351636},
	{0x873f, 353148},
	{0x8f20, 354637},
	{0x8f21, 357547},
	{0x8f22, 360369},
	{0x8f23, 363110},
	{0x8f24, 365773},
	{0x8f25, 368364},
	{0x8f26, 370885},
	{0x8f27, 373341},
	{0x8f28, 375735},
	{0x8f29, 378069},
	{0x8f2a, 380348},
	{0x8f2b, 382573},
	{0x8f2c, 384746},
	{0x8f2d, 386871},
	{0x8f2e, 388949},
	{0x8f2f, 390982},
	{0x8f30, 392973},
	{0x8f31, 394922},
	{0x8f32, 396832},
	{0x8f33, 398705},
	{0x8f34, 400541},
	{0x8f35, 402342},
	{0x8f36, 404109},
	{0x8f37, 405844},
	{0x8f38, 407547},
	{0x8f39, 409221},
	{0x8f3a, 410865},
	{0x8f3b, 412481},
	{0x8f3c, 414070},
	{0x8f3d, 415633},
	{0x8f3e, 417171},
	{0x8f3f, 418683},
};


struct tx_isp_sensor_attribute sc635hai_attr;
unsigned int sc635hai_alloc_again(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again)
{
	struct again_lut *lut = sc635hai_again_lut;
    while (lut->gain <= sc635hai_attr.again.max) {
        if (isp_gain == 0) {
            *sensor_again = lut[0].value;
            return 0;
        } else if (isp_gain < lut->gain) {
            *sensor_again = (lut - 1)->value;
            return (lut - 1)->gain;
        } else {
            if ((lut->gain == sc635hai_attr.again.max) && (isp_gain >= lut->gain)) {
                *sensor_again = lut->value;
                return lut->gain;
            }
        }

        lut++;
    }

	return isp_gain;
}

unsigned int sc635hai_alloc_dgain(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain)
{
	return 0;
}

struct tx_isp_mipi_bus sc635hai_mipi_linear_sboot0 = {
   .mode = SENSOR_MIPI_OTHER_MODE,
	.clk = 1080,
	.lans = 2,
	.image_twidth = 3200,
	.image_theight = 1800,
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

int sc635hai_set_integration_time(int value);
int sc635hai_set_analog_gain(int value);
struct tx_isp_sensor_attribute sc635hai_attr={
		.name = "sc635hai",
	.chip_id = 0xce7c,
	.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C,
	.cbus_mask = TISP_SBUS_MASK_SAMPLE_8BITS | TISP_SBUS_MASK_ADDR_16BITS,
	.cbus_device = 0x30,
	.sensor_ctrl.alloc_again = sc635hai_alloc_again,
	.sensor_ctrl.alloc_dgain = sc635hai_alloc_dgain,
#ifdef SENSOR_WDR_2_FRAME
	.sensor_ctrl.alloc_again_short = sc635hai_alloc_again_short,
#endif /* SENSOR_WDR_2_FRAME */

	.dgain = {0},
	.dgain_short = {0},
};

static struct tx_isp_video_in videoin = {
    .attr = &sc635hai_attr,
};

int sc635hai_set_integration_time(int value)
{
     int ret = ISP_SUCCESS;

	printf("sc635hai_set_integration_time %d\n", value);
	return 0;
}

int sc635hai_set_analog_gain(int value)
{
	  int ret = ISP_SUCCESS;


    return ret;
}

static struct tx_isp_sensor_win_setting sc635hai_win_sizes[] = {
   {
		.width          = 3200,
		.height         = 1800,
		.fps            = 25 << 16 | 1,
		.mbus_code      = TISP_VI_FMT_SBGGR10_1X10,
		.colorspace     = TISP_COLORSPACE_SRGB,
		.regs           = NULL,
	},
};

static struct tx_isp_sensor_win_setting *wsize = &sc635hai_win_sizes[0];

static int sc635hai_write_array(unsigned int vinum, void *regval_list)
{
	uint32_t ret=0;
	/* uint32_t i = 1; */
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

static int sc635hai_attr_set(struct tx_isp_sensor_win_setting *wise)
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
		wsize = &sc635hai_win_sizes[0];
		sc635hai_attr.data_type = TX_SENSOR_DATA_TYPE_LINEAR;

		sc635hai_attr.again.value = 0;
		sc635hai_attr.again.max = 418683;
		sc635hai_attr.again.min = 0;
		sc635hai_attr.again.apply_delay = 2;

		sc635hai_attr.integration_time.value = 2242;
		sc635hai_attr.integration_time.max = 2250 - 8;
		sc635hai_attr.integration_time.min = 2;
		sc635hai_attr.integration_time.apply_delay = 2;

		sc635hai_attr.total_width = 1920;
		sc635hai_attr.total_height = 2250;

		sc635hai_attr.expo_fs = 1;

#ifdef SENSOR_HCG
		sc635hai_attr.hcg.base_gain = ;
		sc635hai_attr.hcg.apply_delay = ;
#endif /* SENSOR_HCG */

#ifdef SENSOR_WDR_2_FRAME
		sc635hai_attr.again_short.value = ;
		sc635hai_attr.again_short.max = ;
		sc635hai_attr.again_short.min = ;
		sc635hai_attr.again_short.apply_delay = ;

		sc635hai_attr.integration_time_short.value = ;
		sc635hai_attr.integration_time_short.max = ;
		sc635hai_attr.integration_time_short.min = ;
		sc635hai_attr.integration_time_short.apply_delay = ;

		sc635hai_attr.wdr_cache = wdr_line * sc635hai_attr.total_width;

#ifdef SENSOR_HCG
		sc635hai_attr.hcg_short.base_gain = ;
		sc635hai_attr.hcg_short.apply_delay = ;
#endif /* SENSOR_HCG */
#endif /* SENSOR_WDR_2_FRAME */

        memcpy((void *)(&(sc635hai_attr.mipi)), (void *)(&sc635hai_mipi_linear_sboot0), sizeof(sc635hai_attr.mipi));
        break;
    default:
        printf("Have no this Setting Source!!!\n");

	}

	switch(vi_interface){
	case TISP_SENSOR_VI_MIPI_CSI0:
		sc635hai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc635hai_attr.mipi.index = 0;
		break;
	case TISP_SENSOR_VI_MIPI_CSI1:
		sc635hai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_MIPI;
		sc635hai_attr.mipi.index = 1;
		break;
	case TISP_SENSOR_VI_DVP:
		sc635hai_attr.dbus_type = TX_SENSOR_DATA_INTERFACE_DVP;
		break;
	default:
		printf("this data interface is not supported yet!!!\n");
	}

    sc635hai_attr_set(wsize);
	return 0;
}

static int sc635hai_set_fps(int fps)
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
        sclk = 1440 * 2500 * 30;  /**< HTS * VTS * FPS */
        max_fps = 30;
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
    val = actual_sensor_read(g_vinum,0x380c);
    hts = val << 8;
    val = actual_sensor_read(g_vinum,0x380d);
    hts |= val;
    if (0 != ret) {
        printf("err: sc635hai read err\n");
        return ret;
    }

    vts = sclk * (fps & 0xffff) / hts / ((fps & 0xffff0000) >> 16);

    actual_sensor_write(g_vinum,0x380f, (unsigned char) (vts & 0xff));
    actual_sensor_write(g_vinum,0x380e, (unsigned char) (vts >> 8));
    if (0 != ret) {
        printf("err: sc635hai_write err\n");
        return ret;
    }

    videoin.fps.value = fps;

#ifndef SENSOR_WDR_2_FRAME
    /* Linear mode */
    sc635hai_attr.total_height = vts;
    sc635hai_attr.integration_time.max = vts - 8;
#else
    /* WDR mode */
    sc635hai_attr.total_height = vts;
    sc635hai_attr.integration_time.max = vts - xx;
    sc635hai_attr.integration_time_short.max = vts - xx;
#endif /* SENSOR_WDR_2_FRAME */

    return ret;
}

static struct regval_list sc635hai_stream_on_mipi[] = {
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

static struct regval_list sc635hai_stream_off_mipi[] = {
    { SENSOR_REG_END, 0x00 }, /* END MARKER */
};

void sc635hai_stream_on()
{
	sc635hai_write_array(g_vinum,sc635hai_stream_on_mipi);
	return;
}
void sc635hai_stream_off()
{
	sc635hai_write_array(g_vinum,sc635hai_stream_off_mipi);
	return;
}

static struct regval_list sc635hai_init_regs_2560_1440_25fps_mipi[] = {
   	{0x3105,0x32},
	{0x0103,0x01},
	{0x0100,0x00},
	{0x302c,0x0c},
	{0x302c,0x00},
	{0x3105,0x12},
	{0x23b0,0x00},
	{0x23b1,0x08},
	{0x23b2,0x00},
	{0x23b3,0x18},
	{0x23b4,0x00},
	{0x23b5,0x38},
	{0x23b6,0x04},
	{0x23b7,0x08},
	{0x23b8,0x04},
	{0x23b9,0x18},
	{0x23ba,0x04},
	{0x23bb,0x38},
	{0x23bc,0x04},
	{0x23bd,0x08},
	{0x23be,0x04},
	{0x23bf,0x78},
	{0x23c0,0x04},
	{0x23c1,0x00},
	{0x23c2,0x04},
	{0x23c3,0x18},
	{0x23c4,0x04},
	{0x23c5,0x78},
	{0x23c6,0x04},
	{0x23c7,0x08},
	{0x23c8,0x04},
	{0x23c9,0x78},
	{0x3018,0x3b},
	{0x3019,0x0c},
	{0x301e,0xf0},
	{0x301f,0x06},
	{0x302c,0x00},
	{0x30b0,0x01},
	{0x30b8,0x44},
	{0x3204,0x0c},
	{0x3205,0x87},
	{0x3206,0x07},
	{0x3207,0x0f},
	{0x3208,0x0c},
	{0x3209,0x80},
	{0x320a,0x07},
	{0x320b,0x08},
	{0x320c,0x07},
	{0x320d,0x80},
	{0x320e,0x08},
	{0x320f,0xca},
	{0x3211,0x04},
	{0x3213,0x04},
	{0x3214,0x11},
	{0x3215,0x11},
	{0x3223,0xc0},
	{0x3250,0x00},
	{0x3271,0x10},
	{0x327f,0x3f},
	{0x32e0,0x00},
	{0x3301,0x12},
	{0x3304,0x50},
	{0x3305,0x00},
	{0x3306,0x70},
	{0x3308,0x18},
	{0x3309,0xb0},
	{0x330a,0x01},
	{0x330b,0x20},
	{0x331e,0x39},
	{0x331f,0x99},
	{0x3333,0x10},
	{0x3334,0x40},
	{0x3364,0x5e},
	{0x338f,0xa0},
	{0x3393,0x18},
	{0x3394,0x2c},
	{0x3395,0x3c},
	{0x3399,0x12},
	{0x339a,0x16},
	{0x339b,0x1e},
	{0x339c,0x2e},
	{0x33ac,0x0c},
	{0x33ad,0x2c},
	{0x33ae,0x30},
	{0x33af,0x90},
	{0x33b0,0x0f},
	{0x33b2,0x24},
	{0x33b3,0x10},
	{0x33f8,0x00},
	{0x33f9,0x70},
	{0x33fa,0x00},
	{0x33fb,0x70},
	{0x349f,0x03},
	{0x34a8,0x10},
	{0x34a9,0x10},
	{0x34aa,0x01},
	{0x34ab,0x20},
	{0x34ac,0x01},
	{0x34ad,0x20},
	{0x34f9,0x12},
	{0x3632,0x6d},
	{0x3633,0x4d},
	{0x363a,0x80},
	{0x363b,0x57},
	{0x363c,0xd8},
	{0x363d,0x40},
	{0x3670,0x42},
	{0x3671,0x33},
	{0x3672,0x34},
	{0x3673,0x04},
	{0x3674,0x08},
	{0x3675,0x04},
	{0x3676,0x18},
	{0x367e,0x69},
	{0x367f,0x6d},
	{0x3680,0x8d},
	{0x3681,0x04},
	{0x3682,0x08},
	{0x3683,0x04},
	{0x3684,0x78},
	{0x3685,0x81},
	{0x3686,0x81},
	{0x3687,0x83},
	{0x3688,0x80},
	{0x3689,0x83},
	{0x368a,0x84},
	{0x368b,0x8d},
	{0x368c,0x9a},
	{0x368d,0x00},
	{0x368e,0x08},
	{0x368f,0x00},
	{0x3690,0x18},
	{0x3691,0x04},
	{0x3692,0x00},
	{0x3693,0x04},
	{0x3694,0x08},
	{0x3695,0x04},
	{0x3696,0x18},
	{0x3697,0x04},
	{0x3698,0x38},
	{0x3699,0x04},
	{0x369a,0x78},
	{0x36d0,0x0d},
	{0x36ea,0x0f},
	{0x36eb,0x45},
	{0x36ec,0x4b},
	{0x36ed,0x08},
	{0x370f,0x13},
	{0x3721,0x6c},
	{0x3722,0x8b},
	{0x3724,0xc1},
	{0x3727,0x24},
	{0x3729,0xb4},
	{0x37b0,0x77},
	{0x37b1,0x77},
	{0x37b2,0x73},
	{0x37b3,0x04},
	{0x37b4,0x08},
	{0x37b5,0x04},
	{0x37b6,0x38},
	{0x37b7,0x13},
	{0x37b8,0x00},
	{0x37b9,0x00},
	{0x37ba,0xc4},
	{0x37bb,0xc4},
	{0x37bc,0xc4},
	{0x37bd,0x04},
	{0x37be,0x08},
	{0x37bf,0x04},
	{0x37c0,0x38},
	{0x37c1,0x04},
	{0x37c2,0x08},
	{0x37c3,0x04},
	{0x37c4,0x38},
	{0x37fa,0x09},
	{0x37fb,0x55},
	{0x37fc,0x19},
	{0x37fd,0x1a},
	{0x3900,0x05},
	{0x3903,0x60},
	{0x3905,0x0d},
	{0x391a,0x60},
	{0x391b,0x40},
	{0x391c,0x26},
	{0x391d,0x00},
	{0x3926,0xe0},
	{0x3933,0x80},
	{0x3934,0x06},
	{0x3935,0x00},
	{0x3936,0xf0},
	{0x3937,0x7b},
	{0x3938,0x7c},
	{0x3939,0x0f},
	{0x393a,0xf3},
	{0x393b,0x0f},
	{0x393c,0xf9},
	{0x393f,0x80},
	{0x3940,0x0b},
	{0x3941,0x00},
	{0x3942,0x0b},
	{0x3943,0x7e},
	{0x3944,0x7f},
	{0x3945,0x7f},
	{0x3946,0x7e},
	{0x39dd,0x00},
	{0x39de,0x08},
	{0x39e7,0x04},
	{0x39e8,0x04},
	{0x39e9,0x80},
	{0x3e00,0x00},
	{0x3e01,0x8c},
	{0x3e02,0x20},
	{0x3e03,0x0b},
	{0x3e08,0x00},
	{0x3e16,0x01},
	{0x3e17,0x54},
	{0x3e18,0x01},
	{0x3e19,0x54},
	{0x450a,0x80},
	{0x450d,0x0a},
	{0x4800,0x24},
	{0x480f,0x03},
	{0x4837,0x1d},
	{0x5000,0x26},
	{0x5780,0x76},
	{0x5784,0x10},
	{0x5785,0x08},
	{0x5787,0x0a},
	{0x5788,0x0a},
	{0x5789,0x08},
	{0x578a,0x0a},
	{0x578b,0x0a},
	{0x578c,0x08},
	{0x578d,0x41},
	{0x5790,0x08},
	{0x5791,0x04},
	{0x5792,0x04},
	{0x5793,0x08},
	{0x5794,0x04},
	{0x5795,0x04},
	{0x5799,0x46},
	{0x579a,0x77},
	{0x57a1,0x04},
	{0x57a8,0xd2},
	{0x57aa,0x2a},
	{0x57ab,0x7f},
	{0x57ac,0x00},
	{0x57ad,0x00},
	{0x58c0,0x30},
	{0x58c1,0x28},
	{0x58c2,0x20},
	{0x58c3,0x30},
	{0x58c4,0x28},
	{0x58c5,0x20},
	{0x58c6,0x3c},
	{0x58c7,0x30},
	{0x58c8,0x28},
	{0x58c9,0x3c},
	{0x58ca,0x30},
	{0x58cb,0x28},
	{0x36e9,0x27},
	{0x37f9,0x27},
	{0x0100,0x01},
	{SENSOR_REG_END, 0x00},/* END MARKER */
};

void sc635hai_to_large()
{
	sc635hai_write_array(g_vinum,sc635hai_init_regs_2560_1440_25fps_mipi);
	return;
}

void sc635hai_set_deboot()
{
	g_default_boot = 4;
	sensor_attr_check(g_default_boot, 0);
	return;
}

static int sc635hai_set_hvflip(unsigned int vinum, struct tx_isp_hvflip_par *par)
{
	return -1;
}

struct tx_isp_video_in *init_sensor0(int32_t default_boot, int32_t vi_interface, sensor_common_func *sensor_common)
{
	if(default_boot > 0){
		g_default_boot = default_boot;
	}
	printf("sc635hai init default boot:%d\n", g_default_boot);
	sc635hai_attr.dgain.min = 1024;
	sc635hai_attr.dgain.max = 4096;

	sc635hai_attr.sensor_ctrl.set_integration_time = sc635hai_set_integration_time;
	sc635hai_attr.sensor_ctrl.set_analog_gain = sc635hai_set_analog_gain;
	sc635hai_attr.sensor_ctrl.set_fps = sc635hai_set_fps;

    sensor_attr_check(g_default_boot, vi_interface);
	sensor_common->set_intt_common = sc635hai_set_integration_time;
	sensor_common->set_again_common = sc635hai_set_analog_gain;
	sensor_common->array_func = sc635hai_write_array;
	sensor_common->small_to_large_common = sc635hai_to_large;
	sensor_common->set_deboot_common = sc635hai_set_deboot;
	sensor_common->sensor_stream_on = sc635hai_stream_on;
	sensor_common->sensor_stream_off = sc635hai_stream_off;
	sensor_common->set_hvflip_common = sc635hai_set_hvflip;

    return &videoin;
}
