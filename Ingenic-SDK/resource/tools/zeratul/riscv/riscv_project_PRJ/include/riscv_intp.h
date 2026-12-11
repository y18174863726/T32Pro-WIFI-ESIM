#ifndef __RISCV_INTP_H__
#define __RISCV_INTP_H__

/* 小核中断号：0..63 = CCU INTC 的位号（闭源 ISP 库用的 29/30 就是这两位），
 * 64/65 = 核上门铃线 MSIP / MFIP_0。MTIP 归内核 tick、MEIE 是 INTC 的汇聚
 * 线，两位都不占号。 */
#define RISCV_IRQ_ISP_INTP      29
#define RISCV_IRQ_ISP_VIC       30
#define RISCV_IRQ_MSIP          64
#define RISCV_IRQ_MFIP_0        65
#define RISCV_IRQ_VECTOR_NUM    66

/* 中断入口按位派发；注册/开关用 rt_hw_interrupt_install/umask。 */
void rt_hw_interrupt_dispatch(int vector);

/* 门铃/邮箱落点（MSIP 与 MFIP_0 共用），实现在 src/riscv_intp.c */
void ccu_mailbox_isr(int vector, void *param);

void riscv_intp_enable(void);
void riscv_intp_disable(void);

/* 闭源 ISP 库（tiziano_intp.o / tiziano_vic.o）按 int(*)(void) 的老原型注册，
 * 与 rt_isr_handler_t 对不上，这里转接一下。 */
int riscv_intp_handler_register(int irq, void *func);

#endif /* __RISCV_INTP_H__ */
