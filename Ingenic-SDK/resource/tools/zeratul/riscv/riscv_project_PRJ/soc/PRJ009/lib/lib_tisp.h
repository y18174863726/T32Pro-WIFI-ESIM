#ifndef __LIB_TISP_H__
#define __LIB_TISP_H__

#include <stdint.h>

#define TISP_MAX_CACHE_BIN 6
#define TISPNUM 4

#define CODE_PRINTK(format, ...) printf("[CODE][%s, %d]: " format, __func__, __LINE__, ##__VA_ARGS__)

typedef enum {
	IMPISP_TOTAL_ONE = 1,
	IMPISP_TOTAL_TWO,
	IMPISP_TOTAL_THR,
	IMPISP_TOTAL_FOUR,
	IMPISP_TOTAL_BUTT,
} sensor_num_t;

typedef struct {
	sensor_num_t sensorNum;
} tisp_multis_sensor_attr_t;

typedef enum {
	TISP_OPS_TYPE_AUTO,                     /**< AUTO mode of the current module*/
	TISP_OPS_TYPE_MANUAL,                   /**< MANUAL mode of the current module*/
	TISP_OPS_TYPE_BUTT,                     /**< effect paramater, parameters have to be less than this value*/
} TISP_OPS_TYPE;

/******************************  VIC *****************************/
enum tx_sensor_csi_fmt {
        TX_SENSOR_RAW8 = 0,
        TX_SENSOR_RAW10,
        TX_SENSOR_RAW12,
};

enum  mipi_sensor_data_type_value {
        YUV422_8BIT = 0x1e,
        RAW8 = 0x2a,
        RAW10 = 0x2b,
        RAW12 = 0x2c,
};

enum tx_sensor_frm_mode {
        TX_SENSOR_DEFAULT_FRAME_MODE = 0,
        TX_SENSOR_WDR_2_FRAME_MODE,
        TX_SENSOR_WDR_3_FRAME_MODE,
        TX_SENSOR_WDR_4_FRAME_MODE,
};

enum tx_sensor_mode {
        TX_SENSOR_DEFAULT_MODE = 0,
        TX_SENSOR_NOT_VC_MODE,
        TX_SENSOR_VC_MODE,
};

struct vic_mipi_sensor_ctl {
        uint32_t hcrop_diff_en;
        uint32_t mipi_vcomp_en;
        uint32_t mipi_hcomp_en;
        uint16_t mipi_crop_start0x;
        uint16_t mipi_crop_start0y;
        uint16_t mipi_crop_start1x;
        uint16_t mipi_crop_start1y;
        uint16_t mipi_crop_start2x;
        uint16_t mipi_crop_start2y;
        uint16_t mipi_crop_start3x;
        uint16_t mipi_crop_start3y;
        uint32_t line_sync_mode;
        uint32_t work_start_flag;
        uint32_t data_type_en;
        enum  mipi_sensor_data_type_value data_type_value;//0x1E 2A 2B 2C
        uint32_t del_start;
        uint32_t sensor_fid_mode;
        enum tx_sensor_frm_mode sensor_frame_mode;
        enum tx_sensor_mode sensor_mode;
        enum tx_sensor_csi_fmt sensor_csi_fmt;
};

typedef struct tisp_vic_init_par {
    struct vic_mipi_sensor_ctl stMipiSensorCtl;
    uint16_t image_twidth;
    uint16_t image_theight;
	tisp_multis_sensor_attr_t stMultisSensorAttr;
} tisp_vic_init_par_t;

void lib_tisp_vic_init(uint8_t vicIndex, tisp_vic_init_par_t *vicInitPar);

typedef struct lib_awb_flag {
        uint8_t  vu8FlagFirstFrame;
        uint8_t  vu8FlagDNRefresh;
        uint32_t vu32FlagFrameCnt;
        uint8_t  vu8FlagStable;
} lib_awb_flag_t;

typedef struct lib_awb_rgbg_ct_rec {
        uint32_t au32Irg[15];
        uint32_t au32Ibg[15];
        uint32_t au32Ict[15];
} lib_awb_rgbg_ct_rec_t;

