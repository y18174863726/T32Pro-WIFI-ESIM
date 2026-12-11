#include "fast_imp_framesource.h"
#include "fast_imp_ioctl.h"

#define STRIDE64

typedef struct {
	uint8_t chn;
	uint8_t close;
	uint16_t width;
	uint16_t height;
	uint32_t addr_offset;
	uint32_t addr_uv_offset;
}IMPFSJointBaseAttr;

typedef struct {
	uint32_t addr_offset;
	uint32_t addr_uv_offset;
}IMPFSJointChnAttr;

typedef struct {
	/* public */
	uint8_t chans_per_row[FS_CHN_MAX];
	uint8_t rows_num;
	uint8_t chn_num;
	uint16_t line_width[FS_CHN_MAX];
	uint16_t line_height_max[FS_CHN_MAX];
	uint16_t width_max;
	uint16_t height_max;
	uint32_t sizeimage;
	uint16_t stride;
	uint16_t chn_flag;
	/* joint */
	IMPFSJointBaseAttr base[FS_CHN_MAX];
	/* chn */
	IMPFSJointChnAttr chn[FS_CHN_MAX];
	/*buf*/
	IMPFSJointbufAttr buf[5];
}IMPFSJointManageAttr;

typedef struct {
	int direct_mode;
	IMPFSChnAttr attr;
	IMPFSJointManageAttr *joint_handler;
} FSChannel;
FSChannel fastFSChannel[FS_CHN_MAX];

static int ivdcbuf_len;
static int ivdcbuf_paddr;

int IMP_FrameSource_CreateChn(int chnNum, IMPFSChnAttr *chnAttr)
{
	FSChannel *channel = &fastFSChannel[chnNum];
	int ret = 0;

	ret = frame_channel_open_fast(chnNum);
	if(ret != 0) {
		printk(KERN_ERR "frame_channel_open failed\n");
	}

	ret = ivdc_misc_unlocked_ioctl(NULL, TISP_VIDIOC_GET_DIRECT, (unsigned long)&(channel->direct_mode));
	if (ret < 0) {
		printk(KERN_ERR "%s(%d): TISP_VIDIOC_GET_DIRECT failed\n", __func__, __LINE__);
		return ret;
         }

	ivdcbuf_len = 0;
	ivdcbuf_paddr = 0;

	return ret;
}

int IMP_FrameSource_SetChnAttr(int chnNum, const IMPFSChnAttr *chnAttr)
{
	memcpy(&(fastFSChannel[chnNum].attr), chnAttr, sizeof(IMPFSChnAttr));
	fastFSChannel[chnNum].joint_handler = NULL;

	return 0;
}

