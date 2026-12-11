#ifndef _OSD_H
#define _OSD_H
#include "../osd/ingenic_ipu_hal.h"
#include "../osd/imp_osd.h"

/* Customer config: set count to 0 to disable that ISP OSD module. */
#define ISP_OSD_ENABLE_TIMESTAMP	1
#define ISP_OSD_PIC_NUM			2
#define ISP_OSD_LINE_NUM		1
#define ISP_OSD_COVER_NUM		1

#define ISP_OSD_HANDLE_PIC_BASE	0
#define ISP_OSD_HANDLE_TIMESTAMP	(ISP_OSD_HANDLE_PIC_BASE + ISP_OSD_PIC_NUM)
#define ISP_OSD_HANDLE_NUM		(ISP_OSD_PIC_NUM + ISP_OSD_ENABLE_TIMESTAMP)

#define IPU_OSD_ENABLE_TIMESTAMP	1
#define IPU_OSD_PIC_NUM			1
#define IPU_OSD_LAYER_NUM		(IPU_OSD_PIC_NUM + IPU_OSD_ENABLE_TIMESTAMP)
#define IPU_OSD_MAX_LAYER_NUM		4

#define IPU_OSD_HANDLE_TIMESTAMP	0
#define IPU_OSD_HANDLE_PIC_BASE		IPU_OSD_ENABLE_TIMESTAMP
#define IPU_OSD_HANDLE_NUM		IPU_OSD_LAYER_NUM

typedef enum {
	TX_ISP_IPU_OSD_MODE,
    TX_ISP_ISP_OSD_MODE,
    TX_ISP_BUTT_MODE,
} TX_ISP_OSD_MODE;

typedef struct {
	int enable;
	int left;
	int top;
	int width;
	int height;
	int stride;
	int group;
	void *data;
} ISP_OSD_PicConfig;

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

typedef struct {
	int enable;
	int left;
	int top;
	int width;
	int height;
	int stride;
	int group;
} ISP_OSD_TimeConfig;

typedef struct {
	int enable;
	int left;
	int top;
	int width;
	int height;
	IMPPixelFormat fmt;
	void *data;
} IPU_OSD_PicConfig;

typedef struct {
	int enable;
	int left;
	int top;
	int width;
	int height;
	IMPPixelFormat fmt;
} IPU_OSD_TimeConfig;

 int update_time(void *p);
 int update_thread(void *p);
int OSD_CreateRgn(uint32_t *timeStampData_ipu, int type);
#endif
