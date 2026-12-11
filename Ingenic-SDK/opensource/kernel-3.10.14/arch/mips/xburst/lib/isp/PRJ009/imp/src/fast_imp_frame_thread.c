#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/errno.h>
#include <linux/err.h>
#include <linux/sched.h>
#if defined(CONFIG_KERNEL_5_10) || defined(CONFIG_KERNEL_5_15)
/* 4.11 之后 sched.h 被拆分：local_clock() 在 sched/clock.h，
 * get_task_struct()/put_task_struct() 在 sched/task.h。 */
#include <linux/sched/clock.h>
#include <linux/sched/task.h>
#endif
#include <linux/math64.h>
#include <linux/kthread.h>

#include "fast_imp_frame_thread.h"
#include "fast_imp_framesource.h"

/*
 * 统计量由线程单写、proc 读侧单读，不加锁。
 * 32 位成员在 MIPS 上单次读写不会撕裂；total_us 是 64 位，proc 读有可能取到
 * 半新半旧的值，后果仅是那一次打印的 avg 略有偏差，不参与任何状态判断。
 * 为一个纯调试计数器引入 seqlock 不划算。
 */
typedef struct {
	uint32_t cnt;
	uint32_t min_us;
	uint32_t max_us;
	uint32_t last_us;
	uint64_t total_us;
} FastFrameStat;

typedef struct {
	char name[FAST_FRAME_NAME_LEN];
	FastFrameHandlerFn fn;
	void *arg;
	int priority;
	uint32_t err_cnt;
	FastFrameStat stat;
} FastFrameHandler;

/*
 * 一个通道一份：帧是按通道来的，一个线程只处理自己那个通道的帧，
 * 所以每个有注册内容的通道各起一个线程，各自持有自己的注册表与统计。
 */
typedef struct {
	FastFrameHandler handler[FAST_FRAME_HANDLER_MAX];
	int cnt;			/* 已注册数量，按 priority 升序 */
	int chn;			/* 本线程处理的通道号 */
	int running;
	struct task_struct *task;
	uint32_t max_loop;		/* 循环次数上限，0 为不限制 */
	int max_loop_set;		/* 是否显式设过，未设过 Start 时填默认值 */
	uint32_t loop_cnt;		/* 已完成的循环次数，含超时那次 */
	uint32_t frame_cnt;
	uint32_t timeout_cnt;		/* 等帧超时的次数 */
	FastFrameStat wait;		/* 等帧的时长 */
	FastFrameStat disp;		/* 一轮 handler 分发的总时长 */
} FastFrameChn;

/* handler 错误日志每 N 次打一条，第 1 次必打 */
#define FAST_FRAME_ERR_LOG_GAP		100


static FastFrameChn g_frame_chn[FS_CHN_MAX];
/* 任一通道已启动即置位，用于拦截启动后的注册 */
static int g_frame_started;

static void fast_frame_stat_update(FastFrameStat *s, unsigned long long delta_ns)
{
	uint32_t us = (uint32_t)div_u64(delta_ns, 1000);

	if (s->cnt == 0) {
		s->min_us = us;
		s->max_us = us;
	} else if (us < s->min_us) {
		s->min_us = us;
	} else if (us > s->max_us) {
		s->max_us = us;
	}

	s->last_us = us;
	s->total_us += us;
	s->cnt++;
}