typedef struct lib_awb_api_params {
        uint32_t vu32Ev;
        uint32_t vu32Tgain;
        uint8_t  vu8FlagTrig;
        uint8_t  vu8FlagFreez;
        uint8_t  vu8ManualMode;
        uint32_t vu32CtManual;
        uint16_t au16ManualRgBg[2];
        uint16_t au16GlobalRgBg[6];
        uint16_t au16WeightRgBg[4];
        uint32_t au16ZoneEveR[1024];
        uint32_t au16ZoneEveG[1024];
        uint32_t au16ZoneEveB[1024];
} lib_awb_api_params_t;

typedef struct __attribute__((aligned(256))) _mips_para{
	// AE 参数
	uint32_t head;
	uint32_t is_night;
	uint32_t aeResult[6];
	uint32_t luma;
	uint32_t ev;
	uint32_t num;

	// AWB 参数
	uint32_t awbMfPara[6];
	uint16_t awbCof[6];
	uint32_t awbCtManual;

	uint32_t sensor_type;
	uint32_t codec_status;
	uint32_t ae_stable;
	// mdns
	uint32_t mdnsPaddr;
	uint32_t mdnsSize;
	uint32_t mdnsRiscvInfo0;
	uint32_t mdnsRiscvInfo1;
	uint32_t mdnsRiscvInfo2;
	uint8_t  vu8FlagStable;
	uint8_t  riscv_enable;
	uint8_t  riscv_mdns_enable;

	lib_awb_flag_t stFlag;
	lib_awb_rgbg_ct_rec_t stCtRec;
	lib_awb_api_params_t  stApiPara;

	uint32_t hvflip_mode;        // offset @0x3160
	uint32_t mbus_code;          // offset @0x3164
} mips_para; // Max 0x4000

/*编译时检查*/
typedef char _mips_para_check_head     [__builtin_offsetof(mips_para, head)           == 0x0000 ? 1 : -1];
typedef char _mips_para_check_is_night [__builtin_offsetof(mips_para, is_night)       == 0x0004 ? 1 : -1];
typedef char _mips_para_check_aeResult [__builtin_offsetof(mips_para, aeResult)       == 0x0008 ? 1 : -1];
typedef char _mips_para_check_luma     [__builtin_offsetof(mips_para, luma)           == 0x0020 ? 1 : -1];
typedef char _mips_para_check_ev       [__builtin_offsetof(mips_para, ev)             == 0x0024 ? 1 : -1];
typedef char _mips_para_check_num      [__builtin_offsetof(mips_para, num)            == 0x0028 ? 1 : -1];
typedef char _mips_para_check_awbMf    [__builtin_offsetof(mips_para, awbMfPara)      == 0x002C ? 1 : -1];
typedef char _mips_para_check_awbCof   [__builtin_offsetof(mips_para, awbCof)         == 0x0044 ? 1 : -1];
typedef char _mips_para_check_stFlag   [__builtin_offsetof(mips_para, stFlag)         == 0x0078 ? 1 : -1];
typedef char _mips_para_check_stCtRec  [__builtin_offsetof(mips_para, stCtRec)        == 0x0084 ? 1 : -1];
typedef char _mips_para_check_stApi    [__builtin_offsetof(mips_para, stApiPara)      == 0x0138 ? 1 : -1];
typedef char _mips_para_check_hvflip   [__builtin_offsetof(mips_para, hvflip_mode)    == 0x3160 ? 1 : -1];
typedef char _mips_para_check_mbus     [__builtin_offsetof(mips_para, mbus_code)      == 0x3164 ? 1 : -1];
typedef char _mips_para_check_size     [sizeof(mips_para)                             == 0x3200 ? 1 : -1];

typedef struct debug_time{
	uint32_t inttrupt_start;
	uint32_t inttrupt_end;
	uint32_t awb_start;
	uint32_t awb_end;
	uint32_t ae_mdns_start;
	uint32_t ae_mdns_end;
	uint32_t i2c_start;
	uint32_t i2c_end;
	uint32_t all_done_start;
	uint32_t all_done_end;
	uint8_t vinum;
} debug_time_t;

typedef struct debug{
	debug_time_t debug_time[1024];
}debug_t;

