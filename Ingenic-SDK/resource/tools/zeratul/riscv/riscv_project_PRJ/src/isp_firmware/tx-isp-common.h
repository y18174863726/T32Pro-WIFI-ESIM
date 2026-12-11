#ifndef __TX_ISP_COMMON_H__
#define __TX_ISP_COMMON_H__

#include <lib_tisp.h>
#define MULTICAMERA

#define ISP_SUCCESS 0
#define SENSORNUM 4
#define CSINUM 2
#define VINNUM 4
#define VICNUM 2
#define ISPCORENUM 4
#define TIZIANONUM 2

/* T31 */
#define TX_ISP_INPUT_PORT_MAX_WIDTH             4096
#define TX_ISP_INPUT_PORT_MAX_HEIGHT            4096
#define TX_ISP_FR_CAHNNEL_MAX_WIDTH             2624
#define TX_ISP_FR_CAHNNEL_MAX_HEIGHT            2048
#define TX_ISP_DS1_CAHNNEL_MAX_WIDTH            1920
#define TX_ISP_DS1_CAHNNEL_MAX_HEIGHT           1080

/*****************************************************
  sensor attributes
 *****************************************************/
#define SENSOR_R_BLACK_LEVEL    0
#define SENSOR_GR_BLACK_LEVEL   1
#define SENSOR_GB_BLACK_LEVEL   2
#define SENSOR_B_BLACK_LEVEL    3

#define TISP_SBUS_MASK_SAMPLE_8BITS     0x01
#define TISP_SBUS_MASK_SAMPLE_16BITS    0x02
#define TISP_SBUS_MASK_SAMPLE_32BITS    0x04
#define TISP_SBUS_MASK_ADDR_8BITS       0x08
#define TISP_SBUS_MASK_ADDR_16BITS      0x10
#define TISP_SBUS_MASK_ADDR_32BITS      0x20
#define TISP_SBUS_MASK_ADDR_STEP_16BITS 0x40
#define TISP_SBUS_MASK_ADDR_STEP_32BITS 0x80
#define TISP_SBUS_MASK_SAMPLE_SWAP_BYTES 0x100
#define TISP_SBUS_MASK_SAMPLE_SWAP_WORDS 0x200
#define TISP_SBUS_MASK_ADDR_SWAP_BYTES  0x400
#define TISP_SBUS_MASK_ADDR_SWAP_WORDS  0x800
#define TISP_SBUS_MASK_ADDR_SKIP        0x1000
#define TISP_SBUS_MASK_SPI_READ_MSB_SET 0x2000
#define TISP_SBUS_MASK_SPI_INVERSE_DATA 0x4000
#define TISP_SBUS_MASK_SPI_HALF_ADDR    0x8000
#define TISP_SBUS_MASK_SPI_LSB          0x10000

enum input_mbus_fmt {
        TISP_VI_FMT_UYVY8_1X16 = 0x5000,
        TISP_VI_FMT_VYUY8_1X16,
        TISP_VI_FMT_YUYV8_1X16,
        TISP_VI_FMT_YVYU8_1X16,

        TISP_VI_FMT_UYVY8_2X8 = 0x5100,
        TISP_VI_FMT_VYUY8_2X8,
        TISP_VI_FMT_YUYV8_2X8,
        TISP_VI_FMT_YVYU8_2X8,

        TISP_VI_FMT_SBGGR8_1X8 = 0x5200,
        TISP_VI_FMT_SGBRG8_1X8,
        TISP_VI_FMT_SGRBG8_1X8,
        TISP_VI_FMT_SRGGB8_1X8,
        TISP_VI_FMT_SBGGR10_1X10,
        TISP_VI_FMT_SGBRG10_1X10,
        TISP_VI_FMT_SGRBG10_1X10,
        TISP_VI_FMT_SRGGB10_1X10,
        TISP_VI_FMT_SBGGR12_1X12,
        TISP_VI_FMT_SGBRG12_1X12,
        TISP_VI_FMT_SGRBG12_1X12,
        TISP_VI_FMT_SRGGB12_1X12,
        TISP_VI_FMT_SBGGR14_1X14,
        TISP_VI_FMT_SGBRG14_1X14,
        TISP_VI_FMT_SGRBG14_1X14,
        TISP_VI_FMT_SRGGB14_1X14,
        TISP_VI_FMT_SBGGR16_1X16,
        TISP_VI_FMT_SGBRG16_1X16,
        TISP_VI_FMT_SGRBG16_1X16,
        TISP_VI_FMT_SRGGB16_1X16,

