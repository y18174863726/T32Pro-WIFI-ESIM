/* 主机版平台层：CCU 寄存器换成变量，门铃中断直接调对面 ISR。 */
#include <stdint.h>
#include <stdio.h>
#include <time.h>

#include "rpmsg_lite.h"
#include "rpmsg_platform.h"
#include "host_bus.h"

#define REG_FROM_HOST 0 /* 大核写、小核读清 */
#define REG_TO_HOST   1 /* 小核写、大核读清 */

static int g_side = -1;
static int g_present[2];
static int g_isr_set[2][HOST_BUS_MAX_ISR];

static uint32_t g_reg[2];

static uint32_t g_ev[256];
static int g_ev_n;
static int g_dropped;

void host_bus_enter(int side)
{
    g_side = side;
}

void host_bus_leave(void)
{
    g_side = -1;
}

int host_bus_side(void)
{
    return g_side;
}

void host_bus_attach(int side)
{
    if ((side >= 0) && (side < 2))
    {
        g_present[side] = 1;
    }
}

uint32_t host_bus_reg_from_host(void)
{
    return g_reg[REG_FROM_HOST];
}

uint32_t host_bus_reg_to_host(void)
{
    return g_reg[REG_TO_HOST];
}

void host_bus_poke_legacy(uint32_t bits)
{
    g_reg[REG_FROM_HOST] |= (bits & 0x0FU);
    g_reg[REG_TO_HOST] |= (bits & 0x0FU);
}

void host_bus_clear_events(void)
{
    g_ev_n = 0;
    g_dropped = 0;
}

int host_bus_event_count(void)
{
    return g_ev_n;
}

uint32_t host_bus_event(int i)
{
    if ((i < 0) || (i >= g_ev_n))
    {
        return 0xFFFFFFFFU;
    }
    return g_ev[i];
}

int host_bus_dropped_count(void)
{
    return g_dropped;
}

/* platform_notify：门铃寄存器高 4 位写 vqid+1，低 4 位不动。 */
void platform_notify(uint32_t vector_id)
{
    uint32_t vqid = RL_GET_Q_ID(vector_id);
    uint32_t byte = ((vqid + 1U) << 4) & 0xF0U;
    int reg = (g_side == HOST_SIDE_MASTER) ? REG_FROM_HOST : REG_TO_HOST;
    int other = 1 - g_side;
    int save;

    g_reg[reg] = (g_reg[reg] & ~0xF0U) | byte;
    if (g_ev_n < (int)(sizeof(g_ev) / sizeof(g_ev[0])))
    {
        g_ev[g_ev_n++] = byte;
    }

    if ((g_side < 0) || (g_present[other] == 0) || (g_isr_set[other][vqid] == 0))
    {
        /* 对面还没起来：板上这一脚就是把中断踢进了空气（CCU 的 pending 位
         * 会被下一脚覆盖），所以这里记一笔丢掉，不派发。 */
        g_dropped++;
        return;
    }

    /* 收方清自己这一侧的高 4 位（掩码写，老协议低 4 位不许碰）。 */
    g_reg[reg] &= ~0xF0U;

    /* 切到对面那一侧去执行 ISR —— 板上就是另一块核在跑。 */
    save = g_side;
    g_side = other;
    env_isr(vqid);
    g_side = save;
}

/* 地址映射截断到 32 位：描述符里必须是 32 位物理地址。 */
uintptr_t platform_vatopa(void *addr)
{
    return (uintptr_t)(uint32_t)(uintptr_t)addr;
}

void *platform_patova(uintptr_t addr)
{
    return (void *)(uintptr_t)(uint32_t)addr;
}

int32_t platform_init_interrupt(uint32_t vector_id, void *isr_data)
{
    int side = host_bus_side();

    if ((vector_id >= HOST_BUS_MAX_ISR) || (side < 0))
    {
        return -1;
    }
    env_register_isr(vector_id, isr_data);
    /* 这一侧现在有落点了：对面再踢就派发得进来。板上的等价物是
     * 「另一块核把它的中断向量装好了」。 */
    g_isr_set[side][vector_id] = 1;
    return 0;
}

int32_t platform_deinit_interrupt(uint32_t vector_id)
{
    int side = host_bus_side();

    if ((vector_id >= HOST_BUS_MAX_ISR) || (side < 0))
    {
        return -1;
    }
    env_unregister_isr(vector_id);
    g_isr_set[side][vector_id] = 0;
    return 0;
}

int32_t platform_interrupt_enable(uint32_t vector_id)
{
    (void)vector_id;
    return 0;
}

int32_t platform_interrupt_disable(uint32_t vector_id)
{
    (void)vector_id;
    return 0;
}

int32_t platform_in_isr(void)
{
    return 0;
}

void platform_time_delay(uint32_t num_msec)
{
    struct timespec ts;

    ts.tv_sec = (time_t)(num_msec / 1000U);
    ts.tv_nsec = (long)(num_msec % 1000U) * 1000000L;
    nanosleep(&ts, NULL);
}

void platform_map_mem_region(uint32_t vrt_addr, uint32_t phy_addr, uint32_t size, uint32_t flags)
{
    (void)vrt_addr;
    (void)phy_addr;
    (void)size;
    (void)flags;
}

void platform_cache_all_flush_invalidate(void)
{
}

void platform_cache_disable(void)
{
}

void platform_cache_invalidate(void *data, uint32_t len)
{
    (void)data;
    (void)len;
}

void platform_cache_flush(void *data, uint32_t len)
{
    (void)data;
    (void)len;
}

int32_t platform_init(void)
{
    /* 不清门铃：两个 instance 都会走到这，会抹掉前一次的 kick；
     * 开机清门铃在测试主体里做。 */
    return 0;
}

int32_t platform_deinit(void)
{
    return 0;
}

/* 库的断言钩子（rpmsg_config.h 里把 RL_ASSERT 指到这里）。 */
void zrt_rpmsg_assert_failed(int line)
{
    printf("  \033[31m[rpmsg assert]\033[0m line %d\n", line);
}
