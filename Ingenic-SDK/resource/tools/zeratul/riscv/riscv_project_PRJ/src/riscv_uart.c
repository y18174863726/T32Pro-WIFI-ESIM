#include "stdint.h"
#include "riscv.h"
#include "riscv_cpm.h"
#include "riscv_gpio.h"
#include "config.h"

void config_uart()
{
#if defined(UART0_DEBUG_PC08) || defined(UART0_DEBUG_PB22)
#define UART_BASEADDR 0x10030000
    /* WRITE_ADDR(CPM_BASE + CPM_CLKGR0, READ_ADDR(CPM_BASE + CPM_CLKGR0) & (~CPM_CLKGR_UART0)); */
#endif

#if defined(UART1_DEBUG_PA06) || defined(UART1_DEBUG_PB23)
#define UART_BASEADDR 0x10031000
    /* WRITE_ADDR(... & ~CPM_CLKGR_UART1); */
#endif

#if defined(UART2_DEBUG_PA10) || defined(UART2_DEBUG_PA13)
#define UART_BASEADDR 0x10032000
    /* WRITE_ADDR(CPM_BASE + CPM_CLKGR0,READ_ADDR(CPM_BASE + CPM_CLKGR0) & (~CPM_CLKGR_UART2)); */
#endif

/* #ifdef UART1_DEBUG_PA06 */
/*     WRITE_ADDR(GPIOA_BASE + PXINTC,(1U<<6)); */
/*     WRITE_ADDR(GPIOA_BASE + PXMSKC,(1U<<6)); */
/*     WRITE_ADDR(GPIOA_BASE + PXPAT1S,(1U<<6)); */
/*     WRITE_ADDR(GPIOA_BASE + PXPAT0C,(1U<<6)); */
/* #endif */
/* #ifdef UART2_DEBUG_PA10 */
/*     WRITE_ADDR(GPIOA_BASE + PXINTC,(1U<<10)); */
/*     WRITE_ADDR(GPIOA_BASE + PXMSKC,(1U<<10)); */
/*     WRITE_ADDR(GPIOA_BASE + PXPAT1S,(1U<<10)); */
/*     WRITE_ADDR(GPIOA_BASE + PXPAT0C,(1U<<10)); */
/* #endif */
/* #ifdef UART2_DEBUG_PA13 */
/*     WRITE_ADDR(GPIOA_BASE + PXINTC,(1U<<13)); */
/*     WRITE_ADDR(GPIOA_BASE + PXMSKC,(1U<<13)); */
/*     WRITE_ADDR(GPIOA_BASE + PXPAT1S,(1U<<13)); */
/*     WRITE_ADDR(GPIOA_BASE + PXPAT0C,(1U<<13)); */
/* #endif */
/* #ifdef UART0_DEBUG_PB22 */
/*     WRITE_ADDR(GPIOB_BASE + PXINTC,(1U<<22)); */
/*     WRITE_ADDR(GPIOB_BASE + PXMSKC,(1U<<22)); */
/*     WRITE_ADDR(GPIOB_BASE + PXPAT1C,(1U<<22)); */
/*     WRITE_ADDR(GPIOB_BASE + PXPAT0C,(1U<<22)); */
/* #endif */
/* #ifdef UART1_DEBUG_PB23 */
/*     WRITE_ADDR(GPIOB_BASE + PXINTC,(1U<<23)); */
/*     WRITE_ADDR(GPIOB_BASE + PXMSKC,(1U<<23)); */
/*     WRITE_ADDR(GPIOB_BASE + PXPAT1C,(1U<<23)); */
/*     WRITE_ADDR(GPIOB_BASE + PXPAT0C,(1U<<23)); */
/* #endif */
/* #ifdef UART0_DEBUG_PC08 */
/*     WRITE_ADDR(GPIOC_BASE + PXINTC,(1U<<8)); */
/*     WRITE_ADDR(GPIOC_BASE + PXMSKC,(1U<<8)); */
/*     WRITE_ADDR(GPIOC_BASE + PXPAT1C,(1U<<8)); */
/*     WRITE_ADDR(GPIOC_BASE + PXPAT0S,(1U<<8)); */
/* #endif */
}
