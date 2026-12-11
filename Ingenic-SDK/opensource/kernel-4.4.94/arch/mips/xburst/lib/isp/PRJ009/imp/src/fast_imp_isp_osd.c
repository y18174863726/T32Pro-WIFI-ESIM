#include <linux/errno.h>
#include <linux/err.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/mm.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#include "fast_imp_osd.h"
#include "fast_imp_core.h"
#include "fast_imp_ioctl.h"
#include "fast_start_params.h"

/* ------------------------------ 节点管理 ------------------------------ */

typedef struct {
	int sensorNum;
	int rAttrIndex;
	IMPIspOsdRngStat status;
	int fw_on;
	IMPIspOsdAttrAsm stIspOsdAsm;
} IMPISPOSDNode;

typedef struct {
	IMPISPOSDNode IspOsdNode[MAXISPOSDPIC];
} IMPISPOSDChn;

typedef struct {
	IMPISPOSDChn IspOsdChn[MAXSUPCHNMUN];
} IMPISPOSD;

static IMPISPOSD g_isp_osd;

/* 各 sensor 建出的节点下标相同，因此只存一组 */
static IMPRgnHandle g_isposd_handles[ISP_OSD_HANDLE_NUM];
static void *g_isposd_zombie[MAXSUPCHNMUN * MAXISPOSDPIC];
static unsigned int g_isposd_zombie_num;

static void isposd_zombie_add(void *buf)
{
	if (g_isposd_zombie_num >= ARRAY_SIZE(g_isposd_zombie)) {
		printk(KERN_ERR "[%s] zombie list full, drop %p\n", __func__, buf);
		return;
	}
	g_isposd_zombie[g_isposd_zombie_num++] = buf;
}

/* 时间戳的位置尺寸由 sample 下发一次，之后每秒复用 */
static ISP_OSD_TimeConfig g_isposd_time;
static int g_isposd_time_valid;

/* --------------------------- ISP 下发接口 --------------------------- */

/* 所有 ISP 调优属性走同一个 ioctl，只有 CID 不同；失败时按 CID 打日志 */
static int32_t isposd_set_tuning(IMPVI_NUM num, unsigned int cid, void *attr)
{
	mm_segment_t old_fs;
	int32_t ret;

	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = isp_core_tunning_unlocked_ioctl_fast(num, TX_ISP_PRIVATE_IOCTL_SET,
			cid, (unsigned long)attr);
	set_fs(old_fs);

	if (ret)
		printk(KERN_ERR "MSG: ioctl [%s] cid 0x%x ret=%d!\n", __func__, cid, ret);

	return ret;
}

static int isposd_set_osd_attr(IMPVI_NUM num, IMPISPOSDAttr *attr)
{
	return isposd_set_tuning(num, IMAGE_TUNING_CID_OSD_ATTR, attr);
}

static int isposd_set_osd_block(IMPVI_NUM num, IMPISPOSDBlockAttr *attr)
{
	return isposd_set_tuning(num, IMAGE_TUNING_CID_OSD_BLOCK_ATTR, attr);
}

/* RGB -> YUV，线框/色块的颜色在 sample 侧是 RGB，硬件要 YUV */
static void isposd_dump_mask(IMP_ISP_COLOR_VALUE *value)
{
	uint8_t tmp[3];
	uint64_t n;

	memcpy(tmp, &(value->argb), sizeof(tmp));

	/* Y = 0.299*R + 0.587*G + 0.114*B */
	n = 299ULL * tmp[0] + 587ULL * tmp[1] + 114ULL * tmp[2];
	do_div(n, 1000);
	value->ayuv.y_value = (uint8_t)n;

	/* U = -0.168736*R - 0.331264*G + 0.500*B + 128 */
	n = 128000000ULL - 168736ULL * tmp[0] - 331264ULL * tmp[1] + 500000ULL * tmp[2];
	do_div(n, 1000000);
	value->ayuv.u_value = (uint8_t)n;

	/* V = 0.500*R - 0.418688*G - 0.081312*B + 128 */
	n = 128000000ULL + 500000ULL * tmp[0] - 418688ULL * tmp[1] - 81312ULL * tmp[2];
	do_div(n, 1000000);
	value->ayuv.v_value = (uint8_t)n;
}

