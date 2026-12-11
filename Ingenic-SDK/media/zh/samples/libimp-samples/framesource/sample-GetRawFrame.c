/*
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 */

#include "sample-common.h"
#include "sample-common-framesource.h"

#define TAG "sample-GetFrame"

#define RAW_FS_CHN0_INDEX 12
#define RAW_FS_CHN1_INDEX 14
#define RAW_FS_CHN2_INDEX 16
#define RAW_FS_CHN3_INDEX 18
#define RAW_CAPTURE_PATH "/tmp/S%u_isp_snap%d.raw"
#define RAW_SNAP_RAW_TYPE_16 3
#define RAW_SNAP_WDR_LONG 0
#define SAVE_RAW_ENABLE 1

/* Each captured frame is stored in a separate RAW_CAPTURE_PATH file. */
#ifndef RAW_CAPTURE_FRAME_COUNT
#define RAW_CAPTURE_FRAME_COUNT 1U
#endif

/* 刚起流时第一帧可能还没到，GetFrame 会"成功但 frame==NULL"。
 * T32P 走 RawCaptureRequestBuffer + GetFrame，单次取帧拿不到就静默跳过，
 * 导致"rc=0 但没有任何 raw 文件"（2026-11-10 单摄 16 格全 FAIL 的根因）。
 * 这里补重试与显式失败，不改 SDK 库、只改 sample。 */
#ifndef RAW_CAPTURE_MAX_RETRY
#define RAW_CAPTURE_MAX_RETRY 10
#endif
#ifndef RAW_CAPTURE_RETRY_DELAY_US
#define RAW_CAPTURE_RETRY_DELAY_US (100 * 1000)
#endif

#if RAW_CAPTURE_FRAME_COUNT < 1
#error "RAW_CAPTURE_FRAME_COUNT must be greater than zero"
#endif

/* These declarations match the RAW FrameSource interfaces provided by libimp. */
struct frame_snap_raw {
	int vinum;
	int total_cnt;
	int raw_type;
	int wdr_rawmode;
	int size;
	uint32_t paddr;
	uint32_t vaddr;
};

extern int IMP_FrameSource_CreateChn_Ext(int chnNum, IMPFSChnAttr *chnAttr, const IMPFixedBufPool *fixed_pool);
extern int IMP_FrameSource_SnapRaw_Start(struct frame_snap_raw *snap_param);
extern int IMP_FrameSource_SnapRaw_End(void);
static int sample_destroy_raw_channel(int chn_num);

