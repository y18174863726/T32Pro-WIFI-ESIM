#include <linux/delay.h>
#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/ktime.h>
#include <linux/math64.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/time.h>

#include "fast_sample_common.h"
#include "fast_sample_common_osd.h"
#include "fast_imp_osd.h"
#include "bgramapinfo.h"
#include "logodata_100x100_bgra.h"


/* ------------------------------ 公共策略 ------------------------------ */

/*
 * 把“锚点 + 留白”换算成画面内的绝对左上角坐标。
 * 画面尺寸未知（通道没启用，frame_w/h 为 0）时退回留白处，避免算出负坐标。
 */
static void fast_sample_osd_anchor_xy(int anchor, int margin, int frame_w, int frame_h,
		int width, int height, int *x, int *y)
{
	int rx = frame_w - margin - width;
	int by = frame_h - margin - height;

	switch (anchor) {
	case OSD_ANCHOR_TOP_LEFT:
		*x = margin;
		*y = margin;
		break;
	case OSD_ANCHOR_TOP_RIGHT:
		*x = rx;
		*y = margin;
		break;
	case OSD_ANCHOR_BOTTOM_LEFT:
		*x = margin;
		*y = by;
		break;
	case OSD_ANCHOR_BOTTOM_RIGHT:
	default:
		*x = rx;
		*y = by;
		break;
	}

	if (*x < margin)
		*x = margin;
	if (*y < margin)
		*y = margin;
}

/* 时间戳点阵缓冲的大小，ISP/IPU 一样 */
static uint32_t *fast_sample_osd_time_alloc(void)
{
	return kzalloc(OSD_LETTER_NUM * OSD_REGION_HEIGHT * OSD_REGION_WIDTH *
			sizeof(uint32_t), GFP_KERNEL);
}

/* ------------------------------ 时间戳渲染 ------------------------------ */

/*
 * 把时间值 sec 渲染成 "YYYY-MM-DD HH:MM:SS" 的点阵写进 data。
 * ISP OSD 与 IPU OSD 共用这一份，区别只在拿到点阵之后怎么下发。
 *
 * 时间值由调用者读出后作为参数传入，本函数不读时钟，因此重渲染的时机完全由
 * 调用者掌控。
 * 返回占用的总列宽；若下一字形会越出区域宽度则截断。
 */
static int fast_sample_osd_render_timestamp(uint32_t sec, uint32_t *data)
{
	char DateStr[40] = { 0 };
	void *dateData = NULL;
	struct tm tm;
	unsigned int len;
	int fontadv;
	int penpos = 0;
	int i;
	int j;

#if defined(CONFIG_KERNEL_3_10) || defined(CONFIG_KERNEL_4_4_94)
	time_to_tm((time_t)sec, 0, &tm);
#endif
#if defined(CONFIG_KERNEL_5_10) || defined(CONFIG_KERNEL_5_15)
	time64_to_tm((time64_t)sec, 0, &tm);
#endif
	snprintf(DateStr, sizeof(DateStr), "%04d-%02d-%02d %02d:%02d:%02d",
			(int)tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
			tm.tm_hour, tm.tm_min, tm.tm_sec);

	memset(data, 0, OSD_LETTER_NUM * OSD_REGION_HEIGHT * OSD_REGION_WIDTH * sizeof(uint32_t));
	len = strlen(DateStr);
	for (i = 0; i < len; i++) {
		switch (DateStr[i]) {
		case '0' ... '9':
			dateData = (void *)gBgramap[DateStr[i] - '0'].pdata;
			fontadv = gBgramap[DateStr[i] - '0'].width;
			break;
		case '-':
			dateData = (void *)gBgramap[10].pdata;
			fontadv = gBgramap[10].width;
			break;
		case ' ':
			dateData = (void *)gBgramap[11].pdata;
			fontadv = gBgramap[11].width;
			break;
		case ':':
			dateData = (void *)gBgramap[12].pdata;
			fontadv = gBgramap[12].width;
			break;
		default:
			continue;
		}

		/* penpos 是当前字形的起始列，penpos + fontadv 是它的右边界。
		 * 越界说明这个字形会写到本行之外，直接截断。 */
		if (penpos + fontadv > OSD_LETTER_NUM * OSD_REGION_WIDTH) {
			printk("osd: timestamp text overflows region, truncated\n");
			break;
		}
		for (j = 0; j < gBgramapHight; j++) {
			memcpy((void *)(data + j * OSD_LETTER_NUM * OSD_REGION_WIDTH + penpos),
					(void *)((uint32_t *)dateData + j * fontadv),
					fontadv * sizeof(uint32_t));
		}
		penpos += fontadv;
	}

	return penpos;
}

