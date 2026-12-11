#include <stdint.h>
#include <riscv.h>
#include "riscv_intp.h"

/* 这几个 handler 的强符号在 src/riscv_intp.c，这里只是换 SOC 变体时的兜底
 * （soc/PRJ008/ 那份就自己带一套）。 */

void SysTick_Handler(void);

__attribute__ ((weak)) void ext_handler (void){
    printf("EXT handler\n");
}

__attribute__ ((weak)) void ccu_mailbox_isr (int vector, void *param){
    (void)vector;
    (void)param;
    printf("SOFT handler\n");
}

__attribute__ ((weak)) void exc_handler (void){
    uint32_t cause, irq, exccode, mip, mie, mtval, mepc;

    CSR_READ(MCAUSE, cause);
	CSR_READ(MTVAL, mtval);
	CSR_READ(MEPC, mepc);
    irq = cause >> 31;
    exccode = cause & 0x7fffffff;
    if (irq) { // Interrupt
        CSR_READ(MIE, mie);
        CSR_READ(MIP, mip);
        if      (mie & mip & MIP_MSIP)   ccu_mailbox_isr(RISCV_IRQ_MSIP, 0);
        else if (mie & mip & MIP_MTIP)   SysTick_Handler();
        else if (mie & mip & MIP_MEIP)   ext_handler();
        else if (mie & mip & MIP_MFIP_0) ccu_mailbox_isr(RISCV_IRQ_MFIP_0, 0);
    } else {
        printf("Find exception exccode:0x%x, mepc:0x%x, mtval:0x%x\n", exccode, mepc, mtval);
    }
}