static struct chn_conf raw_channels[] = {
	{
		.index = RAW_FS_CHN0_INDEX,
		.fs_chn_attr = {
			.pixFmt = PIX_FMT_RAW16,
			.nrVBs = 1,
			.type = FS_PHY_CHANNEL,
			.crop.top = 0,
			.crop.left = 0,
			.crop.width = FIRST_SENSOR_WIDTH,
			.crop.height = FIRST_SENSOR_HEIGHT,
			.scaler.enable = 1,
			.scaler.outwidth = FIRST_SENSOR_WIDTH,
			.scaler.outheight = FIRST_SENSOR_HEIGHT,
			.picWidth = FIRST_SENSOR_WIDTH,
			.picHeight = FIRST_SENSOR_HEIGHT,
		},
	},
#if (SENSOR_NUM >= 2)
	{
		.index = RAW_FS_CHN1_INDEX,
		.fs_chn_attr = {
			.pixFmt = PIX_FMT_RAW16,
			.nrVBs = 1,
			.type = FS_PHY_CHANNEL,
			.crop.top = 0,
			.crop.left = 0,
			.crop.width = SECOND_SENSOR_WIDTH,
			.crop.height = SECOND_SENSOR_HEIGHT,
			.scaler.enable = 1,
			.scaler.outwidth = SECOND_SENSOR_WIDTH,
			.scaler.outheight = SECOND_SENSOR_HEIGHT,
			.picWidth = SECOND_SENSOR_WIDTH,
			.picHeight = SECOND_SENSOR_HEIGHT,
		},
	},
#endif
#if (SENSOR_NUM >= 3)
	{
		.index = RAW_FS_CHN2_INDEX,
		.fs_chn_attr = {
			.pixFmt = PIX_FMT_RAW16,
			.nrVBs = 1,
			.type = FS_PHY_CHANNEL,
			.crop.top = 0,
			.crop.left = 0,
			.crop.width = THIRD_SENSOR_WIDTH,
			.crop.height = THIRD_SENSOR_HEIGHT,
			.scaler.enable = 1,
			.scaler.outwidth = THIRD_SENSOR_WIDTH,
			.scaler.outheight = THIRD_SENSOR_HEIGHT,
			.picWidth = THIRD_SENSOR_WIDTH,
			.picHeight = THIRD_SENSOR_HEIGHT,
		},
	},
#endif
#if (SENSOR_NUM >= 4)
	{
		.index = RAW_FS_CHN3_INDEX,
		.fs_chn_attr = {
			.pixFmt = PIX_FMT_RAW16,
			.nrVBs = 1,
			.type = FS_PHY_CHANNEL,
			.crop.top = 0,
			.crop.left = 0,
			.crop.width = FOURTH_SENSOR_WIDTH,
			.crop.height = FOURTH_SENSOR_HEIGHT,
			.scaler.enable = 1,
			.scaler.outwidth = FOURTH_SENSOR_WIDTH,
			.scaler.outheight = FOURTH_SENSOR_HEIGHT,
			.picWidth = FOURTH_SENSOR_WIDTH,
			.picHeight = FOURTH_SENSOR_HEIGHT,
		},
	},
#endif
};

static const uint32_t raw_sensor_width[] = {
	FIRST_SENSOR_WIDTH,
#if (SENSOR_NUM >= 2)
	SECOND_SENSOR_WIDTH,
#endif
#if (SENSOR_NUM >= 3)
	THIRD_SENSOR_WIDTH,
#endif
#if (SENSOR_NUM >= 4)
	FOURTH_SENSOR_WIDTH,
#endif
};

static const uint32_t raw_sensor_height[] = {
	FIRST_SENSOR_HEIGHT,
#if (SENSOR_NUM >= 2)
	SECOND_SENSOR_HEIGHT,
#endif
#if (SENSOR_NUM >= 3)
	THIRD_SENSOR_HEIGHT,
#endif
#if (SENSOR_NUM >= 4)
	FOURTH_SENSOR_HEIGHT,
#endif
};

/* 运行时查询 sensor 真实输出分辨率。
 * t32p_s1 的 sample-common.h 在构建期被统一 patch 成缩放输出（gc8613a
 * 3840x2160 -> 1920x1080），但 raw 通道按 sensor 原生分辨率出帧；SDK
 * 2026-11-04 版起 VBMCreatePool 强校验 fixed pool >= 原生帧大小，否则报
 * "fixed mem size too small" 且 EnableChn 失败，一个 raw 文件都不会生成
 * （2026-11-10 起 t32p_s1 六格 sample-GetRawFrame 全 FAIL 的根因）。 */
static int sample_query_sensor_size(uint32_t sensor_index, uint32_t *width, uint32_t *height)
{
	IMPISPSENSORAttr attr;
	int ret;

	memset(&attr, 0, sizeof(attr));
	ret = IMP_ISP_Tuning_GetSensorAttr((IMPVI_NUM)sensor_index, &attr);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetSensorAttr(%u) failed: %d\n", sensor_index, ret);
		return -1;
	}
	if (attr.width == 0 || attr.height == 0) {
		IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetSensorAttr(%u) invalid size %ux%u\n",
			sensor_index, attr.width, attr.height);
		return -1;
	}

	*width = attr.width;
	*height = attr.height;
	return 0;
}

