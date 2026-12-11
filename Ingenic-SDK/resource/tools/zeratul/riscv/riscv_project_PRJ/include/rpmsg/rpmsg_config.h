/* rpmsg-lite 应用配置；跨核参数必须与大核保持一致。 */
#ifndef RPMSG_CONFIG_H_
#define RPMSG_CONFIG_H_

/* ---- 跨核契约 ---------------------------------------------------------- */

/* 每条消息的净荷字节数。加 16 字节 rpmsg 头正好一条 512 字节的 buffer，
 * 跟 Linux `virtio_rpmsg_bus.c` 的 RPMSG_BUF_SIZE 一致。契约。 */
#define RL_BUFFER_PAYLOAD_SIZE (496U)

/* 每个方向的 buffer 条数。 */
#define RL_BUFFER_COUNT (2U)

/* ---- 小核这边的实现选择 ------------------------------------------------ */

/* 非阻塞 API 内部的轮询间隔。 */
#define RL_MS_PER_INTERVAL (1)

/* 固定一套共享内存布局。 */
#define RL_ALLOW_CUSTOM_SHMEM_CONFIG (0)

/* 保留零拷贝 API。 */
#define RL_API_HAS_ZEROCOPY (1)

/* 静态 API，不使用堆。 */
#define RL_USE_STATIC_API (1)

/* 不清零已使用的 buffer。 */
#define RL_CLEAR_USED_BUFFERS (0)

/* 共享内存不做 cache 维护。 */
#define RL_USE_DCACHE (0)

/* 不使用 NXP MCMGR 中断路由。 */
#define RL_USE_MCMGR_IPC_ISR_HANDLER (0)

/* 不使用环境层 context。 */
#define RL_USE_ENVIRONMENT_CONTEXT (0)

/* 关闭 buffer 指针检查。 */
#define RL_DEBUG_CHECK_BUFFERS (0)

/* 释放接收 buffer 后通知 Linux。 */
#define RL_ALLOW_CONSUMED_BUFFERS_NOTIFICATION (1)

/* ---- 断言 -------------------------------------------------------------- */

/* 断言写入日志后继续运行。 */
void zrt_rpmsg_assert_failed(int line);

#define RL_ASSERT(x)                 \
    do                               \
    {                                \
        if (!(x))                    \
        {                            \
            zrt_rpmsg_assert_failed(__LINE__); \
        }                            \
    } while (0)

#endif /* RPMSG_CONFIG_H_ */