/******************************  ISP *****************************/
typedef enum {
	TISP_BIN_MODE_DEFAULT = 0,
	TISP_BIN_MODE_SELPATH,
	TISP_BIN_MODE_ADDR,
} tisp_bin_mode_t;

typedef struct {
	tisp_bin_mode_t binMode;
	uint32_t vaddr[TISP_MAX_CACHE_BIN];
	uint32_t binSize[TISP_MAX_CACHE_BIN];
	uint8_t binNum;
	uint8_t binId;
	uint8_t binStatic[TISP_MAX_CACHE_BIN];
	uint8_t *binPath[TISP_MAX_CACHE_BIN];
} tisp_bin_attr_t;

typedef enum {
    TISP_T32 = 0,
    TISP_T33 = 1,
} soc_type;

typedef enum {
    TISP_LDC = 0,
    TISP_HLDC = 1,
    TISP_I2D = 2,
} ldc_mode_type;

typedef enum {
    LDC_I2D_0 = 0,
    LDC_I2D_90,
    LDC_I2D_180,
    LDC_I2D_270,
    LDC_I2D_MIRR,
    LDC_I2D_FLIP,
} ldc_i2d_angle;

typedef struct tisp_ldc_attr {
    ldc_mode_type ldcMode;
    ldc_i2d_angle ldcI2dAngle;
} tisp_ldc_attr_t;

typedef struct {
    soc_type socType;
	uint32_t bayer;
	uint32_t deirEn;
	uint16_t width;
	uint16_t height;
    uint16_t outWidth;
    uint16_t outHeight;
    uint16_t back4;
    uint16_t back5;
	char sensor[16];
	uint8_t wdrEn;
	uint8_t dnMode;
	uint8_t sensorId;
	uint8_t directMode;
	uint8_t ldcInsideEn;
	uint8_t ispMode;
	uint8_t mdnsZipRatio;
	uint8_t rawCache; /* 用来解决MDNS内存不够导致RAW数据抓不出来的问题。默认为０ */
    uint8_t back0;
    uint8_t back1;
    uint8_t back2;
    uint8_t back3;
	tisp_bin_attr_t stBinAttr;
	tisp_multis_sensor_attr_t stMultisSensorAttr;
    tisp_ldc_attr_t ldcAttr;
} tisp_init_par_t;

typedef struct {
        uint32_t tisp_wb_manual;
        uint32_t tisp_wb_rg;
        uint32_t tisp_wb_bg;
        uint32_t tisp_wb_rg_sta_global;
        uint32_t tisp_wb_bg_sta_global;
        uint32_t tisp_wb_rg_sta_weight;
        uint32_t tisp_wb_bg_sta_weight;
} tisp_wb_attr_t;

typedef struct _sensor_context_t
{
    int sensor_id;
    uint16_t again;
    uint16_t dgain;
    uint16_t again_x2;
    uint16_t dgain_coarse;
    uint16_t dgain_fine;
    uint16_t again_short;
    uint16_t it;
    uint16_t it_short;
    uint16_t dgain_short;
    uint8_t n_context;
    uint8_t wdr_mode;
    uint8_t column_buffer_gain_index;

} sensor_context_t;

typedef struct _image_resolution_t
{
    uint16_t width;
    uint16_t height;
} image_resolution_t;

typedef struct _sensor_param_t
{
    image_resolution_t total;
    image_resolution_t active;
    sensor_context_t sensor_ctx;
    int32_t  max_again;
    int32_t  max_dgain;
    int32_t  xoffset;
    int32_t  yoffset;
    int32_t  anti_flicker_pos;
    uint32_t fps;
    uint32_t min_fps;
    uint32_t max_fps;
    uint32_t min_integration_time;
    uint32_t max_integration_time;
    uint32_t max_integration_time_long;
    uint32_t integration_time_limit;
    uint32_t lines_per_second;
    uint32_t min_integration_time_short;
    uint32_t max_integration_time_short;
    uint32_t max_again_short;
    uint32_t max_dgain_short;
    uint16_t day_light_integration_time_max;

    uint8_t  integration_time_apply_delay;
    uint8_t  analog_gain_apply_delay;
    uint8_t  digital_gain_apply_delay;
    uint8_t  analog_gain_short_apply_delay;
    uint8_t  digital_gain_short_apply_delay;
    uint8_t  integration_time_short_apply_delay;
    uint8_t  mode;

} sensor_param_t;

