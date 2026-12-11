#include <linux/vmalloc.h>
#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/err.h>
#include <linux/ktime.h>
#include <linux/time.h>
#include <linux/math64.h>
#include <linux/string.h>

#include "include/osd/imp_osd.h"
#include "include/osd/ingenic_ipu_hal.h"
#include "include/user/osd.h"
#include "include/osd/cpu_osd.h"

extern unsigned long frame_channel_width[12];
extern	unsigned long frame_channel_height[12];
extern uint8_t logodata_100x100_bgra[40000];

/* --------------------------------------------------------------------------
   基础辅助函数（直接设置Y/UV）
   -------------------------------------------------------------------------- */
static inline void set_y(uint8_t* nv12, int w, int h, int x, int y, uint8_t val)
{
	if (x < 0 || x >= w || y < 0 || y >= h) return;
	nv12[y * w + x] = val;
}

static inline void set_uv(uint8_t* nv12, int w, int h, int x, int y, uint8_t u, uint8_t v)
{
	int uv_w, uv_h, uv_x, uv_y, uv_offset, index;

	if (x < 0 || x >= w || y < 0 || y >= h) return;

	uv_w = w / 2;
	uv_h = h / 2;
	uv_x = x / 2;
	uv_y = y / 2;

	if (uv_x >= uv_w || uv_y >= uv_h) return;

	uv_offset = w * h;
	index = uv_y * uv_w * 2 + uv_x * 2;
	nv12[uv_offset + index] = u;
	nv12[uv_offset + index + 1] = v;
}

/* --------------------------------------------------------------------------
   RGB 转 YUV（BT.601）
   -------------------------------------------------------------------------- */
static inline uint8_t rgb_to_y(uint8_t r, uint8_t g, uint8_t b)
{
	return ((66 * r + 129 * g + 25 * b + 128) >> 8) + 16;
}
static inline uint8_t rgb_to_u(uint8_t r, uint8_t g, uint8_t b)
{
	return ((-38 * r - 74 * g + 112 * b + 128) >> 8) + 128;
}
static inline uint8_t rgb_to_v(uint8_t r, uint8_t g, uint8_t b)
{
	return ((112 * r - 94 * g - 18 * b + 128) >> 8) + 128;
}

/* --------------------------------------------------------------------------
   背景读取与混合辅助函数（支持透明度）
   -------------------------------------------------------------------------- */
static inline uint8_t get_y(const uint8_t* nv12, int w, int h, int x, int y)
{
	if (x < 0 || x >= w || y < 0 || y >= h) return 0;
	return nv12[y * w + x];
}

static inline void get_uv(const uint8_t* nv12, int w, int h, int x, int y,
						  uint8_t* u, uint8_t* v)
{
	int uv_w, uv_h, uv_x, uv_y, uv_offset, index;

	if (x < 0 || x >= w || y < 0 || y >= h) {
		*u = 128; *v = 128;
		return;
	}
	uv_w = w / 2;
	uv_h = h / 2;
	uv_x = x / 2;
	uv_y = y / 2;
	if (uv_x >= uv_w || uv_y >= uv_h) {
		*u = 128; *v = 128;
		return;
	}
	uv_offset = w * h;
	index = uv_y * uv_w * 2 + uv_x * 2;
	*u = nv12[uv_offset + index];
	*v = nv12[uv_offset + index + 1];
}

static inline void blend_y(uint8_t* nv12, int w, int h, int x, int y,
						   uint8_t fg_y, uint8_t alpha)
{
	uint8_t bg_y;
	uint32_t result;

	if (x < 0 || x >= w || y < 0 || y >= h) return;
	bg_y = nv12[y * w + x];
	result = (alpha * fg_y + (255 - alpha) * bg_y) / 255;
	nv12[y * w + x] = (uint8_t)result;
}

static inline void blend_uv(uint8_t* nv12, int w, int h, int x, int y,
							uint8_t fg_u, uint8_t fg_v, uint8_t alpha)
{
	int uv_w, uv_h, uv_x, uv_y, uv_offset, index;
	uint8_t bg_u, bg_v;
	uint32_t new_u, new_v;

	if (x < 0 || x >= w || y < 0 || y >= h) return;
	uv_w = w / 2;
	uv_h = h / 2;
	uv_x = x / 2;
	uv_y = y / 2;
	if (uv_x >= uv_w || uv_y >= uv_h) return;

	uv_offset = w * h;
	index = uv_y * uv_w * 2 + uv_x * 2;
	bg_u = nv12[uv_offset + index];
	bg_v = nv12[uv_offset + index + 1];

	new_u = (alpha * fg_u + (255 - alpha) * bg_u) / 255;
	new_v = (alpha * fg_v + (255 - alpha) * bg_v) / 255;

	nv12[uv_offset + index]     = (uint8_t)new_u;
	nv12[uv_offset + index + 1] = (uint8_t)new_v;
}