static int IMP_FrameSource_IVDCMemAlloc(int chnNum)
{
	FSChannel *channel = &fastFSChannel[chnNum];
	int ivdc_max_stride = 0;
	int ivdc_mem_line = 0;
	int sizeimage = 0;
	int ret = 0;

	ret = ivdc_misc_unlocked_ioctl(NULL, TISP_VIDIOC_MAX_STRIDE, (unsigned long)&ivdc_max_stride);
	if (ret < 0) {
		printk(KERN_ERR "%s(%d): TISP_VIDIOC_MAX_STRIDE failed\n", __func__, __LINE__);
		return -1;
	}

	ret = ivdc_misc_unlocked_ioctl(NULL, TISP_VIDIOC_MEM_LINE, (unsigned long)&ivdc_mem_line);
	if (ret < 0) {
		printk(KERN_ERR "[%s][%d] TISP_VIDIOC_MEM_LINE failed\n", __func__, __LINE__);
		return -1;
	}

	if (ivdcbuf_paddr == 0) {
		if (channel->direct_mode == 1) {
			int stride = 0;

			if (0 == ivdc_max_stride) {
#ifdef STRIDE64
				stride = (channel->attr.picWidth + 63) / 64 * 64;
#endif
#ifdef STRIDE128
				stride = (channel->attr.picWidth + 127) / 128 * 128;
#endif
#ifdef STRIDE192
				stride = (channel->attr.picWidth + 191) / 192 * 192;
#endif
#ifdef STRIDE256
				stride = (channel->attr.picWidth + 255) / 256 * 256;
#endif
			} else {
				stride = ivdc_max_stride;
			}

			if (0 == ivdc_mem_line) {
				sizeimage = stride * channel->attr.picHeight * 3 / 4;
			} else {
				sizeimage = stride * ivdc_mem_line * 3 / 2;
			}
		} else {
			int max_height = 0;

			if (ivdc_mem_line == 0)
				max_height = 1080;
			else
				max_height = ivdc_mem_line;

			if (0 == ivdc_max_stride) {
				ivdc_max_stride = 4096;
			}

			sizeimage = ivdc_max_stride * max_height * 3 / 2;
		}

		ivdcbuf_paddr = IMP_Alloc_direct("ivdc", &sizeimage, ALLOC_DIRECTION_DOWN);
		if(ivdcbuf_paddr == 0){
			printk(KERN_ERR "[%s][%d] IMP_ALLOC failed size = %d \n",__func__, __LINE__, sizeimage);
			return -1;
		}
		printk("[%s][%d] ivdc_buf_len=%d, ivdc_paddr:0x%08x\n", __func__, __LINE__, sizeimage, ivdcbuf_paddr);
		ivdcbuf_len = sizeimage;
	}

	ret = ivdc_misc_unlocked_ioctl(NULL, TISP_VIDIOC_SET_PADDR, (unsigned long)&ivdcbuf_paddr);
	if(ret < 0) {
		printk(KERN_ERR "[%s][%d] TISP_VIDIOC_SET_PADDR failed\n", __func__, __LINE__);
		return -1;
	}

	return ret;
}

int IMP_FrameSource_GetIVDCBufLen(int *len)
{
	*len = ivdcbuf_len;

	return *len ? 0 : -1;
}

static int calculate_sizeimage(int w, int h, uint32_t fourcc)
{
	int depth = 0;
	int sizeimage = 0;
	switch (fourcc) {
	case PIX_FMT_NV12:
	case PIX_FMT_NV21:
		depth = 12;
		sizeimage = ((((w + 15) / 16 * 16) * depth) >> 3) * ((h + 15) / 16 * 16);
		break;
	case PIX_FMT_RAW:
	case PIX_FMT_RAW16:
		depth = 16;
		sizeimage = (w * h * depth) >> 3;
		break;
	case PIX_FMT_RAW8:
		depth = 8;
		sizeimage = (w * h * depth) >> 3;
		break;
	default:
		return -1;
	}

	return sizeimage;
}

static int get_vbm_size(int chnNum, int buf_num, int align)
{
	FSChannel *channel = &fastFSChannel[chnNum];
	uint32_t vbm_size = 0;

	switch(channel->direct_mode){
	case 4:
		if(chnNum == 0 || chnNum == 3 || chnNum == 6 || chnNum == 9)
			vbm_size = 0;
		else
			vbm_size = buf_num * align;
		break;
	case 3:
		if(chnNum == 0 || chnNum == 3 || chnNum == 6)
			vbm_size = 0;
		else
			vbm_size = buf_num * align;
		break;
	case 2:
		if(chnNum == 0 || chnNum == 3)
			vbm_size = 0;
		else
			vbm_size = buf_num * align;
		break;
	case 1:
		if(chnNum == 0)
			vbm_size = 0;
		else
			vbm_size = buf_num * align;
		break;
	case 0:
		if (channel->joint_handler != NULL) {
			if(chnNum == channel->joint_handler->base[0].chn){
				vbm_size = buf_num * channel->joint_handler->sizeimage;
			}
		}else{
			/* TODO i2d */
			/* if(g_chn[chnNum].i2dattr.i2d_enable == 1){ */
			/* 	buf.m.userptr = g_chn[chnNum].ldc_module_attr.i2d_attr.buf[buf_num].paddr;//LDC Address Exchange */
			/* 	g_chn[chnNum].vb_buf[buf_num].paddr = addr + buf_num * align; */
			/* 	g_chn[chnNum].vb_buf[buf_num].paddr_uv = g_chn[chnNum].vb_buf[buf_num].paddr + (frame_channel_width[chnNum] * frame_channel_height[chnNum]); */
			/* 	printk("%d [ldc]---i2d addr:0x%lx, VB addr:0x%x \n", __LINE__, buf.m.userptr, g_chn[chnNum].vb_buf[buf_num].paddr); */

			/* }else{ */
			vbm_size = buf_num * align;
			/* } */
		}
		break;
	}

	return vbm_size;
}

