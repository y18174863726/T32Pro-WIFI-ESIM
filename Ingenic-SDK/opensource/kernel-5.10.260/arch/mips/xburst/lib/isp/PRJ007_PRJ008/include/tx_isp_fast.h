#ifndef __TX_ISP_FAST_H__
#define __TX_ISP_FAST_H__

#include <linux/list.h>
//#include "tx_isp_fw_common.h"

#define TX_ISP_NRVBS                2
#define TX_ISP_FRAME_BUFFER_IGNORE_NUM 1    // 顺序丢帧
#define FRAME_CHANNEL_DEF_WIDTH 1920
#define FRAME_CHANNEL_DEF_HEIGHT 1080
#define VI_MAX 4
#define FS_CHN_MAX 12
/* char buf[256]; */

#define DEBUG_TTFF(a, b, c) ISP_WARNING("TTFF %s:%d %s:%d\n", a, b, (c==NULL? " " : c), *(volatile uint32_t *)0xb0002078 * 1024 / 24000 )  //TCU3用于快起计时

#define ALIGN_BLOCK_SIZE (1 << 12)
#define ALIGN_ADDR(base) (((base)+((ALIGN_BLOCK_SIZE)-1))&~((ALIGN_BLOCK_SIZE)-1))
#define ALIGN_SIZE(size) (((size)+((ALIGN_BLOCK_SIZE)-1))&~((ALIGN_BLOCK_SIZE)-1))

enum camera_mode {
	SINGLE_CAMERA = 0,
	DUAL_CAMERA,
	TRIPLE_CAMERA,
	QUAD_CAMERA,
};

struct add_sensor {
	const char *name;
	const char *wdr_mode;
	const int h_id;
	const int l_id;
	int (*sensor_init)(void);
	char (*add_sensor_get_name)(void);
	char (*add_sensor_get_i2c_addr)(void);
	struct list_head list;
};

struct tx_isp_sensor_fast_attr {
	char name[16];
	int i2c_addr;
	int width;
	int height;
	int wdr;
	int (* init_sensor)(void);
	void (* exit_sensor)(void);
};

struct tx_isp_callback_ops {

	int (*tx_isp_start_device)(struct tx_isp_module *module);

	/**
	 * 内核高帧率小图模式,切换流程
	 * 返回值：0 成功， 1 失败
	 */
	int (*tx_isp_kernel_hf_resize)(void);

	/**
	 * Riscv高帧率小图模式,切换准备
	 * 返回值：0 成功， 1 失败
	 */
	int (*tx_isp_riscv_hf_prepare)(void);

	/**
	 * Riscv高帧率小图模式,切换流程
	 * 返回值：0 成功， 1 失败
	 */
	int (*tx_isp_riscv_hf_resize)(void);

	/**
	 * The first camera
	 * 帧完成中断回调函数
	 * count: 帧数
	 * 返回值：0 成功， 1 失败
	 * 说明：该函数为中断函数，切勿作复杂处理
	 */
	int (*tx_isp_frame0_done_int_handler)(int count);

	/**
	 * The second camera
	 * 帧完成中断回调函数
	 * count: 帧数
	 * 返回值：0 成功， 1 失败
	 * 说明：该函数为中断函数，切勿作复杂处理
	 */
	int (*tx_isp_frame1_done_int_handler)(int count);

	/**
	 * The third camera
	 * 帧完成中断回调函数
	 * count: 帧数
	 * 返回值：0 成功， 1 失败
	 * 说明：该函数为中断函数，切勿作复杂处理
	 */
	int (*tx_isp_frame2_done_int_handler)(int count);

	/**
	 * The fourth camera
	 * 帧完成中断回调函数
	 * channel 通道号，buffer_index 缓存缓冲区位置
	 * 返回值：0 成功， 1 失败
	 * 说明：该函数为中断函数，切勿作复杂处理
	 */
	int (*tx_isp_frame3_done_int_handler)(int count);

	/**
	 * channel完成中断回调函数
	 * count: 帧数
	 * 返回值：0 成功， 1 失败
	 * 说明：该函数为中断函数，切勿作复杂处理
	 */
	int (*tx_isp_channel_done_int_handler)(int channel, int buffer_index);
};

extern int zeratul_open;
extern int atlas_open;
extern int kernel_encode;
int riscv_printf(void);
extern int g_is_night;
extern unsigned long rememAddrCh[4];
extern unsigned long virYAddr0;
extern unsigned long virYAddr1;
extern unsigned long kernel_save_ch0;
extern unsigned long kernel_save_ch1;
extern unsigned long frame_channel_width[12];
extern unsigned long frame_channel_height[12];
extern unsigned long frame_channel_nrvbs[12];
extern unsigned long direct_mode_save_kernel_ch1;
extern int sensor_wdr_mode;
extern int sensor_number;
extern int camera_mode;
extern int use_num_sensor;
extern unsigned int user_wdr_mode;
extern struct tx_isp_sensor_fast_attr fast_sensors[VI_MAX];
extern struct tx_isp_callback_ops g_tx_isp_callback_ops;
extern struct add_sensor  *sensors[8];
extern unsigned long bufferSize0;
extern unsigned long bufferSize1;
extern char isp_buf_len[64 * VI_MAX];
extern char ivdc_buf_len[64];
extern char wdr_buf_len[64];
extern int vpuBs_size;
extern struct tx_isp_module *g_isp_module;
extern uint32_t g_start_sensor_inttime;
extern uint32_t g_start_sensor_again;
extern uint32_t g_start_isp_dgain;
extern uint32_t g_start_isp_ev;
extern uint32_t g_sec_start_isp_ev;
extern uint32_t g_discard_frame;
extern int g_debug_per_frame;
extern int g_debug_frame_count;
extern int g_sensor_expo_switch;
extern struct miscdevice *g_f_mdev[12];
extern struct tx_isp_frame_sources *global_fs;

void  release_sensor_setting(int sensor_index, int iq_index, int iq_section);
int8_t get_sensor_start_iq_index(int sensor_index);
int32_t get_sensor_section_num(int sensor_index, int iq_index);
uint8_t *get_sensor_setting(int sensor_index, int iq_index, int iq_section);
uint32_t get_sensor_setting_len(int sensor_index, int iq_index, int iq_section);
void get_sensor_setting_md5(int sensor_index, int iq_index, int iq_section);
int add_sensor_chose(void);
int VPU_Encoder_SendFrame(int chnNum);
#endif /* __TX_ISP_FAST_H__  */
