#ifndef __TAG_H__
#define __TAG_H__

#include <riscv_isp.h>

/*Maximum number of IQ files supported per sensor.*/
#define MAX_SENSOR_NUMS		4
#define MAX_IQ_NUMS		4
#define MAX_SECTIONS_NUMS	4
#define PWM_CHN_NUM		4
/*header information alignment size.*/
#define TAG_RISCV_HEAD_ALIG	64
#define TAG_IQ_HEAD_ALIG	1024
#define LBZ_MAX_ATTR		256
#define GPIO_CFG_MAX		64
#define PWM_CFG_MAX		64
#define TABLE_CFG_MAX		128
#define TAG_INFO_ATTR_ALIG	256
/*Version check*/
#define SENSOR_INIT_VERSION	0x0001
#define SENSOR_TIME_VERSION	0x0001
#define START_TABLE_VERSION	0x0001
#define PWM_CFG_VERSION		0x0001
#define IQ_CFG_VERSION		0x0001
#define GPIO_CFG_VERSION	0x0001

enum {
	SENSOR0_INDEX = 0,
	SENSOR1_INDEX,
	SENSOR2_INDEX,
	SENSOR3_INDEX,
	SENSOR_NUM_MAX,
};

typedef union {
	uint16_t data;
	struct{
		uint16_t pin_mask:8;
		uint16_t output:1;
		uint16_t pullup:1;
		uint16_t pulldown:1;
		uint16_t enable:1;
	};
}gpio_request_t;

struct __attribute__((aligned(GPIO_CFG_MAX))) gpio_user_config{
	gpio_request_t gpio[8];
};

typedef union {
	int16_t gpio_func;
	struct{
		uint16_t enable:1;
		uint16_t chn_mode:2;
		uint16_t port:2;
		uint16_t func:2;
		uint16_t pins:8;
	};
}pwm_gpio_def;

struct __attribute__((aligned(PWM_CFG_MAX)))pwm_config{
	uint32_t version;		/*<PWM_CFG_VERSION*/
	uint32_t pwm_clk_source_rate;
	uint8_t pwm_enable;
	uint32_t period_ns[PWM_CHN_NUM];
	uint32_t duty_ns[PWM_CHN_NUM];
	pwm_gpio_def gpio[PWM_CHN_NUM];
};

struct  __attribute__((aligned(TABLE_CFG_MAX))) vol_start_value_table_info {
	uint32_t head;
	uint32_t version;		/*<START_TABLE_VERSION*/
	uint32_t crc;
	int32_t table_offset;
	int32_t len_day_table;
	int32_t len_night_table;
	int32_t len_res1_table;
	int32_t len_res2_table;
	/**
	 * gpio_led_mode:
	 * = -1: Uncontrolled
	 * = 0: High level: light on, low level: light off
	 * = 1: High level: light off, low level: light on
	 *  gpio_led:
	 *  =E.g GPIO_PA(N), N 0~31
	 */
	int32_t gpio_led_mode;
	int32_t gpio_led;
	/**
	 * gpio_ircut_mode:
	 * = -1: not control
	 * = 0: Voltage level trigger mode, gpio_ircut_p high level gpio_ircut_n low level, switch to night vision.
	 * = 1: Voltage level trigger mode, gpio_ircut_p high level gpio_ircut_n low level, switch to night vision.
	 * = 2: Edge trigger mode, gpio_ircut_edge rising edge trigger to switch to night vision
	 * = 3: Edge trigger mode, gpio_ircut_edge falling edge trigger to switch to night vision
	 */
	int32_t gpio_ircut_mode;
	int32_t gpio_ircut_p;
	int32_t gpio_ircut_n;
	int32_t gpio_ircut_edge;
	/*
	 * Hard light sensitivity parameter configuration
	 * */
	int32_t adc_value;		/*< Day and night vision switching threshold, if the value is less than 0, it is not controlled */
	int32_t adc_direction;		/*< 0: night vision when below threshold, 1: night vision when above threshold */
	int32_t adc_ref;		/*< Reference voltage for AD conversion, default is 1800. Can be manually adjusted based on actual voltage value.*/
	/*
	 * White light configuration
	 * */
	int16_t gpio_white_led_trigger;	/*<Trigger level*/
	int16_t gpio_white_led;		/*<Trigger pin*/
	/*
	 * Configure key to trigger entry into the recover system
	 * */
	int16_t recovery_gpio;		/*<Trigger pin*/
	int16_t recovery_trigger_level;	/*<Trigger level*/
	/*
	 * swtich GPIO
	 * */
	int16_t switch_config_gpio;	/*<IC switch pin configure*/
	int16_t switch_default_level;	/*<IC switch default level*/
};