int IMP_FrameThread_Register(int chn, const char *name, FastFrameHandlerFn fn,
		void *arg, int priority)
{
	FastFrameChn *c;
	int i, pos;

	if (chn < 0 || chn >= FS_CHN_MAX) {
		printk(KERN_ERR "[frame_thread] register invalid channel %d\n", chn);
		return -EINVAL;
	}

	if (name == NULL || name[0] == '\0' || fn == NULL) {
		printk(KERN_ERR "[frame_thread] register invalid argument\n");
		return -EINVAL;
	}

	if (g_frame_started) {
		printk(KERN_ERR "[frame_thread] register %s after started\n", name);
		return -EBUSY;
	}

	c = &g_frame_chn[chn];

	for (i = 0; i < c->cnt; i++) {
		if (strncmp(c->handler[i].name, name, FAST_FRAME_NAME_LEN - 1) == 0) {
			printk(KERN_ERR "[frame_thread] chn%d handler %s already registered\n",
					chn, name);
			return -EEXIST;
		}
	}

	if (c->cnt >= FAST_FRAME_HANDLER_MAX) {
		printk(KERN_ERR "[frame_thread] chn%d handler table full, %s dropped\n",
				chn, name);
		return -ENOSPC;
	}

	/* 按 priority 升序找插入位，相同 priority 时后注册的排在后面 */
	for (pos = 0; pos < c->cnt; pos++) {
		if (c->handler[pos].priority > priority)
			break;
	}

	if (pos < c->cnt) {
		memmove(&c->handler[pos + 1], &c->handler[pos],
				(c->cnt - pos) * sizeof(FastFrameHandler));
	}

	memset(&c->handler[pos], 0, sizeof(FastFrameHandler));
	strncpy(c->handler[pos].name, name, FAST_FRAME_NAME_LEN - 1);
	c->handler[pos].name[FAST_FRAME_NAME_LEN - 1] = '\0';
	c->handler[pos].fn = fn;
	c->handler[pos].arg = arg;
	c->handler[pos].priority = priority;
	c->cnt++;

	return 0;
}

int IMP_FrameThread_Unregister(int chn, const char *name)
{
	FastFrameChn *c;
	int i;

	if (chn < 0 || chn >= FS_CHN_MAX)
		return -EINVAL;

	if (name == NULL || name[0] == '\0')
		return -EINVAL;

	if (g_frame_started) {
		printk(KERN_ERR "[frame_thread] unregister %s after started\n", name);
		return -EBUSY;
	}

	c = &g_frame_chn[chn];

	for (i = 0; i < c->cnt; i++) {
		if (strncmp(c->handler[i].name, name, FAST_FRAME_NAME_LEN - 1) != 0)
			continue;

		if (i < c->cnt - 1) {
			memmove(&c->handler[i], &c->handler[i + 1],
					(c->cnt - i - 1) * sizeof(FastFrameHandler));
		}
		c->cnt--;
		memset(&c->handler[c->cnt], 0, sizeof(FastFrameHandler));

		return 0;
	}

	return -ENOENT;
}

/*
 * 只允许 Start 之前设置：max_loop 在运行期是线程的循环条件，Start 之后改就成了
 * 跨线程写，与"注册表运行期只读"这套无锁前提冲突。
 *
 * max_loop_set 用来区分"没设过"和"显式设成 0（不限制）"，Start 时只给没设过的
 * 通道填默认值。
 */
int IMP_FrameThread_SetMaxLoop(int chn, uint32_t max_loop)
{
	if (chn < 0 || chn >= FS_CHN_MAX) {
		printk(KERN_ERR "[frame_thread] set max_loop invalid channel %d\n", chn);
		return -EINVAL;
	}

	if (g_frame_started) {
		printk(KERN_ERR "[frame_thread] set chn%d max_loop after started\n", chn);
		return -EBUSY;
	}

	g_frame_chn[chn].max_loop = max_loop;
	g_frame_chn[chn].max_loop_set = 1;

	return 0;
}

