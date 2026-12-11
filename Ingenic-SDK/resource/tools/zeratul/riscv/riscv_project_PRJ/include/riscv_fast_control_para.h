#ifndef __RISCV_FAST_CONTROL_PARA_H
#define __RISCV_FAST_CONTROL_PARA_H

#include <stdint.h>

/* 小核 -> 大核快起的操控传参区：0x03FD5000，落在 SPL 加载窗口
 * 0x03B78000-0x04000000 的 resv_mem 内。只由小核写、大核 fast sample 读；
 * 大核声明在 linux-3.10 的 arch/mips/xburst/lib/isp/PRJ009/sample/common/
 * fast_sample_common_riscv.h，改这里要同步那边。
 * 与闭源 ISP 库的 _mips_para（lib_tisp.h）是两回事。 */
#define RISCV_FAST_CONTROL_PARA_ADDR  0x03FD5000U
#define RISCV_FAST_CONTROL_PARA_SIZE  0x100U
#define RISCV_FAST_CONTROL_PARA_HEAD    0x52464350U
#define RISCV_FAST_CONTROL_PARA_VERSION 1U

/* 小核照 tag 配过的 sensor 板级参数，交班给大核注册时用，免得两边各写一份。
 * 字段顺序照大核 IMPSensorInfo 排，前 16 字节是成员，其余 rsv 留白，整条 32 字节。
 * 负数 = 小核没这一项，大核保持自己 sample 里的值。 */
typedef struct sensor_info {
	int8_t i2c_addr;             // IMPI2CInfo.addr
	int8_t i2c_index;            // IMPI2CInfo.i2c_adapter_id
	int16_t reset_gpio;          // rst_gpio
	int16_t pwdn_gpio;           // pwdn_gpio
	int16_t power_gpio;          // power_gpio，小核不碰，恒 -1
	int16_t switch_gpio;         // switch_gpio，小核 main.c 配（多摄 MIPI switch），单/双摄恒 -1
	int16_t switch_gpio_state;   // switch_gpio_state，小核不碰，恒 -1
	int8_t sensor_interface;     // video_interface，tag 无来源，恒 -1
	int8_t mclk_index;           // mclk
	int8_t default_boot;         // 选哪张 init 寄存器表
	uint8_t rsv[16];
} sensor_info_t;

typedef struct __attribute__((aligned(256))) _riscv_fast_control_para {
	uint32_t head;
	uint32_t version;
	uint8_t  is_standby;
	uint8_t  rsv[7];
	sensor_info_t sensor_info[4];/* @0x10 大核注册 sensor 用（含出厂档位）*/
	uint32_t rsv2[8];
	uint32_t epoch_utc[4];       /* @0xB0 大核取时间前轮询 */
	uint32_t soft_ev[4];
} riscv_fast_control_para;

/* 大核那边按这些偏移取数，改字段顺序要在这里编译期失败，而不是在板端 */
typedef char _riscv_fcp_check_head  [__builtin_offsetof(riscv_fast_control_para, head)        == 0x00 ? 1 : -1];
typedef char _riscv_fcp_check_ver   [__builtin_offsetof(riscv_fast_control_para, version)     == 0x04 ? 1 : -1];
typedef char _riscv_fcp_check_stby  [__builtin_offsetof(riscv_fast_control_para, is_standby)  == 0x08 ? 1 : -1];
typedef char _riscv_fcp_check_sinfo [__builtin_offsetof(riscv_fast_control_para, sensor_info) == 0x10 ? 1 : -1];
typedef char _riscv_fcp_check_epoch [__builtin_offsetof(riscv_fast_control_para, epoch_utc)   == 0xB0 ? 1 : -1];
typedef char _riscv_fcp_check_soft  [__builtin_offsetof(riscv_fast_control_para, soft_ev)     == 0xC0 ? 1 : -1];
typedef char _riscv_fcp_check_size  [sizeof(riscv_fast_control_para)                          == 0x100 ? 1 : -1];
typedef char _sensor_info_check_size[sizeof(sensor_info_t)                                    == 32    ? 1 : -1];

/* 定义在 main.c */
extern volatile struct _riscv_fast_control_para* g_riscvFastControlPara;

#endif /* __RISCV_FAST_CONTROL_PARA_H */