static int sample_create_raw_channel(int chn_num, IMPFSChnAttr *attr, const IMPFixedBufPool *fixed_pool)
{
	int ret;

	ret = IMP_FrameSource_CreateChn_Ext(chn_num, attr, fixed_pool);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_FrameSource_CreateChn_Ext(%d) failed: %d\n", chn_num, ret);
		return ret;
	}

	ret = IMP_FrameSource_SetChnAttr(chn_num, attr);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_FrameSource_SetChnAttr(%d) failed: %d\n", chn_num, ret);
		sample_destroy_raw_channel(chn_num);
		return ret;
	}

	ret = IMP_FrameSource_EnableChn(chn_num);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_FrameSource_EnableChn(%d) failed: %d\n", chn_num, ret);
		sample_destroy_raw_channel(chn_num);
		return ret;
	}

	return 0;
}

static int sample_destroy_raw_channel(int chn_num)
{
	int ret = 0;

	ret = IMP_FrameSource_DisableChn(chn_num);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_FrameSource_DisableChn(%d) failed\n", chn_num);
		return ret;
	}

	ret = IMP_FrameSource_DestroyChn(chn_num);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_FrameSource_DestroyChn(%d) failed\n", chn_num);
		return ret;
	}

	return ret;
}

#if SAVE_RAW_ENABLE
static int sample_write_all(int fd, const void *data, uint32_t size)
{
	const uint8_t *buffer = data;
	size_t written = 0;

	while (written < size) {
		ssize_t ret = write(fd, buffer + written, size - written);

		if (ret < 0) {
			if (errno == EINTR) {
				continue;
			}
			return -1;
		}
		if (ret == 0) {
			errno = EIO;
			return -1;
		}
		written += (size_t)ret;
	}

	return 0;
}

static int sample_write_raw_file(const char *path, uint8_t sensor_index, uint32_t frame_index, const void *data, uint32_t size)
{
	char frame_path[64];
	int frame_fd;
	int ret;

	ret = snprintf(frame_path, sizeof(frame_path), path, sensor_index, frame_index);
	if (ret < 0 || (size_t)ret >= sizeof(frame_path)) {
		IMP_LOG_ERR(TAG, "frame path is too long for frame %u\n", frame_index);
		return -1;
	}

	frame_fd = open(frame_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (frame_fd < 0) {
		IMP_LOG_ERR(TAG, "open %s failed: %s\n", frame_path, strerror(errno));
		return -1;
	}

	ret = sample_write_all(frame_fd, data, size);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "write frame %u to %s failed: %s\n", frame_index, frame_path, strerror(errno));
	}

	if (close(frame_fd) < 0) {
		IMP_LOG_ERR(TAG, "close %s failed: %s\n", frame_path, strerror(errno));
		ret = -1;
	}

	return ret;
}
#endif /* SAVE_RAW_ENABLE */

