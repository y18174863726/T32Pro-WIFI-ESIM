#include <linux/vmalloc.h>
#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/err.h>
//#include <linux/hrtimer.h>
#include <linux/ktime.h>
#include<linux/string.h>

#include "include/osd/imp_osd.h"
#include "include/osd/ingenic_ipu_hal.h"
#include "include/osd/logodata_100x100_bgra.h"
#include "include/user/osd.h"

static IMPOsd g_osd_group;
extern IMP_Sample_OsdParam ipuosdparam;
//extern uint8_t logodata_100x100_bgra[40000];

static unsigned int application_to_hal_fmt(IMPPixelFormat app_fmt);

#if IPU_OSD_PIC_NUM > 0
static IPU_OSD_PicConfig g_ipu_osd_pics[IPU_OSD_PIC_NUM] = {
	{
		.enable = 1,
		.left = 50,
		.top = 50,
		.width = 100,
		.height = 100,
		.fmt = PIX_FMT_BGRA,
		.data = logodata_100x100_bgra,
	},
};
#endif

static IPU_OSD_TimeConfig g_ipu_osd_time = {
	.enable = IPU_OSD_ENABLE_TIMESTAMP,
	.left = 300,
	.top = 50,
	.width = OSD_LETTER_NUM * OSD_REGION_WIDTH,
	.height = OSD_REGION_HEIGHT,
#ifdef SUPPORT_RGB555LE
	.fmt = PIX_FMT_RGB555LE,
#else
	.fmt = PIX_FMT_BGRA,
#endif
};

static unsigned int ipu_osd_layer_flag(int layer)
{
	switch (layer) {
	case 0:
		return IPU_OSD_FLAGS_OSD0;
	case 1:
		return IPU_OSD_FLAGS_OSD1;
	case 2:
		return IPU_OSD_FLAGS_OSD2;
	case 3:
		return IPU_OSD_FLAGS_OSD3;
	default:
		return 0;
	}
}

static int ipu_osd_fill_layer(struct ipu_osd_param *osdp, int layer,
			      IMPOSDRgnAttr *attr, unsigned int offset_x,
			      unsigned int offset_y)
{
	int pos_x = attr->rect.p0.x + offset_x;
	int pos_y = attr->rect.p0.y + offset_y;
	int src_w = attr->rect.p1.x - attr->rect.p0.x + 1;
	int src_h = attr->rect.p1.y - attr->rect.p0.y + 1;

	if (pos_x < 0 || pos_y < 0 || src_w <= 0 || src_h <= 0)
		return -1;
	if (pos_x >= osdp->bg_w || pos_y >= osdp->bg_h)
		return -1;
	if (pos_x + src_w > osdp->bg_w)
		src_w = osdp->bg_w - pos_x;
	if (pos_y + src_h > osdp->bg_h)
		src_h = osdp->bg_h - pos_y;

	osdp->osd_flags |= ipu_osd_layer_flag(layer);
	osdp->ch[layer].osd_chx_fmt = application_to_hal_fmt(attr->fmt);
	osdp->ch[layer].osd_chx_alpha = 0xff;
	osdp->ch[layer].osd_chx_pos_x = pos_x;
	osdp->ch[layer].osd_chx_pos_y = pos_y;
	osdp->ch[layer].osd_chx_src_w = src_w;
	osdp->ch[layer].osd_chx_src_h = src_h;
	osdp->ch[layer].osd_chx_buf = (unsigned int)attr->data.picData.pData;
	if (HAL_PIXEL_FORMAT_2BIT == osdp->ch[layer].osd_chx_fmt) {
		osdp->ch[layer].osd_chx_2bit_mask = 0x0;
		osdp->ch[layer].osd_chx_2bit_bit0_fmt = 0x7F00FF00;
		osdp->ch[layer].osd_chx_2bit_bit1_fmt = 0x7FFF0000;
	}

	return 0;
}
#if 0
#define SECONDS_IN_MINUTE 60
#define SECONDS_IN_HOUR 3600
#define SECONDS_IN_DAY 86400
#define DAYS_IN_COMMON_YEAR 365
#define DAYS_IN_LEAP_YEAR 366
#define MONTHS_IN_YEAR 12
#endif

int osd_thread_create(IMP_Sample_OsdParam *ipuosdparam)
{
	int err;
	struct task_struct *osd_task;
	ipuosdparam->osd_task = kthread_run(update_thread, ipuosdparam, "ipu_osd_update");
	osd_task = ipuosdparam->osd_task;
	if(IS_ERR(osd_task)){
		printk("Unable to start kernel thread. ");
		err = PTR_ERR(osd_task);
		osd_task = NULL;
		return err;
	}

	return 0;
}

static unsigned int application_to_hal_fmt(IMPPixelFormat app_fmt)
{
	unsigned int hal_fmt = HAL_PIXEL_FORMAT_BGRA_8888;
	switch (app_fmt) {
		case PIX_FMT_BGRA:
			hal_fmt = HAL_PIXEL_FORMAT_BGRA_8888;
			break;
		case PIX_FMT_RGBA:
			hal_fmt = HAL_PIXEL_FORMAT_RGBA_8888;
			break;
		case PIX_FMT_ABGR:
			hal_fmt = HAL_PIXEL_FORMAT_ABGR_8888;
			break;
		case PIX_FMT_ARGB:
			hal_fmt = HAL_PIXEL_FORMAT_ARGB_8888;
			break;
		case PIX_FMT_BGR555LE:
			hal_fmt = HAL_PIXEL_FORMAT_BGRA_5551;
			break;
		case PIX_FMT_RGB555LE:
			hal_fmt = HAL_PIXEL_FORMAT_RGBA_5551;
			break;
		case PIX_FMT_NV12:
			hal_fmt = HAL_PIXEL_FORMAT_NV12;
			break;
		case PIX_FMT_NV21:
			hal_fmt = HAL_PIXEL_FORMAT_NV21;
			break;
		case PIX_FMT_YUV420P:
			hal_fmt = HAL_PIXEL_FORMAT_YCbCr_420_P;
			break;
		case PIX_FMT_2BIT:
			hal_fmt = HAL_PIXEL_FORMAT_2BIT;
			break;
		default:
			hal_fmt = HAL_PIXEL_FORMAT_BGRA_8888;
			break;
	}
	return hal_fmt;
}


