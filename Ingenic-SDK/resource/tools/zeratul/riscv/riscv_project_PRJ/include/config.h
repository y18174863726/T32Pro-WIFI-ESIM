#ifndef __CONFIG_H
#define __CONFIG_H

#include "stdint.h"
#include <stdbool.h>
#include "lib_tisp.h"
#include "riscv_fast_control_para.h"
#include "riscv_gpio.h"

#define RISCV_VERSION "V1.0.0"
/* #define CONFIG_FPGA */

/* 板级硬件。 */
//I2C配置 定义I2C0选择i2c0 定义I2C1 选择i2c1
#define I2C0
#define VI_MAX 4

/* 运行窗口与参数区地址。 */
/* 小核代码段地址范围，也是它自己的运行空间。 */
#define RISCV_INITRAM_START 0x03B78000U
#define RISCV_INITRAM_END 0x04000000U

#define MIPS_PARA_ADDR 0x03FBC000U
#define MIPS_PARA_SIZE 0x4000U
#define RISCV_PARA_ADDR 0x03FCC000U
#define USER_PARA_ADDR 0x03FDC000U

/* 与大核的交接消息。 */
#if SOC_PRJ008
#define RISCV_TO_HOST_PARA_MSG 0
#define RISCV_TO_HOST_DONE_MSG 1
#else
#define RISCV_TO_HOST_FLAG_MASK 0x0000000fU
#define RISCV_TO_HOST_DONE_FLAG 0x00000001U
#define RISCV_TO_HOST_ADDR_MASK (~RISCV_TO_HOST_FLAG_MASK)
#define RISCV_TO_HOST_PARA_MSG ((uint32_t)mips_para_t[0] & RISCV_TO_HOST_ADDR_MASK)
#define RISCV_TO_HOST_DONE_MSG (RISCV_TO_HOST_PARA_MSG | RISCV_TO_HOST_DONE_FLAG)
#endif

/* 功能开关。 */
#define SWITCH_ENABLE 0 //高帧率小图切大图使能
#define SOFT_PH_ENABLE 1 //软光敏使能
#define MDNS_ENABLE 0 //3D降噪使能

/*用户自定义*/
/*自行定义二次测光的示例代码*/
#define USER_SECOND_AE_ENABLE 0 //二次测光使能


/* SDIO 通路配置 */
#define CONFIG_RISCV_SDIO 0
#define RISCV_AETABLE_LEN 300

#define ISP_FRAME_NUM 1

#define ISP_STOP_EXTRA_COND

/* #if SOC_PRJ008 */
/* #define ISP_STOP_EXTRA_COND && g_awbCount[0] > 0 */
/* #endif */

#ifndef RISCV_STANDBY_ENABLE
#define RISCV_STANDBY_ENABLE 0
#endif

#define GET_TIME_FROM_WIFI 0

#if GET_TIME_FROM_WIFI
#define RISCV_GET_UTC_UART_INDEX       0
#define RISCV_GET_UTC_UART_TX_GPIO     GPIO_PC(8)
#define RISCV_GET_UTC_UART_RX_GPIO     GPIO_PC(9)
#define RISCV_GET_UTC_UART_GPIO_FUNC   GPIO_FUNC_0
#define RISCV_GET_UTC_UART_BAUD        921600
#endif // GET_TIME_FROM_WIFI

/* 日志。 */
/*  日志级别, 定义在 log.h 中
	#define RISCV_LOG_OFF	0   全关
	#define RISCV_LOG_WARN	1   只留告警
	#define RISCV_LOG_INFO	2   摘要 （软光敏配置 + 每帧 3A）
	#define RISCV_LOG_DEBUG	3   详细
	#define RISCV_LOG_TRACE	4   全量
*/

#define RISCV_LOG_DEFAULT RISCV_LOG_INFO

// Logread 调试相关宏定义
#define DEBUG_LOGREAD_EN 1
//#define g_logReadAddr ((128-5) * 1024 * 1024 + 512 * 1024) // 127.5M
extern uint32_t g_logReadAddr;
#define LOGREAD_MAX_SIZE (32 * 1024)
// 串口调试相关宏定义
#define UART_DEBUG_EN 0

// T32Pro 串口调试 GPIO 定义
#if UART_DEBUG_EN
//#define UART0_DEBUG_PC08
//#define UART0_DEBUG_PB22

//#define UART1_DEBUG_PA06
#define UART1_DEBUG_PB23

//#define UART2_DEBUG_PA10
//#define UART2_DEBUG_PA13
#endif // UART_DEBUG_EN

/* 结构体。 */
typedef struct _awb_start{
	unsigned int rgain;
	unsigned int bgain;
} tisp_awb_start_t;

struct __attribute__((aligned(256))) _riscv_param{
	unsigned int adc;
	unsigned int ev;
	unsigned int tag_addr;
	unsigned int isp_addr;
	unsigned int isp_dgain;
	unsigned int tuning_mode;
	tisp_awb_start_t awb_start;
	void *sensor_init_addr;
	void *iq_data;/*对于T32节省memcpy时间,直接用解压后的数据地址*/
	void *iq_attr;/*预留,给数据地址上文件分布*/
	unsigned int ae_ev_step[4];
	bool mask_boot_funcs;/*由uboot 告诉riscv 状态, true代表已经屏蔽uboot功能,false代表正常执行uboot功能*/
	unsigned char spl_sensor_setting; /*uboot 下不下 setting。*/
	unsigned char sensor_setting_done; /*uboot 下完该摄序列后置 1。*/
	unsigned char reserved[1];
	void *ldc_data;/*LDC 表解压后数据地址。*/
};

/* 别处定义的符号。 */
/* extern uint32_t AE_DMA_DATA_DDR_ADDR  ; */
/* extern uint32_t AWB_DMA_DATA_DDR_ADDR ; */
extern volatile struct _mips_para* mips_para_t[4];
/**
 * 主CPU传递给RISC-V的参数存放的地址
 */
extern volatile struct _riscv_param* riscv_param_t[4];
/* 定义在 main.c，取值 SENSOR_NUM。 */
extern int g_sensorNum;
/* 定义在 main.c，取值 SWITCH_ENABLE；1 表示小图切大图。 */
extern unsigned int g_switchSetting;
/* 定义在 main.c，每个 sensor 的 AWB 收敛次数。 */
extern unsigned int g_awbCount[4];

#endif // __CONFIG_H
