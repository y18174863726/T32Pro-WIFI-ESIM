#include <stdint.h>
#include <string.h>
#include "assert.h"
#include "log.h"
#include "riscv.h"
#include "riscv_timer.h"

unsigned int g_riscvClk = 450000000;
uint64_t get_mtime()
{
	return (uint64_t)*CCU_TIME_L + ((uint64_t)(*CCU_TIME_H) << 32);
}

