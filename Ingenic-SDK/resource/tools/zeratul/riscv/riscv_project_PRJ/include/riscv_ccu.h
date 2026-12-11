#ifndef __RISCV_CCU_H__
#define __RISCV_CCU_H__

#include <riscv.h>

/* 核内 CCU 控制寄存器：0x12220000 + 0x0 ~ 0x7f（末段是 PMA 寄存器）。 */
#define RISCV_CCU_BASE_ADDR 0x12220000U
#define RISCV_CCU_WINDOW_SIZE 0x80U

/* 大核 -> 小核消息，0x08。 */
static inline uint32_t riscv_ccu_from_host_get(void)
{
	return *CCU_FROM_HOST;
}
/* 只清 mask 里的位。 */
static inline void riscv_ccu_from_host_clear(uint32_t mask)
{
	*CCU_FROM_HOST = *CCU_FROM_HOST & ~mask;
}

/* 小核 -> 大核消息，0x0c。 */
static inline uint32_t riscv_ccu_to_host_get(void)
{
	return *CCU_TO_HOST;
}
static inline void riscv_ccu_to_host_set(uint32_t val)
{
	*CCU_TO_HOST = val;
}
/* 读改写，只清 mask 里的位。 */
static inline void riscv_ccu_to_host_clear(uint32_t mask)
{
	*CCU_TO_HOST = *CCU_TO_HOST & ~mask;
}
/* 读改写：keep_mask 的位保留，其余按 val 写。 */
static inline void riscv_ccu_to_host_keep_set(uint32_t keep_mask, uint32_t val)
{
	*CCU_TO_HOST = (*CCU_TO_HOST & keep_mask) | val;
}

/* 门铃中断标志，0x30。 */
static inline void riscv_ccu_sip_clear(void)
{
	*CCU_SIP = 0x0;
}

/* 外部中断使能掩码，0x20/0x24；0 = 全交给大核。 */
static inline void riscv_ccu_intc_mask_set(uint32_t mask_l, uint32_t mask_h)
{
	*CCU_INTC_MASK_L = mask_l;
	*CCU_INTC_MASK_H = mask_h;
}
static inline uint32_t riscv_ccu_intc_mask_l(void)
{
	return *CCU_INTC_MASK_L;
}
static inline uint32_t riscv_ccu_intc_mask_h(void)
{
	return *CCU_INTC_MASK_H;
}

/* 外部中断挂起，0x28/0x2c。 */
static inline uint32_t riscv_ccu_intc_pend_l(void)
{
	return *CCU_INTC_PEND_L;
}
static inline uint32_t riscv_ccu_intc_pend_h(void)
{
	return *CCU_INTC_PEND_H;
}

#endif /* __RISCV_CCU_H__ */
