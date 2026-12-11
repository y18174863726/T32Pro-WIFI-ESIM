/* 主机测试的环境层结构，顶掉固件那份（test/hostenv 在 -I 首位）：
 * rt_semaphore 换成计数器。rpmsg_config.h / rpmsg_platform.h 仍用固件的。 */
#ifndef RPMSG_ENV_SPECIFIC_H_
#define RPMSG_ENV_SPECIFIC_H_

#include <stdint.h>
#include "rpmsg_default_config.h"

/* 跟固件那份逐字一样。 */
typedef struct
{
    uint32_t src;
    void *data;
    uint32_t len;
} rpmsg_queue_rx_cb_data_t;

#if defined(RL_USE_STATIC_API) && (RL_USE_STATIC_API == 1)

/* 主机是单线程，锁没有意义；但库要求 *lock 非空（非空才去 lock/unlock），
 * 所以给个占位结构，env_create_mutex() 把它自己塞进去。 */
typedef struct
{
    uint32_t placeholder;
} LOCK_STATIC_CONTEXT;

/* 固件那份的 sem.value（现有个数）在这里就是一个计数。 */
typedef struct
{
    rpmsg_queue_rx_cb_data_t *buf;
    uint32_t length;          /* 元素个数 */
    volatile uint32_t head;   /* 消费者动 */
    volatile uint32_t tail;   /* 生产者动 */
    volatile uint32_t count;  /* 队列里现有元素个数 */
} rpmsg_static_queue_ctxt;

#define RL_ENV_QUEUE_STATIC_STORAGE_SIZE (2 * RL_BUFFER_COUNT * sizeof(rpmsg_queue_rx_cb_data_t))

#endif /* RL_USE_STATIC_API */

#endif /* RPMSG_ENV_SPECIFIC_H_ */
