/*
 * 小核（PRJ009/t32p）的 rt_hw_interrupt_*：上游把这张表留给 libcpu 填。
 *
 * 向量号见 include/riscv_intp.h —— 0..63 是 CCU INTC 的位号，64/65 是核上两条
 * 门铃线；两条线的"屏蔽"是 mie 里的 MSIE / MFIE_0，不在 INTC 屏蔽字里。
 */

#include <rthw.h>

#include "riscv.h"
#include "riscv_intp.h"

static struct rt_irq_desc irq_desc[RISCV_IRQ_VECTOR_NUM];

void rt_hw_interrupt_init(void)
{
	int i;

	for (i = 0; i < RISCV_IRQ_VECTOR_NUM; i++) {
		irq_desc[i].handler = RT_NULL;
		irq_desc[i].param   = RT_NULL;
#ifdef RT_USING_INTERRUPT_INFO
		irq_desc[i].counter = 0;
		irq_desc[i].name[0] = '\0';
#endif
	}

	*CCU_INTC_MASK_L = 0;
	*CCU_INTC_MASK_H = 0;
}

rt_isr_handler_t rt_hw_interrupt_install(int vector, rt_isr_handler_t handler,
                                         void *param, const char *name)
{
	rt_isr_handler_t old;

	if (vector < 0 || vector >= RISCV_IRQ_VECTOR_NUM)
		return RT_NULL;

	old = irq_desc[vector].handler;
	irq_desc[vector].handler = handler;
	irq_desc[vector].param   = param;

#ifdef RT_USING_INTERRUPT_INFO
	irq_desc[vector].counter = 0;
	rt_strncpy(irq_desc[vector].name, (name != RT_NULL) ? name : "unknown",
	           RT_NAME_MAX - 1);
	irq_desc[vector].name[RT_NAME_MAX - 1] = '\0';
#else
	(void)name;
#endif

	return old;
}

/* 都只翻转自己那一位：整字写会把别人开的位一起抹掉（riscv_intp_enable 原来
 * 就是整字写 0x60000000，两个消费者谁后写谁说了算）。 */
void rt_hw_interrupt_umask(int vector)
{
	if (vector < 0 || vector >= RISCV_IRQ_VECTOR_NUM)
		return;

	if (vector < 32)
		*CCU_INTC_MASK_L |= (1u << vector);
	else if (vector < 64)
		*CCU_INTC_MASK_H |= (1u << (vector - 32));
	else if (vector == RISCV_IRQ_MSIP) {
		CSR_SET(MIE, MIE_MSIE);
	} else {
		CSR_SET(MIE, MIE_MFIE_0);
	}
}

void rt_hw_interrupt_mask(int vector)
{
	if (vector < 0 || vector >= RISCV_IRQ_VECTOR_NUM)
		return;

	if (vector < 32)
		*CCU_INTC_MASK_L &= ~(1u << vector);
	else if (vector < 64)
		*CCU_INTC_MASK_H &= ~(1u << (vector - 32));
	else if (vector == RISCV_IRQ_MSIP) {
		CSR_CLEAR(MIE, MIE_MSIE);
	} else {
		CSR_CLEAR(MIE, MIE_MFIE_0);
	}
}

/* INTC 每个使能且挂起的位、以及两条门铃线，都从这里进。没装回调的位直接丢
 * —— 例如 INTC 上那个常挂但没人认的位。 */
void rt_hw_interrupt_dispatch(int vector)
{
	struct rt_irq_desc *desc;

	if (vector < 0 || vector >= RISCV_IRQ_VECTOR_NUM)
		return;

	desc = &irq_desc[vector];
	if (desc->handler == RT_NULL)
		return;

#ifdef RT_USING_INTERRUPT_INFO
	desc->counter++;
#endif
	desc->handler(vector, desc->param);
}