static int32_t isposd_set_draw_block(IMPVI_NUM num, IMPISPDrawBlockAttr *attr)
{
	int enable = 0;
	IMP_ISP_COLOR_VALUE *color = NULL;
	int32_t ret;

	if (!attr)
		return -EINVAL;

	switch (attr->type) {
	case IMP_ISP_DRAW_LINE:
		enable = attr->cfg.line.enable;
		color = &attr->cfg.line.color;
		break;
	case IMP_ISP_DRAW_RANGE:
		enable = attr->cfg.rang.enable;
		color = &attr->cfg.rang.color;
		break;
	case IMP_ISP_DRAW_WIND:
		enable = attr->cfg.wind.enable;
		color = &attr->cfg.wind.color;
		break;
	default:
		break;
	}

	if (enable && attr->color_type == IMPISP_MASK_TYPE_RGB)
		isposd_dump_mask(color);

	ret = isposd_set_tuning(num, IMAGE_TUNING_CID_DRAW_BLOCK_ATTR, attr);
	if (ret)
		printk("MSG: ioctl IMAGE_TUNING_CID_DRAW_ATTR ret=%d!\n", ret);

	return ret;
}

static int32_t isposd_set_mask_block(IMPVI_NUM num, IMPISPMaskBlockAttr *mask)
{
	int32_t ret;

	if (!mask)
		return -EINVAL;

	if (mask->mask_en && mask->mask_type == IMPISP_MASK_TYPE_RGB)
		isposd_dump_mask(&mask->mask_value);

	ret = isposd_set_tuning(num, IMAGE_TUNING_CID_MASK_BLOCK_ATTR, mask);
	if (ret)
		printk("MSG: ioctl IMAGE_TUNING_CID_MASK_BLOCK_ATTR ret=%d!\n", ret);

	return ret;
}

/* 线框和色块是一次性下发的属性，没有节点概念 */
static int isposd_set_rgn_attr(int sensornum, IMPOSDRgnAttr *prAttr)
{
	if (sensornum < 0 || sensornum >= MAXSUPCHNMUN)
		return -EINVAL;
	if (!prAttr)
		return -EINVAL;

	if (prAttr->type == OSD_REG_ISP_LINE_RECT)
		return isposd_set_draw_block((IMPVI_NUM)sensornum,
				&prAttr->osdispdraw.stDrawAttr);
	if (prAttr->type == OSD_REG_ISP_COVER)
		return isposd_set_mask_block((IMPVI_NUM)sensornum,
				&prAttr->osdispdraw.stCoverAttr);

	return -EINVAL;
}

/* ------------------------------ 节点池 ------------------------------ */

static IMPISPOSDNode *isposd_node(int chn, int handle)
{
	if (chn < 0 || chn >= MAXSUPCHNMUN)
		return NULL;
	if (handle < 0 || handle >= MAXISPOSDPIC)
		return NULL;

	return &g_isp_osd.IspOsdChn[chn].IspOsdNode[handle];
}

int IMP_FastISPOSD_Init(void)
{
	int i;
	int j;

	memset(&g_isp_osd, 0, sizeof(g_isp_osd));
	for (i = 0; i < MAXSUPCHNMUN; i++)
		for (j = 0; j < MAXISPOSDPIC; j++)
			g_isp_osd.IspOsdChn[i].IspOsdNode[j].rAttrIndex = j;

	for (j = 0; j < ISP_OSD_HANDLE_NUM; j++)
		g_isposd_handles[j] = -1;

	memset(&g_isposd_time, 0, sizeof(g_isposd_time));
	g_isposd_time_valid = 0;

	return 0;
}

