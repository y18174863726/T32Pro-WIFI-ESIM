/* rpmsg-lite 的 RT-Thread 环境层结构；文件名由 rpmsg_env.h 直接 include。 */
#ifndef RPMSG_ENV_SPECIFIC_H_
#define RPMSG_ENV_SPECIFIC_H_

#include <stdint.h>
#include "rpmsg_default_config.h"

/* struct rt_semaphore 要完整定义：编的时候带 -DRT_USING_SEMAPHORE（见 Makefile 的 RPMSG_ENABLE 段）。 */
#if !defined(RT_USING_SEMAPHORE)
#error "rpmsg 的 RT-Thread 环境层要用信号量：编的时候得有 -DRT_USING_SEMAPHORE（见 Makefile 的 RPMSG_ENABLE 段）"
#endif
#include <rtdef.h>

/* 队列里的一个元素。跟上游各家的定义逐字一样。 */
typedef struct
{
    uint32_t src;
    void *data;
    uint32_t len;
} rpmsg_queue_rx_cb_data_t;

#if defined(RL_USE_STATIC_API) && (RL_USE_STATIC_API == 1)

/* 走的静态 API：这些上下文都由调用方给，库自己不分配。 */

/* 锁的静态上下文。就是信号量本身的大小。 */
typedef struct rt_semaphore LOCK_STATIC_CONTEXT;

/* 队列静态上下文：环形游标 + 计数信号量（value = 元素个数）。
 * 存储由调用方按 RL_ENV_QUEUE_STATIC_STORAGE_SIZE 提供，这里只记指针。 */
typedef struct
{
    struct rt_semaphore sem;
    rpmsg_queue_rx_cb_data_t *buf;
    uint32_t length;         /* 元素个数 */
    volatile uint32_t head;  /* 消费者（线程）动这个 */
    volatile uint32_t tail;  /* 生产者（中断）动这个 */
} rpmsg_static_queue_ctxt;

/* 调用方要给队列留多少字节。跟上游 freertos 那份同一个式子。 */
#define RL_ENV_QUEUE_STATIC_STORAGE_SIZE (2 * RL_BUFFER_COUNT * sizeof(rpmsg_queue_rx_cb_data_t))

#endif /* RL_USE_STATIC_API */

#endif /* RPMSG_ENV_SPECIFIC_H_ */
