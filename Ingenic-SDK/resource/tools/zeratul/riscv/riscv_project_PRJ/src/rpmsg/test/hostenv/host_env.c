/* 主机版环境层：信号量换成计数器，中断表按核分开，等链路改成轮询。 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "rpmsg_lite.h"
#include "rpmsg_platform.h"
#include "host_bus.h"

#define ENV_ISR_COUNT HOST_BUS_MAX_ISR

static int32_t env_init_counter;
static struct
{
    void *data;
    int enabled;
} isr_tab[2][ENV_ISR_COUNT];

/* 只记账，给测试断言用：非阻塞读空了几次 / 有没有出现「本该阻塞」的场景。 */
static uint32_t g_link_block_calls;
static uint32_t g_link_block_timeouts;

uint32_t host_env_link_block_calls(void)
{
    return g_link_block_calls;
}

uint32_t host_env_link_block_timeouts(void)
{
    return g_link_block_timeouts;
}

int32_t env_init(void)
{
    env_init_counter++;
    if (env_init_counter > 1)
    {
        return 0; /* 两个 instance 会各调一次，重复 init 当成功 */
    }
    memset(isr_tab, 0, sizeof(isr_tab));
    return platform_init();
}

int32_t env_deinit(void)
{
    env_init_counter--;
    if (env_init_counter > 0)
    {
        return 0;
    }
    return platform_deinit();
}

void *env_allocate_memory(uint32_t size)
{
    return malloc(size);
}

void env_free_memory(void *ptr)
{
    free(ptr);
}

void env_memset(void *ptr, int32_t value, uint32_t size)
{
    memset(ptr, (int)value, size);
}

void env_memcpy(void *dst, void const *src, uint32_t len)
{
    memcpy(dst, src, len);
}

int32_t env_strcmp(const char *dst, const char *src)
{
    return (int32_t)strcmp(dst, src);
}

void env_strncpy(char *dest, const char *src, uint32_t len)
{
    strncpy(dest, src, len);
}

int32_t env_strncmp(char *dest, const char *src, uint32_t len)
{
    return (int32_t)strncmp(dest, src, len);
}

uint32_t env_map_vatopa(void *address)
{
    return (uint32_t)platform_vatopa(address);
}

void *env_map_patova(uint32_t address)
{
    return platform_patova((uintptr_t)address);
}

void env_mb(void)
{
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
}

void env_rmb(void)
{
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
}

void env_wmb(void)
{
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
}

/* ---- 锁：单线程，全部空实现。*lock 必须非空，库靠它判断要不要去抢。 ---- */

int32_t env_create_mutex(void **lock, int32_t count, void *context)
{
    (void)count;
    if ((lock == NULL) || (context == NULL))
    {
        return -1;
    }
    *lock = context;
    return 0;
}

void env_delete_mutex(void *lock)
{
    (void)lock;
}

void env_lock_mutex(void *lock)
{
    (void)lock;
}

void env_unlock_mutex(void *lock)
{
    (void)lock;
}

int32_t env_create_sync_lock(void **lock, int32_t state, void *context)
{
    (void)state;
    if ((lock == NULL) || (context == NULL))
    {
        return -1;
    }
    *lock = context;
    return 0;
}

void env_delete_sync_lock(void *lock)
{
    (void)lock;
}

void env_sleep_msec(uint32_t num_msec)
{
    platform_time_delay(num_msec);
}

uint64_t env_get_timestamp(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ((uint64_t)ts.tv_sec * 1000000ULL) + ((uint64_t)ts.tv_nsec / 1000ULL);
}

/* ---- 中断 ---- */

void env_register_isr(uint32_t vector_id, void *data)
{
    int side = host_bus_side();

    if ((side < 0) || (vector_id >= ENV_ISR_COUNT))
    {
        return;
    }
    isr_tab[side][vector_id].data = data;
}

void env_unregister_isr(uint32_t vector_id)
{
    int side = host_bus_side();

    if ((side < 0) || (vector_id >= ENV_ISR_COUNT))
    {
        return;
    }
    isr_tab[side][vector_id].data = NULL;
}

void env_enable_interrupt(uint32_t vector_id)
{
    int side = host_bus_side();

    if ((side >= 0) && (vector_id < ENV_ISR_COUNT))
    {
        isr_tab[side][vector_id].enabled = 1;
    }
    (void)platform_interrupt_enable(vector_id);
}

void env_disable_interrupt(uint32_t vector_id)
{
    int side = host_bus_side();

    if ((side >= 0) && (vector_id < ENV_ISR_COUNT))
    {
        isr_tab[side][vector_id].enabled = 0;
    }
    (void)platform_interrupt_disable(vector_id);
}

