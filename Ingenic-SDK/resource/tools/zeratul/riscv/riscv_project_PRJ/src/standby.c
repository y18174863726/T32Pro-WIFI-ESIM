#include <riscv.h>
#include "log.h"
#include "config.h"
#include "riscv_ccu.h"
#include "riscv_common.h"
#if RISCV_STANDBY_ENABLE
#include "riscv_hwspace.h"
#endif
#include "riscv_intp.h"
#include "standby.h"
#include <rthw.h>
#if RISCV_STANDBY_ENABLE
#include "rpmsg_zrt.h"
#endif

#if !RISCV_STANDBY_ENABLE
void stop_riscv()
{
	printf_info("riscv stop\n");

	CSR_CLEAR(MIE, MIE_MTIE);
	CSR_CLEAR(MSTATUS, MSTATUS_MIE);

	/* 心跳：回门铃，等中断。 */
	while (1) {
		riscv_ccu_intc_mask_set(0x0, 0x0);
		riscv_ccu_to_host_set(RISCV_TO_HOST_DONE_MSG);
		riscv_mdelay(2);

#if 0
		set_ircut_idle(0);
		if(g_sensorNum > 1){
			set_ircut_idle(1);
		}
#endif
		/* printf("riscv is running\n"); */
		__asm("wfi");
	}
	/* printf("it should not be exec\n"); */
}
#endif

#if RISCV_STANDBY_ENABLE
void riscv_standby()
{
	printf_info("riscv standby\n");

	riscv_hw_lock();
	rt_hw_interrupt_umask(RISCV_IRQ_MSIP);

	if (zrt_rpmsg_start() != 0)
		tprintf_ms("rpmsg: 线程起不来\n");

	while (1) {
		riscv_ccu_intc_mask_set(0x0, 0x0);
		riscv_ccu_to_host_keep_set(RPMSG_DOORBELL_VQID_MASK, RISCV_TO_HOST_DONE_MSG);

		/* P1 命令入口暂不处理。 */
		__asm("wfi");
	}
}
#endif

void err_stop()
{
	printf("err stop!\n");
	stop_riscv_early();
}