typedef struct _sensor_control_t
{
    int32_t (*alloc_analog_gain)(int32_t gain, sensor_context_t *p_ctx);
    int32_t (*alloc_analog_gain_short)(int32_t gain, sensor_context_t *p_ctx);
    int32_t (*alloc_digital_gain)(int32_t gain, sensor_context_t *p_ctx);
    int32_t (*alloc_digital_gain_short)(int32_t gain, sensor_context_t *p_ctx);
    uint32_t (*alloc_integration_time)(uint32_t int_time, sensor_context_t *p_ctx);
    uint32_t (*fps_control)(uint8_t fps, sensor_param_t *param);
    uint32_t (*alloc_integration_time_short)(uint32_t int_time, sensor_context_t *p_ctx);
    uint32_t (*get_lines_per_second)(sensor_param_t *param);

    uint16_t (*get_normal_fps)(sensor_param_t *param);
    uint16_t (*read_black_pedestal)(int i, uint32_t gain);
    uint16_t (*get_id)(sensor_context_t *p_ctx);

    void (*set_integration_time)(uint16_t int_time, sensor_param_t *param);
    void (*set_integration_time_short)(uint16_t int_time, sensor_param_t *param);
    void (*start_changes)(sensor_context_t *p_ctx);
    void (*end_changes)(sensor_context_t *p_ctx);
    void (*set_analog_gain)(uint32_t again_reg_val, sensor_context_t *p_ctx);
    void (*set_analog_gain_short)(uint32_t again_reg_val, sensor_context_t *p_ctx);
    void (*set_digital_gain)(uint32_t dgain_reg_val, sensor_context_t *p_ctx);
    void (*set_digital_gain_short)(uint32_t dgain_reg_val, sensor_context_t *p_ctx);
    void (*set_mode)( uint8_t mode, sensor_param_t *param);
    void (*set_wdr_mode)(uint8_t wdr, sensor_param_t *param);
    void (*disable_isp)(sensor_context_t *p_ctx);
    void (*set_fps)(uint32_t fps, sensor_param_t* param);
    void (*hw_reset_disable)(void);
    void (*hw_reset_enable)(void);

} sensor_control_t;

typedef struct _sensor_attr_t {
    sensor_param_t sensor_param;
    sensor_control_t sensor_ctrl;
} sensor_attr_t;

typedef struct tisp_mem_cfg {
	uint32_t addrShare;
	uint32_t addrShareSize;
	uint32_t addrIsp;
	uint32_t addrIspSize;
	uint32_t addrRcfg;
	uint32_t addrRcfgSize;
	uint32_t mdnsZipRatio;
	uint16_t ipcCacheRow;
	uint16_t width;
	uint16_t height;
	uint8_t ldcInsideEn;
	uint8_t wdrEn;
	uint8_t memOpt;
	uint8_t sensorNum;
	uint8_t back0;
	uint8_t back1;
} tisp_mem_cfg_t;

void lib_tisp_init(uint8_t vinum, tisp_init_par_t *p);

void lib_tisp_stream_on(void);
void lib_tisp_debug_info(void);

uint32_t lib_tisp_sensor_init(uint8_t vinum, sensor_attr_t *sensor_init);
// in
int riscv_intp_handler_register(int irq, void *func);

uint32_t lib_tisp_get_isp_memory_space(uint8_t vinum, tisp_mem_cfg_t *p);
void lib_tisp_set_isp_memory_space(uint8_t vinum, tisp_mem_cfg_t *p);

void lib_tisp_vic_debug_info(void);

void lib_riscv_tisp_vic_start(void);

void lib_tisp_rcfg_switch_interrupt(uint8_t vinum);

void lib_tisp_stream_off(void);

void lib_tisp_event_process(uint8_t vinum);

void lib_tisp_vic_reset(void);
void lib_riscv_tisp_vic_stop(void);
int tx_isp_cpm_reset(void);

#endif /* __LIB_TISP_H__ */