        TISP_VI_FMT_SRGIB8_1X8 = 0x5300,
        TISP_VI_FMT_SBGIR8_1X8,
        TISP_VI_FMT_SRIGB8_1X8,
        TISP_VI_FMT_SBIGR8_1X8,
        TISP_VI_FMT_SGRBI8_1X8,
        TISP_VI_FMT_SGBRI8_1X8,
        TISP_VI_FMT_SIRBG8_1X8,
        TISP_VI_FMT_SIBRG8_1X8,
        TISP_VI_FMT_SRGGI8_1X8,
        TISP_VI_FMT_SBGGI8_1X8,
        TISP_VI_FMT_SGRIG8_1X8,
        TISP_VI_FMT_SGBIG8_1X8,
        TISP_VI_FMT_SGIRG8_1X8,
        TISP_VI_FMT_SGIBG8_1X8,
        TISP_VI_FMT_SIGGR8_1X8,
        TISP_VI_FMT_SIGGB8_1X8,
        TISP_VI_FMT_SRGIB10_1X10,
        TISP_VI_FMT_SBGIR10_1X10,
        TISP_VI_FMT_SRIGB10_1X10,
        TISP_VI_FMT_SBIGR10_1X10,
        TISP_VI_FMT_SGRBI10_1X10,
        TISP_VI_FMT_SGBRI10_1X10,
        TISP_VI_FMT_SIRBG10_1X10,
        TISP_VI_FMT_SIBRG10_1X10,
        TISP_VI_FMT_SRGGI10_1X10,
        TISP_VI_FMT_SBGGI10_1X10,
        TISP_VI_FMT_SGRIG10_1X10,
        TISP_VI_FMT_SGBIG10_1X10,
        TISP_VI_FMT_SGIRG10_1X10,
        TISP_VI_FMT_SGIBG10_1X10,
        TISP_VI_FMT_SIGGR10_1X10,
        TISP_VI_FMT_SIGGB10_1X10,
        TISP_VI_FMT_SRGIB12_1X12,
        TISP_VI_FMT_SBGIR12_1X12,
        TISP_VI_FMT_SRIGB12_1X12,
        TISP_VI_FMT_SBIGR12_1X12,
        TISP_VI_FMT_SGRBI12_1X12,
        TISP_VI_FMT_SGBRI12_1X12,
        TISP_VI_FMT_SIRBG12_1X12,
        TISP_VI_FMT_SIBRG12_1X12,
        TISP_VI_FMT_SRGGI12_1X12,
        TISP_VI_FMT_SBGGI12_1X12,
        TISP_VI_FMT_SGRIG12_1X12,
        TISP_VI_FMT_SGBIG12_1X12,
        TISP_VI_FMT_SGIRG12_1X12,
        TISP_VI_FMT_SGIBG12_1X12,
        TISP_VI_FMT_SIGGR12_1X12,
        TISP_VI_FMT_SIGGB12_1X12,
        TISP_VI_FMT_SRGIB14_1X14,
        TISP_VI_FMT_SBGIR14_1X14,
        TISP_VI_FMT_SRIGB14_1X14,
        TISP_VI_FMT_SBIGR14_1X14,
        TISP_VI_FMT_SGRBI14_1X14,
        TISP_VI_FMT_SGBRI14_1X14,
        TISP_VI_FMT_SIRBG14_1X14,
        TISP_VI_FMT_SIBRG14_1X14,
        TISP_VI_FMT_SRGGI14_1X14,
        TISP_VI_FMT_SBGGI14_1X14,
        TISP_VI_FMT_SGRIG14_1X14,
        TISP_VI_FMT_SGBIG14_1X14,
        TISP_VI_FMT_SGIRG14_1X14,
        TISP_VI_FMT_SGIBG14_1X14,
        TISP_VI_FMT_SIGGR14_1X14,
        TISP_VI_FMT_SIGGB14_1X14,
        TISP_VI_FMT_SRGIB16_1X16,
        TISP_VI_FMT_SBGIR16_1X16,
        TISP_VI_FMT_SRIGB16_1X16,
        TISP_VI_FMT_SBIGR16_1X16,
        TISP_VI_FMT_SGRBI16_1X16,
        TISP_VI_FMT_SGBRI16_1X16,
        TISP_VI_FMT_SIRBG16_1X16,
        TISP_VI_FMT_SIBRG16_1X16,
        TISP_VI_FMT_SRGGI16_1X16,
        TISP_VI_FMT_SBGGI16_1X16,
        TISP_VI_FMT_SGRIG16_1X16,
        TISP_VI_FMT_SGBIG16_1X16,
        TISP_VI_FMT_SGIRG16_1X16,
        TISP_VI_FMT_SGIBG16_1X16,
        TISP_VI_FMT_SIGGR16_1X16,
        TISP_VI_FMT_SIGGB16_1X16,
};