/* 取本通道最低下标的空闲节点；各 sensor 因此拿到同一组 handle */
static int isposd_create_rgn(int chn)
{
	IMPISPOSDNode *node = NULL;
	int i;

	if (chn < 0 || chn >= MAXSUPCHNMUN)
		return -EINVAL;

	for (i = 0; i < MAXISPOSDPIC; i++) {
		if (g_isp_osd.IspOsdChn[chn].IspOsdNode[i].status == IMP_ISP_OSD_RGN_FREE) {
			node = &g_isp_osd.IspOsdChn[chn].IspOsdNode[i];
			break;
		}
	}
	if (!node) {
		printk("chn %d only support %d pic\n", chn, MAXISPOSDPIC);
		return -ENOSPC;
	}

	node->status = IMP_ISP_OSD_RGN_BUSY;
	/* 未下发的节点用 9 当哨兵：任何 handle 都不等于它，因此 ShowRgn 不会误下发 */
	node->stIspOsdAsm.stsinglepicAttr.pic.pinum = 9;

	return node->rAttrIndex;
}

static int isposd_destroy_rgn(int chn, int handle)
{
	IMPISPOSDNode *node = isposd_node(chn, handle);
	IMPISPOSDBlockAttr *pic;

	if (!node)
		return -EINVAL;
	if (node->status == IMP_ISP_OSD_RGN_FREE)
		return 0;

	pic = &node->stIspOsdAsm.stsinglepicAttr.pic;
	if (pic->osd_image) {
		if (node->fw_on) {
			/* 下发过就交给 zombie 列表，不能 free：firmware 可能还在读这块内存 */
			printk(KERN_ERR "[%s] chn%d handle%d may still be in fw, keep %d bytes\n",
					__func__, chn, handle,
					pic->osd_stride * pic->osd_height);
			isposd_zombie_add(pic->osd_image);
		} else {
			kfree(pic->osd_image);
		}
		pic->osd_image = NULL;
	}

	memset(&node->stIspOsdAsm, 0, sizeof(node->stIspOsdAsm));
	node->fw_on = 0;
	node->sensorNum = 0;
	node->status = IMP_ISP_OSD_RGN_FREE;

	return 0;
}

/* 建节点失败时的倒序回收：先收已完成的所有 sensor，再收当前 sensor 已建的部分 */
static void isposd_rollback(int sensor_done, int cur_handle)
{
	int i;
	int j;

	for (i = 0; i < sensor_done; i++)
		for (j = 0; j < ISP_OSD_HANDLE_NUM; j++)
			isposd_destroy_rgn(i, g_isposd_handles[j]);
	for (j = 0; j < cur_handle; j++)
		isposd_destroy_rgn(sensor_done, g_isposd_handles[j]);
}

int IMP_FastISPOSD_RgnCreate(void)
{
	int sensor;
	int j;

	if (sensor_number <= 0 || sensor_number > MAXSUPCHNMUN)
		return -EINVAL;
	if (ISP_OSD_HANDLE_NUM <= 0 || ISP_OSD_HANDLE_NUM > MAXISPOSDPIC)
		return -EINVAL;

	for (sensor = 0; sensor < sensor_number; sensor++) {
		for (j = 0; j < ISP_OSD_HANDLE_NUM; j++) {
			int handle = isposd_create_rgn(sensor);

			if (handle < 0) {
				isposd_rollback(sensor, j);
				return handle;
			}
			if (sensor == 0) {
				g_isposd_handles[j] = handle;
			} else if (g_isposd_handles[j] != handle) {
				/* 这个刚建的节点不在 g_isposd_handles 里，单独销毁 */
				isposd_destroy_rgn(sensor, handle);
				isposd_rollback(sensor, j);
				return -EINVAL;
			}
		}
	}

	return 0;
}

