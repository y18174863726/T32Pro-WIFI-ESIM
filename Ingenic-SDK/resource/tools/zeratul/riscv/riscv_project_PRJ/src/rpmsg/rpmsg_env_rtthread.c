/* rpmsg-lite 的 RT-Thread 环境适配：静态信号量、环形队列和中断判定。 */
#include "rpmsg_lite.h"
#include "rpmsg_queue.h"
#include "rpmsg_platform.h"
#include "virtqueue.h"
#include "rpmsg_zrt.h"

#include <rtthread.h>
#include <rthw.h>

#include <string.h>

#define RL_ENV_MAX_LINK_COUNT (RL_PLATFORM_HIGHEST_LINK_ID + 1U)
#define ISR_COUNT RL_PLATFORM_MAX_ISR_COUNT

static int32_t env_init_counter = 0;

struct isr_info
{
    void *data;
};

static struct isr_info isr_table[ISR_COUNT];
static uint8_t isr_enabled[ISR_COUNT];

static struct rt_semaphore link_sem[RL_ENV_MAX_LINK_COUNT];
static uint8_t link_sem_ready[RL_ENV_MAX_LINK_COUNT];


static int env_in_isr(void)
{
    return (rt_interrupt_get_nest() != 0);
}

int32_t env_init(void)
{
    RL_ASSERT(env_init_counter >= 0);
    if (env_init_counter < 0)
    {
        return -1;
    }
    env_init_counter++;
    if (env_init_counter > 1)
    {
        return 0; /* 重复 init 当成成功 */
    }
    for (uint32_t i = 0; i < ISR_COUNT; i++)
    {
        isr_table[i].data = RT_NULL;
        isr_enabled[i] = 0;
    }
    for (uint32_t i = 0; i < RL_ENV_MAX_LINK_COUNT; i++)
    {
        link_sem_ready[i] = 0;
    }
    return platform_init();
}

int32_t env_deinit(void)
{
    RL_ASSERT(env_init_counter > 0);
    if (env_init_counter <= 0)
    {
        return -1;
    }
    env_init_counter--;
    if (env_init_counter > 0)
    {
        return 0;
    }
    return platform_deinit();
}

/* 静态 API 不使用堆；若误调用，直接触发断言。 */
void *env_allocate_memory(uint32_t size)
{
    (void)size;
    RL_ASSERT(0);
    return RT_NULL;
}

void env_free_memory(void *ptr)
{
    (void)ptr;
    RL_ASSERT(0);
}

void env_memset(void *ptr, int32_t value, uint32_t size)
{
    (void)memset(ptr, (int)(((uint32_t)value) & 0xFFU), size);
}

void env_memcpy(void *dst, void const *src, uint32_t len)
{
    (void)memcpy(dst, src, len);
}

int32_t env_strcmp(const char *dst, const char *src)
{
    return (int32_t)strcmp(dst, src);
}

void env_strncpy(char *dest, const char *src, uint32_t len)
{
    (void)strncpy(dest, src, len);
}

int32_t env_strncmp(char *dest, const char *src, uint32_t len)
{
    return (int32_t)strncmp(dest, src, len);
}

/* vring 更新需要显式内存屏障。 */
void env_mb(void)
{
    __asm__ __volatile__("fence" ::: "memory");
}

void env_rmb(void)
{
    __asm__ __volatile__("fence" ::: "memory");
}

void env_wmb(void)
{
    __asm__ __volatile__("fence" ::: "memory");
}

/* 无 MMU；vring 描述符使用物理地址。 */
uint32_t env_map_vatopa(void *address)
{
    return platform_vatopa(address);
}

void *env_map_patova(uint32_t address)
{
    return platform_patova(address);
}

void env_map_memory(uint32_t pa, uint32_t va, uint32_t size, uint32_t flags)
{
    platform_map_mem_region(va, pa, size, flags);
}

/* 共享内存不做 cache 维护，理由见 rpmsg_config.h 的 RL_USE_DCACHE。 */
void env_disable_cache(void)
{
    platform_cache_all_flush_invalidate();
    platform_cache_disable();
}

void env_cache_flush(void *data, uint32_t len)
{
#if defined(RL_USE_DCACHE) && (RL_USE_DCACHE == 1)
    platform_cache_flush(data, len);
#else
    (void)data;
    (void)len;
#endif
}

void env_cache_invalidate(void *data, uint32_t len)
{
#if defined(RL_USE_DCACHE) && (RL_USE_DCACHE == 1)
    platform_cache_invalidate(data, len);
#else
    (void)data;
    (void)len;
#endif
}

