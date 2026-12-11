#ifndef __TAG_COMMON_H__
#define __TAG_COMMON_H__
/*
 * Copyright (c) 2024 Ingenic Semiconductor Co.,Ltd
 * Author:  <kwang@ingenic.com>
 * Attention: Developers should not modify the content of this file.
 *
 */

/*
 * V1.0.0 version
 *  | | |---Revision Version Number
 *  | |---Minor Version Number
 *  |----Major Version Number
 *
 * Major Version Number: Represents the major version of TAG and U-Boot.
 * When the major version number changes,it indicates significant changes to TAG and U-Boot, which may affect the application programs.
 *
 * Minor Version Number: Represents the minor version of TAG and U-Boot.
 * When the minor version number changes, it indicates the addition of new features or modifications to existing features in TAG and U-Boot.
 *
 * Revision Version Number: Represents the revision version of TAG and U-Boot.
 * When the revision version number changes, it indicates the presence of bugs in TAG and U-Boot that require fixing.
 *
 *
 * When the major version is updated, it means that U-Boot and TAG need to be updated together.
 * When the minor version is updated, it means that certain features are supported, and TAG and U-Boot can be updated independently.
 * When the revision version is updated, it means that certain bugs in TAG or U-Boot have been fixed, and there is no need for synchronous updating.
 * */
#define TAG_VERSION "V1.0.0"


#define GPIO_PA(n) (0*32 + n)
#define GPIO_PB(n) (1*32 + n)
#define GPIO_PC(n) (2*32 + n)
#define GPIO_PD(n) (3*32 + n)
/*Maximum number of IQ files supported per sensor.*/
#define MAX_SENSOR_NUMS		4
#define MAX_IQ_NUMS		4
#define MAX_SECTIONS_NUMS	4
#define PWM_CHN_NUM		4
/*header information alignment size.*/
#define TAG_IQ_HEAD_ALIG	1024
#define TAG_RISCV_HEAD_ALIG	64
#define LBZ_MAX_ATTR		256
#define GPIO_CFG_MAX		32
#define PWM_CFG_MAX		64
#define TABLE_CFG_MAX		128
/*Version check*/
#define SENSOR_INIT_VERSION	0x0001
#define SENSOR_TIME_VERSION	0x0001
#define START_TABLE_VERSION	0x0001
#define PWM_CFG_VERSION		0x0001
#define IQ_CFG_VERSION		0x0001
#define LDC_CONFIG_VERSION	0x0001
#define GPIO_CFG_VERSION	0x0001
#define TAG_ATTR_VERSION	0x0001

/*sensor setting reg*/
struct regval_list
{
	uint16_t reg_num;
	uint16_t value;
};

/*
 * len : sensor init file size
 * mclk : sensor mclk output
 * pin mask: MIPI/DVP Bits
 * index_max_len: all size
 *
 * */
struct sensor_init_setting_info
{
	uint32_t head;
	uint32_t version;	/*<SENSOR_INIT_VERSION*/
	int32_t len;
	uint32_t crc;
	uint32_t mclk_freq;
	uint32_t mclk_index;
	uint32_t index;
	uint32_t index_max_len;
	uint32_t pin_mask;
	uint32_t i2c_addr;
	uint32_t i2c_index;
	uint32_t reg_addr_size;
	uint32_t reg_value_size;
	uint16_t i2c_speed;	/* unit: KHz, default: 400 */
	uint8_t sensor_interface;
	uint8_t reserved[1];
	uint8_t data[0]; /* Just a way for get data */
};
struct sensor_win_size {
	struct regval_list *regs;
	uint32_t reg_size;
};
#define SENSOR_INIT_SETTING_SIZE	sizeof(struct sensor_init_setting_info)

/*The definitions related to the header information of the sensor IQ file.*/
typedef struct {
	uint32_t size;				/*< vaddr section size*/
	uint32_t offset;			/*< vaddr section offset*/
	uint32_t crc;				/*< vaddr section crc*/
}Sections;
typedef union {
	Sections section[MAX_SECTIONS_NUMS];	/*By default, section[0] is Day, section[1] is Night, section[2] is Day WDR.*/
	struct {
		uint32_t size;
		uint32_t offset;
		uint32_t crc;
	} attrs;				/*If the section does not exist, it means there is only one IQ file.*/
}VMAP;
typedef struct {
	uint8_t sections_cnt;
	VMAP vmap;
}IQ;
typedef struct {
	uint8_t iq_cnt;				/*<Number of IQ files corresponding to the sensor*/
	IQ iq_groups[MAX_IQ_NUMS];
}Sensor;
struct  __attribute__((aligned(TAG_IQ_HEAD_ALIG))) sensor_calibration_info {
	uint32_t head;				/*<IQ file header identifier. SSET*/
	uint32_t version;			/*<IQ_CFG_VERSION*/
	uint32_t head_crc;			/*<Header structure verification*/
	uint32_t uncomp_fw_crc;			/*<Uncompressed data verification*/
	uint32_t comp_fw_crc;			/*<Compressed data verification*/
	uint32_t uncomp_len;			/*<Uncompressed data length*/
	uint32_t com_len;			/*<Compressed data length*/
	uint32_t sensor_cnt;			/*<Number of effective sensors.*/
	uint32_t per_max_size;			/*<Maximum length of each IQ file.*/
	Sensor sensor[MAX_SENSOR_NUMS];
};
struct sensor_calibration_head {
	struct sensor_calibration_info info;
	uint8_t data[0]; /* Just a way for get data */
};
#define SENSOR_CALIBRATION_HEAD_SIZE	sizeof(struct sensor_calibration_head)