/* ------------------------------ 运行时状态 ------------------------------ */

/*
 * 两个引擎各自的运行时状态：初始化标志、时间戳开关、时间戳点阵缓冲。
 * 都是本文件内 static，不 extern 暴露，也不出现在 fast.c 里。
 */
static struct {
	int inited;
	int time_on;
	uint32_t *time_data;
} isposd = { 0 };

static struct {
	int inited;
	int time_on;
	uint32_t *time_data;
} ipuosd = { 0 };

/*
 * 上一次渲染用的时间值。两个引擎共用一个：时间值一变就一起重渲染，不必各记
 * 一份。初值取不可能等于真实秒数的 (uint32_t)-1，保证启用后第一帧一定先渲染
 * 一次，而不是干等到下一秒才有内容。
 */
static uint32_t osd_time_last = (uint32_t)-1;

/*
 * 跨驱动符号：drivers/video/soc_vpu 的 ingenic_vpu.c,
 * 用它决定模块退出时要不要调 _jz_osd_exit()。
 * 由 fast_sample_common_osd.c 按 OSD 是否启用维护，不直接读写。
 */
int gosd_enable;

/*
 * 跨驱动符号：drivers/video/soc_vpu 的 ingenic_vpu.c 靠它决定模块退出时
 * 要不要调 _jz_osd_exit()。这里只反映“有没有 OSD 还活着”，不是 OSD 类型开关。
 */
static void fast_sample_osd_sync_switch(void)
{
	gosd_enable = (isposd.inited || ipuosd.inited) ? 1 : 0;
}

/* ------------------------------ 时间戳刷新 ------------------------------ */

/*
 * 取当前时间值，值变了才重渲染并下发。由帧路径（enc_dqbuf）每帧调用。
 *
 * 调用点只有一处：VPU 的 work 线程（vpu_work_thread_fun -> enc_dqbuf），
 * 单线程顺序执行，所以这里不需要锁。值没变就直接返回，一秒最多真正渲染
 * 下发一次，而不是每帧都重渲染、每秒几十次下发 firmware。
 *
 * IPU 侧不在这里下发：图层登记时 buffer 指针就指向 time_data，HAL 每帧直接读它
 * 当时的内容，重渲染完这一帧自然就带上了新时间。
 */
int fast_sample_osd_time_update(void)
{
	uint32_t sec;

	if (!isposd.time_on && !ipuosd.time_on)
		return 0;

	sec = div_u64(ktime_to_ns(ktime_get_boottime()), NSEC_PER_SEC);
	if (sec == osd_time_last)
		return 0;

	if (isposd.time_on) {
		fast_sample_osd_render_timestamp(sec, isposd.time_data);
		IMP_FastISPOSD_UpdateTime(isposd.time_data);
	}

	if (ipuosd.time_on)
		fast_sample_osd_render_timestamp(sec, ipuosd.time_data);

	osd_time_last = sec;

	return 0;
}

/* ------------------------------ ISP OSD ------------------------------ */

/*
 * 关掉时间戳并放掉点阵缓冲。调用者要先把图元从 firmware 侧撤下来
 * （set_time(enable=0) 或 IMP_FastISPOSD_Clear()），否则 firmware 还在读
 * 这块内存，放完就成了悬空物理地址。
 */
static void isposd_time_free(void)
{
	isposd.time_on = 0;

	if (isposd.time_data) {
		kfree(isposd.time_data);
		isposd.time_data = NULL;
	}
}

int fast_sample_isposd_init(void)
{
	int ret;

	if (isposd.inited)
		return 0;

	ret = IMP_FastISPOSD_Init();
	if (ret < 0) {
		printk(KERN_ERR "IMP_FastISPOSD_Init failed ret=%d\n", ret);
		return ret;
	}

	ret = IMP_FastISPOSD_RgnCreate();
	if (ret < 0) {
		printk(KERN_ERR "IMP_FastISPOSD_RgnCreate failed ret=%d\n", ret);
		IMP_FastISPOSD_Exit();
		return ret;
	}

	isposd.inited = 1;
	fast_sample_osd_sync_switch();

	return 0;
}