static int get_frame_format(int chnNum,struct frame_image_format *format)
{
	FSChannel *channel = &fastFSChannel[chnNum];

	if (chnNum < 0 || chnNum >= FS_CHN_MAX) {
		return -1;
	}

	format->type = TISP_BUF_TYPE_VIDEO_CAPTURE;
	format->pix.pixelformat = TISP_VO_FMT_YUV_SEMIPLANAR_420;//NV12
	format->pix.colorspace = TISP_COLORSPACE_SRGB;
	format->pix.field = TISP_FIELD_ANY;
	format->pix.width = channel->attr.picWidth;
	format->pix.height = channel->attr.picHeight;
	format->crop_width = channel->attr.picWidth;
	format->crop_height = channel->attr.picHeight;
	format->fcrop_width = channel->attr.picWidth;
	format->fcrop_height = channel->attr.picHeight;
	format->scaler_out_width = channel->attr.picWidth;
	format->scaler_out_height = channel->attr.picHeight;
	format->crop_enable = 0;
	format->fcrop_enable = 0;
	format->crop_top = 0;
	format->crop_left = 0;
	format->scaler_enable = 1;
	format->rate_bits = 0;
	format->rate_mask = 1;

	return 0;
}

int IMP_FrameSource_EnableChn(int chnNum)
{
	FSChannel *channel = &fastFSChannel[chnNum];
	struct frame_image_format format;
	struct tisp_requestbuffers req;
	struct tisp_buffer buf;
	uint32_t temp_align = 0;
	uint32_t vbm_size = 0;
	uint32_t vbm_addr = 0;
	int buf_num = 0;
	/* int snap_i = 0; */
	int index = 0;
	int ret = 0;

	if (channel->direct_mode) {
		IMP_FrameSource_IVDCMemAlloc(chnNum);
	}

	/* TODO kernel snap yuv */
	/* #if KERNEL_SNAP_YUV */
	/* //	if(chnNum == 2  || chnNum == 5){ */
	/* 	if(chnNum == 2){ */
	/* 		struct fast_frame_info info; */
	/* 		for( snap_i=0; snap_i < SNAP_YUV_MAX; snap_i++){ */
	/* 			info.vinum = chnNum / 3; */
	/* 			info.channel = chnNum % 3; */
	/* 			info.frame_num = snap_i; */
	/* 			info.width = ((frame_channel_width[chnNum] + 0xF) & ~0xF); */
	/* 			info.height = ((frame_channel_height[chnNum] + 0xF) & ~0xF); */
	/* 			info.alloc_size = (((frame_channel_width[chnNum] + 0xF) & ~0xF) * ((frame_channel_height[chnNum] + 0xF) & ~0xF) * 3 / 2); */
	/* 			info.src_kpaddr = (void *)addr; */
	/* 			ret = zrt_isp_dma_alloc(&info); */
	/* 			if(ret){ */
	/* 				printk("alloc mem%d on CMA failed\n",snap_i); */
	/* 			} */
	/* 		} */
	/* 	} */
	/* #endif */

	/* Set channel format, resolution, cropping and scaling, etc */
	memset(&format, 0x0, sizeof(struct frame_image_format));

	ret = get_frame_format(chnNum, &format);
	if(ret !=0){
		printk(KERN_ERR "get_frame_format failed\n");
	}
	ret = frame_channel_unlocked_ioctl_first(chnNum, TISP_VIDIOC_SET_FRAME_FORMAT,(unsigned long)&format);
	if(ret != 0) {
		printk(KERN_ERR "frame_channel_vidioc_set_fmt failed\n");
	}

	/* set channel buffer */
	memset(&req, 0, sizeof(struct tisp_requestbuffers));
	req.count = channel->attr.nrVBs;
	req.type = TISP_BUF_TYPE_VIDEO_CAPTURE;
	req.memory = TISP_MEMORY_USERPTR;

	ret = frame_channel_unlocked_ioctl_first(chnNum,TISP_VIDIOC_REQBUFS,(unsigned long)&req);
	if(ret != 0) {
		printk(KERN_ERR "frame_channel_reqbufs failed\n");
	}

	buf_num = channel->attr.nrVBs;
	ret = frame_channel_unlocked_ioctl_first(chnNum,TISP_VIDIOC_DEFAULT_CMD_SET_BANKS,(unsigned long)&buf_num);
	if(ret != 0) {
		printk(KERN_ERR "frame_channel_set_channel_banks failed\n");
	}

	if((channel->joint_handler) != NULL){
		if(channel->joint_handler->buf[0].paddr == 0){
			channel->joint_handler->sizeimage = channel->joint_handler->width_max *
				((channel->joint_handler->height_max+15)&~15)* 3 / 2;
			printk("joint_idx:%d width_max:%d height_max%d joint_sizeimage:%d\n",
			       chnNum, channel->joint_handler->width_max,
			       channel->joint_handler->height_max,
			       channel->joint_handler->sizeimage);
		}
	}


	if((channel->joint_handler) != NULL){
		temp_align = channel->joint_handler->chn[chnNum].addr_offset;/* offset */
	}else{
		temp_align = (((channel->attr.picWidth + 0xF) & ~0xF) * ((channel->attr.picHeight + 0xF) & ~0xF) * 3 / 2);
	}

	vbm_size = get_vbm_size(chnNum, buf_num, temp_align);

	if (vbm_size != 0) {
		char name[64];
		memset(name, 0x00, sizeof(name));
		snprintf(name, sizeof(name), "VBMPool%d", chnNum);
		vbm_addr = IMP_Alloc_direct(name, &vbm_size, ALLOC_DIRECTION_DOWN);
		if (vbm_addr == 0) {
			printk(KERN_ERR "%s(%d): IMP_ALLOC failed. channle=%d, vbm_size=%d\n", __func__, __LINE__, chnNum, vbm_size);
			return -1;
		}
	}

	for(index = 0; index < buf_num; index++) {
		memset(&buf, 0, sizeof(struct tisp_buffer));

		buf.type = TISP_BUF_TYPE_VIDEO_CAPTURE;
		buf.memory = TISP_MEMORY_USERPTR;
		buf.index = index;
		buf.length = calculate_sizeimage(channel->attr.picWidth, channel->attr.picHeight, channel->attr.pixFmt);

		if (vbm_size != 0 || (channel->joint_handler) != NULL) {
			if(channel->joint_handler != NULL){
				if(channel->joint_handler->buf[index].paddr == 0){
					int sizeimage = channel->joint_handler->sizeimage;

					channel->joint_handler->buf[index].paddr = vbm_addr + index * sizeimage;
					channel->joint_handler->buf[index].vaddr = (int)ioremap(channel->joint_handler->buf[index].paddr, sizeimage);
					memset((void *)(channel->joint_handler->buf[index].vaddr), 0x00, sizeimage*2/3);
					memset((void *)(channel->joint_handler->buf[index].vaddr + sizeimage*2/3), 128, sizeimage / 3);
					iounmap((void *)(channel->joint_handler->buf[index].vaddr));
				}
				buf.m.userptr = channel->joint_handler->buf[index].paddr + temp_align;/* offset */
			}else{
				/* TODO I2D */
				/* if(g_chn[chnNum].i2dattr.i2d_enable == 1){ */
				/* 	buf.m.userptr = g_chn[chnNum].ldc_module_attr.i2d_attr.buf[index].paddr;//LDC Address Exchange */
				/* 	g_chn[chnNum].vb_buf[index].paddr = addr + index * temp_align; */
				/* 	g_chn[chnNum].vb_buf[index].paddr_uv = g_chn[chnNum].vb_buf[index].paddr + (frame_channel_width[chnNum] * frame_channel_height[chnNum]); */
				/* 	printk("%d [ldc]---i2d addr:0x%lx, VB addr:0x%x \n", __LINE__, buf.m.userptr, g_chn[chnNum].vb_buf[index].paddr); */

				/* }else{ */
				buf.m.userptr = vbm_addr + index * temp_align;
				/* } */
			}
		} else {
			buf.m.userptr = 0x80000000;
		}

		/* printk("[%s %d]qbuf: vinum = %d index = %d buf_ptr = 0x%lx buf_len = %d temp_align = %d\n", */
		/*        __func__, __LINE__, chnNum, buf.index, buf.m.userptr, buf.length, temp_align); */

		if((channel->joint_handler) != NULL){
			buf.joint.uv_addr = channel->joint_handler->buf[index].paddr + (channel->joint_handler->sizeimage * 2/3) + channel->joint_handler->chn[chnNum].addr_uv_offset;
			buf.joint.stride = ((channel->joint_handler->stride + 0xF) & ~0xF);//16BYTE
			buf.joint.state = 1;
			buf.joint.width = channel->attr.picWidth;
			buf.joint.height = channel->attr.picHeight;
		}else{
			buf.joint.uv_addr = buf.m.userptr + ((channel->attr.picWidth + 0xF) & ~0xF) * ((channel->attr.picHeight + 0xF) & ~0xF);
			buf.joint.stride = ((channel->attr.picWidth + 0xF) & ~0xF);//16BYTE
			buf.joint.state = 0;
			buf.joint.width = channel->attr.picWidth;
			buf.joint.height = channel->attr.picHeight;
		}

		ret = frame_channel_unlocked_ioctl_first(chnNum,TISP_VIDIOC_QBUF,(unsigned long)&buf);
		if(ret != 0) {
			printk(KERN_ERR "frame_channel_vb2_qbuf failed\n");
			return -1;
		}
	}

	return 0;
}