struct __attribute__((aligned(LBZ_MAX_ATTR))) attr_group{
	struct vol_start_value_table_info info;
	struct pwm_config pwmc;
	struct gpio_user_config gpioc;
};
struct libz_attr_group{
        struct attr_group attr;
        uint8_t data[0]; /* Just a way for value */
};

#define MAX_TAG_ITER_MA_SIZE				(32 * 1024)
#define MAX_HEAD_SIZE					4 /* head size for each segment */
#define TAG_HEAD					0xa108c309
#define TAG_END						0x55aacc33
#define TAG_INFO_HEAD				0xd5b9f3a0

extern char *g_envP ;
extern struct vol_start_value_table_info g_startAeTable[SENSOR_NUM_MAX];
extern struct vol_start_value_table g_startAeTableData[VI_MAX][RISCV_AETABLE_LEN];
extern struct pwm_config g_startPwmCfg[SENSOR_NUM_MAX];

extern int g_riscvNum;
extern int g_mdnsEn;
extern int g_softPhStartEv[4];
extern int g_softSecEv[4];
extern int g_irMode;
extern int g_evValue[2];

extern int g_hvflipMode[SENSOR_NUM_MAX];
#define GET_STARTTABLE_INFO(G,I) \
	do{ \
		G = &g_startAeTable[I]; \
		if(!G){ \
			printf("%s %d is NULL\n",__func__,__LINE__); \
		} \
	}while(0);

#define GET_STARTTABLE_PWM(G,I) \
	do{ \
		G = &g_startPwmCfg[I]; \
		if(!G){ \
			printf("%s %d is NULL\n",__func__,__LINE__); \
		} \
	}while(0);

#define GET_STARTTABLE_GPIO(G,I) \
	do{ \
		G = &g_startGpioCfg[I]; \
		if(!G){ \
			printf("%s %d is NULL\n",__func__,__LINE__); \
		} \
	}while(0);

#define GET_NEXT_AETAB(name)\
	(name->data + VOL_START_TABLE_SIZE * (name->attr.info.len_day_table + name->attr.info.len_night_table + \
	name->attr.info.len_res1_table + name->attr.info.len_res2_table))


struct __attribute__((aligned(TAG_INFO_ATTR_ALIG))) tag_info_attr{
	uint32_t head;
	uint32_t head_crc;
	uint32_t version;
	uint32_t tag_mtd_size;
	//64KB
	uint32_t head_size;
	uint32_t sensor_size;
	uint32_t cmdline_size;
	uint32_t boot_size;
	uint32_t uesr_size;
	uint32_t aetable_size;
	uint32_t fw_size;
	uint32_t env_size;
	uint32_t head_offset;
	uint32_t sensor_offset;
	uint32_t cmdline_offset;
	uint32_t boot_offset;
	uint32_t uesr_offset;
	uint32_t aetable_offset;
	uint32_t fw_offset;
	uint32_t env_offset;
	//calibration
	uint32_t calibration_bin_offset;
	uint32_t calibration_bin_total_size;
	uint32_t calibration_bin_is_comp;
	uint32_t calibration_bin_without;
	uint32_t calibration_bin_nums;
	//riscv
	uint32_t riscv_fw_offset;
	uint32_t riscv_fw_total_size;
	uint32_t riscv_fw_is_comp;
	uint32_t riscv_fw_without;
	uint32_t riscv_fw_nums;
	//option riscv and calibration index
	uint32_t cr_switch_index;
	//One device, one camera. There are multiple devices.
	uint32_t multi_cameras;
	//There are several cameras on the device.
	uint32_t cameras_on_dev;
	bool mask_boot_funcs;
	uint32_t end;
};
struct tag_info_head {
	struct tag_info_attr attr;
	uint8_t data[0]; /* Just a way for get data */
};
extern struct tag_info_head g_tagHeadGlobal;
#define TAG_INFO_HEAD_SIZE	sizeof(struct tag_info_head)

