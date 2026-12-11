/*
 * Ingenic IMP OSD OSDStringShow
 *
 * Copyright (C) 2016 Ingenic Semiconductor Co.,Ltd
 * Author: Enzo <zhi.han@ingenic.com>
 */

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <sys/ioctl.h>
#include <imp/imp_log.h>

#include "OSDStringShow.hh"
#include "bgramapinfo.h"
#define TAG "OSDStringShow"

#define SUPPORT_COLOR_REVERSE
/* bgramapinfo.h stores the glyphs as 32-bit BGRA pixels. */
#define SUPPORTRGB888

static bool __jz_ipuosd_is_main_group(int group)
{
	return group == 0 || group == 3 || group == 6 || group == 9;
}

static int __jz_ipuosd_glyph_index(char ch)
{
	if (ch >= '0' && ch <= '9')
		return ch - '0';
	if (ch == '-')
		return 10;
	if (ch == ' ')
		return 11;
	if (ch == ':')
		return 12;
	if (ch == '.')
		return 13;
	if (ch >= 'A' && ch <= 'Z')
		return 14 + (ch - 'A');
	if (ch >= 'a' && ch <= 'z')
		return 40 + (ch - 'a');
	return -1;
}

OSDStringShow::OSDStringShow(int grpN, int x, int y, int fontnum,
	int frameWidth, int frameHeight, int gAlphaEn, int fgAlhpa, int layer)
{
	grpNum = grpN;
	maxChars = 55;
	rgnHandler = INVHANDLE;
	if (__jz_ipuosd_is_main_group(grpNum)) {
		fontWidth = gBgramapWidthMax;
		fontHeight = gBgramapHight;
		gBgradata = gBgramap;
	} else {
		fontWidth = gBgramapWidthMax_sec;
		fontHeight = gBgramapHight_sec;
		gBgradata = gBgramap_sec;
	}
	if (fontnum < 1)
		fontnum = 1;
	if (fontnum > maxChars)
		fontnum = maxChars;
	if (frameWidth > x) {
		int widthChars = (frameWidth - x) / fontWidth;
		if (widthChars < 1)
			widthChars = 1;
		if (fontnum > widthChars)
			fontnum = widthChars;
	}
	fontNum = fontnum;
	if (frameHeight > 0 && y + fontHeight > frameHeight)
		y = frameHeight - fontHeight;
	if (y < 0)
		y = 0;

	memset(&rAttr, 0, sizeof(IMPOSDRgnAttr));
	rAttr.type = OSD_REG_PIC;
	rAttr.rect.p0.x = x;
	rAttr.rect.p0.y = y;
	rAttr.rect.p1.x = rAttr.rect.p0.x + fontNum * fontWidth -1;
	rAttr.rect.p1.y = rAttr.rect.p0.y + fontHeight -1;
#ifdef SUPPORT_COLOR_REVERSE
	rAttr.fontData.invertColorSwitch = 1;
	rAttr.fontData.luminance = 220; 
	rAttr.fontData.data.fontWidth = fontWidth;
	rAttr.fontData.data.fontHeight = fontHeight;
	rAttr.fontData.length = 19;
	rAttr.fontData.istimestamp = 1;
#endif

#ifdef SUPPORTRGB888
	rAttr.fmt = PIX_FMT_BGRA;
	pixelsize = 4;
#else
	rAttr.fmt = PIX_FMT_BGR555LE;
	pixelsize = 2;
#endif
	rAttr.data.picData.pData = NULL;
	memset(&grAttr, 0, sizeof(IMPOSDGrpRgnAttr));
	grAttr.gAlphaEn = gAlphaEn;
	grAttr.fgAlhpa = fgAlhpa;
	grAttr.layer = layer;
	grAttr.show = 1;
}