int fast_sample_isposd_draw_timestamp(const ISP_OSD_TimeConfig *cfg)
{
	ISP_OSD_TimeConfig off = { .enable = 0 };
	int ret;

	if (!isposd.inited || !cfg)
		return -EINVAL;

	if (!cfg->enable) {
		ret = IMP_FastISPOSD_SetTime(&off);
		isposd_time_free();
		return ret;
	}

	if (!isposd.time_data) {
		isposd.time_data = fast_sample_osd_time_alloc();
		if (!isposd.time_data)
			return -ENOMEM;
	}

	ret = IMP_FastISPOSD_SetTime(cfg);
	if (ret < 0) {
		printk(KERN_ERR "set isp osd time failed ret=%d\n", ret);
		return ret;
	}

	isposd.time_on = 1;
	/* 重新启用时丢掉上次的值，让下一帧先渲染一次，不必等到秒数变化 */
	osd_time_last = (uint32_t)-1;
	fast_sample_osd_time_update();

	return 0;
}

int fast_sample_isposd_draw_line(const ISP_OSD_LineConfig *cfg)
{
	if (!isposd.inited || !cfg)
		return -EINVAL;

	return IMP_FastISPOSD_SetLine(cfg);
}

int fast_sample_isposd_draw_cover(const ISP_OSD_CoverConfig *cfg)
{
	if (!isposd.inited || !cfg)
		return -EINVAL;

	return IMP_FastISPOSD_SetCover(cfg);
}

int fast_sample_isposd_draw_pic(const ISP_OSD_PicConfig *cfg)
{
	int sensor;

	if (!isposd.inited || !cfg)
		return -EINVAL;
	if (cfg->index < 0 || cfg->index >= ISP_OSD_PIC_NUM)
		return -EINVAL;

	for (sensor = 0; sensor < sensor_number; sensor++) {
		int left = cfg->left;
		int top = cfg->top;

		/* anchor >= 0 时按锚点摆放，否则用 left/top 绝对坐标 */
		if (cfg->enable && cfg->anchor >= 0)
			fast_sample_osd_anchor_xy(cfg->anchor, cfg->margin,
					frame_channel_width[sensor * 3],
					frame_channel_height[sensor * 3],
					cfg->width, cfg->height, &left, &top);

		if (IMP_FastISPOSD_SetPic(cfg->index, sensor, left, top, cfg) < 0)
			printk(KERN_ERR "set isp osd pic failed, sensor=%d\n", sensor);
	}

	return 0;
}

int fast_sample_isposd_clear(void)
{
	int ret;

	if (!isposd.inited)
		return 0;

	/* 先把图元从 firmware 侧撤下来，点阵缓冲才没人读 */
	ret = IMP_FastISPOSD_Clear();
	isposd_time_free();

	return ret;
}

void fast_sample_isposd_exit(void)
{
	if (!isposd.inited)
		return;

	IMP_FastISPOSD_Clear();
	IMP_FastISPOSD_Exit();
	isposd_time_free();

	isposd.inited = 0;
	fast_sample_osd_sync_switch();
}

/* ------------------------------ IPU OSD ------------------------------ */

/*
 * 关掉时间戳图层并放掉点阵缓冲。调用者要先把图层从 HAL 侧撤下来，
 * 否则帧路径还会拿着这个已释放的指针去贴图层。
 */
static void ipuosd_time_free(void)
{
	ipuosd.time_on = 0;

	if (ipuosd.time_data) {
		kfree(ipuosd.time_data);
		ipuosd.time_data = NULL;
	}
}

int fast_sample_ipuosd_init(void)
{
	int ret;

	if (ipuosd.inited)
		return 0;

	ret = IMP_FastIPUOSD_Init();
	if (ret < 0)
		return ret;

	ipuosd.inited = 1;
	fast_sample_osd_sync_switch();

	msleep(2);

	return 0;
}

