#ifndef __RISCV_HWSPACE_H__
#define __RISCV_HWSPACE_H__

#include <stdint.h>

struct riscv_hw_window {
	uint32_t start;
	uint32_t end;
	const char *name;
};

void riscv_hw_lock(void);
int riscv_hw_locked(void);

void riscv_hw_allow(uint32_t start, uint32_t size, const char *name);

void riscv_hw_grant(uint32_t start, uint32_t size);
void riscv_hw_grant_drop(void);

int riscv_hw_check(uint32_t addr, uint32_t len, const char *who);

void riscv_hw_refuse(const char *who);

#endif /* __RISCV_HWSPACE_H__ */
