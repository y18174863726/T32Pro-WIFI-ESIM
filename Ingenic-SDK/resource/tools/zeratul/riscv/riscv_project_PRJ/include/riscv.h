#ifndef __RISCV_H
#define __RISCV_H

#include <log.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <riscv_cpm.h>
#include <riscv_common.h>

/* typedef unsigned int uint32_t; */

/* #define SET_BIT(REG, BIT)     ((REG) |= (BIT)) */

/* #define CLEAR_BIT(REG, BIT)   ((REG) &= ~(BIT)) */

/* #define READ_BIT(REG, BIT)    ((REG) & (BIT)) */

/* #define CLEAR_REG(REG)        ((REG) = (0x0)) */

/* #define WRITE_REG(REG, VAL)   ((REG) = (VAL)) */

/* #define READ_REG(REG)         ((REG)) */

/* #define MODIFY_REG(REG, CLEARMASK, SETMASK)  WRITE_REG((REG), (((READ_REG(REG)) & (~(CLEARMASK))) | (SETMASK))) */


#define readb(addr) (*(volatile unsigned char *)(addr))
#define readw(addr) (*(volatile unsigned short *)(addr))
#define readl(addr) (*(volatile unsigned int *)(addr))

#define writeb(b, addr) (*(volatile unsigned char *)(addr)) = (b)
#define writew(b, addr) (*(volatile unsigned short *)(addr)) = (b)
#define writel(b, addr) (*(volatile unsigned int *)(addr)) = (b)

#define WRITE_ADDR(ADDR,VAL)    ( * ((volatile unsigned int*)(ADDR))  = (unsigned int)(VAL)  )
#define READ_ADDR(ADDR)    ( * ( (volatile unsigned int*)(ADDR))  )
#define MODIFY_ADDR(ADDR,VAL) WRITE_ADDR(ADDR,READ_ADDR(ADDR)|VAL)

#define CCU_BASE                    0x12220000
// bit0:reset/rw bit1:sleep/r
#define CCU_CCSR                    (volatile unsigned int *)(CCU_BASE + 0x0 * 4)
// bit31~0:reset entry/rw
#define CCU_CRER                    (volatile unsigned int *)(CCU_BASE + 0x1 * 4)
// bit31~0:host to riscv mailbox, gen intrrrupt/rw
#define CCU_FROM_HOST               (volatile unsigned int *)(CCU_BASE + 0x2 * 4)
// bit31~0:riscv to host mailbox, gen intrrrupt/rw
#define CCU_TO_HOST                 (volatile unsigned int *)(CCU_BASE + 0x3 * 4)
#define CCU_TIME_L                  (volatile unsigned int *)(CCU_BASE + 0x4 * 4)
#define CCU_TIME_H                  (volatile unsigned int *)(CCU_BASE + 0x5 * 4)
#define CCU_TIME_CMP_L              (volatile unsigned int *)(CCU_BASE + 0x6 * 4)
#define CCU_TIME_CMP_H              (volatile unsigned int *)(CCU_BASE + 0x7 * 4)
#define CCU_INTC_MASK_L             (volatile unsigned int *)(CCU_BASE + 0x8 * 4)
#define CCU_INTC_MASK_H             (volatile unsigned int *)(CCU_BASE + 0x9 * 4)
#define CCU_INTC_PEND_L             (volatile unsigned int *)(CCU_BASE + 0xa * 4)
#define CCU_INTC_PEND_H             (volatile unsigned int *)(CCU_BASE + 0xb * 4)
#define CCU_SIP                     (volatile unsigned int *)(CCU_BASE + 0xc * 4)

#define CCU_PMA_CNT                 8
#define CCU_PMA_ADR_0               (volatile unsigned int *)(CCU_BASE + 0x40)
#define CCU_PMA_ADR_1               (volatile unsigned int *)(CCU_BASE + 0x44)
#define CCU_PMA_ADR_2               (volatile unsigned int *)(CCU_BASE + 0x48)
#define CCU_PMA_ADR_3               (volatile unsigned int *)(CCU_BASE + 0x4c)
#define CCU_PMA_ADR_4               (volatile unsigned int *)(CCU_BASE + 0x50)
#define CCU_PMA_ADR_5               (volatile unsigned int *)(CCU_BASE + 0x54)
#define CCU_PMA_ADR_6               (volatile unsigned int *)(CCU_BASE + 0x58)
#define CCU_PMA_ADR_7               (volatile unsigned int *)(CCU_BASE + 0x5c)

#define CCU_PMA_CFG_0               (volatile unsigned int *)(CCU_BASE + 0x60)
#define CCU_PMA_CFG_1               (volatile unsigned int *)(CCU_BASE + 0x64)
#define CCU_PMA_CFG_2               (volatile unsigned int *)(CCU_BASE + 0x68)
#define CCU_PMA_CFG_3               (volatile unsigned int *)(CCU_BASE + 0x6c)
#define CCU_PMA_CFG_4               (volatile unsigned int *)(CCU_BASE + 0x70)
#define CCU_PMA_CFG_5               (volatile unsigned int *)(CCU_BASE + 0x74)
#define CCU_PMA_CFG_6               (volatile unsigned int *)(CCU_BASE + 0x78)
#define CCU_PMA_CFG_7               (volatile unsigned int *)(CCU_BASE + 0x7c)

#define MSTATUS         (0x300)
#define MSTATUS_MIE     (1 << 3)
#define MSTATUS_MPP     (3<<11)

#define MIE             (0x304)
#define MIE_MSIE        (1 << 3)
#define MIE_MTIE        (1 << 7)
#define MIE_MEIE        (1 << 11)
#define MIE_MFIE_0      (1 << 16)

#define MIP             (0x344)
#define MIP_MSIP        (1 << 3)
#define MIP_MTIP        (1 << 7)
#define MIP_MEIP        (1 << 11)
#define MIP_MFIP_0      (1 << 16)

#define MCAUSE          (0x342)
#define MEPC            (0x341)

#define MTVEC 0x305
#define MTVAL 0x343

#define PCER 0x7a0
#define PCCR 0x780

#define MCYCLE    0xB00
#define MCYCLEH   0xB80
#define MINSTRET  0xB02
#define MINSTRETH 0xB82

#define CSR_SET(csr, value)      \
  asm volatile ("csrs %[d], %[s]"\
      :                          \
      : [d] "i" (csr)            \
      , [s] "r"  (value)         \
  );

#define CSR_WRITE(csr, value)    \
  asm volatile ("csrw %[d], %[s]"\
      :                          \
      : [d] "i" (csr)            \
      , [s] "r"  (value)         \
  );

#define CSR_CLEAR(csr, value)    \
  asm volatile ("csrc %[d], %[s]"\
      :                          \
      : [d] "i" (csr)            \
      , [s] "r"  (value)         \
  );

#define CSR_READ(csr, value)     \
  asm volatile ("csrr %[d], %[s]"\
      : [d] "=r" (value)         \
      : [s] "i"  (csr)           \
  );


#endif