void env_isr(uint32_t vector)
{
    int side = host_bus_side();

    if ((side < 0) || (vector >= ENV_ISR_COUNT))
    {
        return;
    }
    if ((isr_tab[side][vector].data != NULL) && (isr_tab[side][vector].enabled != 0))
    {
        virtqueue_notification((struct virtqueue *)isr_tab[side][vector].data);
    }
}

void env_map_memory(uint32_t pa, uint32_t va, uint32_t size, uint32_t flags)
{
    platform_map_mem_region(va, pa, size, flags);
}

void env_disable_cache(void)
{
    platform_cache_all_flush_invalidate();
    platform_cache_disable();
}

void env_cache_flush(void *data, uint32_t len)
{
    (void)data;
    (void)len;
}

void env_cache_invalidate(void *data, uint32_t len)
{
    (void)data;
    (void)len;
}

/* ---- 队列 ---- */

int32_t env_create_queue(void **queue,
                         int32_t length,
                         int32_t element_size,
                         uint8_t *queue_static_storage,
                         rpmsg_static_queue_ctxt *queue_static_context)
{
    if ((length <= 0) || (element_size != (int32_t)sizeof(rpmsg_queue_rx_cb_data_t)) ||
        (queue_static_storage == NULL) || (queue_static_context == NULL))
    {
        if (queue != NULL)
        {
            *queue = NULL;
        }
        return -1;
    }

    queue_static_context->buf    = (rpmsg_queue_rx_cb_data_t *)queue_static_storage;
    queue_static_context->length = (uint32_t)length;
    queue_static_context->head   = 0;
    queue_static_context->tail   = 0;
    queue_static_context->count  = 0;

    *queue = (void *)queue_static_context;
    return 0;
}

void env_delete_queue(void *queue)
{
    (void)queue;
}

int32_t env_put_queue(void *queue, void *msg, uintptr_t timeout_ms)
{
    rpmsg_static_queue_ctxt *q = (rpmsg_static_queue_ctxt *)queue;

    (void)timeout_ms; /* 满了直接失败，跟固件那份一样 */

    if ((q == NULL) || (msg == NULL))
    {
        return 0;
    }
    if (q->count >= q->length)
    {
        return 0;
    }
    q->buf[q->tail] = *(rpmsg_queue_rx_cb_data_t *)msg;
    q->tail         = (q->tail + 1U) % q->length;
    q->count++;
    return 1;
}

int32_t env_get_queue(void *queue, void *msg, uintptr_t timeout_ms)
{
    rpmsg_static_queue_ctxt *q = (rpmsg_static_queue_ctxt *)queue;
    uint32_t waited = 0U;
    uint32_t limit;

    if ((q == NULL) || (msg == NULL))
    {
        return 0;
    }

    if (timeout_ms == (uintptr_t)RL_BLOCK)
    {
        /* 主机上真阻塞就会挂住测试，给个上限；正常路径不该走到这。 */
        limit = 1000U;
    }
    else
    {
        limit = (uint32_t)timeout_ms;
    }

    while (q->count == 0U)
    {
        if (waited >= limit)
        {
            return 0;
        }
        env_sleep_msec(1U);
        waited++;
    }

    *(rpmsg_queue_rx_cb_data_t *)msg = q->buf[q->head];
    q->head                          = (q->head + 1U) % q->length;
    q->count--;
    return 1;
}

int32_t env_get_current_queue_size(void *queue)
{
    rpmsg_static_queue_ctxt *q = (rpmsg_static_queue_ctxt *)queue;

    if (q == NULL)
    {
        return 0;
    }
    return (int32_t)q->count;
}

/* ---- 链路 ---- */

void env_tx_callback(uint32_t link_id)
{
    (void)link_id;
}

uint32_t env_wait_for_link_up(volatile uint32_t *link_state, uint32_t link_id, uint32_t timeout_ms)
{
    uint32_t waited = 0U;
    uint32_t limit;

    (void)link_id;

    if (link_state == NULL)
    {
        return 0U;
    }
    if (*link_state == 1U)
    {
        return 1U;
    }

    if (timeout_ms == (uint32_t)RL_BLOCK)
    {
        /* 固件那边是 RT_WAITING_FOREVER。主机上必须有限，否则测试挂死 ——
         * 记一笔，测试会断言这个数没涨过。 */
        g_link_block_calls++;
        limit = 200U;
    }
    else
    {
        limit = timeout_ms;
    }

    while (waited < limit)
    {
        env_sleep_msec(1U);
        waited++;
        if (*link_state == 1U)
        {
            return 1U;
        }
    }
    if (timeout_ms == (uint32_t)RL_BLOCK)
    {
        g_link_block_timeouts++;
    }
    return (*link_state == 1U) ? 1U : 0U;
}