/* --------------------------------------------------------------------------
   彩色位图水印（支持透明度）
   -------------------------------------------------------------------------- */
static void overlay_bitmap_color(uint8_t* nv12, int img_w, int img_h,
								 const bitmap_osd_param_t* param)
{
	int start_x, start_y, bmp_w, bmp_h, j, i;
	const uint8_t* bgra;
	uint8_t global_alpha;

	start_x = param->x;
	start_y = param->y;
	bgra = param->rgb_data;
	bmp_w = param->width;
	bmp_h = param->height;
	global_alpha = param->alpha;
	for (j = 0; j < bmp_h; j++) {
		for (i = 0; i < bmp_w; i++) {
			int img_x = start_x + i;
			int img_y = start_y + j;
			const uint8_t* pixel;
			uint8_t b, g, r, a;
			uint32_t eff_alpha;
			uint8_t fg_y, fg_u, fg_v;

			if (img_x < 0 || img_x >= img_w || img_y < 0 || img_y >= img_h)
				continue;

			pixel = bgra + (j * bmp_w + i) * 4;
			b = pixel[0];
			g = pixel[1];
			r = pixel[2];
			a = pixel[3];

			eff_alpha = (global_alpha * a) / 255;
			if (eff_alpha == 0)
				continue;

			fg_y = rgb_to_y(r, g, b);
			fg_u = rgb_to_u(r, g, b);
			fg_v = rgb_to_v(r, g, b);

			blend_y(nv12, img_w, img_h, img_x, img_y, fg_y, eff_alpha);
			blend_uv(nv12, img_w, img_h, img_x, img_y, fg_u, fg_v, eff_alpha);
		}
	}
}

/* --------------------------------------------------------------------------
   黑色遮挡矩形
   -------------------------------------------------------------------------- */
void overlay_black_rect(uint8_t* nv12, int img_w, int img_h,
						const bitmap_osd_param_t* param)
{
	int i, j;
	int x, y, rect_w, rect_h;
	int uv_w, uv_offset;
	int start_x, start_y, end_x, end_y;
	int uv_start_x, uv_start_y, uv_end_x, uv_end_y;

	x = param->x;
	y = param->y;
	rect_w = param->width;
	rect_h = param->height;
	uv_w = img_w / 2;
	uv_offset = img_w * img_h;

	/* 边界裁剪 */
	start_x = (x < 0) ? 0 : x;
	start_y = (y < 0) ? 0 : y;
	end_x = x + rect_w - 1;
	end_y = y + rect_h - 1;
	if (end_x >= img_w) end_x = img_w - 1;
	if (end_y >= img_h) end_y = img_h - 1;
	if (start_x > end_x || start_y > end_y) return;

	/* Y 平面设为黑色（16） */
	for (j = start_y; j <= end_y; j++) {
		for (i = start_x; i <= end_x; i++) {
			nv12[j * img_w + i] = 16;
		}
	}

	/* UV 平面设为中性色（128,128） */
	uv_start_x = start_x / 2;
	uv_start_y = start_y / 2;
	uv_end_x = end_x / 2;
	uv_end_y = end_y / 2;

	for (j = uv_start_y; j <= uv_end_y; j++) {
		for (i = uv_start_x; i <= uv_end_x; i++) {
			int index = j * uv_w * 2 + i * 2;
			nv12[uv_offset + index]     = 128;
			nv12[uv_offset + index + 1] = 128;
		}
	}
}

/* --------------------------------------------------------------------------
   字体获取函数
   -------------------------------------------------------------------------- */
static const uint32_t* get_font_for_char(char c)
{
	if (c >= '0' && c <= '9')
		return gBgramap[c - '0'].pdata;
	else if (c == '-')
		return gBgramap[10].pdata;
	else if (c == ' ')
		return gBgramap[11].pdata;
	else if (c == ':')
		return gBgramap[12].pdata;
	else
		return gBgramap[11].pdata;  /* 空格 */
}

/* --------------------------------------------------------------------------
   绘制一个字符（支持透明度）
   -------------------------------------------------------------------------- */
