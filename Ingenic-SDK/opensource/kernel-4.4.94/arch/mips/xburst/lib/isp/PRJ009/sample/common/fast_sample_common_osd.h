#ifndef __FAST_SAMPLE_COMMON_OSD_H__
#define __FAST_SAMPLE_COMMON_OSD_H__

#include <linux/types.h>

#include "fast_imp_framesource.h"	/* IMPPixelFormat */

/* 时间戳点阵区域：OSD_LETTER_NUM 个字符位，每字符 OSD_REGION_WIDTH x OSD_REGION_HEIGHT */
#define OSD_LETTER_NUM 20
#define OSD_REGION_WIDTH 16
#define OSD_REGION_HEIGHT 34

/* 每个 sensor 能画的图元数量上限 */
#define ISP_OSD_PIC_NUM 2
#define ISP_OSD_LINE_NUM 1
#define ISP_OSD_COVER_NUM 1

#define IPU_OSD_PIC_NUM 1

/*
 * 图片/image 摆放方式：用“贴哪个角 + 离边缘留白”描述，不用绝对像素坐标。
 * 绝对坐标与分辨率强绑定，换个分辨率就偏了；锚点则始终贴合画面边缘。
 * 想用绝对坐标时把 anchor 设为 -1，改用 left/top。
 */
typedef enum {
	OSD_ANCHOR_TOP_LEFT,
	OSD_ANCHOR_TOP_RIGHT,
	OSD_ANCHOR_BOTTOM_LEFT,
	OSD_ANCHOR_BOTTOM_RIGHT,
} OSD_ANCHOR;

#define IPU_OSD_MARGIN 16

/*
 * 图片图元。data 是 ARGB8888(BGRA 排列) 的原始位图，stride 是每行字节数。
 * index 是图片槽位，范围 0 ~ ISP_OSD_PIC_NUM-1，同一槽位重复下发即覆盖。
 */
typedef struct {
	int enable;
	int index;
	int anchor;	/* OSD_ANCHOR_*；为 -1 时用 left/top 绝对坐标 */
	int margin;
	int left;
	int top;
	int width;
	int height;
	int stride;
	int group;
	void *data;
} ISP_OSD_PicConfig;

/* 线条图元，坐标为画面内的绝对像素，颜色是 YUV */
typedef struct {
	int enable;
	int startx;
	int starty;
	int endx;
	int endy;
	int width;
	int alpha;
	int y;
	int u;
	int v;
} ISP_OSD_LineConfig;

/* 色块图元，颜色是 RGB，由 imp 转成硬件需要的 YUV */
typedef struct {
	int enable;
	int left;
	int top;
	int width;
	int height;
	int r;
	int g;
	int b;
} ISP_OSD_CoverConfig;

/*
 * 时间戳图元。位置是绝对坐标，尺寸必须能装下 "YYYY-MM-DD HH:MM:SS"。
 * stride 是点阵每行字节数，一般是 width * 4。
 */
typedef struct {
	int enable;
	int left;
	int top;
	int width;
	int height;
	int stride;
	int group;
} ISP_OSD_TimeConfig;

/* IPU OSD 的图片图层，data 是 fmt 指定的原始位图 */
typedef struct {
	int enable;
	int anchor;
	int margin;
	int width;
	int height;
	IMPPixelFormat fmt;
	void *data;
} IPU_OSD_PicConfig;

/* IPU OSD 的时间戳图层，data 由 sample 内部提供，不用填 */
typedef struct {
	int enable;
	int anchor;
	int margin;
	int width;
	int height;
	IMPPixelFormat fmt;
	void *data;
} IPU_OSD_TimeConfig;

/*
 * 示例 logo。点阵定义在 sample/include/logodata_100x100_bgra.h，由
 * sample/common/fast_sample_common_osd.c 包含（该数组不是 static，只能被一个 .c 包含）。
 * 可以直接替换成自己的位图。
 */
extern uint8_t logodata_100x100_bgra[40000];

/* ----------------------------- ISP OSD ----------------------------- */

/* 建立 ISP OSD 资源，不画任何图元 */
int fast_sample_isposd_init(void);

/* 直接接口：每个接口传一个配置结构体，enable=0 表示关闭该图元 */
int fast_sample_isposd_draw_timestamp(const ISP_OSD_TimeConfig *cfg);
int fast_sample_isposd_draw_line(const ISP_OSD_LineConfig *cfg);
int fast_sample_isposd_draw_cover(const ISP_OSD_CoverConfig *cfg);
int fast_sample_isposd_draw_pic(const ISP_OSD_PicConfig *cfg);

/* 关闭所有 ISP 图元并释放时间戳点阵缓冲 */
int fast_sample_isposd_clear(void);

/* 清图元、放 buffer，幂等 */
void fast_sample_isposd_exit(void);

/* ----------------------------- IPU OSD ----------------------------- */

/* 建立 IPU OSD 资源，不画任何图层 */
int fast_sample_ipuosd_init(void);

/* 直接接口 */
int fast_sample_ipuosd_draw_timestamp(const IPU_OSD_TimeConfig *cfg);
int fast_sample_ipuosd_draw_pic(const IPU_OSD_PicConfig *cfg);

/*
 * 帧路径：由帧处理线程每帧调用，把 OSD 贴到当前帧上。
 */
int fast_sample_ipuosd_set_frame(unsigned int sensor, unsigned int channel,
		unsigned int bg_paddr, unsigned int bg_width, unsigned int bg_height,
		unsigned int offset_x, unsigned int offset_y);

/* 关闭所有 IPU 图层并释放时间戳点阵缓冲 */
int fast_sample_ipuosd_clear(void);

/* 销毁图层、释放 buffer，幂等 */
void fast_sample_ipuosd_exit(void);

/* 拆掉所有 OSD 引擎（ISP + IPU），幂等。*/
void fast_sample_osd_exit(void);

/* --------------------------- 时间戳刷新 --------------------------- */
int fast_sample_osd_time_update(void);

#endif /* __FAST_SAMPLE_COMMON_OSD_H__ */
