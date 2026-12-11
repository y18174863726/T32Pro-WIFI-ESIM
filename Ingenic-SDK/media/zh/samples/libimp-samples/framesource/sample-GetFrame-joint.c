/*
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 */

#include "sample-common.h"
#include "sample-common-framesource.h"

#define TAG "sample-GetFrame"

extern struct chn_conf chn[];

/* Print a prominent framed hint and flush immediately when conditions are not met */
#define SKIP_MSG(fmt, ...) do {                                            \
		printf("\n");                                                  \
		printf("====================================================\n"); \
		printf("  [%s] SKIP: " fmt "\n", TAG, ##__VA_ARGS__);          \
		printf("====================================================\n"); \
		printf("\n");                                                  \
		fflush(stdout);                                                \
	} while (0)

/* Validate per-platform joint output resolution (too large may fail allocation/encoding) */
static int joint_resolution_ok(int w, int h)
{
	IMP_CPUType cpu = sample_system_get_cpuinfo();
	int max_w = 0, max_h = 0;
	long max_pix = 0;

	if (cpu == SAMPLE_CPU_TYPE_T33) {
		max_w = 3200; max_h = 3200; max_pix = 6000000;
	} else if (cpu == SAMPLE_CPU_TYPE_T32) {
		max_w = 3840; max_h = 3840;
	} else if (cpu == SAMPLE_CPU_TYPE_T32PRO) {
		max_w = 4096; max_h = 3024;
	} else {
		return 1;
	}

	if (w < 256 || h < 128 || w > max_w || h > max_h)
		return 0;
	if ((w & 1) || (h & 1))
		return 0;
	if (max_pix && (long)w * h > max_pix)
		return 0;
	return 1;
}

#define JOINT_CHN_NUM 12
static int joint_chn[JOINT_CHN_NUM] = {
			1,//JOINT_CHN0
			0,//JOINT_CHN1
			0,//JOINT_CHN2
			0,//JOINT_CHN3
			0,//JOINT_CHN4
			0,//JOINT_CHN5
			0,//JOINT_CHN6
			0,//JOINT_CHN7
			0,//JOINT_CHN8
			0,//JOINT_CHN9
			0,//JOINT_CHN10
			0,//JOINT_CHN11
		};

//#define GET_FRAME_EX
#ifdef GET_FRAME_EX
static int sample_mainpro_getframeex();
#endif

int main(int argc, char *argv[])
{
	int ret = 0;
	int i = 0;
	int direct_mode = 0;

	/* Step.1 System init */
	ret = sample_system_init();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "System init failed\n");
		return -1;
	}

	/* Condition check: non-direct mode + channel 0/1/3 enabled (layout [0;3;1]) */
	ret = IMP_FrameSource_GetDirectMode(&direct_mode);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "Get direct mode failed\n");
		sample_system_exit();
		return -1;
	}
	if (direct_mode != 0) {
		SKIP_MSG("non-direct mode is required (direct_mode=%d)", direct_mode);
		sample_system_exit();
		return 0;
	}
	if (!(chn[0].enable && chn[1].enable && chn[3].enable)) {
		SKIP_MSG("channel 0, 1 and 3 are required (need 2 sensors)");
		sample_system_exit();
		return 0;
	}

	/* Step.2 FrameSource init */
	ret = sample_framesource_init();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "FrameSource init failed\n");
		return -1;
	}

	/* 创建拼接属性：通道0、3、1竖向拼接 */
	/* Create the splicing attribute: vertical splicing of channels 0, 3, and 1 */
	IMPFSJointAttr attr;
	memset(&attr, 0xff, sizeof(IMPFSJointAttr));
	attr.position[0][0] = 0;
	attr.position[1][0] = 3;
	attr.position[2][0] = 1;
	/* attr.position[2][1] = 4; */
	/* attr.position[1][0] = 1; */
	ret = IMP_FrameSource_CreateJoint(&attr);
	if (ret < 0) {
		SKIP_MSG("joint layout is unsupported on this platform");
		sample_framesource_exit();
		sample_system_exit();
		return 0;
	}

	if (!joint_resolution_ok(attr.width, attr.height)) {
		SKIP_MSG("joint output %dx%d exceeds supported resolution on this platform",
		         attr.width, attr.height);
		IMP_FrameSource_DestroyJoint(attr.handler);
		sample_framesource_exit();
		sample_system_exit();
		return 0;
	}

	for (i = 0; i < JOINT_CHN_NUM; i++) {
		if (joint_chn[i]) {
			chn[i].fs_chn_attr.picWidth  = attr.width;
			chn[i].fs_chn_attr.picHeight = attr.height;
			chn[i].fs_chn_attr.pixFmt   = PIX_FMT_NV12;
		}
	}

	/* Step.3 Stream On */
	ret = sample_framesource_streamon();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "FrameSource StreamOn failed\n");
		return -1;
	}

	/* Step.4 Get frame */