/* --------------------------- 图片节点下发 --------------------------- */

static int isposd_set_rgn_attr_pic(int chn, int handle, IMPIspOsdAttrAsm *pIspOsdAttr)
{
	IMPISPOSDNode *node = isposd_node(chn, handle);
	IMPISPOSDBlockAttr *src;
	IMPIspOsdAttrAsm *ori;
	void *pData = NULL;
	int newrectsize;
	int oldrectsize;

	if (!node || !pIspOsdAttr)
		return -EINVAL;
	if (pIspOsdAttr->type != ISP_OSD_REG_PIC)
		return -EINVAL;
	if (node->status == IMP_ISP_OSD_RGN_FREE)
		return -EINVAL;

	src = &pIspOsdAttr->stsinglepicAttr.pic;
	newrectsize = src->osd_stride * src->osd_height;
	if (newrectsize <= 0)
		return -EINVAL;
	/* 区域必须落在本通道画面内 */
	if (src->osd_top + src->osd_height > frame_channel_height[chn * 3] ||
	    src->osd_left + src->osd_width > frame_channel_width[chn * 3])
		return -EINVAL;

	ori = &node->stIspOsdAsm;
	oldrectsize = ori->stsinglepicAttr.pic.osd_stride * ori->stsinglepicAttr.pic.osd_height;
	if (oldrectsize == 0) {
		pData = kmalloc(newrectsize, GFP_KERNEL);
		if (!pData)
			return -ENOMEM;
	} else if (oldrectsize == newrectsize) {
		pData = ori->stsinglepicAttr.pic.osd_image;
	} else {
		return -EINVAL;
	}

	memcpy(ori, pIspOsdAttr, sizeof(IMPIspOsdAttrAsm));
	if (src->osd_image)
		memcpy(pData, src->osd_image, newrectsize);
	else
		memset(pData, 0, newrectsize);

	ori->stsinglepicAttr.pic.osd_enable = 0;
	ori->stsinglepicAttr.pic.osd_image = pData;

	return 0;
}

/* 用 int 而非 uint16_t：left + width 可能超过 65535，收窄会绕回 */
static int isposd_crossrect(int minx1, int miny1, int maxx1, int maxy1,
		int minx2, int miny2, int maxx2, int maxy2)
{
	int minx = minx1 > minx2 ? minx1 : minx2;
	int miny = miny1 > miny2 ? miny1 : miny2;
	int maxx = maxx1 < maxx2 ? maxx1 : maxx2;
	int maxy = maxy1 < maxy2 ? maxy1 : maxy2;

	return (minx < maxx && miny < maxy) ? 1 : 0;
}

/* 同层(pinum<=3)不同图元重叠时，只保留下标小的那个，其余关掉 */
static void isposd_adjust_pic(int chn)
{
	IMPISPOSDBlockAttr *src;
	IMPISPOSDBlockAttr *dst;
	int i;
	int j;

	for (i = 0; i < MAXISPOSDPIC; i++) {
		src = &g_isp_osd.IspOsdChn[chn].IspOsdNode[i].stIspOsdAsm.stsinglepicAttr.pic;
		if (!src->osd_enable)
			continue;

		for (j = i + 1; j < MAXISPOSDPIC; j++) {
			dst = &g_isp_osd.IspOsdChn[chn].IspOsdNode[j].stIspOsdAsm.stsinglepicAttr.pic;
			if (!dst->osd_enable)
				continue;

			/* pinum <= 3 视为同一层，同层不同 pinum 才互斥；跨层允许叠放 */
			if ((src->pinum <= 3) != (dst->pinum <= 3) || src->pinum == dst->pinum)
				continue;
			if (isposd_crossrect(src->osd_left, src->osd_top,
					src->osd_left + src->osd_width, src->osd_top + src->osd_height,
					dst->osd_left, dst->osd_top,
					dst->osd_left + dst->osd_width, dst->osd_top + dst->osd_height))
				dst->osd_enable = 0;
		}
	}
}

