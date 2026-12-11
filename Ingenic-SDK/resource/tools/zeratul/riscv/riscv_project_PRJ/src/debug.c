/* 调试件：起板点灯、MIPI 寄存器轮询、用户态切换。 */
#include <riscv.h>
#include "log.h"
#include "config.h"
#include "riscv_common.h"
#include "riscv_gpio.h"
#include "riscv_sensor.h"
#include "isp_csi.h"
#include "standby.h"
#include "debug.h"

void reset_sensor()
{
	*(volatile uint32_t *)(GPIOA_BASE + PXPAT0C) = (1U << 18);
	riscv_mdelay(4);
	*(volatile uint32_t *)(GPIOA_BASE + PXPAT0S) = (1U << 18);
	riscv_mdelay(4);
}

void toggle_led()
{
	for (uint32_t i = 0; i < 3; i++) {
		*(volatile uint32_t *)(GPIOB_BASE + PXPAT0S) = (1U << 17);
		riscv_mdelay(100);
		*(volatile uint32_t *)(GPIOB_BASE + PXPAT0C) = (1U << 17);
		riscv_mdelay(100);
	}
}

#define MIPI_014 *(volatile unsigned int *)0x10054014
#define MIPI_020 *(volatile unsigned int *)0x10054020
#define MIPI_024 *(volatile unsigned int *)0x10054024
#define MIPI_040 *(volatile unsigned int *)0x10054040

#define SEC_MIPI_014 *(volatile unsigned int *)0x10023014
#define SEC_MIPI_020 *(volatile unsigned int *)0x10023020
#define SEC_MIPI_024 *(volatile unsigned int *)0x10023024
#define SEC_MIPI_040 *(volatile unsigned int *)0x10023040

void mipi_reg_print()
{
	int i = 380;
	for (; i < 400; i++) {
		printf_debug("0x%x 0x%x 0x%x 0x%x; 0x%x 0x%x 0x%x 0x%x\n", MIPI_014, MIPI_020,
			     MIPI_024, MIPI_040, SEC_MIPI_014, SEC_MIPI_020, SEC_MIPI_024,
			     SEC_MIPI_040);
		riscv_mdelay(8);
	}
}

void test_mipi(void)
{
	int ret = 0, i = 0;
	printf_debug("csi init\n");
	for (i = 0; i < g_sensorNum; i++) {
		mipi_csi_init(i);
	}
	for (i = 0; i < g_sensorNum; i++) {
		ret = sensor_array_init(i);
		if (ret != 0) {
			printf("sensor array set failed\n");
			err_stop();
		}
	}
	printf_debug("sensor inited\n");
	for (;;) {
		if (g_sensorNum > 1) {
			printf_debug("0x%x 0x%x 0x%x 0x%x; 0x%x 0x%x 0x%x 0x%x\n", MIPI_014,
				     MIPI_020, MIPI_024, MIPI_040, SEC_MIPI_014, SEC_MIPI_020,
				     SEC_MIPI_024, SEC_MIPI_040);
		} else {
			printf_debug("0x%x 0x%x 0x%x 0x%x\n", MIPI_014, MIPI_020, MIPI_024,
				     MIPI_040);
		}
		riscv_mdelay(100);
	}
}

void switch_to_usermode()
{
	CSR_CLEAR(MSTATUS, MSTATUS_MPP); // set previous mode to usermode
	asm volatile(".align 2             \t\n"
		     ".option norvc        \t\n"
		     "auipc x6, 0x0        \t\n"
		     "addi  x6, x6, 4*4  \t\n"
		     "csrw mepc, x6        \t\n"
		     "mret                 \t\n");
	printf_debug("switched to usermode.\n");
}