static int sample_capture_raw_frames_t32pro(uint32_t sensor_index, uint32_t width, uint32_t height, uint32_t frame_count, const char *path)
{
	IMPFixedBufPool fixed_pool;
	IMPFSChnAttr chn_attr;
	uint32_t required_size = 0;
	struct chn_conf *raw_channel;
	IMPFrameInfo *frame = NULL;
	uint32_t frame_index;
	uint32_t attempt;
	int chn_num;
	int ret;
	int status = 0;

	raw_channel = &raw_channels[sensor_index];
	chn_num = raw_channel->index;

	/* 编译期宏可能被缩放 patch 过，raw 通道一律以运行时查到的 sensor
	 * 原生分辨率为准申请内存与配置通道；查询失败回落宏值。 */
	chn_attr = raw_channel->fs_chn_attr;
	if (sample_query_sensor_size(sensor_index, &width, &height) == 0) {
		if (width != chn_attr.picWidth || height != chn_attr.picHeight) {
			IMP_LOG_INFO(TAG, "sensor %u native %ux%u differs from build config %ux%u, using native size\n",
				sensor_index, width, height, chn_attr.picWidth, chn_attr.picHeight);
		}
		chn_attr.crop.width = width;
		chn_attr.crop.height = height;
		chn_attr.scaler.outwidth = width;
		chn_attr.scaler.outheight = height;
		chn_attr.picWidth = width;
		chn_attr.picHeight = height;
	}

	required_size = width * height * 2U * chn_attr.nrVBs;
	ret = IMP_ISP_RawCaptureRequestBuffer((IMPVI_NUM)sensor_index, required_size, &fixed_pool);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_ISP_RawCaptureRequestBuffer(%u) failed: %d\n", sensor_index, ret);
		goto End;
	}

	ret = sample_create_raw_channel(chn_num, &chn_attr, &fixed_pool);
	if (ret < 0) {
		goto destroy_channel;
	}

	ret = IMP_FrameSource_SetFrameDepthCopyType(chn_num, 1);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_FrameSource_SetFrameDepthCopyType(%d) failed: %d\n", chn_num, ret);
		goto destroy_channel;
	}

	ret = IMP_FrameSource_SetFrameDepth(chn_num, raw_channel->fs_chn_attr.nrVBs);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_FrameSource_SetFrameDepth(%d,%d) failed: %d\n", chn_num, raw_channel->fs_chn_attr.nrVBs, ret);
		goto depth_failed;
	}

	for (frame_index = 0; frame_index < frame_count; frame_index++) {
		for (attempt = 0; attempt < RAW_CAPTURE_MAX_RETRY; attempt++) {
			frame = NULL;
			ret = IMP_FrameSource_GetFrame(chn_num, &frame);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "IMP_FrameSource_GetFrame(%d) frame %u/%u failed: %d\n",
					chn_num, frame_index + 1, frame_count, ret);
				break;
			}
			if (frame != NULL)
				break;
			usleep(RAW_CAPTURE_RETRY_DELAY_US);
		}

		if (ret < 0 || frame == NULL) {
			IMP_LOG_ERR(TAG, "raw frame %u/%u not ready after %d retries\n",
				frame_index + 1, frame_count, RAW_CAPTURE_MAX_RETRY);
			status = (ret < 0) ? ret : -1;
			break;
		}

		if (frame != NULL) {
#if SAVE_RAW_ENABLE
			sample_write_raw_file(path, sensor_index, frame_index, (void *)(uintptr_t)frame->virAddr, frame->size);
#endif

			ret = IMP_FrameSource_ReleaseFrame(chn_num, frame);
			frame = NULL;
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "IMP_FrameSource_ReleaseFrame(%d) frame %u/%u failed: %d\n", chn_num, frame_index + 1, frame_count, ret);
			}
		}
	}

	if (frame != NULL) {
		ret = IMP_FrameSource_ReleaseFrame(chn_num, frame);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_ReleaseFrame(%d) during cleanup failed: %d\n", chn_num, ret);
		}
	}

depth_failed:
	ret = IMP_FrameSource_SetFrameDepth(chn_num, 0);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_FrameSource_SetFrameDepth(%d,0) failed: %d\n", chn_num, ret);
	}

destroy_channel:
	ret = sample_destroy_raw_channel(chn_num);

End:
	ret = IMP_ISP_RawCaptureFreeBuffer(sensor_index);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_ISP_RawCaptureFreeBuffer failed: %d\n", ret);
		if (status == 0)
			status = ret;
	}

	/* 以前无条件 return 0，任何错误都变成"成功但没产物"，上层只能判输出缺失 */
	return status;
}

