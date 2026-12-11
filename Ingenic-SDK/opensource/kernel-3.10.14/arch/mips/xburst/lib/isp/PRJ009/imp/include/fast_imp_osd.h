#ifndef __FAST_IMP_OSD_H__
#define __FAST_IMP_OSD_H__

#include <linux/types.h>
#include <linux/sched.h>

#include "fast_imp_isp.h"
#include "fast_imp_framesource.h"
#include "ingenic_ipu_hal.h"
#include "fast_sample_common_osd.h"


/* ----------------------------- 公共类型 ----------------------------- */

#define NR_MAX_OSD_REGION 64
#define NR_MAX_OSD_GROUPS 4
#define NR_MAX_OSD_OUTPUT_IN_GROUP 3

typedef enum {
	OSD_REG_INV = 0,
	OSD_REG_HORIZONTAL_LINE,
	OSD_REG_VERTICAL_LINE,
	OSD_REG_RECT,
	OSD_REG_FOUR_CORNER_RECT,
	OSD_REG_BITMAP,
	OSD_REG_COVER,
	OSD_REG_PIC,
	OSD_REG_PIC_RMEM,
	OSD_REG_SLASH,
	OSD_REG_ISP_PIC,
	OSD_REG_ISP_LINE_RECT,
	OSD_REG_ISP_COVER,
	OSD_REG_MOSAIC,
} IMPOsdRgnType;

typedef int IMPRgnHandle;

typedef struct {
	int x;
	int y;
} IMPPoint;

typedef struct {
	IMPPoint p0;
	IMPPoint p1;
} IMPRect;

typedef struct {
	IMPPoint p0;
} IMPLine;

typedef struct color_value {
	struct {
		unsigned char r_value;
		unsigned char g_value;
		unsigned char b_value;
	} argb;
	struct {
		unsigned char y_value;
		unsigned char u_value;
		unsigned char v_value;
	} ayuv;
} IMP_ISP_COLOR_VALUE;

typedef struct {
	uint8_t enable;
	uint16_t left;
	uint16_t top;
	uint16_t width;
	uint16_t height;
	IMP_ISP_COLOR_VALUE color;
	uint8_t line_width;
	uint8_t alpha;
	uint16_t extend;
	uint8_t msk_en;
} IMPISPDrawRangAttr;

typedef struct {
	uint8_t enable;
	uint16_t startx;
	uint16_t starty;
	uint16_t endx;
	uint16_t endy;
	IMP_ISP_COLOR_VALUE color;
	uint8_t width;
	uint8_t alpha;
} IMPISPDrawLineAttr;

typedef struct {
	uint8_t enable;
	uint16_t left;
	uint16_t top;
	uint16_t width;
	uint16_t height;
	IMP_ISP_COLOR_VALUE color;
	uint8_t line_width;
	uint8_t alpha;
	uint8_t msk_en;
} IMPISPDrawWindAttr;

typedef enum {
	IMPISP_MASK_TYPE_RGB = 0,
	IMPISP_MASK_TYPE_YUV = 1,
} IMPISP_MASK_TYPE;

typedef enum {
	IMP_ISP_DRAW_WIND,
	IMP_ISP_DRAW_RANGE,
	IMP_ISP_DRAW_LINE,
} IMPISPDrawType;

typedef struct {
	uint8_t pinum;
	uint8_t msk_size;
	IMPISPDrawType type;
	IMPISP_MASK_TYPE color_type;
	union {
		IMPISPDrawWindAttr wind;
		IMPISPDrawRangAttr rang;
		IMPISPDrawLineAttr line;
	} cfg;
} IMPISPDrawBlockAttr;

typedef struct {
	uint8_t pinum;
	uint8_t osd_enable;
	uint16_t osd_left;
	uint16_t osd_top;
	uint16_t osd_width;
	uint16_t osd_height;
	char *osd_image;
	uint16_t osd_stride;
} IMPISPOSDBlockAttr;

typedef struct isp_mask_block_par {
	uint8_t chx;
	uint8_t pinum;
	uint8_t mask_en;
	uint16_t mask_pos_top;
	uint16_t mask_pos_left;
	uint16_t mask_width;
	uint16_t mask_height;
	IMPISP_MASK_TYPE mask_type;
	IMP_ISP_COLOR_VALUE mask_value;
} IMPISPMaskBlockAttr;

typedef enum {
	IMP_ISP_PIC_ARGB_8888,
	IMP_ISP_PIC_ARGB_1555,
	IMP_ISP_PIC_ARGB_1100,
} IMPISPPICTYPE;

typedef enum {
	IMP_ISP_ARGB_TYPE_BGRA = 0,
	IMP_ISP_ARGB_TYPE_GBRA,
	IMP_ISP_ARGB_TYPE_BRGA,
	IMP_ISP_ARGB_TYPE_RBGA,
	IMP_ISP_ARGB_TYPE_GRBA,
	IMP_ISP_ARGB_TYPE_RGBA,

	IMP_ISP_ARGB_TYPE_ABGR = 8,
	IMP_ISP_ARGB_TYPE_AGBR,
	IMP_ISP_ARGB_TYPE_ABRG,
	IMP_ISP_ARGB_TYPE_AGRB,
	IMP_ISP_ARGB_TYPE_ARBG,
	IMP_ISP_ARGB_TYPE_ARGB,
} IMPISPARGBType;

