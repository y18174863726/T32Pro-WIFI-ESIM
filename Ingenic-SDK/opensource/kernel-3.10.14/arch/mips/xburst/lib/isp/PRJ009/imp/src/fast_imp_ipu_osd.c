#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/string.h>

#include "fast_imp_osd.h"
#include "fast_imp_core.h"
#include "fast_start_params.h"
#include "ingenic_ipu_hal.h"

/*
 * IPU OSD 的硬件侧实现：图层区域表、像素格式转换、物理地址组织和 IPU HAL 调用。
 *
 * 图层的位置由 sample/common 换算成绝对坐标后传入（锚点策略在 sample 侧），
 * 本文件只负责落到 IPU 硬件参数上。运行时状态全部是本文件内 static。
 */

/* 每个 group（= sensor）一组图层区域，下标就是图层号 */
static IMPOsd g_osd_group;

static int g_ipuosd_inited;

/* --------------------------- 参数适配 --------------------------- */

static unsigned int ipuosd_to_hal_fmt(IMPPixelFormat app_fmt)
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
		break;
	}

	return hal_fmt;
}

static unsigned int ipuosd_layer_flag(int layer)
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

/*
 * 把一个图层填进 HAL 参数：位置加上背景帧内的偏移，再按背景边界裁掉超出部分。
 * 完全落在背景外或尺寸非法时返回错误，调用者跳过该层。
 */
static int ipuosd_fill_layer(struct ipu_osd_param *osdp, int layer,
		IMPOSDRgnAttr *attr, unsigned int offset_x, unsigned int offset_y)
{
	int pos_x = attr->rect.p0.x + offset_x;
	int pos_y = attr->rect.p0.y + offset_y;
	int src_w = attr->rect.p1.x - attr->rect.p0.x + 1;
	int src_h = attr->rect.p1.y - attr->rect.p0.y + 1;

	if (pos_x < 0 || pos_y < 0 || src_w <= 0 || src_h <= 0)
		return -EINVAL;
	if (pos_x >= osdp->bg_w || pos_y >= osdp->bg_h)
		return -EINVAL;
	if (pos_x + src_w > osdp->bg_w)
		src_w = osdp->bg_w - pos_x;
	if (pos_y + src_h > osdp->bg_h)
		src_h = osdp->bg_h - pos_y;

	osdp->osd_flags |= ipuosd_layer_flag(layer);
	osdp->ch[layer].osd_chx_fmt = ipuosd_to_hal_fmt(attr->fmt);
	osdp->ch[layer].osd_chx_alpha = 0xff;
	osdp->ch[layer].osd_chx_pos_x = pos_x;
	osdp->ch[layer].osd_chx_pos_y = pos_y;
	osdp->ch[layer].osd_chx_src_w = src_w;
	osdp->ch[layer].osd_chx_src_h = src_h;
	osdp->ch[layer].osd_chx_buf = (unsigned int)attr->data.picData.pData;
	if (osdp->ch[layer].osd_chx_fmt == HAL_PIXEL_FORMAT_2BIT) {
		osdp->ch[layer].osd_chx_2bit_mask = 0x0;
		osdp->ch[layer].osd_chx_2bit_bit0_fmt = 0x7F00FF00;
		osdp->ch[layer].osd_chx_2bit_bit1_fmt = 0x7FFF0000;
	}

	return 0;
}

/* --------------------------- 图层登记 --------------------------- */

/*
 * 把 sample 传进来的绝对坐标、尺寸、格式和缓冲登记成图层区域。
 * data 为 NULL 表示关闭该图层：区域清空，尺寸不参与校验，下发时自然被跳过。
 */
static int ipuosd_register_layer(int layer, int sensor, int x, int y,
		int width, int height, IMPPixelFormat fmt, void *data)
{
	IMPOSDRgnAttr attr;

	if (layer < 0 || layer >= IPU_OSD_MAX_LAYER_NUM || layer >= NR_MAX_OSD_REGION)
		return -EINVAL;
	if (sensor < 0 || sensor >= NR_MAX_OSD_GROUPS)
		return -EINVAL;

	memset(&attr, 0, sizeof(attr));
	if (data) {
		if (width <= 0 || height <= 0)
			return -EINVAL;

		attr.type = OSD_REG_PIC;
		attr.rect.p0.x = x;
		attr.rect.p0.y = y;
		attr.rect.p1.x = x + width - 1;
		attr.rect.p1.y = y + height - 1;
		attr.fmt = fmt;
		attr.data.picData.pData = data;
	}

	memcpy(&g_osd_group.group[sensor].rAttr[layer], &attr, sizeof(attr));

	return 0;
}