static int sample_capture_raw_frames_snapraw(uint32_t sensor_index, uint32_t frame_count, const char *path)
{
	struct frame_snap_raw snap_param;
	const uint8_t *raw_base;
	size_t total_size;
	uint32_t frame_index;
	int ret;
	int status = 0;

	memset(&snap_param, 0, sizeof(snap_param));
	snap_param.vinum = (int)sensor_index;
	snap_param.total_cnt = (int)frame_count;
	snap_param.raw_type = RAW_SNAP_RAW_TYPE_16;
	snap_param.wdr_rawmode = RAW_SNAP_WDR_LONG;

	ret = IMP_FrameSource_SnapRaw_Start(&snap_param);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_FrameSource_SnapRaw_Start(%u) failed: %d\n", sensor_index, ret);
		return ret;
	}

	if (snap_param.vaddr == 0 || snap_param.size <= 0 || snap_param.total_cnt <= 0) {
		IMP_LOG_ERR(TAG, "invalid snap raw result: vaddr=0x%x size=%d total_cnt=%d\n",
			snap_param.vaddr, snap_param.size, snap_param.total_cnt);
		status = -1;
		goto out;
	}

	total_size = (size_t)snap_param.size * (size_t)snap_param.total_cnt;
	if (snap_param.total_cnt != 0 && total_size / (size_t)snap_param.total_cnt != (size_t)snap_param.size) {
		IMP_LOG_ERR(TAG, "snap raw payload overflow: frame=%d total=%d\n",
			snap_param.size, snap_param.total_cnt);
		status = -1;
		goto out;
	}

	raw_base = (const uint8_t *)(uintptr_t)snap_param.vaddr;
	ret = IMP_Buf_FlushCache((void *)raw_base, total_size, DMA_FROM_DEVICE);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_Buf_FlushCache failed: %d\n", ret);
	}

	for (frame_index = 0; frame_index < (uint32_t)snap_param.total_cnt; frame_index++) {
#if SAVE_RAW_ENABLE
		const uint8_t *frame_ptr = raw_base + ((size_t)frame_index * (size_t)snap_param.size);

		ret = sample_write_raw_file(path, sensor_index, frame_index, frame_ptr, (uint32_t)snap_param.size);
		if (ret < 0 && status == 0) {
			status = ret;
		}
#endif
	}

out:
	ret = IMP_FrameSource_SnapRaw_End();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_FrameSource_SnapRaw_End failed: %d\n", ret);
		if (status == 0) {
			status = ret;
		}
	}

	return status;
}

static int sample_capture_raw_frames(uint32_t sensor_index, uint32_t width, uint32_t height, uint32_t frame_count, const char *path)
{
	IMP_CPUType cpu_type = sample_system_get_cpuinfo();

	switch (cpu_type) {
	case SAMPLE_CPU_TYPE_T32PRO:
	case SAMPLE_CPU_TYPE_CW080:
		return sample_capture_raw_frames_t32pro(sensor_index, width, height, frame_count, path);
	case SAMPLE_CPU_TYPE_T32:
	case SAMPLE_CPU_TYPE_T33:
		return sample_capture_raw_frames_snapraw(sensor_index, frame_count, path);
	case SAMPLE_CPU_TYPE_UNKNOWN:
	default:
		IMP_LOG_ERR(TAG, "unsupported cpu type '%s' for raw capture\n",
			sample_system_cpu_type_name(cpu_type));
		return -1;
	}
}

int main(void)
{
	int ret;
	uint32_t sensor_index;

	/* Step.1 System init */
	ret = sample_system_init();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "System init failed: %d\n", ret);
		return -1;
	}

	/* Step.2 FrameSource init */
	ret = sample_framesource_init();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "FrameSource init failed: %d\n", ret);
		return -1;
	}

	/* Step.3 Get frame */
	usleep(1000 * 1000); /* Wait for 1s to ensure the frame is ready. */
	for (sensor_index = 0; sensor_index < SENSOR_NUM; sensor_index++) {
		ret = sample_capture_raw_frames(sensor_index, raw_sensor_width[sensor_index], raw_sensor_height[sensor_index], RAW_CAPTURE_FRAME_COUNT, RAW_CAPTURE_PATH);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "Raw capture failed: %d\n", ret);
			return -1;
		}
	}

	/* Step.4 FrameSource exit */
	ret = sample_framesource_exit();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "FrameSource exit failed: %d\n", ret);
		return -1;
	}

	/* Step.5 System exit */
	ret = sample_system_exit();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "System exit failed: %d\n", ret);
		return -1;
	}

	return 0;
}