static int fast_frame_thread_fn(void *data)
{
	FastFrameChn *c = (FastFrameChn *)data;
	unsigned long long t0, t1, ta;
	FastFrameHandler *h;
	int i, ret;

	while (!kthread_should_stop()) {
		/*
		 * 循环上限判断放在等待之前：跑满就不再进新的一次等待，
		 * 避免多等一个超时周期才退出。max_loop 为 0 时不限制。
		 */
		if (c->max_loop && c->loop_cnt >= c->max_loop) {
			printk(KERN_INFO "[frame_thread] chn%d reach max_loop %u, exit. frames=%u timeout=%u\n",
					c->chn, c->max_loop, c->frame_cnt, c->timeout_cnt);
			break;
		}

		t0 = local_clock();
		/*
		 * 唯一的阻塞点：LISTEN_BUF。firmware 侧在 FrameDone 中断里唤醒它，
		 * 并自带超时，所以这里不需要再叠一层信号量或自己的等待超时。
		 *
		 * 阻塞放在 imp 层的 FrameDone 接口里，DQBUF 由各 handler 自己做，
		 * 全系统只有这一个线程等这个通道的帧。
		 */
		ret = IMP_FrameSource_FrameDone(c->chn);
		t1 = local_clock();
		/* 拿到帧和超时都算一次循环：坏通道也才能靠上限退出 */
		c->loop_cnt++;

		if (kthread_should_stop())
			break;

		if (ret < 0) {
			/*
			 * 负值统一当作"这一轮没等到帧"，不分错误码、不打印、不退避，
			 * 直接重新等 —— 最常见的负值就是 LISTEN_BUF 自身的等待超时，
			 * 属正常空闲；真正的失败 firmware 侧已经打过日志。
			 *
			 * 超时本身提供了让出点，所以这里 continue 不会空转；这一轮
			 * 已经计进 loop_cnt，坏通道照样能靠 max_loop 退出。
			 * 次数从 /proc/fast 的 timeout 列看。
			 */
			c->timeout_cnt++;
			continue;
		}
		fast_frame_stat_update(&c->wait, t1 - t0);

		for (i = 0; i < c->cnt; i++) {
			h = &c->handler[i];
			ta = local_clock();
			ret = h->fn(h->arg);
			fast_frame_stat_update(&h->stat, local_clock() - ta);
			if (ret != 0) {
				/*
				 * 分发按帧率触发，持续失败的 handler 会一秒打几十条，
				 * 因此限流；累计值带在日志里，配合 /proc/fast 的 err
				 * 列可区分偶发与一直失败。
				 */
				h->err_cnt++;
				if (h->err_cnt % FAST_FRAME_ERR_LOG_GAP == 1) {
					printk(KERN_ERR "[frame_thread] chn%d handler %s failed ret=%d, err_cnt=%u\n",
							c->chn, h->name, ret, h->err_cnt);
				}
				/*
				 * 不 return：某个 handler 偶发失败不应把整条分发链
				 * 停掉，且退出后 running 仍为 1 再也起不来。
				 */
			}
		}
		fast_frame_stat_update(&c->disp, local_clock() - t1);
		c->frame_cnt++;
	}

	c->running = 0;

	return 0;
}

/* 起一个通道的线程，线程名带通道号便于 ps 里区分 */
static int fast_frame_chn_start(FastFrameChn *c)
{
	struct task_struct *task;

	/* running/loop_cnt 必须在 kthread_run() 之前置好，线程可能一被创建就跑起来 */
	c->running = 1;
	c->loop_cnt = 0;

	task = kthread_run(fast_frame_thread_fn, c, "fast_frame%d", c->chn);
	if (IS_ERR(task)) {
		c->running = 0;
		printk(KERN_ERR "[frame_thread] chn%d kthread_run failed\n", c->chn);
		return -ENOMEM;
	}

	/*
	 * 线程跑满 max_loop 会自己退出，退出后 kthreadd 忽略 SIGCHLD、task_struct
	 * 随即被回收，而 c->task 还留着这个指针，Stop() 再去 kthread_stop() 就是
	 * 访问已释放内存。这里自己持一份引用把 task_struct 钉住，Stop() 里配对
	 * put_task_struct()。
	 *
	 * 对已退出的线程调 kthread_stop() 本身是安全的：它先 get_task_struct()，
	 * 再看 vfork_done —— 线程退出时该字段已被清空，于是跳过等待直接取
	 * exit_code 返回。
	 */
	get_task_struct(task);
	c->task = task;

	return 0;
}