int IMP_FastIPUOSD_SetTime(int sensor, int x, int y, const IPU_OSD_TimeConfig *cfg)
{
	if (!cfg)
		return -EINVAL;

	return ipuosd_register_layer(IPU_OSD_LAYER_TIMESTAMP, sensor, x, y,
			cfg->width, cfg->height, cfg->fmt,
			cfg->enable ? cfg->data : NULL);
}

int IMP_FastIPUOSD_SetPic(int index, int sensor, int x, int y,
		const IPU_OSD_PicConfig *cfg)
{
	int layer;

	if (!cfg)
		return -EINVAL;
	if (index < 0 || index >= IPU_OSD_PIC_NUM)
		return -EINVAL;

	layer = IPU_OSD_LAYER_PIC_BASE + index;
	if (layer >= IPU_OSD_MAX_LAYER_NUM)
		return -EINVAL;

	return ipuosd_register_layer(layer, sensor, x, y, cfg->width, cfg->height,
			cfg->fmt, cfg->enable ? cfg->data : NULL);
}

/* ------------------------------ 对外接口 ------------------------------ */

int IMP_FastIPUOSD_Init(void)
{
	unsigned int mem_size = OSD_MMAP_SIZES;
	unsigned int paddr;
	int ret;

	memset(&g_osd_group, 0, sizeof(g_osd_group));

	paddr = IMP_Alloc_direct("osd", &mem_size, ALLOC_DIRECTION_DOWN);
	if (paddr == 0 || mem_size == 0) {
		printk(KERN_ERR "create ipuosd memory failed\n");
		return -ENOMEM;
	}

	ret = ipu_osd_init(paddr);
	if (ret < 0) {
		printk(KERN_ERR "ipu_osd_init failed ret=%d\n", ret);
		return ret;
	}

	g_ipuosd_inited = 1;

	return 0;
}

int IMP_FastIPUOSD_SetFrame(unsigned int sensor, unsigned int bg_paddr,
		unsigned int bg_width, unsigned int bg_height,
		unsigned int offset_x, unsigned int offset_y)
{
	struct ipu_osd_param osdp;
	int layer;
	int ret;

	if (!g_ipuosd_inited)
		return 0;
	if (sensor >= NR_MAX_OSD_GROUPS)
		return -EINVAL;
	if (bg_width == 0 || bg_height == 0)
		return -EINVAL;

	memset(&osdp, 0, sizeof(osdp));
	osdp.bg_w = bg_width;
	osdp.bg_h = bg_height;
	osdp.bg_fmt = HAL_PIXEL_FORMAT_NV12;
	osdp.bg_buf = bg_paddr;
	osdp.osd_mask_para = 0xffff8080;

	for (layer = 0; layer < IPU_OSD_MAX_LAYER_NUM; layer++) {
		IMPOSDRgnAttr *attr = &g_osd_group.group[sensor].rAttr[layer];

		/* data 为 NULL 说明这层没被 sample 登记，跳过 */
		if (!attr->data.picData.pData)
			continue;
		if (ipuosd_fill_layer(&osdp, layer, attr, offset_x, offset_y) < 0)
			continue;
	}

	/* 没有任何图层贴上去（未启用或全被裁掉），不必占着 IPU 空跑一遍 */
	if (osdp.osd_flags == 0)
		return 0;

	ret = ipu_osd(&osdp);
	if (ret) {
		printk("ipu_osd error ret = %d\n", ret);
		return ret;
	}

	return 0;
}

int IMP_FastIPUOSD_Clear(void)
{
	memset(&g_osd_group, 0, sizeof(g_osd_group));

	return 0;
}

void IMP_FastIPUOSD_Exit(void)
{
	memset(&g_osd_group, 0, sizeof(g_osd_group));

	if (g_ipuosd_inited) {
		ipu_deinit();
		g_ipuosd_inited = 0;
	}
}
