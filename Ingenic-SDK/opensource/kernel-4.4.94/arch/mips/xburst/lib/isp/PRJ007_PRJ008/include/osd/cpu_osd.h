#ifndef __CPU_OSD_H__
#define __CPU_OSD_H__

/* --------------------------------------------------------------------------
   数据结构定义
   -------------------------------------------------------------------------- */

/** OSD类型枚举 */
typedef enum {
	OSD_BLACKBITMAP, /*全黑遮挡*/
	OSD_BITMAP,     /**< 位图水印 */
	OSD_TIMESTAMP   /**< 时间戳 */
} osd_type_t;

/** 位图水印参数结构体 */
typedef struct {
	int x;                  /**< 叠加起始X坐标（像素） */
	int y;                  /**< 叠加起始Y坐标（像素） */
	const unsigned char* rgb_data; /**< RGB24格式数据，每个像素3字节（R,G,B顺序） */
	int width;              /**< 位图宽度（像素） */
	int height;             /**< 位图高度（像素） */
	unsigned char alpha;
} bitmap_osd_param_t;

/** 时间戳参数结构体 */
typedef struct {
	int x;                  /**< 起始X坐标（像素） */
	int y;                  /**< 起始Y坐标（像素） */
	const char* format;     /**< strftime格式字符串，若为NULL则使用默认格式"%Y-%m-%d %H:%M:%S" */
	unsigned char alpha;
} timestamp_osd_param_t;

/* --------------------------------------------------------------------------
   8x16点阵字体数据（仅包含数字、冒号、连字符和空格）
   -------------------------------------------------------------------------- */

#define FONT_WIDTH  16
#define FONT_HEIGHT 34
#define FONT_SPACING (FONT_WIDTH + 1)   /* 字符间距：16像素宽 + 1像素间隙 */

/* 假设 bitmapinfo_t 已定义（若未定义，请添加） */
typedef struct {
	int width;
	const unsigned int* pdata;
} bitmapinfo_t;

/* 外部引用您提供的字体数组和映射表 */
extern bitmapinfo_t gBgramap[13];

#endif /* __CPU_OSD_H__ end*/