int IMP_FrameSource_StreamOnChn(int chnNum)
{
	enum tisp_buf_type type;
	int ret = 0;

	type = TISP_BUF_TYPE_VIDEO_CAPTURE;
	ret = frame_channel_unlocked_ioctl_first(chnNum,TISP_VIDIOC_FRAME_STREAMON,(unsigned long)&type);
	if(ret != 0) {
		printk(KERN_ERR "frame_channel_vb2_streamon failed\n");
	}

	return ret;
}

int IMP_FrameSource_QBuf(int chnNum, struct tisp_buffer *buf)
{
	int ret = 0;

	ret = frame_channel_unlocked_ioctl_first(chnNum,TISP_VIDIOC_QBUF,(unsigned long)buf);
	if(ret != 0) {
		printk(KERN_ERR "frame_channel_vb2_qbuf failed\n");
	}

	return ret;
}

/*
 * 阻塞等本通道下一帧写完，firmware 在 FrameDone 中断里唤醒，自带超时。
 * 返回值原样来自 LISTEN_BUF：负值表示这一轮没等到帧（含等待超时），
 * 非负表示等到了。
 *
 * buffers 是 LISTEN_BUF 约定要带的出参，实际内容用不上：等到帧之后取帧信息
 * 走 IMP_FrameSource_DQBuf()。
 */