#define CONCAT(a, b) a ## b
#define GET_TAG_BLOCK_STATUS(B) g_tagHeadGlobal.attr.CONCAT(B,_is_comp)
#define GET_TAG_BLOCK_WITHOUT(B) (g_tagHeadGlobal.attr.CONCAT(B,_without) & 0xffffffff)

#define GET_TAG_BLOCK_OFFSET(B) g_tagHeadGlobal.attr.CONCAT(B,_offset)
#define GET_TAG_BLOCK_SIZE(B) g_tagHeadGlobal.attr.CONCAT(B,_total_size)
#define SET_TAG_BLOCK_OFFSET(V,B) g_tagHeadGlobal.attr.CONCAT(B,_offset) = V

#define GET_TAG_BLOCK_NUMS \
	(g_tagHeadGlobal.attr.cameras_on_dev)

/*error code*/
#define TAG_ITERM_ERROR             (0)
#define TAG_CMDLINE_ERROR           (1)
#define TAG_ENV_ERROR               (2)
#define TAG_SENSOR_SETTING_ERROR    (3)
#define TAG_AE_TABLE_ERROR          (4)
#define TAG_BOOTINFO_ERROR          (5)
#define TAG_RISCV_ERROR             (6)
#define TAG_IQ_ERROR                (7)
#define TAG_ALL_ITERM_ERROR         (16)
#define TAG_BACKUP_ERROR            (24)

#define TAG_MAIN_HEAD_ERROR		(-1)
#define TAG_SEC_HEAD_ERROR		(-2)
#define TAG_INFO_CRC_ERROR		(-3)
#define TAG_BLOCK_ERROR			(-4)

#define RISCV_LZMA_TIMEOUT		(-1)
#define RISCV_HEAD_ERROR		(-2)
#define RISCV_CRC1_ERROR		(-3)
#define RISCV_CRC2_ERROR		(-4)

#define IQ_LZMA_TIMEOUT			(-1)
#define IQ_HEAD_ERROR			(-2)
#define IQ_CRC1_ERROR			(-3)
#define IQ_CRC2_ERROR			(-4)


#define TAG_ERROR_HEAD_PRINTF(X)	"E:tagt="#X
#define TAG_ERROR_CMD_PRINTF(X)		"E:cmd="#X
#define TAG_ERROR_ENV_PRINTF(X)		"E:env="#X
#define TAG_ERROR_SES_PRINTF(X)		"E:sens="#X
#define TAG_ERROR_ATAB_PRINTF(X)	"E:atab="#X
#define TAG_ERROR_BITF_PRINTF(X)	"E:btif="#X
#define TAG_ERROR_SYS_PRINTF(X)		"E:sysl="#X
#define TAG_ERROR_RIS_PRINTF(X)		"E:ris="#X
#define TAG_ERROR_RISCV_PRINTF(X)	"E:riscv="#X
#define TAG_ERROR_IQ_PRINTF(X)		"E:IQ="#X

#define MAX_HEAD_SIZE					4 /* head size for each segment */

extern unsigned int g_memSize;
extern unsigned int g_rmemSize;
extern unsigned int g_rmemStart;
/* extern int sensor_num; */

int load_tag(char *tag_buf);
void load_tag_params(void);

#endif
