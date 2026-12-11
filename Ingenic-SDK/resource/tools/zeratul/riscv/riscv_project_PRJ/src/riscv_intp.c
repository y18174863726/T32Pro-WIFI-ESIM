#include "riscv_intp.h"
#include <riscv.h>
#include <rthw.h>
#include "log.h"
#include "config.h"
#include "riscv_ccu.h"
#if RISCV_STANDBY_ENABLE
#include "riscv_hwspace.h"
#endif
#if defined(RPMSG_ENABLE) && (RPMSG_ENABLE == 1)
#include "rpmsg_zrt.h"
#endif

/* MTIP 归 RT-Thread 的 tick，实现在 rtthread/bsp/board.c */
void SysTick_Handler(void);

static void isp_cb_trampoline(int vector, void *param)
{
	(void)vector;

#if RISCV_STANDBY_ENABLE
	if (riscv_hw_locked()) {
		riscv_hw_refuse("isp isr");
		return;
	}
#endif

	((int (*)(void))param)();
}

int riscv_intp_handler_register(int irq, void *func)
{
	rt_hw_interrupt_install(irq, isp_cb_trampoline, func, "isp");

	return 0;
}

void riscv_intp_enable(void)
{
	rt_hw_interrupt_umask(RISCV_IRQ_ISP_INTP);
	rt_hw_interrupt_umask(RISCV_IRQ_ISP_VIC);

	CSR_SET(MIE, MIE_MEIE);
	CSR_SET(MIE, MIE_MFIE_0);
	CSR_SET(MSTATUS, MSTATUS_MIE);
}

void riscv_intp_disable(void)
{
	riscv_ccu_intc_mask_set(0x0, 0x0);
}

void ccu_mailbox_isr(int vector, void *param)
{
	uint32_t from_host;

	(void)vector;
	(void)param;

	riscv_ccu_sip_clear();

	from_host = riscv_ccu_from_host_get();

#if defined(RPMSG_ENABLE) && (RPMSG_ENABLE == 1)
	/* 门铃在高 4 位，低 4 位是老协议，见 include/rpmsg/rpmsg_zrt.h */
	if ((from_host & RPMSG_DOORBELL_VQID_MASK) != 0U)
		zrt_rpmsg_doorbell_isr(from_host);
#endif

	if ((from_host & 0x01) == 0x01) {
		printf_debug("mailbox:0x%x\n", (unsigned int)from_host);
	} else {
#if defined(RPMSG_ENABLE) && (RPMSG_ENABLE == 1)
		riscv_ccu_from_host_clear(~RPMSG_DOORBELL_VQID_MASK);
#else
		riscv_ccu_from_host_clear(~0U);
#endif
	}
}

void ext_handler(void)
{
	uint32_t pend, mask;
	int bit;

	pend = riscv_ccu_intc_pend_l();
	mask = riscv_ccu_intc_mask_l();
	for (bit = 0; bit < 32; bit++)
		if ((pend & mask) & (1u << bit))
			rt_hw_interrupt_dispatch(bit);

	pend = riscv_ccu_intc_pend_h();
	mask = riscv_ccu_intc_mask_h();
	for (bit = 0; bit < 32; bit++)
		if ((pend & mask) & (1u << bit))
			rt_hw_interrupt_dispatch(bit + 32);
}

void exc_handler(void)
{
	uint32_t cause, mip, epc;

	CSR_READ(MCAUSE, cause);
	CSR_READ(MEPC, epc);
	if (cause >> 31) { /* Interrupt */
		CSR_READ(MIP, mip);
		if (mip & MIP_MSIP)
			rt_hw_interrupt_dispatch(RISCV_IRQ_MSIP);
		else if (mip & MIP_MTIP)
			SysTick_Handler();
		else if (mip & MIP_MEIP)
			ext_handler();
		else if (mip & MIP_MFIP_0)
			rt_hw_interrupt_dispatch(RISCV_IRQ_MFIP_0);
		else {
			printf("IRQ disappear\n");
			riscv_ccu_intc_mask_set(0x0, 0x0);
			riscv_ccu_to_host_set(RISCV_TO_HOST_DONE_MSG);
			__asm volatile("wfi");
		}
	} else {
		printf("Find exception:%d epc:0x%x\n", cause, epc);
		riscv_ccu_intc_mask_set(0x0, 0x0);
		riscv_ccu_to_host_set(RISCV_TO_HOST_DONE_MSG);
		__asm volatile("wfi");
	}
}