int IMP_FrameThread_Start(void)
{
	FastFrameChn *c;
	int started = 0;
	int ret;
	int i;

	if (g_frame_started) {
		printk(KERN_ERR "[frame_thread] already started\n");
		return -EBUSY;
	}

	/* 先置位，注册表从这一刻起对线程只读 */
	g_frame_started = 1;

	for (i = 0; i < FS_CHN_MAX; i++) {
		c = &g_frame_chn[i];
		if (c->cnt == 0)
			continue;

		c->chn = i;

		/* 没显式设过上限的通道用默认值，显式设成 0 的保持不限制 */
		if (!c->max_loop_set)
			c->max_loop = FAST_FRAME_MAX_LOOP_DEFAULT;

		ret = fast_frame_chn_start(c);
		if (ret < 0) {
			/* 已起来的线程停掉，避免只有部分通道在跑 */
			IMP_FrameThread_Stop();
			return ret;
		}

		started++;
	}

	if (started == 0) {
		g_frame_started = 0;
		printk(KERN_ERR "[frame_thread] no handler registered, nothing to start\n");
		return -EINVAL;
	}

	return 0;
}

/*
 * 停掉所有通道的线程。注册表和统计都保留：停下来之后 /proc/fast 仍能读到这一轮
 * 的数据，也可以原样再 Start 一次。要连注册表一起清掉用 IMP_FrameThread_Exit()。
 *
 * kthread_stop() 会等线程真正退出才返回，因此本函数只能在可睡眠上下文调用，
 * 返回之后可以确定没有线程再访问注册表。
 *
 * 线程此刻大概率正阻塞在 LISTEN_BUF 上，而唤醒它的是 firmware 侧的 FrameDone
 * 与超时，kthread_stop() 的唤醒叫不动它，所以这里最坏要等一个 LISTEN_BUF 超时
 * 周期；出帧正常时下一帧就返回了。中间不做别的催促：往 firmware 的等待队列里
 * 插手需要它那边配合，这里没有这样的接口。
 *
 * 线程也可能已经跑满 max_loop 自行退出了，此时 kthread_stop() 立即返回，只起到
 * 回收 task_struct 引用的作用。
 */
int IMP_FrameThread_Stop(void)
{
	FastFrameChn *c;
	int i;

	for (i = 0; i < FS_CHN_MAX; i++) {
		c = &g_frame_chn[i];
		if (c->task == NULL)
			continue;

		kthread_stop(c->task);
		/* 配对 fast_frame_chn_start() 里的 get_task_struct() */
		put_task_struct(c->task);
		c->task = NULL;
		c->running = 0;
	}

	g_frame_started = 0;

	return 0;
}

/*
 * 停线程并清空注册表与统计，回到一次注册都没发生过的状态。
 *
 * 与 Stop() 的区别只在于清不清注册表：清了之后可以重新走一遍
 * Register -> Start，同名 handler 不会再撞 -EEXIST。
 * 清空发生在 Stop() 之后，此时线程已确认退出，不存在并发访问。可重复调用。
 */
int IMP_FrameThread_Exit(void)
{
	IMP_FrameThread_Stop();

	memset(g_frame_chn, 0, sizeof(g_frame_chn));

	return 0;
}

/*
 * 统计表的列定义，表头与数据行共用，改宽度只需改这里两处。
 *
 * item 列放得下 "handler " + FAST_FRAME_NAME_LEN；prio 列对 handler 行放
 * priority，对 wait/dispatch 行留空，因为那两行不属于任何 handler。
 * err 列对 wait/dispatch 同样留空：分发前后的耗时没有"失败"这一说。
 *
 * err 是行末最后一列，列间的两个空格由调用方连同数值一起传进来（见
 * FAST_STAT_ERR_SEP），格式串里不留分隔符。否则 err 为空的那两行会各自拖出
 * 两个尾随空格 —— cat 下看不见，但会干扰 diff 和复制粘贴。
 */