/* 把节点的图片属性真正推到 firmware；osd_image 要先换成物理地址 */
static void isposd_notify(IMPISPOSDNode *node)
{
	void *vaddr;
	void *paddr;
	int ret;

	if (node->rAttrIndex != node->stIspOsdAsm.stsinglepicAttr.pic.pinum)
		return;

	vaddr = node->stIspOsdAsm.stsinglepicAttr.pic.osd_image;
	paddr = (void *)virt_to_phys(vaddr);
	node->stIspOsdAsm.stsinglepicAttr.pic.osd_image = (char *)paddr;

	ret = isposd_set_osd_attr((IMPVI_NUM)node->sensorNum,
			&node->stIspOsdAsm.stsinglepicAttr.chnOSDAttr);
	if (ret < 0)
		goto out;

	ret = isposd_set_osd_block((IMPVI_NUM)node->sensorNum,
			&node->stIspOsdAsm.stsinglepicAttr.pic);

out:
	node->stIspOsdAsm.stsinglepicAttr.pic.osd_image = vaddr;
	/*enable=0 时不能清firmware 撤下图元有延迟 */
	if (ret < 0 || node->stIspOsdAsm.stsinglepicAttr.pic.osd_enable)
		node->fw_on = 1;
	if (ret < 0)
		printk("[%s][%d] set isp osd attr/block err ret=%d\n", __func__, __LINE__, ret);
}

static int isposd_show_rgn(int chn, int handle, int showFlag)
{
	IMPISPOSDNode *node = isposd_node(chn, handle);

	if (!node)
		return -EINVAL;
	if (node->status == IMP_ISP_OSD_RGN_FREE)
		return -EINVAL;

	node->stIspOsdAsm.stsinglepicAttr.pic.osd_enable = showFlag;
	node->sensorNum = chn;

	isposd_adjust_pic(chn);
	isposd_notify(node);

	return 0;
}

/* ISP_OSD_REG_PIC 图元里 chnOSDAttr 的固定字段 + 位置尺寸，图片与时间戳共用 */
static void isposd_pic_attr(IMPIspOsdAttrAsm *a, int group, int pinum, int left,
		int top, int width, int height, int stride, char *data)
{
	memset(a, 0, sizeof(*a));
	a->type = ISP_OSD_REG_PIC;
	a->stsinglepicAttr.chnOSDAttr.osd_type = IMP_ISP_PIC_ARGB_8888;
	a->stsinglepicAttr.chnOSDAttr.osd_group = group;
	a->stsinglepicAttr.chnOSDAttr.osd_argb_type = IMP_ISP_ARGB_TYPE_BGRA;
	a->stsinglepicAttr.chnOSDAttr.osd_pixel_alpha_disable = IMPISP_TUNING_OPS_MODE_DISABLE;
	a->stsinglepicAttr.pic.pinum = pinum;
	a->stsinglepicAttr.pic.osd_enable = 1;
	a->stsinglepicAttr.pic.osd_left = left;
	a->stsinglepicAttr.pic.osd_top = top;
	a->stsinglepicAttr.pic.osd_width = width;
	a->stsinglepicAttr.pic.osd_height = height;
	a->stsinglepicAttr.pic.osd_image = data;
	a->stsinglepicAttr.pic.osd_stride = stride;
}

/* ------------------------------ 对外接口 ------------------------------ */