int ipu_osd_set_offset(int grpNum, int chnNum, unsigned int ipu_bg_paddr,
		       unsigned int bg_width, unsigned int bg_height,
		       unsigned int osd_offset_x, unsigned int osd_offset_y)
{
	int ret = 0;
	int i = 0;
	struct ipu_osd_param osdp;
	IMPOSDRgnAttr *rAttr = NULL;

	memset(&osdp, 0, sizeof(osdp));
	// Prepare background.
	osdp.bg_w = bg_width;
	osdp.bg_h = bg_height;
	osdp.bg_fmt =  HAL_PIXEL_FORMAT_NV12;
	osdp.bg_buf = ipu_bg_paddr;
	osdp.osd_mask_para = 0xffff8080;

	if (!ipuosdparam.phandles) {
		printk("ipuosd phandles is null\n");
		return -1;
	}
	if (grpNum < 0) {
		printk("ipuosd invalid group:%d chn:%d\n", grpNum, chnNum);
		return -1;
	}

	for (i = 0; i < IPU_OSD_HANDLE_NUM && i < IPU_OSD_MAX_LAYER_NUM; i++) {
		rAttr = &g_osd_group.group[grpNum].rAttr[ipuosdparam.phandles[i]];
		if (!rAttr->data.picData.pData)
			continue;
		if (ipu_osd_fill_layer(&osdp, i, rAttr, osd_offset_x, osd_offset_y) < 0)
			continue;
	}

	ret = ipu_osd(&osdp);	// Apply OSD overlay.
	if (ret != 0) {
		printk("ipu_osd error ret = %d\n", ret);
		return -1;
	}
	memset(&osdp, 0, sizeof(struct ipu_osd_param));

	return 0;
}

int ipu_osd_set(int grpNum, int chnNum, unsigned int ipu_bg_paddr,unsigned int bg_width, unsigned int bd_height)
{
	return ipu_osd_set_offset(grpNum, chnNum, ipu_bg_paddr, bg_width, bd_height, 0, 0);
}
int *ipu_osd_create_rgn(int grpNum, uint32_t *timeStampData_ipu)
{
	IMPRgnHandle *prHander = NULL;
	int handle = 0;
	int i = 0;
	IMPOSDRgnAttr rAttr;

	if (IPU_OSD_HANDLE_NUM <= 0 || IPU_OSD_HANDLE_NUM > IPU_OSD_MAX_LAYER_NUM) {
		printk("ipu osd config invalid, handles:%d max:%d\n",
		       IPU_OSD_HANDLE_NUM, IPU_OSD_MAX_LAYER_NUM);
		return NULL;
	}

	prHander = kmalloc(IPU_OSD_HANDLE_NUM * sizeof(IMPRgnHandle), GFP_KERNEL);
	if (!prHander)
		return NULL;

#if IPU_OSD_ENABLE_TIMESTAMP
	if (g_ipu_osd_time.enable) {
		memset(&rAttr, 0, sizeof(IMPOSDRgnAttr));
		rAttr.type = OSD_REG_PIC;
		rAttr.rect.p0.x = g_ipu_osd_time.left;
		rAttr.rect.p0.y = g_ipu_osd_time.top;
		rAttr.rect.p1.x = rAttr.rect.p0.x + g_ipu_osd_time.width - 1;
		rAttr.rect.p1.y = rAttr.rect.p0.y + g_ipu_osd_time.height - 1;
		rAttr.fmt = g_ipu_osd_time.fmt;
		rAttr.data.picData.pData = timeStampData_ipu;

		prHander[IPU_OSD_HANDLE_TIMESTAMP] = handle;
		memcpy(&g_osd_group.group[grpNum].rAttr[handle], &rAttr, sizeof(IMPOSDRgnAttr));
		handle++;
	}
#endif

#if IPU_OSD_PIC_NUM > 0
	for (i = 0; i < IPU_OSD_PIC_NUM; i++) {
		IPU_OSD_PicConfig *cfg = &g_ipu_osd_pics[i];

		if (!cfg->enable)
			continue;

		memset(&rAttr, 0, sizeof(IMPOSDRgnAttr));
		rAttr.type = OSD_REG_PIC;
		rAttr.rect.p0.x = cfg->left;
		rAttr.rect.p0.y = cfg->top;
		rAttr.rect.p1.x = rAttr.rect.p0.x + cfg->width - 1;
		rAttr.rect.p1.y = rAttr.rect.p0.y + cfg->height - 1;
		rAttr.fmt = cfg->fmt;
		rAttr.data.picData.pData = cfg->data;

		prHander[IPU_OSD_HANDLE_PIC_BASE + i] = handle;
		memcpy(&g_osd_group.group[grpNum].rAttr[handle], &rAttr, sizeof(IMPOSDRgnAttr));
		handle++;
	}
#endif

	return prHander;
}

void ipu_osd_destroy_rgn(void)
{
	memset(&g_osd_group, 0, sizeof(g_osd_group));
}
