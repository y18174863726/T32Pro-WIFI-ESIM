#ifndef __FAST_IMP_FRAME_THREAD_H__
#define __FAST_IMP_FRAME_THREAD_H__

#include <linux/types.h>

/**
 * 帧处理线程框架。
 *
 * 线程阻塞在 IMP_FrameSource_FrameDone()（LISTEN_BUF）上，firmware 侧每写完一帧
 * 就在 FrameDone 中断里唤醒它，并自带超时，因此这里不再叠一层信号量或自己的等待
 * 超时。醒来后按 priority 升序依次调用注册进来的处理函数。线程只做等待 + 分发，
 * 不碰 buffer，DQBUF/QBUF 由各 handler 自行完成。
 *
 * 之所以不在中断里直接分发：送编码这类 handler 耗时不可控，也可能睡眠，只能挪到
 * 线程上下文。
 *
 * 帧是按通道来的，因此每个有注册内容的通道各起一个线程，各自持有独立的注册表与
 * 统计，也各自阻塞在自己通道的 LISTEN_BUF 上。没有任何注册的通道不起线程。
 *
 * 注册只允许发生在 IMP_FrameThread_Start() 之前，因此运行期注册表是只读的,
 * 无锁、无动态内存。
 */

/*
 * 单通道注册表容量，静态数组。一个通道通常只有编码送帧和少量 debug handler，
 * 16 有足够余量。
 */
#define FAST_FRAME_HANDLER_MAX		16
#define FAST_FRAME_NAME_LEN		16	/* 含结尾 '\0' */

/* priority 越小越先执行 */
#define FAST_FRAME_PRIO_HIGH		50
#define FAST_FRAME_PRIO_DEFAULT		100
#define FAST_FRAME_PRIO_LOW		200

/*
 * 单个线程默认的最大循环次数，跑满之后线程自行退出。
 *
 * 快起只负责开机到用户态接手这一段，线程没有必要长期在后台跑，跑满即退出可以
 * 避免用户态接手后内核侧还在盲抢帧。按 25fps 估算 1000 次约 40 秒，足够覆盖
 * 交接过程；通道一直没有帧时每次等待超时也计一次循环，因此坏通道会更早退出，
 * 不会留一个永远在超时等待的线程。
 *
 * 需要别的上限用 IMP_FrameThread_SetMaxLoop() 按通道单独设置。
 */
#define FAST_FRAME_MAX_LOOP_DEFAULT	1000

/**
 * 帧处理回调。
 *
 * 返回非 0 只累计错误数并打印，不中断后续 handler。回调运行在线程上下文,
 * 但不允许睡眠、不允许分配内存。
 */
typedef int (*FastFrameHandlerFn)(void *arg);

/**
 * @brief 给指定通道注册一个帧处理函数。只能在 IMP_FrameThread_Start() 之前调用。
 *
 * 名字只需在本通道内唯一，不同通道可以重名。
 *
 * @param chn	   处理函数挂在哪个通道的线程上
 * @param name 	   handler 名字，用于统计输出与注销，超长截断
 * @param fn	   回调，不可为 NULL
 * @param arg	   回调私有参数，可为 NULL
 * @param priority 执行顺序，升序，见 FAST_FRAME_PRIO_*
 *
 * @retval 0 成功
 * @retval -EINVAL 参数非法
 * @retval -EBUSY  线程已启动
 * @retval -ENOSPC 本通道注册表已满
 * @retval -EEXIST 本通道已有同名
 */
int IMP_FrameThread_Register(int chn, const char *name, FastFrameHandlerFn fn,
		void *arg, int priority);

/**
 * @brief 按通道和名字注销。只能在 IMP_FrameThread_Start() 之前调用。
 *
 * @param chn  注册时使用的通道号
 * @param name 注册时使用的名字
 *
 * @retval 0 成功
 * @retval -EINVAL 参数非法
 * @retval -EBUSY  线程已启动
 * @retval -ENOENT 未找到
 */
int IMP_FrameThread_Unregister(int chn, const char *name);

/**
 * @brief 设置指定通道线程的最大循环次数。只能在 IMP_FrameThread_Start() 之前调用。
 *
 * 不调用时用 FAST_FRAME_MAX_LOOP_DEFAULT。一次循环 = 一次 LISTEN_BUF 返回，
 * 无论等到帧还是超时都计数，跑满后线程自行退出，此时 /proc/fast 里该通道
 * running 变 0。
 *
 * @param chn      通道号
 * @param max_loop 上限次数，0 表示不限制、一直跑到 IMP_FrameThread_Stop()
 *
 * @retval 0 成功
 * @retval -EINVAL 通道号非法
 * @retval -EBUSY  线程已启动
 */
int IMP_FrameThread_SetMaxLoop(int chn, uint32_t max_loop);

/**
 * @brief 给每个有注册内容的通道启动一个帧处理线程。
 *
 * 必须由 sample 层显式调用，imp 层不自启动。任一通道启动失败时会把已起来的
 * 线程一并停掉，不留下只有部分通道在跑的中间态。
 *
 * @retval 0 成功
 * @retval -EINVAL 没有任何通道注册过 handler
 * @retval -EBUSY  已启动
 * @retval -ENOMEM kthread 创建失败
 */
int IMP_FrameThread_Start(void);

/**
 * @brief 停止所有帧处理线程，保留注册表与统计。
 *
 * 线程可能正阻塞在 LISTEN_BUF 上，唤醒它的是 firmware 侧的 FrameDone 与超时，
 * 所以最坏要等一个 LISTEN_BUF 超时周期才返回；出帧正常时下一帧就返回。返回后
 * 可确定没有线程再访问注册表。只能在可睡眠上下文调用。未启动时幂等返回。
 *
 * 停下来之后 /proc/fast 仍可读到本轮统计，也可原样再 Start 一次。
 *
 * @retval 0 成功
 */
int IMP_FrameThread_Stop(void);

/**
 * @brief 停止所有线程并清空注册表与统计。
 *
 * 与 IMP_FrameThread_Stop() 的区别只在于清注册表：清空后可重新走一遍
 * Register -> Start。同样只能在可睡眠上下文调用，可重复调用。
 *
 * @retval 0 成功
 */
int IMP_FrameThread_Exit(void);

/**
 * @brief 把各通道线程与其 handler 的耗时统计格式化进 buf。
 *
 * @param buf  输出缓冲
 * @param size 缓冲大小
 *
 * @return 写入的字节数，不含结尾 '\0'
 */
int IMP_FrameThread_DumpStat(char *buf, int size);

#endif /* __FAST_IMP_FRAME_THREAD_H__ */