int OSDStringShow::OSDSetRgnParam()
{
	int ret;
	if (rgnHandler != INVHANDLE)
		return 0;
	IMPRgnHandle rgnhandler;
	rgnhandler = IMP_OSD_CreateRgn(NULL);
	if (rgnhandler == INVHANDLE) {
		IMP_LOG_ERR(TAG, "IMP_OSD_CreateRgn OSDStringShow error !\n");
		return -1;
	}
	rgnHandler = rgnhandler;

	ret = IMP_OSD_RegisterRgn(rgnHandler, grpNum, NULL);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_OSD_RegisterRgn OSDStringShow error !\n");
		IMP_OSD_DestroyRgn(rgnHandler);
		rgnHandler = INVHANDLE;
		return -1;
	}
	ret = IMP_OSD_SetRgnAttr(rgnHandler, &rAttr);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_OSD_SetRgnAttr OSDStringShow error !\n");
		IMP_OSD_UnRegisterRgn(rgnHandler, grpNum);
		IMP_OSD_DestroyRgn(rgnHandler);
		rgnHandler = INVHANDLE;
		return -1;
	}
	if (IMP_OSD_SetGrpRgnAttr(rgnHandler, grpNum, &grAttr)) {
		IMP_LOG_ERR(TAG, "IMP_OSD_SetGrpRgnAttr OSDStringShow error !\n");
		IMP_OSD_UnRegisterRgn(rgnHandler, grpNum);
		IMP_OSD_DestroyRgn(rgnHandler);
		rgnHandler = INVHANDLE;
		return -1;
	}

	if (IMP_OSD_ShowRgn(rgnHandler, grpNum, 1) != 0) {
		IMP_LOG_ERR(TAG, "IMP_OSD_ShowRgn() OSDStringShow error\n");
		IMP_OSD_UnRegisterRgn(rgnHandler, grpNum);
		IMP_OSD_DestroyRgn(rgnHandler);
		rgnHandler = INVHANDLE;
		return -1;
	}
	return 0;
}

int OSDStringShow::StringWrite(const char *DataStr)
{
	int len;
	int i = 0, j = 0;
	int penpos_t = 0;
	int fontadv = 0;
	void *dataData = NULL;
	int length = 0;
	int draw_len = 0;
	int max_chars = 0;
	char normalized[56];
	if (DataStr == NULL || rgnHandler == INVHANDLE)
		return -1;
	strncpy(normalized, DataStr, sizeof(normalized) - 1);
	normalized[sizeof(normalized) - 1] = '\0';
	DataStr = normalized;
	len = strlen(DataStr);
	/* The allocation must match rAttr.rect, which is always fontNum wide.
	 * Limit only the number of glyphs copied into that fixed-size region. */
	length = fontNum;
	max_chars = maxChars;
	if (length <= 0)
		return -1;
	draw_len = len < length ? len : length;
	if (draw_len > max_chars)
		draw_len = max_chars;
	void *data = valloc(length * fontWidth * fontHeight * pixelsize);
	if (data == NULL) {
		IMP_LOG_ERR(TAG, "valloc StringWrite data error\n");
		return -1;
	}
	memset(data, 0, length * fontWidth * fontHeight * pixelsize);
	IMPOSDRgnAttrData rAttrData;
	memset(&rAttrData, 0, sizeof(rAttrData));
	for (i = 0; i < draw_len; i++) {
		int glyph_index = __jz_ipuosd_glyph_index(DataStr[i]);
		if (glyph_index < 0)
			continue;
		dataData = (void *)gBgradata[glyph_index].pdata;
		fontadv = gBgradata[glyph_index].width;
		penpos_t += fontadv;
		for (j = 0; j < fontHeight; j++) {
#ifdef SUPPORTRGB888
				memcpy((void *)((uint32_t *)data + j*length*fontWidth + penpos_t - fontadv),
					(void *)((uint32_t *)dataData + j*fontadv), fontadv*pixelsize);
#else
				memcpy((void *)((uint16_t *)data + j*length*fontWidth + penpos_t - fontadv),
					(void *)((uint16_t *)dataData + j*fontadv), fontadv*pixelsize);
#endif
		}
	}
	rAttrData.picData.pData = data;
	if (IMP_OSD_UpdateRgnAttrData(rgnHandler, &rAttrData) < 0) {
		IMP_LOG_ERR(TAG, "IMP_OSD_UpdateRgnAttrData failed\n");
		free(data);
		return -1;
	}
	free(data);
	return 0;
}

OSDStringShow::~OSDStringShow()
{
	if (rgnHandler == INVHANDLE)
		return;
	if (IMP_OSD_ShowRgn(rgnHandler, grpNum, 0) < 0) {
		printf("IMP_OSD_ShowRgn close OSDStringShow error\n");
	}
	if (IMP_OSD_UnRegisterRgn(rgnHandler, grpNum) < 0) {
		printf("IMP_OSD_UnRegisterRgn OSDStringShow error\n");
	}
	IMP_OSD_DestroyRgn(rgnHandler);
	rgnHandler = INVHANDLE;
}