int fast_sample_ipuosd_draw_timestamp(const IPU_OSD_TimeConfig *cfg)
{
	IPU_OSD_TimeConfig local;
	int sensor;

	if (!ipuosd.inited || !cfg)
		return -EINVAL;

	if (!cfg->enable) {
		/* 先把图层从 HAL 侧摘掉，再放 buffer */
		local = *cfg;
		local.data = NULL;
		for (sensor = 0; sensor < sensor_number; sensor++)
			IMP_FastIPUOSD_SetTime(sensor, 0, 0, &local);

		ipuosd_time_free();
		return 0;
	}

	if (!ipuosd.time_data) {
		ipuosd.time_data = fast_sample_osd_time_alloc();
		if (!ipuosd.time_data)
			return -ENOMEM;
	}

	/* data 由 sample 提供，不用填 */
	local = *cfg;
	local.data = ipuosd.time_data;

	for (sensor = 0; sensor < sensor_number; sensor++) {
		int x;
		int y;

		fast_sample_osd_anchor_xy(cfg->anchor, cfg->margin,
				frame_channel_width[sensor * 3],
				frame_channel_height[sensor * 3],
				cfg->width, cfg->height, &x, &y);
		if (IMP_FastIPUOSD_SetTime(sensor, x, y, &local) < 0)
			printk(KERN_ERR "set ipu osd timestamp failed, sensor=%d\n", sensor);
	}

	ipuosd.time_on = 1;
	/* 重新启用时丢掉上次的值，让下一帧先渲染一次，不必等到秒数变化 */
	osd_time_last = (uint32_t)-1;
	fast_sample_osd_time_update();

	return 0;
}

int fast_sample_ipuosd_draw_pic(const IPU_OSD_PicConfig *cfg)
{
	int sensor;

	if (!ipuosd.inited || !cfg)
		return -EINVAL;
	if (cfg->enable && !cfg->data)
		return -EINVAL;

	for (sensor = 0; sensor < sensor_number; sensor++) {
		int x = 0;
		int y = 0;

		if (cfg->enable)
			fast_sample_osd_anchor_xy(cfg->anchor, cfg->margin,
					frame_channel_width[sensor * 3],
					frame_channel_height[sensor * 3],
					cfg->width, cfg->height, &x, &y);

		if (IMP_FastIPUOSD_SetPic(0, sensor, x, y, cfg) < 0)
			printk(KERN_ERR "set ipu osd pic failed, sensor=%d\n", sensor);
	}

	return 0;
}

/*
 * 帧处理线程每帧调用，决定这一帧要不要贴 IPU OSD。
 *
 * 主通道（chn % 3 == 0）的图元归属：
 *   direct_mode == 0 且 ISP OSD 没启用时，主通道也由 IPU 贴；
 *   其余情况主通道归 ISP OSD，IPU 只贴非主通道。
 */
int fast_sample_ipuosd_set_frame(unsigned int sensor, unsigned int channel,
		unsigned int bg_paddr, unsigned int bg_width, unsigned int bg_height,
		unsigned int offset_x, unsigned int offset_y)
{
	if (!ipuosd.inited)
		return 0;

	if (channel % 3 == 0) {
		if (fast_param.direct_mode != 0)
			return 0;
		if (isposd.inited)
			return 0;
	}

	return IMP_FastIPUOSD_SetFrame(sensor, bg_paddr, bg_width,
			bg_height, offset_x, offset_y);
}

int fast_sample_ipuosd_clear(void)
{
	int ret;

	if (!ipuosd.inited)
		return 0;

	/* 先把图层从 HAL 侧摘掉，点阵缓冲才没人读 */
	ret = IMP_FastIPUOSD_Clear();
	ipuosd_time_free();

	return ret;
}

void fast_sample_ipuosd_exit(void)
{
	if (!ipuosd.inited)
		return;

	IMP_FastIPUOSD_Clear();
	IMP_FastIPUOSD_Exit();
	ipuosd_time_free();

	ipuosd.inited = 0;
	fast_sample_osd_sync_switch();
}

/*
 * 拆掉所有 OSD 引擎。
 * 两个引擎的 Exit 都是幂等的，没用过 OSD 时这里是空转，所以可以直接调，
 * 不需要先判断开了哪个。
 */
void fast_sample_osd_exit(void)
{
	fast_sample_isposd_exit();
	fast_sample_ipuosd_exit();
}