enum tisp_colorspace {
    TISP_COLORSPACE_DEFAULT       = 0,
    TISP_COLORSPACE_SMPTE170M     = 1,
    TISP_COLORSPACE_SMPTE240M     = 2,
    TISP_COLORSPACE_REC709        = 3,
    TISP_COLORSPACE_BT878         = 4,
    TISP_COLORSPACE_470_SYSTEM_M  = 5,
    TISP_COLORSPACE_470_SYSTEM_BG = 6,
    TISP_COLORSPACE_JPEG          = 7,
    TISP_COLORSPACE_SRGB          = 8,
    TISP_COLORSPACE_ADOBERGB      = 9,
    TISP_COLORSPACE_BT2020        = 10,
    TISP_COLORSPACE_RAW           = 11,
    TISP_COLORSPACE_DCI_P3        = 12,
};

enum tisp_field {
    TISP_FIELD_ANY           = 0,
    TISP_FIELD_NONE          = 1,
    TISP_FIELD_TOP           = 2,
    TISP_FIELD_BOTTOM        = 3,
    TISP_FIELD_INTERLACED    = 4,
    TISP_FIELD_SEQ_TB        = 5,
    TISP_FIELD_SEQ_BT        = 6,
    TISP_FIELD_ALTERNATE     = 7,
    TISP_FIELD_INTERLACED_TB = 8,
    TISP_FIELD_INTERLACED_BT = 9,
};

struct tx_isp_sensor_win_setting {
    int width;
    int height;
    int fps;
    enum input_mbus_fmt mbus_code;
    enum tisp_colorspace colorspace;
    void *regs;     /* Regs to tweak; the default fps is fast */
};

/*
 *------ definition sensor associated structure -----
 */
#define I2C_NAME_SIZE  (20)
#define SPI_NAME_SIZE  (32)

/* define control bus */
enum tx_sensor_control_bus_type{
    TX_SENSOR_CONTROL_INTERFACE_I2C = 1,
    TX_SENSOR_CONTROL_INTERFACE_SPI,
};

struct tx_isp_i2c_board_info {
    char type[I2C_NAME_SIZE];
    int addr;
    //      struct i2c_board_info board_info;
    int i2c_adapter_id;
};

struct tx_isp_spi_board_info {
    char modalias[SPI_NAME_SIZE];
    int bus_num;
    //      struct spi_board_info board_info;
};

/* define data bus */
enum tx_sensor_data_bus_type{
    TX_SENSOR_DATA_INTERFACE_MIPI = 1,
    TX_SENSOR_DATA_INTERFACE_DVP,
    TX_SENSOR_DATA_INTERFACE_BT601,
    TX_SENSOR_DATA_INTERFACE_BT656,
    TX_SENSOR_DATA_INTERFACE_BT1120,
};

enum tx_sensor_data_type {
    TX_SENSOR_DATA_TYPE_LINEAR = 0,
    TX_SENSOR_DATA_TYPE_WDR_FS,
    TX_SENSOR_DATA_TYPE_WDR_DOL,    /**< Clear HDR / DOL HDR */
    TX_SENSOR_DATA_TYPE_WDR_NATIVE, /**< NATIVE / DAG */
};


typedef enum {
    DVP_PA_LOW_10BIT,
    DVP_PA_HIGH_10BIT,
    DVP_PA_12BIT,
    DVP_PA_LOW_8BIT,
    DVP_PA_HIGH_8BIT,
} sensor_dvp_gpio_mode;

