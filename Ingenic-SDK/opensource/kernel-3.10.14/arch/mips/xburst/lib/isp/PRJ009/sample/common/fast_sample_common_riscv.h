#ifndef __FAST_SAMPLE_COMMON_RISCV_H__
#define __FAST_SAMPLE_COMMON_RISCV_H__

#include <linux/types.h>
#include <linux/kernel.h>
#include <linux/printk.h>

typedef int int32_t;
typedef unsigned int uint32_t;

#define TX_ISP_RISCV_CCU_BASE             0xb2220000U
#define TX_ISP_RISCV_CCU_TO_HOST          ((volatile unsigned int *)(uintptr_t)(TX_ISP_RISCV_CCU_BASE + 0x3U * 4U))
#define TX_ISP_RISCV_PARA_HEAD_MAGIC      0x55aaaa55U
#define TX_ISP_RISCV_PARA_STRIDE          0x4000U
#define TX_ISP_RISCV_PARA_SLOTS           4U
#define TX_ISP_RISCV_TO_HOST_FLAG_MASK    0x0000000fU
#define TX_ISP_RISCV_TO_HOST_DONE_FLAG    0x00000001U
#define TX_ISP_RISCV_TO_HOST_ADDR_MASK    (~TX_ISP_RISCV_TO_HOST_FLAG_MASK)
#define TX_ISP_RISCV_HEAD_OFFSET          0U
#define TX_ISP_RISCV_IS_NIGHT_OFFSET      sizeof(uint32_t)

#define TX_ISP_RISCV_FAST_CONTROL_PARA_BASE    0x03FD5000U
#define TX_ISP_RISCV_FAST_CONTROL_PARA_HEAD    0x52464350U
#define TX_ISP_RISCV_FAST_CONTROL_PARA_VERSION 1U

#define TX_ISP_ZERATUL_DEBUG_FRAME_COUNT 40U
#define TX_ISP_ZERATUL_DEBUG 0

struct tx_isp_riscv_sensor_info {
	__s8  i2c_addr;
	__s8  i2c_index;
	__s16 reset_gpio;
	__s16 pwdn_gpio;
	__s16 power_gpio;
	__s16 switch_gpio;
	__s16 switch_gpio_state;
	__s8  sensor_interface;
	__s8  mclk_index;
	__s8  default_boot;
	__u8  rsv[16];
};

struct tx_isp_riscv_fast_control_para {
	__u32 head;
	__u32 version;
	__u8  is_standby;
	__u8  rsv[14];
	struct tx_isp_riscv_sensor_info sensor_info[TX_ISP_RISCV_PARA_SLOTS];
} __attribute__((aligned(256)));

typedef char _tx_isp_riscv_fcp_size[sizeof(struct tx_isp_riscv_fast_control_para) == 0x100 ? 1 : -1];
typedef char _tx_isp_riscv_sinfo_size[sizeof(struct tx_isp_riscv_sensor_info) == 32 ? 1 : -1];
typedef char _tx_isp_riscv_fcp_stby[__builtin_offsetof(struct tx_isp_riscv_fast_control_para, is_standby) == 0x08 ? 1 : -1];

/* int tx_isp_riscv_hf_prepare_tiziano_para(void); */

#endif /* __FAST_SAMPLE_COMMON_RISCV_H__ */