/*The definitions related to the header information of the sensor LDC config table file.*/
struct __attribute__((aligned(TAG_RISCV_HEAD_ALIG))) ldc_config_info {
	uint32_t head;				/*<LDC file header identifier. "LDCT"*/
	uint32_t version;			/*<LDC_CONFIG_VERSION*/
	uint32_t head_crc;			/*<Header structure verification*/
	uint32_t uncomp_fw_crc;			/*<Uncompressed data verification*/
	uint32_t comp_fw_crc;			/*<Compressed data verification*/
	uint32_t uncomp_len;			/*<Uncompressed data length*/
	uint32_t com_len;			/*<Compressed data length*/
	uint32_t sensor_cnt;			/*<Number of effective sensors.*/
	uint32_t per_max_size;			/*<Maximum length of each LDC config table.*/
};
struct ldc_config_head {
	struct ldc_config_info info;
	uint8_t data[0]; /* Just a way for get data */
};
#define LDC_CONFIG_HEAD_SIZE	sizeof(struct ldc_config_head)
#define LDC_CONFIG_HEAD_MAGIC	0x4c444354U /* "LDCT" */

enum {
	INPUT_DVP=0,
	INPUT_CSI0,
	INPUT_CSI1,
	INPUT_CSI0_CSI1,
	INPUT_INVAL,
};
/**
 * pr_order                 = PWDN_RESET_ORDER  \\The operation of PWDN is default before RESET.
 * pr_interval              = t2                \\The interval between the operations of PWDN and reset
 *
 * pwdn_pre_enable_time     = t0                \\Pull the PWDN GPIO pin high/low in advance according to the inverted output level of pwdn_gpio_status
 * pwdn_gpio_num            = GPIO_PA(19)       \\The pwdn_gpio_num is the sequence number of the PWDN pin. Writing -1 means that the PWDN function is completely invalid; otherwise, it is valid.
 * pwdn_gpio_status         = LOW_ENABLED       \\PWDN enable level. high/low
 * pwdn_delay               = t1                \\The PWDN pin maintains the output level according to pwdn_gpio_status for a certain duration.
 *
 * reset_pre_enabled_time   = t3
 * reset_gpio_num           = GPIO_PA(18)
 * reset_gpio_status        = LOW_ENABLED
 * reset_delay              = t4
 *
 * end_delay                = t5                \\The additional delay time after operating PWDN and RESET.
 *
 * Note: that the unit of t is milliseconds.
 *
 *|
 *|             <---t0--->
 *|1            ----------          --------------------------------------------
 *|             |        |<---t1--->|
 *|0  PWDM ------        ------------
 *|
 *|                                 |<t2>|                        |<t5>|
 *|                                      <---t3--->
 *|
 *|1                                     ----------           ------------------
 *|                                      |        | <---t4--->|
 *|0  RESET-------------------------------        -------------
 *|
 *|-------------------------------------------------------------------------->times
 * */
#define PWDN_RESET_ORDER  0
#define RESET_PWDN_ORDER  1
#define HIGH_ENABLED      1
#define LOW_ENABLED       0
struct sensor_timming_control
{
	uint32_t version;		/*SENSOR_TIME_VERSION*/
	uint32_t pr_order;
	uint32_t pr_interval;

	uint32_t pwdn_pre_enable_time;
	int32_t pwdn_gpio_num;
	uint32_t pwdn_gpio_status;
	uint32_t pwdn_delay;

	uint32_t reset_pre_enable_time;
	int32_t reset_gpio_num;
	uint32_t reset_gpio_status;
	uint32_t reset_delay;

	uint32_t end_delay;
	uint8_t data[0]; /* Just a way for get data */
};
#define SENSOR_TIMMING_SIZE sizeof(struct sensor_timming_control)

typedef union {
	uint16_t data;
	struct{
		uint16_t pin_mask:8;
		uint16_t output:1;
		uint16_t pullup:1;
		uint16_t pulldown:1;
		uint16_t enable:1;
	};
}gpio_request;

struct __attribute__((aligned(GPIO_CFG_MAX))) gpio_user_config{
	gpio_request gpio[8];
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

struct vol_start_value_table {
	uint32_t vol0;
	uint32_t value;
};
#define ACTIVE_LIBZ_SIZE	sizeof(struct libz_attr_group)
#define ACTIVE_GPIO_SIZE	sizeof(struct gpio_user_config)
#define ACTIVE_PWM_SIZE		sizeof(struct pwm_config)
#define ACTIVE_TAB_SIZE		sizeof(struct vol_start_value_table_info)

#endif /* __TAG_COMMON_H__ */
