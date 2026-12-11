/* rpmsg-lite 平台层：CCU 门铃、平台中断、地址和 cache 接口。 */
#include "rpmsg_lite.h"
#include "rpmsg_platform.h"
#include "rpmsg_zrt.h"

#include <riscv.h>
#include <rtthread.h>
#include "riscv_ccu.h"


void zrt_rpmsg_assert_failed(int line)
{
    printf("rpmsg assert fail line %d\n", line);
}

/* 写入 vq 编号；低 4 位保留给旧协议。 */
void platform_notify(uint32_t vector_id)
{
    uint32_t vqid = RL_GET_Q_ID(vector_id);

    riscv_ccu_to_host_keep_set(~RPMSG_DOORBELL_VQID_MASK,
                               ((vqid + 1U) << RPMSG_DOORBELL_VQID_SHIFT) & RPMSG_DOORBELL_VQID_MASK);
}

/* 中断入口；派发过程必须包在 RT-Thread ISR 上下文中。 */
void zrt_rpmsg_doorbell_isr(uint32_t from_host)
{
    uint32_t vqid_plus1;
    uint32_t vqid;

    rt_interrupt_enter();

    vqid_plus1 = (from_host & RPMSG_DOORBELL_VQID_MASK) >> RPMSG_DOORBELL_VQID_SHIFT;
    if (vqid_plus1 != 0U)
    {
        vqid = vqid_plus1 - 1U;
        /* 只清 rpmsg 位，保留旧协议位。 */
        riscv_ccu_from_host_clear(RPMSG_DOORBELL_VQID_MASK);
        if (vqid < RL_PLATFORM_MAX_ISR_COUNT)
        {
            env_isr(vqid);
        }
        while ((riscv_ccu_from_host_get() & RPMSG_DOORBELL_VQID_MASK) != 0U)
        {
            vqid_plus1 = (riscv_ccu_from_host_get() & RPMSG_DOORBELL_VQID_MASK) >> RPMSG_DOORBELL_VQID_SHIFT;
            riscv_ccu_from_host_clear(RPMSG_DOORBELL_VQID_MASK);
            vqid = vqid_plus1 - 1U;
            if (vqid < RL_PLATFORM_MAX_ISR_COUNT)
            {
                env_isr(vqid);
            }
        }
    }

    rt_interrupt_leave();
}

int32_t platform_init_interrupt(uint32_t vector_id, void *isr_data)
{
    if (vector_id >= RL_PLATFORM_MAX_ISR_COUNT)
    {
        return -1;
    }
    env_register_isr(vector_id, isr_data);
    return 0;
}

int32_t platform_deinit_interrupt(uint32_t vector_id)
{
    if (vector_id >= RL_PLATFORM_MAX_ISR_COUNT)
    {
        return -1;
    }
    env_unregister_isr(vector_id);
    return 0;
}

#define RPMSG_MIE_BITS (MIE_MSIE | MIE_MFIE_0)

int32_t platform_interrupt_enable(uint32_t vector_id)
{
    (void)vector_id;
    CSR_SET(MIE, RPMSG_MIE_BITS);
    return 0;
}

int32_t platform_interrupt_disable(uint32_t vector_id)
{
    (void)vector_id;
    CSR_CLEAR(MIE, RPMSG_MIE_BITS);
    return 0;
}

int32_t platform_in_isr(void)
{
    return (rt_interrupt_get_nest() != 0) ? 1 : 0;
}


void platform_time_delay(uint32_t num_msec)
{
    riscv_mdelay(num_msec);
}

/* 无 MMU；共享内存描述符使用物理地址，去掉 KSEG 别名。 */
uintptr_t platform_vatopa(void *addr)
{
    return (uintptr_t)addr & 0x1FFFFFFFUL;
}

void *platform_patova(uintptr_t addr)
{
    return (void *)(addr & 0x1FFFFFFFUL);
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
    CSR_SET(MIE, RPMSG_MIE_BITS);

    riscv_ccu_from_host_clear(RPMSG_DOORBELL_VQID_MASK);
    riscv_ccu_to_host_clear(RPMSG_DOORBELL_VQID_MASK);

    return 0;
}

int32_t platform_deinit(void)
{
    CSR_CLEAR(MIE, RPMSG_MIE_BITS);
    riscv_ccu_from_host_clear(RPMSG_DOORBELL_VQID_MASK);
    riscv_ccu_to_host_clear(RPMSG_DOORBELL_VQID_MASK);
    return 0;
}