typedef enum {
    SENSOR_DVP_HREF_MODE,
    SENSOR_DVP_HSYNC_MODE,
    SENSOR_DVP_SONY_MODE,
} sensor_dvp_timing_mode;

typedef enum {
    SENSOR_MIPI_OTHER_MODE,
    SENSOR_MIPI_SONY_MODE,
}sensor_mipi_mode;

typedef enum {
    SENSOR_BT_8BIT,
    SENSOR_BT_16BIT,
}sensor_bt_mode;

typedef enum {
    ISP_CLK_960P_MODE = 60000000,
    ISP_CLK_1080P_MODE = 90000000,
    ISP_CLK_3M_MODE = 100000000,
} isp_clk_mode;

typedef enum {
    TX_SENSOR_MAX_FPS_120 = 120,
    TX_SENSOR_MAX_FPS_110 = 110,
    TX_SENSOR_MAX_FPS_100 = 100,
    TX_SENSOR_MAX_FPS_90 = 90,
    TX_SENSOR_MAX_FPS_80 = 80,
    TX_SENSOR_MAX_FPS_70 = 70,
    TX_SENSOR_MAX_FPS_60 = 60,
    TX_SENSOR_MAX_FPS_50 = 50,
    TX_SENSOR_MAX_FPS_45 = 45,
    TX_SENSOR_MAX_FPS_40 = 30,
    TX_SENSOR_MAX_FPS_30 = 30,
    TX_SENSOR_MAX_FPS_25 = 25,
    TX_SENSOR_MAX_FPS_20 = 20,
    TX_SENSOR_MAX_FPS_15 = 15,
    TX_SENSOR_MAX_FPS_12 = 12,
    TX_SENSOR_MAX_FPS_10 = 10,
    TX_SENSOR_MAX_FPS_5 = 5,
} sensor_max_fps_mode;

typedef enum {
    TX_SENSOR_RES_30 = 30,
    TX_SENSOR_RES_100 = 100,
    TX_SENSOR_RES_130 = 130,
    TX_SENSOR_RES_200 = 200,
    TX_SENSOR_RES_300 = 300,
    TX_SENSOR_RES_400 = 400,
    TX_SENSOR_RES_500 = 500,
    TX_SENSOR_RES_800 = 800,
} sensor_resolution_type;

enum tx_isp_dvp_polarity {
    DVP_POLARITY_DEFAULT,
    DVP_POLARITY_HIGH,
    DVP_POLARITY_LOW,
};

typedef struct {
    unsigned short vblanking;
    unsigned short hblanking;
} sensor_dvp_blanking;

typedef struct {
    unsigned char hsync_polar;
    unsigned char vsync_polar;
    unsigned char pclk_polar;   /**< reserved */
} sensor_dvp_polar;

struct mipi_crop_ch {
    unsigned int all_image_width;
    unsigned int hcrop_del_start_pixel;
};

struct vic_mipi_vcrop_del{
    unsigned int del0;
    unsigned int del1;
    unsigned int del2;
    unsigned int del3;
};

struct tx_isp_mipi_bus{
    sensor_mipi_mode mode;
    unsigned int clk;
    unsigned int clk_nocontinue;
    unsigned int data;
    unsigned char index;
    unsigned char lans;
    unsigned int def2wdr;
    unsigned int image_twidth;
    unsigned int image_theight;
    unsigned int front_invlid_pix;
    unsigned int after_invlid_pix;
    unsigned int settle_time_apative_en;
    struct vic_mipi_sensor_ctl mipi_sc;
    struct vic_mipi_vcrop_del mipi_vcropdel;
};

struct tx_isp_dvp_bus{
    sensor_dvp_gpio_mode gpio;
    sensor_dvp_timing_mode mode;
    sensor_dvp_blanking blanking;
    sensor_dvp_polar polar;
    unsigned int dvp_hcomp_en;
};

struct tx_isp_bt1120_bus{
    sensor_bt_mode gpio;
};
struct tx_isp_bt656_bus{
    sensor_bt_mode gpio;
};
struct tx_isp_bt601_bus{
    sensor_bt_mode gpio;
};

/* define sensor attribute */
#define TX_ISP_SENSOR_PREVIEW_RES_MAX_FPS       1
#define TX_ISP_SENSOR_FULL_RES_MAX_FPS          2

