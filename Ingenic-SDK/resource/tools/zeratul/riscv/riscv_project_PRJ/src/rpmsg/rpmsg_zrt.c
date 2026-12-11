/* 小核 rpmsg remote 端：固定端点、静态队列和一个接收线程。 */
#include "rpmsg_lite.h"
#include "rpmsg_queue.h"
#include "rpmsg_zrt.h"

#include <riscv.h>
#include "log.h"
#include "tag.h"
#include "riscv_hwspace.h"
#include <rtthread.h>

#define RPMSG_ZRT_EPT_ADDR (0x400U)

#define RPMSG_ZRT_THREAD_STACK (4096)
/* 高于 main，保证待命循环不会阻塞接收线程。 */
#define RPMSG_ZRT_THREAD_PRIO  (5)

static struct rpmsg_lite_instance rpmsg_dev;
static rpmsg_queue_handle rpmsg_q;
static struct rpmsg_lite_ept_static_context rpmsg_ept_ctxt;
static struct rpmsg_lite_endpoint *rpmsg_ept;

static uint8_t rpmsg_q_storage[RL_ENV_QUEUE_STATIC_STORAGE_SIZE];
static rpmsg_static_queue_ctxt rpmsg_q_ctxt;

static struct rt_thread rpmsg_thread;
static rt_uint8_t rpmsg_thread_stack[RPMSG_ZRT_THREAD_STACK];

uint32_t rpmsg_shmem_base(void)
{
    uint32_t end = g_rmemStart + g_rmemSize;

    return (g_rmemSize > RPMSG_SHMEM_SIZE + 32 * 1024) ? (end - RPMSG_SHMEM_SIZE - 32 * 1024) : 0;
}

static void zrt_rpmsg_thread_entry(void *param)
{
    char buf[RL_BUFFER_PAYLOAD_SIZE];
    uint32_t len;
    uint32_t src;
    uint32_t shmem = rpmsg_shmem_base();

    (void)param;

    if (!shmem)
    {
        tprintf_ms("rpmsg: rmem 未知\n");
        return;
    }

    if (rpmsg_lite_remote_init((void *)shmem, 0U, RL_NO_FLAGS, &rpmsg_dev) == RL_NULL)
    {
        tprintf_ms("rpmsg: remote_init 失败\n");
        return;
    }

    if (rpmsg_lite_wait_for_link_up(&rpmsg_dev, RL_BLOCK) != RL_TRUE)
    {
        tprintf_ms("rpmsg: link 没起来\n");
        return;
    }

    rpmsg_q = rpmsg_queue_create(&rpmsg_dev, rpmsg_q_storage, &rpmsg_q_ctxt);
    if (rpmsg_q == RL_NULL)
    {
        tprintf_ms("rpmsg: 队列建不起来\n");
        return;
    }

    rpmsg_ept = rpmsg_lite_create_ept(&rpmsg_dev, RPMSG_ZRT_EPT_ADDR, rpmsg_queue_rx_cb, (void *)rpmsg_q,
                                      &rpmsg_ept_ctxt);
    if (rpmsg_ept == RL_NULL)
    {
        tprintf_ms("rpmsg: 端点建不起来\n");
        return;
    }

    printf_info("rpmsg: link up, ept 0x%x\n", RPMSG_ZRT_EPT_ADDR);

    while (1)
    {
        if (rpmsg_queue_recv(&rpmsg_dev, rpmsg_q, &src, buf, sizeof(buf), &len, RL_BLOCK) != RL_SUCCESS)
        {
            continue;
        }
        printf_debug("rpmsg: 收到 %d 字节 from 0x%x\n", (int)len, (unsigned)src);
    }
}

int zrt_rpmsg_start(void)
{
    uint32_t shmem = rpmsg_shmem_base();

    if (!shmem)
    {
        return -1;
    }
#if RISCV_STANDBY_ENABLE
    riscv_hw_allow(shmem, RPMSG_SHMEM_SIZE, "rpmsg");
#endif
    if (!riscv_hw_check(shmem, RPMSG_SHMEM_SIZE, "rpmsg"))
    {
        return -1;
    }

    if (rt_thread_init(&rpmsg_thread, "rpmsg", zrt_rpmsg_thread_entry, RT_NULL, rpmsg_thread_stack,
                       sizeof(rpmsg_thread_stack), RPMSG_ZRT_THREAD_PRIO, 10) != RT_EOK)
    {
        return -1;
    }
    return (rt_thread_startup(&rpmsg_thread) == RT_EOK) ? 0 : -1;
}

int zrt_rpmsg_send(const void *data, uint32_t len)
{
    if (rpmsg_ept == RL_NULL)
    {
        return -1;
    }
    return (rpmsg_lite_send(&rpmsg_dev, rpmsg_ept, RPMSG_ZRT_EPT_ADDR, (char *)data, len, RL_BLOCK) == RL_SUCCESS) ? 0
                                                                                                                 : -1;
}
