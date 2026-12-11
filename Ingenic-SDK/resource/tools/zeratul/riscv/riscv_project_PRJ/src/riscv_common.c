#include <stdint.h>
#include "stdlib.h"
#include "log.h"
#include "riscv.h"
#include "riscv_timer.h"
#include "riscv_common.h"

extern inline void riscv_cache_refresh();

#if 0
void* memcpy(void* de,const void* src,size_t n)
{
    for(uint8_t i=0;i<n/4;i++)
    {
        ((uint32_t*)de)[i]=((uint32_t*)src)[i];
    }
}
#endif

#define REG_TCU_TCNT3				0x10002078
/* #define EXTAL_FREQ					(24000) */
#define EXTAL_FREQ					(24)
#define TIMER_PRESCALE			1024

int get_timer(void)
{
    uint32_t cnt = READ_ADDR(REG_TCU_TCNT3);
    uint32_t time_ms = cnt * TIMER_PRESCALE/EXTAL_FREQ;
	return time_ms;
}

void riscv_udelay(uint32_t udelay)
{
	if(udelay == 0)
		return;
	uint64_t start_time = get_mtime();
	while(1){
		if( (uint32_t)(get_mtime() - start_time) >= (g_riscvClk/1000000) * udelay ){
			break;
		}
	}
	return ;
}


void riscv_mdelay(uint32_t mdelay)
{
	if(mdelay == 0)
		return;
	uint64_t start_time = get_mtime();
	while(1){
		if( (get_mtime() - start_time) >= (g_riscvClk/1000) * mdelay ){
			break;
		}
    }
	return ;
}

void riscv_sdelay(uint32_t sdelay)
{
	if(sdelay == 0)
		return;
	uint64_t start_time = get_mtime();
	while(1){
		if( get_mtime() - start_time >= g_riscvClk * sdelay )
			break;
    }
	return ;
}

/* 停机(0) / 待命(1)，初值取 config.h 的 RISCV_STANDBY_ENABLE。 */
int g_riscvStandbyEnable = RISCV_STANDBY_ENABLE;

void stop_riscv_early()
{
	int vinum = 0;

	mips_para_t[0]->num = 2;
	for(;vinum < SENSOR_NUM; vinum++){
		mips_para_t[vinum]->num = 2;
		mips_para_t[vinum]->ev = 500;
		mips_para_t[vinum]->aeResult[0] = 500;
		mips_para_t[vinum]->aeResult[1] = 1024;
		mips_para_t[vinum]->aeResult[2] = 1024;
		mips_para_t[vinum]->is_night = 0;
		mips_para_t[vinum]->awbMfPara[0] = 0;
		mips_para_t[vinum]->awbMfPara[1] = 0;
		mips_para_t[vinum]->awbMfPara[2] = 225;
		mips_para_t[vinum]->awbMfPara[3] = 225;
		mips_para_t[vinum]->awbMfPara[4] = 225;
		mips_para_t[vinum]->awbMfPara[5] = 225;
	}

    /* print_boottime("riscv stop"); */
    while(1){
		*CCU_TO_HOST = RISCV_TO_HOST_DONE_MSG;
        *CCU_INTC_MASK_H = 0x0;
        *CCU_INTC_MASK_L = 0x0;
		riscv_mdelay(2);
        __asm("wfi");
    }
}

uint64_t get_mcycle(void)
{
	uint32_t mcycle;
	uint32_t mcycleh;
	CSR_READ(MCYCLE,  mcycle);
	CSR_READ(MCYCLEH,  mcycleh);

	return (uint64_t)mcycle + (((uint64_t)mcycleh) << 32);
}

