#include <riscv.h>
#include "log.h"
#include "config.h"
#include "riscv_ccu.h"
#include "riscv_hwspace.h"

#define HW_EXTRA_MAX 4
#define HW_GRANT_MAX 4

static const struct riscv_hw_window hw_fixed[] = {
	{RISCV_INITRAM_START, RISCV_INITRAM_END, "run"},
	{RISCV_CCU_BASE_ADDR, RISCV_CCU_BASE_ADDR + RISCV_CCU_WINDOW_SIZE, "ccu"},
};
#define HW_FIXED_N (sizeof(hw_fixed) / sizeof(hw_fixed[0]))

static struct riscv_hw_window hw_extra[HW_EXTRA_MAX];
static int hw_extra_n = 0;

static struct riscv_hw_window hw_grant[HW_GRANT_MAX];
static int hw_grant_n = 0;

static int hw_locked = 0;

void riscv_hw_lock(void)
{
	hw_locked = 1;
}

int riscv_hw_locked(void)
{
	return hw_locked;
}

void riscv_hw_allow(uint32_t start, uint32_t size, const char *name)
{
	int i;

	if (size == 0)
		return;
	for (i = 0; i < hw_extra_n; i++)
		if (hw_extra[i].start == start)
			return;
	if (hw_extra_n >= HW_EXTRA_MAX)
		return;

	hw_extra[hw_extra_n].start = start;
	hw_extra[hw_extra_n].end = start + size;
	hw_extra[hw_extra_n].name = name;
	hw_extra_n++;
}

void riscv_hw_grant(uint32_t start, uint32_t size)
{
	if (size == 0 || hw_grant_n >= HW_GRANT_MAX)
		return;

	hw_grant[hw_grant_n].start = start;
	hw_grant[hw_grant_n].end = start + size;
	hw_grant[hw_grant_n].name = "grant";
	hw_grant_n++;
}

void riscv_hw_grant_drop(void)
{
	hw_grant_n = 0;
}

static int hw_in_window(const struct riscv_hw_window *w, uint32_t addr, uint32_t len)
{
	if (len == 0)
		len = 1;

	return (addr >= w->start) && (addr + len <= w->end);
}

int riscv_hw_check(uint32_t addr, uint32_t len, const char *who)
{
	unsigned int i;

	if (!hw_locked)
		return 1;

	for (i = 0; i < HW_FIXED_N; i++)
		if (hw_in_window(&hw_fixed[i], addr, len))
			return 1;
	for (i = 0; i < (unsigned int)hw_extra_n; i++)
		if (hw_in_window(&hw_extra[i], addr, len))
			return 1;
	for (i = 0; i < (unsigned int)hw_grant_n; i++)
		if (hw_in_window(&hw_grant[i], addr, len))
			return 1;

	printf_warn("hw deny %s addr 0x%08x len %u\n", who, (unsigned)addr, (unsigned)len);

	return 0;
}

void riscv_hw_refuse(const char *who)
{
	printf_warn("hw deny %s\n", who);
}