typedef struct {
	uint8_t osd_value_r[4];
	uint8_t osd_value_g[4];
	uint8_t osd_value_b[4];
	uint8_t osd_value_alpha[4];
} tisp_osd_2bit_value;

typedef struct {
	IMPISPPICTYPE osd_type;
	IMPISPARGBType osd_argb_type;
	IMPISPTuningOpsMode osd_pixel_alpha_disable;
	tisp_osd_2bit_value osd_rgb_value;
	uint8_t osd_overlap;
	uint8_t osd_group;
} IMPISPOSDAttr;

#define MAXSUPCHNMUN 4
#define MAXISPOSDPIC 8

typedef enum {
	IMP_ISP_OSD_RGN_FREE,
	IMP_ISP_OSD_RGN_BUSY,
} IMPIspOsdRngStat;

typedef enum {
	ISP_OSD_REG_INV = 0,
	ISP_OSD_REG_PIC = 1,
} IMPISPOSDType;

typedef struct {
	IMPISPOSDAttr chnOSDAttr;
	IMPISPOSDBlockAttr pic;
} IMPISPOSDSingleAttr;

typedef struct {
	IMPISPOSDType type;
	union {
		IMPISPOSDSingleAttr stsinglepicAttr;
	};
} IMPIspOsdAttrAsm;

typedef struct {
	void *pData;
} picData;

typedef union {
	void *bitmapData;
	picData picData;
} IMPOSDRgnAttrData;

typedef struct {
	IMPISPDrawBlockAttr stDrawAttr;
	IMPISPOSDBlockAttr stpicAttr;
	IMPISPMaskBlockAttr stCoverAttr;
} IMPOSDIspDraw;

typedef struct {
	IMPOsdRgnType type;
	IMPRect rect;
	IMPLine line;
	IMPPixelFormat fmt;
	IMPOSDRgnAttrData data;
	IMPOSDIspDraw osdispdraw;
} IMPOSDRgnAttr;

typedef struct {
	IMPOSDRgnAttr rAttr[NR_MAX_OSD_REGION];
} IMPOsdGroup;

typedef struct {
	IMPOsdGroup group[NR_MAX_OSD_GROUPS];
} IMPOsd;



/* --------------------------- ISP 内部布局 --------------------------- */

#define ISP_OSD_ENABLE_TIMESTAMP 1
#define ISP_OSD_HANDLE_PIC_BASE 0
#define ISP_OSD_HANDLE_TIMESTAMP (ISP_OSD_HANDLE_PIC_BASE + ISP_OSD_PIC_NUM)
#define ISP_OSD_HANDLE_NUM (ISP_OSD_PIC_NUM + ISP_OSD_ENABLE_TIMESTAMP)

/* --------------------------- IPU 内部布局 --------------------------- */

/* IPU 最多 4 个图层，0 号固定给时间戳，图片从 1 号开始；图层号直接当区域下标 */
#define IPU_OSD_MAX_LAYER_NUM 4
#define IPU_OSD_LAYER_TIMESTAMP 0
#define IPU_OSD_LAYER_PIC_BASE 1

/* ---------------------------- ISP 窄接口 ---------------------------- */

/* 建资源：清节点池，初始化 handle 表。不申请硬件资源 */
int  IMP_FastISPOSD_Init(void);

/* 逐 sensor 建 OSD 节点，所有 sensor 拿到同一组 handle */
int  IMP_FastISPOSD_RgnCreate(void);

/* 各图元下发：线框/遮罩对所有 sensor 生效，图片逐 sensor 调用 */
int  IMP_FastISPOSD_SetLine(const ISP_OSD_LineConfig *cfg);
int  IMP_FastISPOSD_SetCover(const ISP_OSD_CoverConfig *cfg);
int  IMP_FastISPOSD_SetPic(int index, int sensor, int left, int top,
		const ISP_OSD_PicConfig *cfg);
int  IMP_FastISPOSD_SetTime(const ISP_OSD_TimeConfig *cfg);

/* 时间戳每秒渲染一次后调用，把渲染好的缓冲下发到 firmware */
int  IMP_FastISPOSD_UpdateTime(const uint32_t *data);

/* 关闭所有 ISP 图元 */
int  IMP_FastISPOSD_Clear(void);

/* 释放节点和内核 buffer，幂等 */
void IMP_FastISPOSD_Exit(void);

/* ---------------------------- IPU 窄接口 ---------------------------- */

/* 建资源：申请 IPU OSD 内存并做 HAL 初始化 */
int  IMP_FastIPUOSD_Init(void);

/* 各图层建立：位置由 sample 换算成绝对坐标后传入 */
int  IMP_FastIPUOSD_SetTime(int sensor, int x, int y,
		const IPU_OSD_TimeConfig *cfg);
int  IMP_FastIPUOSD_SetPic(int index, int sensor, int x, int y,
		const IPU_OSD_PicConfig *cfg);

/* 帧路径：把已登记图层贴到当前背景帧上；图层按 group(= sensor) 组织，与通道无关 */
int  IMP_FastIPUOSD_SetFrame(unsigned int sensor, unsigned int bg_paddr,
		unsigned int bg_width, unsigned int bg_height,
		unsigned int offset_x, unsigned int offset_y);

/* 关闭所有 IPU 图层 */
int  IMP_FastIPUOSD_Clear(void);

/* 释放图层和 IPU 资源，幂等 */
void IMP_FastIPUOSD_Exit(void);

#endif /* __FAST_IMP_OSD_H__ */