#define FAST_STAT_HDR_FMT	"  %-4s %-*s %8s %8s %8s %8s %8s%s\n"
#define FAST_STAT_ROW_FMT	"  %-4s %-*s %8u %8u %8u %8u %8u%s\n"
#define FAST_STAT_ITEM_W	(8 + FAST_FRAME_NAME_LEN)
#define FAST_STAT_ERR_SEP	"  "

/*
 * 按固定列宽输出一条统计，返回本次写入的字节数。
 * prio/err 传 NULL 表示该行不属于 handler，对应列连分隔空格一起省掉。
 */
static int fast_frame_stat_line(char *buf, int size, const char *prio,
		const char *item, const FastFrameStat *s, const char *err)
{
	uint32_t avg = s->cnt ? (uint32_t)div_u64(s->total_us, s->cnt) : 0;

	return snprintf(buf, size, FAST_STAT_ROW_FMT,
			prio ? prio : "", FAST_STAT_ITEM_W, item,
			s->cnt, s->min_us, s->max_us, avg, s->last_us,
			err ? err : "");
}

int IMP_FrameThread_DumpStat(char *buf, int size)
{
	FastFrameChn *c;
	FastFrameHandler *h;
	char prio[8];
	char err[16];
	char loop[24];
	int hdr_done = 0;
	int len = 0;
	int i, j;

	if (buf == NULL || size <= 0)
		return 0;

	for (i = 0; i < FS_CHN_MAX; i++) {
		c = &g_frame_chn[i];
		if (c->cnt == 0)
			continue;

		/*
		 * 表头对所有通道是同一套列，只在第一个有内容的通道前打一次，
		 * 通道多起来时不必每段重复一遍。
		 */
		if (!hdr_done) {
			len += snprintf(buf + len, size - len, "frame thread:\n");
			if (len >= size)
				return size - 1;

			len += snprintf(buf + len, size - len, FAST_STAT_HDR_FMT,
					"prio", FAST_STAT_ITEM_W, "item",
					"cnt", "min_us", "max_us", "avg_us", "last_us",
					FAST_STAT_ERR_SEP "err");
			if (len >= size)
				return size - 1;
			hdr_done = 1;
		}

		/* max_loop 为 0 是"不限次"，打成 0 会被误读成上限为零 */
		if (c->max_loop)
			snprintf(loop, sizeof(loop), "%u/%u", c->loop_cnt, c->max_loop);
		else
			snprintf(loop, sizeof(loop), "%u/unlimited", c->loop_cnt);

		/*
		 * 通道摘要行顶在 item 列起始处（前面空出 prio 列的宽度），
		 * 与其下的统计行形成"标题—明细"的层次，不与 prio 列混排。
		 */
		len += snprintf(buf + len, size - len,
				"  %-4s chn%d: running=%d loop=%s frames=%u timeout=%u\n",
				"", i, c->running, loop,
				c->frame_cnt, c->timeout_cnt);
		if (len >= size)
			return size - 1;

		len += fast_frame_stat_line(buf + len, size - len,
				NULL, "wait", &c->wait, NULL);
		if (len >= size)
			return size - 1;

		len += fast_frame_stat_line(buf + len, size - len,
				NULL, "dispatch", &c->disp, NULL);
		if (len >= size)
			return size - 1;

		for (j = 0; j < c->cnt; j++) {
			char item[FAST_STAT_ITEM_W + 1];

			h = &c->handler[j];

			snprintf(prio, sizeof(prio), "%d", h->priority);
			snprintf(err, sizeof(err), FAST_STAT_ERR_SEP "%u", h->err_cnt);
			snprintf(item, sizeof(item), "handler %s", h->name);

			len += fast_frame_stat_line(buf + len, size - len,
					prio, item, &h->stat, err);
			if (len >= size)
				return size - 1;
		}
	}

	if (len == 0)
		return snprintf(buf, size, "frame_thread: no handler registered\n");

	return len;
}
