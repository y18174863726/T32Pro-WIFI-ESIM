/*
 * Ingenic OSD OSDStringShow.hh
 *
 * Copyright (C) 2016 Ingenic Semiconductor Co.,Ltd
 * Author: Enzo <zhi.han@ingenic.com>
 */

#ifndef __OSDSTRINGSHOW_HH__
#define __OSDSTRINGSHOW_HH__

using namespace std;

#include <pthread.h>
#include <MediaSink.hh>
#include <semaphore.h>
#include <imp/imp_osd.h>
#include <imp/imp_encoder.h>


#include "bgramapinfo_decl.h"

class OSDStringShow {
	public:
		int grpNum;
		int pixelsize;
		int fontNum;
		int fontWidth;
		int fontHeight;
		int maxChars;
		IMPRgnHandle rgnHandler;
	private:
		bitmapinfo_t_2 *gBgradata;
//		IMPRgnHandle rgnHandler;
		IMPOSDRgnAttr rAttr;
		IMPOSDGrpRgnAttr grAttr;
public:
	 /**
	  * if use to timestamp the value of fontnum is equal to 9 or 20,
	  * 9 represent hh:mm:ss and 20 represent yyyy-mm-dd hh:mm:ss;
	  * if use to other string the value of fontnum is equal to strlen(str)+1
	  */
		OSDStringShow(int grpN, int x, int y, int fontnum, int frameWidth, int frameHeight,
			int gAlphaEn, int fgAlhpa, int layer);

		~OSDStringShow();
		OSDStringShow(const OSDStringShow&) = delete;
		OSDStringShow& operator=(const OSDStringShow&) = delete;
		int OSDSetRgnParam();
		int StringWrite(const char *Datastr);
};

#endif