/* 线框是全局属性，同一份配置逐个 sensor 下发 */
int IMP_FastISPOSD_SetLine(const ISP_OSD_LineConfig *cfg)
{
	IMPOSDRgnAttr attr;
	int sensor;

	if (!cfg)
		return -EINVAL;

	memset(&attr, 0, sizeof(attr));
	attr.type = OSD_REG_ISP_LINE_RECT;
	attr.osdispdraw.stDrawAttr.pinum = 0;
	attr.osdispdraw.stDrawAttr.type = IMP_ISP_DRAW_LINE;
	attr.osdispdraw.stDrawAttr.color_type = IMPISP_MASK_TYPE_YUV;
	attr.osdispdraw.stDrawAttr.cfg.line.enable = cfg->enable ? 1 : 0;
	attr.osdispdraw.stDrawAttr.cfg.line.startx = cfg->startx;
	attr.osdispdraw.stDrawAttr.cfg.line.starty = cfg->starty;
	attr.osdispdraw.stDrawAttr.cfg.line.endx = cfg->endx;
	attr.osdispdraw.stDrawAttr.cfg.line.endy = cfg->endy;
	attr.osdispdraw.stDrawAttr.cfg.line.color.ayuv.y_value = cfg->y;
	attr.osdispdraw.stDrawAttr.cfg.line.color.ayuv.u_value = cfg->u;
	attr.osdispdraw.stDrawAttr.cfg.line.color.ayuv.v_value = cfg->v;
	attr.osdispdraw.stDrawAttr.cfg.line.width = cfg->width;
	attr.osdispdraw.stDrawAttr.cfg.line.alpha = cfg->alpha;

	for (sensor = 0; sensor < sensor_number; sensor++)
		if (isposd_set_rgn_attr(sensor, &attr) < 0)
			printk("set isp osd line failed, sensor=%d\n", sensor);

	return 0;
}

/* 色块同样是全局属性，颜色是 RGB，由 isposd_set_mask_block 内部转 YUV */
int IMP_FastISPOSD_SetCover(const ISP_OSD_CoverConfig *cfg)
{
	IMPOSDRgnAttr attr;
	int sensor;

	if (!cfg)
		return -EINVAL;

	memset(&attr, 0, sizeof(attr));
	attr.type = OSD_REG_ISP_COVER;
	attr.osdispdraw.stCoverAttr.chx = 0;
	attr.osdispdraw.stCoverAttr.pinum = 0;
	attr.osdispdraw.stCoverAttr.mask_en = cfg->enable ? 1 : 0;
	attr.osdispdraw.stCoverAttr.mask_pos_top = cfg->top;
	attr.osdispdraw.stCoverAttr.mask_pos_left = cfg->left;
	attr.osdispdraw.stCoverAttr.mask_width = cfg->width;
	attr.osdispdraw.stCoverAttr.mask_height = cfg->height;
	attr.osdispdraw.stCoverAttr.mask_type = IMPISP_MASK_TYPE_RGB;
	attr.osdispdraw.stCoverAttr.mask_value.argb.r_value = cfg->r;
	attr.osdispdraw.stCoverAttr.mask_value.argb.g_value = cfg->g;
	attr.osdispdraw.stCoverAttr.mask_value.argb.b_value = cfg->b;

	for (sensor = 0; sensor < sensor_number; sensor++)
		if (isposd_set_rgn_attr(sensor, &attr) < 0)
			printk("set isp osd cover failed, sensor=%d\n", sensor);

	return 0;
}

int IMP_FastISPOSD_SetPic(int index, int sensor, int left, int top,
		const ISP_OSD_PicConfig *cfg)
{
	IMPIspOsdAttrAsm a;
	int handle;

	if (!cfg)
		return -EINVAL;
	if (index < 0 || index >= ISP_OSD_PIC_NUM)
		return -EINVAL;
	if (sensor < 0 || sensor >= MAXSUPCHNMUN)
		return -EINVAL;

	handle = g_isposd_handles[ISP_OSD_HANDLE_PIC_BASE + index];
	if (handle < 0)
		return -EINVAL;

	/* enable=0 只隐藏，不再推属性：此时位置尺寸可能已经不合法 */
	if (!cfg->enable)
		return isposd_show_rgn(sensor, handle, 0);

	if (!cfg->data)
		return -EINVAL;

	/* pinum 必须等于节点下标，否则 ShowRgn 不会真正下发到 firmware */
	isposd_pic_attr(&a, cfg->group, handle, left, top, cfg->width, cfg->height,
			cfg->stride, cfg->data);

	if (isposd_set_rgn_attr_pic(sensor, handle, &a) < 0) {
		printk("set isp osd pic failed, sensor=%d index=%d\n", sensor, index);
		return -EINVAL;
	}
	if (isposd_show_rgn(sensor, handle, 1) < 0)
		printk("show isp osd pic failed, sensor=%d index=%d\n", sensor, index);

	return 0;
}

