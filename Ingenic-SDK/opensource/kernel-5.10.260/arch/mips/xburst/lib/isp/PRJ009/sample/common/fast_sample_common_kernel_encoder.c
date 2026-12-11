#include <ingenic_vpu.h>
#include "fast_sample_common.h"

int enc_qbuf(int chnNum,FrameInfo *frame)
{
	struct tisp_buffer *buf = (struct tisp_buffer*)frame->isp_priv;
	static int frame_num[FS_CHN_MAX] = {0};
	int ret = 0;

	/* printk("Enc Qbuf: %p buf_id = %d buf_ptr = %x buf_len = %d\n",buf, buf->index, buf->m.userptr, buf->length); */
#ifdef DEBUG_TIMESTAMP
	if(frame_num[chnNum] < 10){
		printk("TTLV End fsChn = %d  num: %d index = %d  TS: %d @@\n",chnNum,frame_num[chnNum],buf->index,frame->timestamp);
	}
#endif

	IMP_FrameSource_QBuf(chnNum, buf);
	frame_num[chnNum] ++;

	return ret;
}

int get_isp_bufsize(void)
{
	return sizeof(struct tisp_buffer);
}

int enc_dqbuf(int chnNum, FrameInfo *frame)
{
	int ret = 0;
	static int frame_num[FS_CHN_MAX] = {0};
	struct tisp_buffer *buf = (struct tisp_buffer *)frame->isp_priv;
	IMPFSJointResultPar joint_par;

	ret = IMP_FrameSource_DQBuf(chnNum, buf);
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] IMP_FrameSource_DQBuf failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}
	/* printk("Enc DQbuf:%p buf_id = %d buf_ptr = %x buf_len = %d\n", buf,buf->index, buf->m.userptr, buf->length); */

	ret = IMP_FrameSource_GetJointResultPar(chnNum, &joint_par);
	if (ret < 0) {
		printk(KERN_ERR "[%s %d] IMP_FrameSource_GetJointResultPar failed ret=%d\n", __func__, __LINE__, ret);
		return ret;
	}
	if(joint_par.enable != 0) {
		buf->joint.uv_addr = joint_par.buf[buf->index].paddr + (joint_par.sizeimage * 2/3) + joint_par.addr_uv_offset;
		buf->joint.stride = ((joint_par.stride + 0xF) & ~0xF);
		buf->joint.state = 1;
		buf->joint.width = joint_par.width;
		buf->joint.height = joint_par.height;
	}else{
		buf->joint.uv_addr = buf->m.userptr + ((fast_param.fchannel[chnNum].width + 0xF) & ~0xF) * ((fast_param.fchannel[chnNum].height + 0xF) & ~0xF);
		buf->joint.stride = ((fast_param.fchannel[chnNum].width + 0xF) & ~0xF);
		buf->joint.state = 1;
		buf->joint.width = fast_param.fchannel[chnNum].width;
		buf->joint.height = fast_param.fchannel[chnNum].height;
	}
	if(joint_par.enable != 0) {
		frame->width = joint_par.width_max;
		frame->height = joint_par.height_max;
		frame->phyAddr = joint_par.buf[buf->index].paddr;
	}else {
		frame->width = fast_param.fchannel[chnNum].width;
		frame->height = fast_param.fchannel[chnNum].height;
		frame->phyAddr = buf->m.userptr;
	}
	frame->virAddr = frame->phyAddr + 0xA0000000;
	frame->sensor_id = chnNum / 3;
	frame->timestamp = (int64_t)((int64_t)buf->timestamp.tv_sec * 1000000 + (int64_t)buf->timestamp.tv_usec);

	fast_sample_osd_time_update();

	if (joint_par.enable != 0 && joint_par.width_max > 0) {
		ret = fast_sample_ipuosd_set_frame(chnNum / 3, chnNum,
				joint_par.buf[buf->index].paddr,
				joint_par.width_max,
				(joint_par.height_max + 0xF) & ~0xF,
				joint_par.addr_offset % joint_par.width_max,
				joint_par.addr_offset / joint_par.width_max);
	} else {
		/* IPU OSD group is sensor id, while chnNum is the current stream. */
		ret = fast_sample_ipuosd_set_frame(chnNum / 3, chnNum, buf->m.userptr,
				fast_param.fchannel[chnNum].width,
				(fast_param.fchannel[chnNum].height + 0xF) & ~0xF,
				0, 0);
	}
	if (ret != 0)
		printk(KERN_ERR "osd_init failed\n");

	frame_num[chnNum] ++;
	/* TODO snap yuv */
/* #if KERNEL_SNAP_YUV */
/* //	if(chnNum == 2 || chnNum == 5) */
/* 	if(chnNum == 2) */
/* 	{ */
/* 		if(frame_num[chnNum] >= (SNAP_YUV_FRAMENUM)){ */
/* 			if(snap_num[chnNum] < SNAP_YUV_MAX){ */
/* 				zrt_isp_copyframe(chnNum, frame->virAddr); */
/* 				snap_num[chnNum] ++; */
/* 			} */
/* 		} */
/* 	} */
/* #endif */
	return ret;
}