int IMP_FrameSource_FrameDone(int chnNum)
{
	int buffers = 0;

	return frame_channel_unlocked_ioctl_first(chnNum,TISP_VIDIOC_DEFAULT_CMD_LISTEN_BUF,(unsigned long)&buffers);
}

int IMP_FrameSource_DQBuf(int chnNum, struct tisp_buffer *buf)
{
	int ret = 0;

	buf->type = TISP_BUF_TYPE_VIDEO_CAPTURE;
	ret = frame_channel_unlocked_ioctl_first(chnNum,TISP_VIDIOC_DQBUF,(unsigned long)buf);
	if(ret != 0) {
		printk(KERN_ERR "frame_channel_vb2_dqbuf failed\n");
	}

	return ret;
}

int IMP_FrameSource_CreateJoint(IMPFSJointAttr *joint_attr)
{
	FSChannel *chan = NULL;
	uint8_t i = 0;
	uint8_t j = 0;
	uint8_t chn_cnt = 0, k = 0;
	uint16_t line_height = 0;

	/* TODO malloc */
	IMPFSJointManageAttr *joint_manage_attr = (IMPFSJointManageAttr *)vmalloc(sizeof(IMPFSJointManageAttr));
	if (!joint_manage_attr) {
		printk(KERN_ERR "[%s][%d] malloc joint manage attr failed\n", __func__, __LINE__);
		return -1;
	}
	memset(joint_manage_attr, 0, sizeof(IMPFSJointManageAttr));
	/* 获取拼接的通道号，分辨率的宽高信息，计算每行的宽度，每行最大高度，每行的通道个数，行数，所有拼接通道的个数 */
	joint_manage_attr->chn_flag = 0;
	for (i = 0; ((i < 12) && (joint_attr->position[i][j] != 0xff)); i++) {
		joint_manage_attr->line_width[i] = 0;
		for (j = 0; ((j < 12) && (joint_attr->position[i][j] != 0xff)); j++) {
			chan = &fastFSChannel[joint_attr->position[i][j]];
			if (chan->joint_handler == NULL) {
				chan->joint_handler = joint_manage_attr;
			} else {
				vfree(joint_manage_attr);
				pr_err("The channel already joint (%d).\n", joint_attr->position[i][j]);
				return -1;
			}
			joint_manage_attr->chn_flag |= (1 << joint_attr->position[i][j]);
			joint_manage_attr->base[chn_cnt].chn = joint_attr->position[i][j];
			joint_manage_attr->base[chn_cnt].width = chan->attr.picWidth;
			joint_manage_attr->base[chn_cnt].height = chan->attr.picHeight;
			joint_manage_attr->line_width[i] += chan->attr.picWidth;

			if ((j == 0) || (chan->attr.picHeight > joint_manage_attr->line_height_max[i])) {
				joint_manage_attr->line_height_max[i] = chan->attr.picHeight;
			}
			chn_cnt++;
		}
		joint_manage_attr->chans_per_row[i] = j;
		j = 0;
	}
	joint_manage_attr->chn_num = chn_cnt;
	joint_manage_attr->rows_num = i;
	/* 遍历最大宽度和最大高度 */
	joint_manage_attr->height_max = 0;
	for(i = 0; i < joint_manage_attr->rows_num; i++) {
		if ((i == 0) || (joint_manage_attr->line_width[i] > joint_manage_attr->width_max)) {
			joint_manage_attr->width_max = joint_manage_attr->line_width[i];
		}
		joint_manage_attr->height_max += joint_manage_attr->line_height_max[i];
	}
	joint_manage_attr->stride = joint_manage_attr->width_max;

	/* 计算Y/UV的偏移地址 */
	chn_cnt = 0;
	for (i = 0; ((i < 12) && (joint_attr->position[i][j] != 0xff)); i++) {
		for (j = 0; ((j < 12) && (joint_attr->position[i][j] != 0xff)); j++) {
			chan = &fastFSChannel[joint_attr->position[i][j]];
			if (j == 0) {
				line_height = 0;
				for (k = 0; k < i; k++) {
					line_height += joint_manage_attr->line_height_max[k];
				}
				joint_manage_attr->base[chn_cnt].addr_offset = line_height * joint_manage_attr->width_max;
				joint_manage_attr->base[chn_cnt].addr_uv_offset = line_height * joint_manage_attr->width_max / 2;

				joint_manage_attr->chn[joint_attr->position[i][j]].addr_offset = line_height * joint_manage_attr->width_max;
				joint_manage_attr->chn[joint_attr->position[i][j]].addr_uv_offset = line_height * joint_manage_attr->width_max / 2;
			} else {
				joint_manage_attr->base[chn_cnt].addr_offset = joint_manage_attr->base[chn_cnt-1].addr_offset +joint_manage_attr->base[chn_cnt-1].width;
				joint_manage_attr->base[chn_cnt].addr_uv_offset = joint_manage_attr->base[chn_cnt-1].addr_uv_offset +joint_manage_attr->base[chn_cnt-1].width;

				joint_manage_attr->chn[joint_attr->position[i][j]].addr_offset = joint_manage_attr->base[chn_cnt-1].addr_offset +joint_manage_attr->base[chn_cnt-1].width;
				joint_manage_attr->chn[joint_attr->position[i][j]].addr_uv_offset = joint_manage_attr->base[chn_cnt-1].addr_uv_offset +joint_manage_attr->base[chn_cnt-1].width;
			}
			chn_cnt++;
			chan->joint_handler = joint_manage_attr;
		}
		j = 0;
	}

	return 0;
}

