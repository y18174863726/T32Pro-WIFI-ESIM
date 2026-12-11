#ifndef __FAST_SAMPLE_COMMON_H__
#define __FAST_SAMPLE_COMMON_H__

#include <linux/types.h>
#include <linux/kernel.h>
#include <linux/printk.h>
#include <linux/delay.h>

#include "fast_start_params.h"
#include "fast_sample_common_osd.h"
#include "fast_imp_isp.h"
#include "fast_imp_framesource.h"
#include "fast_imp_frame_thread.h"
#include "fast_imp_kernel_encoder.h"
#include "fast_imp_core.h"

typedef int int32_t;
typedef unsigned int uint32_t;

#define SENSOR_NUM_MAX 4
#define FS_CHN_MAX 12
#define ENC_CHN_MAX 12

/* 每个 sensor 固定三个 framesource 通道，FS_CHN_MAX = SENSOR_NUM_MAX * 3 */
#define FS_CHN_PER_SENSOR 3
/* 当前配置下实际使能的通道总数 */
#define FS_CHN_NUM(sensor_number) ((sensor_number) * FS_CHN_PER_SENSOR)

#define DEBUG_TTFF(a, b, c) printk("TTFF %s:%d %s:%d\n", a, b, (c==NULL? " " : c), *(volatile uint32_t *)0xb0002078 * 1024 / 24000 )  //TCU3用于快起计时

/* TODO params */
/* int use_num_sensor; */
/* int check_sensor_num; */
/* unsigned long ir_switch_mode; */
/* unsigned long ir_threshold_min; */
/* unsigned long ir_threshold_max; */
/* unsigned long photosensitive_value; */
/* unsigned long isp_debug_flag; */
/* unsigned long isp_skip_count; */
/* unsigned long isp_discard_count; */
/* unsigned long direct_mode_save_kernel_ch1; */
/* unsigned long Joint_mode; */

typedef struct {
	int camera_mode;
	int use_num_sensor;
	unsigned long sensor_number;
	unsigned long i2c_num;

	struct {
		int is_run;
		int is_pass;
		void *g_tisp_para;
	} riscv;

	int is_night;
	int ldc_enable;
	struct {
		struct {
			int width;
			int height;

			unsigned long calibration_mode;
		} sensor;

		unsigned int sensor_wdr_mode;
		unsigned int user_wdr_mode;
		unsigned int debug_3a_print_count;
		unsigned int debug_3a_print_interval;

		IMPISPLDCInitOnlineAttr ldc_online;
	} isp[SENSOR_NUM_MAX];

	int direct_mode;
	struct {
		unsigned long width;
		unsigned long height;
		unsigned long max_width;
		unsigned long max_height;
		unsigned long nrvbs;
		unsigned int debug;
	} fchannel[FS_CHN_MAX];

	struct {
		VPUPayloadType type;
		unsigned int Iqp;
		unsigned int Pqp;
	} kenc[ENC_CHN_MAX];
} FastInitParam;
extern FastInitParam fast_param;

struct chn_conf{
        unsigned int enable;
        IMPFSChnAttr fs_chn_attr;
};
extern struct chn_conf g_chn[FS_CHN_MAX];

struct tx_isp_sensor_fast_attr {
	char name[16];
	int i2c_addr;
	int width;
	int height;
	int wdr;
	int (*init_sensor)(void);
	void (*exit_sensor)(void);
};

enum IR_STATUS{
	IR_STATUS_DAY		= 0 << 0,//day mode
	IR_STATUS_NIGHT		= 1 << 0,//night mode
	IR_STATUS_LED_CLOSE	= 1 << 4,//White light, daytime
	IR_STATUS_LED_OPEN	= 2 << 4,//White light, nighttime
	IR_STATUS_IGNORE=IR_STATUS_NIGHT+IR_STATUS_LED_OPEN,
};

typedef enum {
        IMPISP_FAST_LINEAR_DAY = 0,
        IMPISP_FAST_LINEAR_NIGHT,
        IMPISP_FAST_WDR_DAY,
        IMPISP_FAST_WDR_NIGHT,
} fast_isp_linear_wdr_iq_id;

extern int tx_isp_init(void);

extern const char *const tx_isp_fast_sample_tag;

int32_t fast_sample_init(void);
int32_t tx_isp_riscv_hf_apply_tiziano_result(void);
int32_t fast_sample_isp_init(void);
int32_t fast_sample_isp_streamon(void);
int32_t fast_sample_framesource_streamon(void);
int32_t fast_sample_framesource_init(void);
int32_t fast_sample_enc_kernel_streamon(void);
int32_t fast_sample_proc_create(void);

/*
 * 释放本次快起申请的资源与线程，由 /proc/fast 的 FAST_IOC_RELEASE 触发。
 * 按依赖倒序：帧线程 -> 编码通道 -> FrameSource -> rmem 记账链表。
 * 幂等，只能在进程上下文调用（内部会睡眠）。
 */
int32_t fast_sample_release(void);

/*
 * 帧处理线程的公共零件（sample/common/fast_sample_frame_handler.c）。
 * 注册与启动由各变体的 tx_isp_init_fast() 自行编排：先按需 Register，
 * 最后调 IMP_FrameThread_Start()。
 */
int fast_sample_frame_chn_enabled(int chn);
int fast_sample_frame_chn_joint_base(int chn);
int fast_sample_frame_register_enc(void);
int fast_sample_frame_register_dbg(void);
int fast_frame_enc_handler(void *arg);
int fast_frame_dbg_handler(void *arg);

int8_t get_sensor_start_iq_index(int sensor_index);
int32_t get_sensor_section_num(int sensor_index, int iq_index);
uint8_t *get_sensor_setting(int sensor_index, int iq_index, int iq_section);
uint32_t get_sensor_setting_len(int sensor_index, int iq_index, int iq_section);
void get_sensor_setting_md5(int sensor_index, int iq_index, int iq_section);
uint8_t *get_sensor_ldc_data(int sensor_index);
uint32_t get_sensor_ldc_size(int sensor_index);

#endif /* __FAST_SAMPLE_COMMON_H__ */
