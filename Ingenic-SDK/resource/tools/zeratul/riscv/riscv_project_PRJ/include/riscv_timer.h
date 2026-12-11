#ifndef __RISCV_TIMER_H
#define __RISCV_TIMER_H

#include <stdint.h>

typedef struct cpm_pcr{
	uint32_t en:1;
	uint32_t reserved:1;
	uint32_t lock:1;
	uint32_t on:1;
	uint32_t vcopd:1;
	uint32_t posdivpd:1;
	uint32_t phasepd:1;
	uint32_t dsmpd:1;
	uint32_t od2:3;
	uint32_t od1:3;
	uint32_t n:6;
	uint32_t m:12;
}cpm_pcr_t;

union PCR_REG{
	uint32_t value;
	cpm_pcr_t pcr_reg;
};

uint64_t get_mtime(void);

extern unsigned int g_riscvClk;

#if 0
#define read_csr(reg) ({ unsigned long __tmp; \
  asm volatile ("csrr %0, " #reg : "=r"(__tmp)); \
  __tmp; })

#define write_csr(reg, val) ({ \
  if (__builtin_constant_p(val) && (unsigned long)(val) < 32) \
    asm volatile ("csrw " #reg ", %0" :: "i"(val)); \
  else \
    asm volatile ("csrw " #reg ", %0" :: "r"(val)); })

#define set_csr(reg, bit) ({ unsigned long __tmp; \
  if (__builtin_constant_p(bit) && (unsigned long)(bit) < 32) \
    asm volatile ("csrrs %0, " #reg ", %1" : "=r"(__tmp) : "i"(bit)); \
  else \
    asm volatile ("csrrs %0, " #reg ", %1" : "=r"(__tmp) : "r"(bit)); \
  __tmp; })

#define clear_csr(reg, bit) ({ unsigned long __tmp; \
  if (__builtin_constant_p(bit) && (unsigned long)(bit) < 32) \
    asm volatile ("csrrc %0, " #reg ", %1" : "=r"(__tmp) : "i"(bit)); \
  else \
    asm volatile ("csrrc %0, " #reg ", %1" : "=r"(__tmp) : "r"(bit)); \
  __tmp; })

#define mcycle		    (0xB00)
#define mcountinhibit   (0x320)
#define cycle_clear_cnt()			write_csr(mcycle,0)
#define cycle_stop()			    set_csr(mcountinhibit,0x1)
#define cycle_start()				clear_csr(mcountinhibit,0x1)
#define clkutils_read_cycle()		read_csr(mcycle)

inline uint32_t clkutils_read_mcycle(void) {
	uint32_t mcycle_val;
	mcycle_val=read_csr(mcycle);
	return mcycle_val;
}

inline void clkutils_delay_us(int delay_us) {
	uint32_t	now_cycle;
	uint32_t	delay_cycle;
	cycle_stop();
	cycle_clear_cnt();
	delay_cycle =delay_us * (g_riscvClk / 1000000);
	cycle_start();
	do {
		now_cycle = clkutils_read_cycle();
	}
	while (now_cycle < delay_cycle);
	cycle_stop();
}

inline void clkutils_delay_ms(int delay_ms) {
	uint32_t	now_cycle;
	uint32_t	delay_cycle;
	cycle_stop();
	cycle_clear_cnt();
	delay_cycle =delay_ms * (g_riscvClk / 1000);
	cycle_start();
	do {
		now_cycle = clkutils_read_cycle();
	}
	while (now_cycle < delay_cycle);
	cycle_stop();
}
#endif
#endif