int IMP_FastISPOSD_SetTime(const ISP_OSD_TimeConfig *cfg)
{
	if (!cfg)
		return -EINVAL;

	g_isposd_time = *cfg;
	g_isposd_time_valid = cfg->enable ? 1 : 0;

	return 0;
}

int IMP_FastISPOSD_UpdateTime(const uint32_t *data)
{
	IMPIspOsdAttrAsm a;
	int handle;
	int sensor;

	if (!g_isposd_time_valid || !data)
		return 0;

	handle = g_isposd_handles[ISP_OSD_HANDLE_TIMESTAMP];
	if (handle < 0)
		return -EINVAL;

	isposd_pic_attr(&a, g_isposd_time.group, handle, g_isposd_time.left,
			g_isposd_time.top, g_isposd_time.width, g_isposd_time.height,
			g_isposd_time.stride, (char *)data);

	/* 图元属性要逐个 sensor 下发；单个 sensor 失败不该拖住其它 sensor */
	for (sensor = 0; sensor < sensor_number; sensor++) {
		if (isposd_set_rgn_attr_pic(sensor, handle, &a) < 0) {
			printk("update isp osd timestamp failed, sensor=%d\n", sensor);
			continue;
		}
		if (isposd_show_rgn(sensor, handle, 1) < 0)
			printk("show isp osd timestamp failed, sensor=%d\n", sensor);
	}

	return 0;
}

int IMP_FastISPOSD_Clear(void)
{
	IMPOSDRgnAttr attr;
	int sensor;
	int j;

	/* 线框、色块用 0 值属性下发 enable=0，不需要记住原来的配置 */
	memset(&attr, 0, sizeof(attr));
	attr.type = OSD_REG_ISP_LINE_RECT;
	attr.osdispdraw.stDrawAttr.type = IMP_ISP_DRAW_LINE;
	attr.osdispdraw.stDrawAttr.cfg.line.enable = 0;
	for (sensor = 0; sensor < sensor_number; sensor++)
		isposd_set_rgn_attr(sensor, &attr);

	memset(&attr, 0, sizeof(attr));
	attr.type = OSD_REG_ISP_COVER;
	attr.osdispdraw.stCoverAttr.mask_en = 0;
	for (sensor = 0; sensor < sensor_number; sensor++)
		isposd_set_rgn_attr(sensor, &attr);

	for (sensor = 0; sensor < sensor_number; sensor++)
		for (j = 0; j < ISP_OSD_HANDLE_NUM; j++)
			if (g_isposd_handles[j] >= 0 &&
			    isposd_show_rgn(sensor, g_isposd_handles[j], 0) < 0)
				printk(KERN_ERR "[%s] disable sensor%d handle%d failed\n",
						__func__, sensor, g_isposd_handles[j]);

	g_isposd_time_valid = 0;

	return 0;
}

void IMP_FastISPOSD_Exit(void)
{
	int i;
	int j;

	for (i = 0; i < MAXSUPCHNMUN; i++)
		for (j = 0; j < MAXISPOSDPIC; j++)
			isposd_destroy_rgn(i, j);

	for (j = 0; j < ISP_OSD_HANDLE_NUM; j++)
		g_isposd_handles[j] = -1;

	g_isposd_time_valid = 0;
}