typedef enum {
    TISP_SENSOR_VI_MIPI_CSI0 = 0,
    TISP_SENSOR_VI_MIPI_CSI1 = 1,
    TISP_SENSOR_VI_DVP = 2,
    TISP_SENSOR_VI_BUTT = 3,
} vin_type_t;

typedef enum {
    TISP_SENSOR_MCLK0 = 0,
    TISP_SENSOR_MCLK1 = 1,
    TISP_SENSOR_MCLK2 = 2,
    TISP_SENSOR_MCLK_BUTT = 3,
} vin_mclk_t;

struct tx_isp_sensor_register_info {
    char name[32];
    enum tx_sensor_control_bus_type cbus_type;
    union {
        struct tx_isp_i2c_board_info i2c;
        struct tx_isp_spi_board_info spi;
    };
    int rst_gpio;
    int pwdn_gpio;
    int power_gpio;
    unsigned short sensor_id;
    vin_type_t video_interface;
    vin_mclk_t mclk;
    int default_boot;
};

struct tx_isp_sensor_item {
    unsigned int value;
    unsigned int min;
    unsigned int max;
    unsigned short apply_delay;
};

struct tx_isp_sensor_hcg {
    unsigned int base_gain;
    unsigned short apply_delay;
};

typedef struct tx_isp_sensor_ctrl{
    /* isp_gain mean that the value is output of ISP-FW,it is not a gain multiplier unit.
     *  gain_mutiplier = (2^(isp_gain/(2^LOG_GAIN_SHIFT))).
     *  the fuction will convert gain_mutiplier to sensor_Xgain.
     *  the return value is isp_gain of sensor_Xgain's inverse conversion.
     */
    int (*set_integration_time)(int value);
    int (*set_analog_gain)(int value);
    int (*set_fps)(int value);
    unsigned int (*alloc_again)(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again);
    unsigned int (*alloc_again_short)(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_again);
    unsigned int (*alloc_dgain)(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain);
    unsigned int (*alloc_dgain_short)(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_dgain);
    unsigned int (*alloc_integration_time)(unsigned int it, unsigned char shift, unsigned int *sensor_it);
    unsigned int (*alloc_integration_time_short)(unsigned int it_short, unsigned char shift, unsigned int *sensor_it_short);

    unsigned int (*alloc_hcg)(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg);
    unsigned int (*alloc_hcg_short)(unsigned int isp_gain, unsigned char shift, unsigned int *sensor_hcg);
} TX_ISP_SENSOR_CTRL;

enum tx_isp_sensor_fsync_mode {
    TX_ISP_SENSOR_FSYNC_MODE_CLOSE = 0,
    TX_ISP_SENSOR_FSYNC_MODE_MS_SINGLE,
    TX_ISP_SENSOR_FSYNC_MODE_MS_REALTIME,
    TX_ISP_SENSOR_FSYNC_MODE_MS_REALTIME_MISPLACE,
    TX_ISP_SENSOR_FSYNC_MODE_SS_SINGLE_PWM,
    TX_ISP_SENSOR_FSYNC_MODE_SS_SINGLE_PWM_MISPLACE,
    TX_ISP_SENSOR_FSYNC_MODE_SS_DUAL_PWM,
    TX_ISP_SENSOR_FSYNC_MODE_SS_DUAL_PWM_MISPLACE,
};

struct tx_isp_sensor_fsync_pwm {
    unsigned int mgpio;     /**< master gpio */
    unsigned int sgpio;     /**< slave gpio */
    unsigned int freq;      /**< frequency (unit:Hz) */
    unsigned int dratio;    /**< duty ratio (range:[0, 100]) */
    unsigned int polar;     /**< polarity (range:[0, 1])*/
    unsigned int offset;    /**< Phase offset in dual pwm mode */
    void *priv;
};

struct tx_isp_sensor_fsync_attr {
    enum tx_isp_sensor_fsync_mode mode;

    int call_times;         /**< The number of function loop calls. */
    unsigned int sdelay;    /**< Switch delay time. (unit:ns) */

    struct tx_isp_sensor_fsync_pwm pwm;

    void *priv;
};

enum tx_sensor_expo_triggers {
    TX_SENSOR_EXPO_FRAME_DONE,
    TX_SENSOR_EXPO_FRAME_START
};