/*
 * 释放 FrameSource 自己申请的资源，回到 CreateChn 之前的状态。
 *
 * 目前只有拼接管理结构是 vmalloc 出来的：一份 IMPFSJointManageAttr 被参与拼接
 * 的所有通道共享（IMP_FrameSource_CreateJoint() 里给每个通道的 joint_handler
 * 都指向同一份），所以先把指向它的通道全部清空再释放，避免重复 vfree。
 *
 * VBM / ivdc 那些走的是 IMP_Alloc_direct()，属于 rmem 记账，由 IMP_Alloc_Exit()
 * 统一处理，这里只把本层的 ivdcbuf 记录清零。
 *
 * 通道的 stream-off 不在这里做：本层没有对应的 stream-on 反操作接口，硬件侧的
 * 停流由 ISP 库负责，调用方需保证进来之前帧线程已经停了。
 */
void IMP_FrameSource_Exit(void)
{
	IMPFSJointManageAttr *joint;
	int i, j;

	for (i = 0; i < FS_CHN_MAX; i++) {
		joint = fastFSChannel[i].joint_handler;
		if (joint == NULL)
			continue;

		/* 共享同一份的通道一起清掉，然后只 vfree 一次 */
		for (j = i; j < FS_CHN_MAX; j++) {
			if (fastFSChannel[j].joint_handler == joint)
				fastFSChannel[j].joint_handler = NULL;
		}

		vfree(joint);
	}

	memset(fastFSChannel, 0, sizeof(fastFSChannel));

	ivdcbuf_len = 0;
	ivdcbuf_paddr = 0;
}

int IMP_FrameSource_GetJointResultPar(int chnNum, IMPFSJointResultPar *param)
{
	FSChannel *channel = &fastFSChannel[chnNum];

	if (param == NULL) {
		return -1;
	}

	memset(param, 0x00, sizeof(IMPFSJointResultPar));
	if (channel->joint_handler != NULL) {
		param->enable = 1;
		if(chnNum == channel->joint_handler->base[0].chn){
			param->is_base = 1;
		}
		param->width_max = channel->joint_handler->width_max;
		param->height_max = channel->joint_handler->height_max;
		param->width = channel->attr.picWidth;
		param->height = channel->attr.picHeight;
		param->stride = channel->joint_handler->stride;
		param->sizeimage = channel->joint_handler->sizeimage;
		param->addr_offset = channel->joint_handler->chn[chnNum].addr_offset;
		param->addr_uv_offset = channel->joint_handler->chn[chnNum].addr_uv_offset;
		memcpy(param->buf, channel->joint_handler->buf, sizeof(IMPFSJointbufAttr) * 5);
	}

	return 0;
}