static void draw_char(uint8_t* nv12, int img_w, int img_h, int x, int y,
					  const uint32_t* font_data, uint8_t alpha)
{
	int row, col;
	uint32_t pixel;
	uint8_t r, g, b, fg_y;
	int py, px;

	for (row = 0; row < FONT_HEIGHT; row++) {
		py = y + row;
		if (py < 0 || py >= img_h) continue;

		for (col = 0; col < FONT_WIDTH; col++) {
			px = x + col;
			if (px < 0 || px >= img_w) continue;

			pixel = font_data[row * FONT_WIDTH + col];
			if (pixel == 0x00000000) continue;   /* 透明像素 */

			b = (pixel >> 0) & 0xff;
			g = (pixel >> 8) & 0xff;
			r = (pixel >> 16) & 0xff;

			fg_y = (uint8_t)(( (66 * r + 129 * g + 25 * b + 128) >> 8 ) + 16);
			blend_y(nv12, img_w, img_h, px, py, fg_y, alpha);
			blend_uv(nv12, img_w, img_h, px, py, 128, 128, alpha);
		}
	}
}

/* --------------------------------------------------------------------------
   时间戳叠加（基于单调时间，从1970-01-01开始）
   -------------------------------------------------------------------------- */
static void overlay_timestamp(uint8_t* nv12, int img_w, int img_h,
							  const timestamp_osd_param_t* param)
{
	struct tm tm;
	char buffer[64];
	int len, cursor_x, cursor_y, i;
	char c;
	const uint32_t* font;
	u64 boot_sec;
	uint8_t alpha;
	ktime_t boot_time;

	alpha = param->alpha;

	/* 获取单调时间 */
	boot_time = ktime_get_boottime();
	boot_sec = div_u64(ktime_to_ns(boot_time), NSEC_PER_SEC);

	/* 转换为日历时间（UTC） */
	time_to_tm((time_t)boot_sec, 0, &tm);

	/* 固定格式：YYYY-MM-DD HH:MM:SS */
	len = snprintf(buffer, sizeof(buffer), "%04ld-%02d-%02d %02d:%02d:%02d",
				   tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
				   tm.tm_hour, tm.tm_min, tm.tm_sec);

	cursor_x = param->x;
	cursor_y = param->y;

	i = 0;
	while (i < len) {
		c = buffer[i];
		font = get_font_for_char(c);
		draw_char(nv12, img_w, img_h, cursor_x, cursor_y, font, alpha);
		cursor_x += FONT_SPACING;
		i++;
	}
}

/* --------------------------------------------------------------------------
   对外接口
   -------------------------------------------------------------------------- */
void overlay_osd(uint8_t* nv12_data, int width, int height,
				 osd_type_t type, void* param)
{
	if (!nv12_data || width <= 0 || height <= 0 || !param)
		return;

	switch (type) {
	case OSD_BLACKBITMAP:
		overlay_black_rect(nv12_data, width, height,
						   (const bitmap_osd_param_t*)param);
		break;
	case OSD_BITMAP:
		overlay_bitmap_color(nv12_data, width, height,
							 (const bitmap_osd_param_t*)param);
		break;
	case OSD_TIMESTAMP:
		overlay_timestamp(nv12_data, width, height,
						  (const timestamp_osd_param_t*)param);
		break;
	default:
		break;
	}
}

int cpu_osd_set(int grpNum, unsigned int ipu_bg_paddr,unsigned int bg_width, unsigned int bd_height)
{
	bitmap_osd_param_t black_bmp_param= {
		.x = 10,
		.y = 10,
		.rgb_data = NULL,
		.width = 100,
		.height = 100,
	};

	bitmap_osd_param_t bmp_param = {
		.x = 130,
		.y = 130,
		.rgb_data = logodata_100x100_bgra, 
		.width = 100,
		.height = 100,
		.alpha = 128
	};

	timestamp_osd_param_t ts_param = {
		.x = 0,
		.y = frame_channel_height[grpNum] - 30,
		.format = "%Y-%m-%d %H:%M:%S", 
		.alpha = 128
	};

	overlay_osd((uint8_t*)ipu_bg_paddr+0xA0000000, bg_width, bd_height, OSD_BLACKBITMAP, &black_bmp_param);
	overlay_osd((uint8_t*)ipu_bg_paddr+0xA0000000, bg_width, bd_height, OSD_BITMAP, &bmp_param);
	overlay_osd((uint8_t*)ipu_bg_paddr+0xA0000000, bg_width, bd_height, OSD_TIMESTAMP, &ts_param);

	return 0;
}