#define TX_ISP_GAIN_FIXED_POINT 16
#define LOG2_GAIN_SHIFT 16
struct tx_isp_sensor_attribute{
    const char *name;
    unsigned int chip_id;
    enum tx_sensor_control_bus_type cbus_type;
    unsigned int cbus_mask;
    unsigned int cbus_device;
    enum tx_sensor_data_bus_type dbus_type;
    union {
        struct tx_isp_mipi_bus          mipi;
        struct tx_isp_dvp_bus           dvp;
        struct tx_isp_bt1120_bus        bt1120;
        struct tx_isp_bt656_bus         bt656bus;
        struct tx_isp_bt601_bus         bt601bus;
        char string[64];
    };
    enum tx_sensor_data_type data_type;

    struct tx_isp_sensor_item again;
    struct tx_isp_sensor_item again_short;
    struct tx_isp_sensor_item dgain;
    struct tx_isp_sensor_item dgain_short;
    struct tx_isp_sensor_item integration_time;
    struct tx_isp_sensor_item integration_time_short;

    /* Read-only */
    unsigned int expo;
    unsigned int expo_short;

    enum tx_sensor_expo_triggers expo_fs;

    struct tx_isp_sensor_hcg hcg;
    struct tx_isp_sensor_hcg hcg_short;

    unsigned short total_width;
    unsigned short total_height;

    /* Read-only for Sensor drivers (format: us_den | (us_num << 16)) */
    unsigned int one_line_expr_in_us;

    TX_ISP_SENSOR_CTRL sensor_ctrl;

    unsigned int wdr_cache; //the format is .16

    struct tx_isp_sensor_fsync_attr fsync_attr;

    unsigned int priv_size;
    void *priv; /* point to struct tx_isp_sensor_board_info */
};

struct tx_isp_sensor_value{
    int vinum;
    int value;
};

struct tx_isp_wdr_par {
    int boot;
    int wdr_en;
    int exp_ratio;
};

enum tx_isp_hvflip_mode {
    TX_ISP_SENSOR_HVFLIP_NOMAL,
    TX_ISP_SENSOR_HVFLIP_HFLIP,
    TX_ISP_SENSOR_HVFLIP_VFLIP,
    TX_ISP_SENSOR_HVFLIP_HVFLIP
};

struct tx_isp_hvflip_par {
    enum tx_isp_hvflip_mode hvflip;
    int drop_frame;
    int reset;
};

struct frame_image_scalercap {
    unsigned short max_width;
    unsigned short max_height;
    unsigned short min_width;
    unsigned short min_height;
};
struct frame_image_scaler {
    unsigned short out_width;
    unsigned short out_height;
};

struct tisp_mbus_framefmt {
        uint32_t                        width;
        uint32_t                        height;
        uint32_t                        code;
        uint32_t                        field;
        uint32_t                        colorspace;
        uint16_t                        ycbcr_enc;
        uint16_t                        quantization;
        uint16_t                        xfer_func;
        uint16_t                        reserved[11];
};

struct tx_isp_sensor_subdev_id {
    int grp;
    int vic;
};

#ifdef PRJ007_ISP_FPGA
struct tx_isp_video_in {
    struct tisp_mbus_framefmt mbus;
    unsigned int mbus_change;
    struct tx_isp_sensor_attribute *attr;
    struct tx_isp_sensor_register_info *info;
    unsigned int vi_max_width;      //the max width of sensor output setting
    unsigned int vi_max_height;     //the max height of sensor output setting
    unsigned int fps;
    unsigned int min_fps;
    unsigned int max_fps;
    int grp_id;
    int vic_id;
    unsigned int shvflip;
    int state;
};
#else
struct tx_isp_video_in {
    struct tisp_mbus_framefmt mbus;
    unsigned int mbus_change;
    struct tx_isp_sensor_attribute *attr;
    struct tx_isp_sensor_register_info *info;
    unsigned int vi_max_width;      //the max width of sensor output setting
    unsigned int vi_max_height;     //the max height of sensor output setting
    struct tx_isp_sensor_item fps;
    struct tx_isp_sensor_subdev_id sd_id;
    int hvflip_mode;
    unsigned int wdr;
    int state;
};
#endif
#endif
