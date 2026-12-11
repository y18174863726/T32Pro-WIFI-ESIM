/*
 * PRJ009 小核 RT-Thread 板级支持。
 *
 * tick 复用 CCU_TIME/CCU_TIME_CMP。CCU_TIME 也是 riscv_udelay/mdelay 的
 * 时间基准，不能在中断里清零；这里只更新 CMP。
 * CMP 每次取 now + tick，避免中断延迟后连续补 tick。
 *
 * CCU_CCSR bit5 在 rtthread_startup() 里放行，避免调度器启动前进 tick。
 */

#include <rthw.h>
#include <rtthread.h>

#include "riscv.h"
#include "riscv_timer.h"

/* 这里只声明 printf，避免引入 log.h 牵出 config.h/lib_tisp.h。 */
int printf(const char *fmt, ...);

static rt_uint64_t rt_hw_tick_cycles(void)
{
	return (rt_uint64_t)g_riscvClk / RT_TICK_PER_SECOND;
}

static void rt_hw_timer_init(void)
{
	rt_uint64_t next;

	/* 写 CMP 期间先关放行位。 */
	*CCU_CCSR = *CCU_CCSR & ~(1u << 5);

	next = get_mtime() + rt_hw_tick_cycles();
	*CCU_TIME_CMP_H = (rt_uint32_t)(next >> 32);
	*CCU_TIME_CMP_L = (rt_uint32_t)next;

	CSR_SET(MIE, MIE_MTIE);
}

/* MTIP 由 exc_handler() 转到这里；栈切换在 interrupt_gcc.S 中完成。 */
void SysTick_Handler(void)
{
	rt_uint64_t next = get_mtime() + rt_hw_tick_cycles();

	*CCU_TIME_CMP_H = (rt_uint32_t)(next >> 32);
	*CCU_TIME_CMP_L = (rt_uint32_t)next;

	rt_interrupt_enter();
	rt_tick_increase();
	rt_interrupt_leave();
}

/**
 * This function will initial your board.
 */
void rt_hw_board_init(void)
{
	/* System Tick Configuration */
	rt_hw_timer_init();

	/* main() 注册闭源 ISP 回调前，先初始化中断表。 */
	rt_hw_interrupt_init();

	/* Call components board initial (use INIT_BOARD_EXPORT()) */
#ifdef RT_USING_COMPONENTS_INIT
	rt_components_board_init();
#endif
}

/* 覆盖 RT_WEAK 空实现，让 rt_kprintf 走本工程 printf/rmem 日志。 */
void rt_hw_console_output(const char *str)
{
	printf("%s", str);
}