#ifdef GET_FRAME_EX
	ret = sample_mainpro_getframeex();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "get frameex failed\n");
		return -1;
	}
#else
	ret = sample_get_frame();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "get frame failed\n");
		return -1;
	}
#endif

	/* 销毁拼接属性 */
	/* Destroy the splicing attribute */
	ret = IMP_FrameSource_DestroyJoint(attr.handler);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_FrameSource_DestroyJoint failed\n");
		return -1;
	}

	/* Step.5 Stream Off */
	ret = sample_framesource_streamoff();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "FrameSource StreamOff failed\n");
		return -1;
	}

	/* Step.6 FrameSource exit */
	ret = sample_framesource_exit();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "FrameSource exit failed\n");
		return -1;
	}

	/* Step.7 System exit */
	ret = sample_system_exit();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "System exit failed\n");
		return -1;
	}

	return 0;
}

#ifdef GET_FRAME_EX
static void *mainpro_getframeex_thread(void *args)
{
	int i = 0;
	int ret = 0;
	int fd = -1;
	char framefilename[64] = { 0 };
	int index = (int)args;
	int chnNum = chn[index].index;
	IMPFrameInfo *frame = NULL;

	if (PIX_FMT_NV12 == chn[index].fs_chn_attr.pixFmt) {
		sprintf(framefilename, "/tmp/frame%dx%d_%d.nv12", chn[index].fs_chn_attr.picWidth, chn[index].fs_chn_attr.picHeight, index);
	} else {
		sprintf(framefilename, "/tmp/frame%dx%d_%d.raw", chn[index].fs_chn_attr.picWidth, chn[index].fs_chn_attr.picHeight, index);
	}

	fd = open(framefilename, O_RDWR | O_CREAT, 0x644);
	if (fd < 0) {
		IMP_LOG_ERR(TAG, "open %s failed\n", framefilename);
		return NULL;
	}

	for (i = 0; i < NR_FRAMES_TO_SAVE; i++) {
		printf("IMP_FrameSource_GetFrameEx%d i=%d\n",chnNum,i);
		ret = IMP_FrameSource_GetFrameEx(chnNum, &frame);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_GetFrameEx(%d) failed\n", chnNum);
			return NULL;
		}

		if (NR_FRAMES_TO_SAVE/2 == i) {
			write(fd, (void *)frame->virAddr, frame->width * frame->height);
			write(fd, (void *)frame->virAddr + frame->width * ((frame->height + 15) & ~15),frame->width * frame->height / 2);
		}


		ret = IMP_FrameSource_ReleaseFrameEx(chnNum, frame);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_ReleaseFrameEx(%d) failed\n", chnNum);
			return NULL;
		}
	}

	close(fd);

	return NULL;
}

static int sample_mainpro_getframeex(void)
{
	int i = 0;
	int ret = 0;
	pthread_t tid[FS_CHN_NUM];

	for (i = 0; i < FS_CHN_NUM; i++) {
		if (chn[i].enable) {
			ret = pthread_create(&tid[i], NULL, mainpro_getframeex_thread, (void *)(chn[i].index));
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "Create Chn%d mainpro_getframeex_thread failed\n", chn[i].index);
				return -1;
			}
		}
	}

	for (i = 0; i < FS_CHN_NUM; i++) {
		if (chn[i].enable) {
			pthread_join(tid[i],NULL);
		}
	}

	return 0;
}
#endif