void env_sleep_msec(uint32_t num_msec)
{
    rt_thread_mdelay((rt_int32_t)num_msec);
}

/* 库声明了但没有任何地方调（只有 qnx/xos/freertos/threadx 那几份实现了）。
 * 给一个真值，省得以后有人用的时候是个空符号。 */
uint64_t env_get_timestamp(void)
{
    return (uint64_t)rt_tick_get() * (1000000ULL / RT_TICK_PER_SECOND);
}


/* count / state 直接当信号量的初值。库内部那个互斥锁传的是 1，同步锁传 0/1。 */
static int32_t env_sem_create(void **lock, int32_t value, void *context)
{
    struct rt_semaphore *sem = (struct rt_semaphore *)context;

    if ((lock == RT_NULL) || (sem == RT_NULL) || (value < 0))
    {
        return -1;
    }
    if (rt_sem_init(sem, "rpm", (rt_uint32_t)value, RT_IPC_FLAG_FIFO) != RT_EOK)
    {
        *lock = RT_NULL;
        return -1;
    }
    *lock = (void *)sem;
    return 0;
}

int32_t env_create_mutex(void **lock, int32_t count, void *context)
{
    return env_sem_create(lock, count, context);
}

void env_delete_mutex(void *lock)
{
    if (lock != RT_NULL)
    {
        (void)rt_sem_detach((rt_sem_t)lock);
    }
}

/* 库里说这两个只在非中断上下文调（freertos 那份也是这么假设的），
 * 中断里进来就什么也不做。 */
void env_lock_mutex(void *lock)
{
    if ((lock != RT_NULL) && (env_in_isr() == 0))
    {
        (void)rt_sem_take((rt_sem_t)lock, RT_WAITING_FOREVER);
    }
}

void env_unlock_mutex(void *lock)
{
    if ((lock != RT_NULL) && (env_in_isr() == 0))
    {
        (void)rt_sem_release((rt_sem_t)lock);
    }
}

int32_t env_create_sync_lock(void **lock, int32_t state, void *context)
{
    return env_sem_create(lock, state, context);
}

void env_delete_sync_lock(void *lock)
{
    env_delete_mutex(lock);
}


void env_register_isr(uint32_t vector_id, void *data)
{
    if (vector_id < ISR_COUNT)
    {
        isr_table[vector_id].data = data;
    }
    RL_ASSERT(vector_id < ISR_COUNT);
}

void env_unregister_isr(uint32_t vector_id)
{
    if (vector_id < ISR_COUNT)
    {
        isr_table[vector_id].data = RT_NULL;
    }
    RL_ASSERT(vector_id < ISR_COUNT);
}

void env_enable_interrupt(uint32_t vector_id)
{
    if (vector_id < ISR_COUNT)
    {
        isr_enabled[vector_id] = 1;
    }
    (void)platform_interrupt_enable(vector_id);
}

void env_disable_interrupt(uint32_t vector_id)
{
    if (vector_id < ISR_COUNT)
    {
        isr_enabled[vector_id] = 0;
    }
    (void)platform_interrupt_disable(vector_id);
}

void env_isr(uint32_t vector)
{
    if ((vector < ISR_COUNT) && (isr_table[vector].data != RT_NULL) && (isr_enabled[vector] != 0))
    {
        virtqueue_notification((struct virtqueue *)isr_table[vector].data);
    }
    RL_ASSERT(vector < ISR_COUNT);
}


int32_t env_create_queue(void **queue,
                         int32_t length,
                         int32_t element_size,
                         uint8_t *queue_static_storage,
                         rpmsg_static_queue_ctxt *queue_static_context)
{
    if ((length <= 0) || (element_size != (int32_t)sizeof(rpmsg_queue_rx_cb_data_t)) ||
        (queue_static_storage == RT_NULL) || (queue_static_context == RT_NULL))
    {
        if (queue != RT_NULL)
        {
            *queue = RT_NULL;
        }
        return -1;
    }

    queue_static_context->buf    = (rpmsg_queue_rx_cb_data_t *)queue_static_storage;
    queue_static_context->length = (uint32_t)length;
    queue_static_context->head   = 0;
    queue_static_context->tail   = 0;

    if (rt_sem_init(&queue_static_context->sem, "rpmq", 0, RT_IPC_FLAG_FIFO) != RT_EOK)
    {
        *queue = RT_NULL;
        return -1;
    }

    *queue = (void *)queue_static_context;
    return 0;
}

void env_delete_queue(void *queue)
{
    rpmsg_static_queue_ctxt *q = (rpmsg_static_queue_ctxt *)queue;

    if (q != RT_NULL)
    {
        (void)rt_sem_detach(&q->sem);
    }
}

int32_t env_put_queue(void *queue, void *msg, uintptr_t timeout_ms)
{
    rpmsg_static_queue_ctxt *q = (rpmsg_static_queue_ctxt *)queue;
    rt_base_t level;

    (void)timeout_ms; /* 满了就直接失败，不阻塞 —— 库里 put 传的也是 0 */

    if ((q == RT_NULL) || (msg == RT_NULL))
    {
        return 0;
    }

    level = rt_hw_interrupt_disable();
    if (q->sem.value >= q->length)
    {
        rt_hw_interrupt_enable(level);
        return 0;
    }
    q->buf[q->tail] = *(rpmsg_queue_rx_cb_data_t *)msg;
    q->tail         = (q->tail + 1U) % q->length;
    rt_hw_interrupt_enable(level);

    (void)rt_sem_release(&q->sem);
    return 1;
}

int32_t env_get_queue(void *queue, void *msg, uintptr_t timeout_ms)
{
    rpmsg_static_queue_ctxt *q = (rpmsg_static_queue_ctxt *)queue;
    rt_int32_t ticks;
    rt_base_t level;

    if ((q == RT_NULL) || (msg == RT_NULL))
    {
        return 0;
    }
    if (env_in_isr() != 0)
    {
        /* 中断里不能阻塞 */
        if (rt_sem_take(&q->sem, 0) != RT_EOK)
        {
            return 0;
        }
    }
    else if (timeout_ms == (uintptr_t)RL_BLOCK)
    {
        if (rt_sem_take(&q->sem, RT_WAITING_FOREVER) != RT_EOK)
        {
            return 0;
        }
    }
    else
    {
        ticks = (rt_int32_t)(timeout_ms / (1000U / RT_TICK_PER_SECOND));
        if ((timeout_ms != 0U) && (ticks == 0))
        {
            ticks = 1;
        }
        if (rt_sem_take(&q->sem, ticks) != RT_EOK)
        {
            return 0;
        }
    }

    level = rt_hw_interrupt_disable();
    *(rpmsg_queue_rx_cb_data_t *)msg = q->buf[q->head];
    q->head                          = (q->head + 1U) % q->length;
    rt_hw_interrupt_enable(level);
    return 1;
}

int32_t env_get_current_queue_size(void *queue)
{
    rpmsg_static_queue_ctxt *q = (rpmsg_static_queue_ctxt *)queue;

    if (q == RT_NULL)
    {
        return 0;
    }
    return (int32_t)q->sem.value;
}

void env_tx_callback(uint32_t link_id)
{
    if (link_id >= RL_ENV_MAX_LINK_COUNT)
    {
        return;
    }
    if (link_sem_ready[link_id] == 0)
    {
        return;
    }
    (void)rt_sem_release(&link_sem[link_id]);
}

uint32_t env_wait_for_link_up(volatile uint32_t *link_state, uint32_t link_id, uint32_t timeout_ms)
{
    rt_int32_t ticks;

    if ((link_state == RT_NULL) || (link_id >= RL_ENV_MAX_LINK_COUNT))
    {
        return 0U;
    }
    if (*link_state == 1U)
    {
        return 1U;
    }

    if (link_sem_ready[link_id] == 0)
    {
        if (rt_sem_init(&link_sem[link_id], "rpml", 0, RT_IPC_FLAG_FIFO) != RT_EOK)
        {
            return 0U;
        }
        link_sem_ready[link_id] = 1;
    }
    while (rt_sem_take(&link_sem[link_id], 0) == RT_EOK)
    {
        /* drain */
    }

    if (timeout_ms == (uint32_t)RL_BLOCK)
    {
        ticks = RT_WAITING_FOREVER;
    }
    else if (timeout_ms == 0U)
    {
        ticks = 0;
    }
    else
    {
        ticks = (rt_int32_t)(timeout_ms / (1000U / RT_TICK_PER_SECOND));
        if (ticks == 0)
        {
            ticks = 1;
        }
    }

    if (rt_sem_take(&link_sem[link_id], ticks) == RT_EOK)
    {
        return 1U;
    }
    return (*link_state == 1U) ? 1U : 0U;
}
