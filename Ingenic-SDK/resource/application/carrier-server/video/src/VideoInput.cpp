/*
 * Ingenic IMP RTSPServer VideoInput
 *
 * Copyright (C) 2022 Ingenic Semiconductor Co.,Ltd
 * Author: XXX <xxx@ingenic.com>
 */

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>
#include <stdlib.h>
#include <limits.h>
#include <time.h>
#include <math.h>
#include <sys/ioctl.h>
#include <sys/prctl.h>
#include <iostream>
#include <ios>

#include <imp/imp_log.h>
#include <imp/imp_common.h>
#include <imp/imp_system.h>
#include <imp/imp_utils.h>
#include <imp/imp_framesource.h>
#include <imp/imp_encoder.h>
#include <imp/imp_isp.h>

#ifdef PERSONVEH
#include <ivs/ivs_common.h>
#include <ivs/ivs_interface.h>
#include <ivs/ivs_inf_multiobjectDet.h>
#endif

#include "Options.hh"
#include "VideoInput.hh"
#include "H264VideoStreamSource.hh"
#include "H265VideoStreamSource.hh"
#include "videoinput.h"
#define TAG	"VideoInput"
#include "OSDStringShow.hh"

#ifdef WEB_SERVER
extern "C" int webserver_deinit(void);
#endif

/* The SDK exports this data-only ISPOSD update entry point but does not
 * declare it in the installed public headers. */
extern "C" int IMP_OSD_UpdateRgnAttrData_ISP(int chn, int handle,
	IMPIspOsdAttrAsm *attr);

#define msleep(x) usleep((x)*1000)

#ifdef CARRIER_ENABLE_FRAME_INJECT_YUV
#ifndef CARRIER_FRAME_INJECT_SOURCE_CHANNEL
#define CARRIER_FRAME_INJECT_SOURCE_CHANNEL 0
#endif
#if CARRIER_FRAME_INJECT_SOURCE_CHANNEL != 0 && \
	CARRIER_FRAME_INJECT_SOURCE_CHANNEL != 3 && \
	CARRIER_FRAME_INJECT_SOURCE_CHANNEL != 6 && \
	CARRIER_FRAME_INJECT_SOURCE_CHANNEL != 9
#error "CARRIER_FRAME_INJECT_SOURCE_CHANNEL must be 0, 3, 6, or 9"
#endif
#define JZ_INJECT_SOURCE_CHANNEL CARRIER_FRAME_INJECT_SOURCE_CHANNEL
#endif

#ifdef PERSONVEH
#if (defined(PERSONVEH_GETFRAME_SNAP) && defined(PERSONVEH_GETFRAME_COPY)) || \
	(defined(PERSONVEH_GETFRAME_SNAP) && defined(PERSONVEH_GETFRAME_NOCOPY)) || \
	(defined(PERSONVEH_GETFRAME_COPY) && defined(PERSONVEH_GETFRAME_NOCOPY))
#error "Only one personveh frame grab mode can be selected"
#endif

#define PERSONVEH_FRAME_GRAB_SNAP 0
#define PERSONVEH_FRAME_GRAB_GETFRAME_COPY 1
#define PERSONVEH_FRAME_GRAB_GETFRAME_NOCOPY 2

#if defined(PERSONVEH_GETFRAME_SNAP)
#define PERSONVEH_FRAME_GRAB_MODE PERSONVEH_FRAME_GRAB_SNAP
#elif defined(PERSONVEH_GETFRAME_COPY)
#define PERSONVEH_FRAME_GRAB_MODE PERSONVEH_FRAME_GRAB_GETFRAME_COPY
#elif defined(PERSONVEH_GETFRAME_NOCOPY)
#define PERSONVEH_FRAME_GRAB_MODE PERSONVEH_FRAME_GRAB_GETFRAME_NOCOPY
#else
#define PERSONVEH_FRAME_GRAB_MODE PERSONVEH_FRAME_GRAB_SNAP
#endif

#ifndef PERSONVEH_GETFRAME_DEPTH
#define PERSONVEH_GETFRAME_DEPTH 1
#endif

#if PERSONVEH_GETFRAME_DEPTH <= 0
#error "PERSONVEH_GETFRAME_DEPTH must be greater than 0"
#endif

#define PERSONVEH_ALIGN16(value) (((value) + 15) & ~15)

static const char *personveh_frame_grab_mode_name(void)
{
#if PERSONVEH_FRAME_GRAB_MODE == PERSONVEH_FRAME_GRAB_GETFRAME_COPY
	return "IMP_FrameSource_GetFrame(copy)";
#elif PERSONVEH_FRAME_GRAB_MODE == PERSONVEH_FRAME_GRAB_GETFRAME_NOCOPY
	return "IMP_FrameSource_GetFrame(nocopy)";
#else
	return "IMP_FrameSource_SnapFrame";
#endif
}

struct PersonvehFrameGrabber {
	int chn;
	int width;
	int height;
	int frame_depth_enabled;
	int copy_type_set;
	unsigned char *snap_buf;
	IMPFrameInfo snap_frame;
	IMPFrameInfo *get_frame;

	PersonvehFrameGrabber()
		: chn(-1), width(0), height(0), frame_depth_enabled(0),
		  copy_type_set(0), snap_buf(NULL), get_frame(NULL)
	{
		memset(&snap_frame, 0, sizeof(snap_frame));
	}

	~PersonvehFrameGrabber()
	{
		deinit();
	}

	int init(int fs_chn, int frame_width, int frame_height)
	{
		int ret = 0;

		chn = fs_chn;
		width = frame_width;
		height = frame_height;

#if PERSONVEH_FRAME_GRAB_MODE == PERSONVEH_FRAME_GRAB_SNAP
		snap_buf = (unsigned char *)malloc(width * PERSONVEH_ALIGN16(height) * 3 / 2);
		if (snap_buf == NULL) {
			IMP_LOG_ERR(TAG, "malloc personveh snap frame buffer failed\n");
			return -1;
		}
#else
		ret = IMP_FrameSource_SetFrameDepthCopyType(
			chn,
			PERSONVEH_FRAME_GRAB_MODE == PERSONVEH_FRAME_GRAB_GETFRAME_NOCOPY);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_SetFrameDepthCopyType(%d) failed\n", chn);
			return ret;
		}
		copy_type_set = 1;

		ret = IMP_FrameSource_SetFrameDepth(chn, PERSONVEH_GETFRAME_DEPTH);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_SetFrameDepth(%d,%d) failed\n",
				    chn, PERSONVEH_GETFRAME_DEPTH);
			return ret;
		}
		frame_depth_enabled = 1;
#endif

		IMP_LOG_DBG(TAG, "personveh frame grab mode: %s\n", personveh_frame_grab_mode_name());
		return 0;
	}

	int grab(IMPFrameInfo **frame)
	{
		int ret = 0;

		if (frame == NULL) {
			IMP_LOG_ERR(TAG, "%s(%d): null frame output parameter\n", __func__, __LINE__);
			return -1;
		}

#if PERSONVEH_FRAME_GRAB_MODE == PERSONVEH_FRAME_GRAB_SNAP
		memset(&snap_frame, 0, sizeof(snap_frame));
		ret = IMP_FrameSource_SnapFrame(chn, PIX_FMT_NV12, width, height, snap_buf, &snap_frame);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "%s(%d): IMP_FrameSource_SnapFrame(chn=%d) failed: %d\n",
				__func__, __LINE__, chn, ret);
			return ret;
		}
		snap_frame.virAddr = (uint32_t)snap_buf;
		*frame = &snap_frame;
#else
		/* A successful GetFrame owns one SDK frame until release().  Do not
		 * overwrite the outstanding pointer if a caller breaks that contract. */
		if (get_frame != NULL) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_GetFrame(%d) called before ReleaseFrame\n", chn);
			return -1;
		}
		ret = IMP_FrameSource_GetFrame(chn, &get_frame);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "%s(%d): IMP_FrameSource_GetFrame(chn=%d) failed: %d\n",
				__func__, __LINE__, chn, ret);
			return ret;
		}
		if (get_frame == NULL) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_GetFrame(%d) returned null frame\n", chn);
			return -1;
		}
		*frame = get_frame;
#endif

		return 0;
	}

	void release()
	{
#if PERSONVEH_FRAME_GRAB_MODE != PERSONVEH_FRAME_GRAB_SNAP
		if (get_frame != NULL) {
			int ret = IMP_FrameSource_ReleaseFrame(chn, get_frame);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "IMP_FrameSource_ReleaseFrame(%d) failed\n", chn);
			}
			get_frame = NULL;
		}
#endif
	}

	void deinit()
	{
#if PERSONVEH_FRAME_GRAB_MODE == PERSONVEH_FRAME_GRAB_SNAP
		if (snap_buf != NULL) {
			free(snap_buf);
			snap_buf = NULL;
		}
#else
		release();
		if (frame_depth_enabled) {
			int ret = IMP_FrameSource_SetFrameDepth(chn, 0);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "IMP_FrameSource_SetFrameDepth(%d,0) failed\n", chn);
			}
			frame_depth_enabled = 0;
		}
		if (copy_type_set) {
			int ret = IMP_FrameSource_SetFrameDepthCopyType(chn, 0);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "IMP_FrameSource_SetFrameDepthCopyType(%d,0) failed\n", chn);
			}
			copy_type_set = 0;
		}
#endif
	}
};
#endif

#define timeStampDataLen 20
#define JZ_RTP_WALLCLOCK_REBASE_THRESHOLD_US 500000LL
#define fpsStampDataLen 32

static bool validStreamIndex(int stream)
{
	return stream >= 0 && stream < MAX_STREAM_CNT;
}

int isivs =1;
int ischangeRcModeThread1 =1;
#ifdef CARRIER_ENABLE_CLI
int iscmd = 1;
#endif
int isispautotuning =1;
int isisposd =1;
extern int g_autoir_enable;  // 0=不自动切换, 1=自动切换, 定义在 Options.cpp
int ivsfps =0;
int sdk_is_init =0;
static IMPSensorInfo g_sensor_info_cache[4];
static unsigned int autoir_glo_rg = 256;
static unsigned int autoir_glo_bg = 256;
static unsigned int autoir_sat = 0;
static unsigned int autoir_bv = 0;

// sensor BV 阈值结构体
typedef struct {
	const char *name;
	int  night_bv;   // 白天→夜景 BV 阈值, -1=禁用
	int  day_bv;     // 夜景→白天 BV 阈值
	int  rgb_diff;
	int  bg_diff;
	int  sat;
} autoir_threshold_t;
// sensor 阈值查找表，night_bv=-1 表示禁用该 sensor 的日夜切换, BV 范围: 1063310 ~ 1137485
static const autoir_threshold_t g_autoir_table[] = {
	{ "gc8613a",    1075000,   1125000,  48,       30,      23  },
	{ "gc5603",     -1,        -1,       -1,       -1,      -1  },
	{ "sc231hai",   -1,        -1,       -1,       -1,      -1  },
	{ "__default",  -1,        -1,       -1,       -1,      -1  },
	{ NULL,         0,         0,        0,        0,       0   },
};

static const autoir_threshold_t* autoir_lookup(const char *name)
{
	for (int i = 0; g_autoir_table[i].name; i++)
		if (strcmp(name, g_autoir_table[i].name) == 0)
			return &g_autoir_table[i];
	for (int i = 0; g_autoir_table[i].name; i++)
		if (strcmp(g_autoir_table[i].name, "__default") == 0)
			return &g_autoir_table[i];
	return NULL;
}
#define AUTOIR_COUNT_LIMIT 15
#define AUTOIR_AE_STABLE_TARGET_THRESHOLD 2
#define AUTOIR_AE_STABLE_BV_THRESHOLD 3000

static void *timeStampData = NULL;
static int timeStampDatasize;
static void *fpsStampData = NULL;
static int fpsStampDatasize;
static void *bitrateStampData = NULL;
static int bitrateStampDatasize;
static void *StringStampData = NULL;
static int StringStampDatasize;

char Time_Data_Str[timeStampDataLen];
char Fps_Data_Str[fpsStampDataLen];

static IMPOSDRgnAttr rIspOsdAttr;

static int autoir_set_ircut(int enable)
{
	int fd = -1, fd0 = -1, fd1 = -1;
	int gpio0 = 61;
	int gpio1 = 62;
	char tmp[128];
	char on[4], off[4];

	if (!access("/tmp/setir", 0)) {
		if (!enable) {
			system("/tmp/setir 0 1");
		} else {
			system("/tmp/setir 1 0");
		}
		return 0;
	}

	fd = open("/sys/class/gpio/export", O_WRONLY);
	if (fd < 0) {
		IMP_LOG_ERR(TAG, "open /sys/class/gpio/export failed\n");
		return -1;
	}

	snprintf(tmp, sizeof(tmp), "%d", gpio0);
	write(fd, tmp, strlen(tmp));
	snprintf(tmp, sizeof(tmp), "%d", gpio1);
	write(fd, tmp, strlen(tmp));
	close(fd);

	snprintf(tmp, sizeof(tmp), "/sys/class/gpio/gpio%d/direction", gpio0);
	fd0 = open(tmp, O_RDWR);
	snprintf(tmp, sizeof(tmp), "/sys/class/gpio/gpio%d/direction", gpio1);
	fd1 = open(tmp, O_RDWR);
	if (fd0 < 0 || fd1 < 0)
		goto err;
	write(fd0, "out", 3);
	write(fd1, "out", 3);
	close(fd0);
	close(fd1);
	fd0 = -1;
	fd1 = -1;

	snprintf(tmp, sizeof(tmp), "/sys/class/gpio/gpio%d/active_low", gpio0);
	fd0 = open(tmp, O_RDWR);
	snprintf(tmp, sizeof(tmp), "/sys/class/gpio/gpio%d/active_low", gpio1);
	fd1 = open(tmp, O_RDWR);
	if (fd0 < 0 || fd1 < 0)
		goto err;
	write(fd0, "0", 1);
	write(fd1, "0", 1);
	close(fd0);
	close(fd1);
	fd0 = -1;
	fd1 = -1;

	snprintf(tmp, sizeof(tmp), "/sys/class/gpio/gpio%d/value", gpio0);
	fd0 = open(tmp, O_RDWR);
	snprintf(tmp, sizeof(tmp), "/sys/class/gpio/gpio%d/value", gpio1);
	fd1 = open(tmp, O_RDWR);
	if (fd0 < 0 || fd1 < 0)
		goto err;

	snprintf(on, sizeof(on), "%d", enable ? 1 : 0);
	snprintf(off, sizeof(off), "%d", enable ? 0 : 1);
	write(fd0, "0", 1);
	usleep(10 * 1000);
	write(fd0, on, strlen(on));
	write(fd1, off, strlen(off));
	if (!enable) {
		usleep(10 * 1000);
		write(fd0, off, strlen(off));
	}

	if (fd0 >= 0) close(fd0);
	if (fd1 >= 0) close(fd1);
	return 0;
err:
	IMP_LOG_ERR(TAG, "%s(%d): open ircut gpio%d/gpio%d control node failed: %s\n",
		__func__, __LINE__, gpio0, gpio1, strerror(errno));
	if (fd0 >= 0) close(fd0);
	if (fd1 >= 0) close(fd1);
	return -1;
}

static unsigned int autoir_max3(unsigned int a, unsigned int b, unsigned int c)
{
	unsigned int max = a;
	if (b > max) max = b;
	if (c > max) max = c;
	return max;
}

static unsigned int autoir_min3(unsigned int a, unsigned int b, unsigned int c)
{
	unsigned int min = a;
	if (b < min) min = b;
	if (c < min) min = c;
	return min;
}

static int autoir_get_awb_statistics(void)
{
	int ret = 0;
	unsigned int avg_r = 0, avg_g = 0, avg_b = 0;
	unsigned int sum_r = 0, sum_g = 0, sum_b = 0;
	unsigned int drop_count = 0;
	IMPISPAWBStatisInfo awb_zone;
	int i = 0, j = 0;

	ret = IMP_ISP_Tuning_GetAwbStatistics(IMPVI_MAIN, &awb_zone);
	if (ret != 0) {
		return 0;
	}

	for (i = 0; i < 15; i++) {
		for (j = 0; j < 15; j++) {
			unsigned int r = awb_zone.awb_r.zone[i][j];
			unsigned int g = awb_zone.awb_g.zone[i][j];
			unsigned int b = awb_zone.awb_b.zone[i][j];
			if (r == 255 || g == 255 || b == 255 || r == 0 || g == 0 || b == 0) {
				drop_count++;
				continue;
			}
			sum_r += r;
			sum_g += g;
			sum_b += b;
		}
	}

	if (drop_count == 225 || sum_g == 0) {
		autoir_glo_rg = 256;
		autoir_glo_bg = 256;
		autoir_sat = 0;
		return 0;
	}

	avg_r = (unsigned int)((double)sum_r / (225.0 - drop_count) * 4.0);
	avg_g = (unsigned int)((double)sum_g / (225.0 - drop_count) * 4.0);
	avg_b = (unsigned int)((double)sum_b / (225.0 - drop_count) * 4.0);
	if ((avg_r > avg_g) && (avg_b > avg_g)) {
		autoir_sat = 0;
	} else {
		autoir_sat = autoir_max3(avg_r, avg_g, avg_b) - autoir_min3(avg_r, avg_g, avg_b);
	}

	autoir_glo_rg = (unsigned int)((double)sum_r / (double)sum_g * 256.0);
	autoir_glo_bg = (unsigned int)((double)sum_b / (double)sum_g * 256.0);
	return 0;
}

static int autoir_get_ae_stable_stage(void)
{
	int ret = 0;
	unsigned int bv0 = 0, bv1 = 0;
	IMPISPAeOnlyReadAttr aeinfo;

	ret = IMP_ISP_Tuning_GetAeOnlyReadAttr(IMPVI_MAIN, &aeinfo);
	bv0 = aeinfo.bv;
	usleep(100000);
	ret += IMP_ISP_Tuning_GetAeOnlyReadAttr(IMPVI_MAIN, &aeinfo);
	bv1 = aeinfo.bv;
	if (ret != 0) {
		return 0;
	}

	autoir_bv = bv1;
	if (aeinfo.stable == 1) {
		return 3;
	}
	if (AUTOIR_AE_STABLE_TARGET_THRESHOLD > (unsigned int)abs((int)aeinfo.ae_mean - (int)aeinfo.target)) {
		return 2;
	}
	if (AUTOIR_AE_STABLE_BV_THRESHOLD > ((bv0 > bv1) ? (bv0 - bv1) : (bv1 - bv0))) {
		return 1;
	}
	return 0;
}

#define JZ_ISP_OSD_CHANNELS 4

static int g_isp_osd_timehandle[JZ_ISP_OSD_CHANNELS] = {-1, -1, -1, -1};
static int g_isp_osd_fpshandle[JZ_ISP_OSD_CHANNELS] = {-1, -1, -1, -1};
static int g_isp_osd_bitratehandle[JZ_ISP_OSD_CHANNELS] = {-1, -1, -1, -1};
static int g_isp_osd_stringhandle[JZ_ISP_OSD_CHANNELS] = {-1, -1, -1, -1};

static OSDStringShow *gOSDTimeStampByStream[MAX_STREAM_CNT] = {NULL};
static OSDStringShow *gOSDFPSShowByStream[MAX_STREAM_CNT] = {NULL};
static OSDStringShow *gOSDRATEShowByStream[MAX_STREAM_CNT] = {NULL};
static OSDStringShow *gOSDStringShowByStream[MAX_STREAM_CNT] = {NULL};
static bool gIpuOsdGroupCreated[MAX_STREAM_CNT] = {false};
static bool gIpuOsdGroupStarted[MAX_STREAM_CNT] = {false};
enum {
	JZ_IPU_DRAW_LINE = 0,
	JZ_IPU_DRAW_RECT = 1,
	JZ_IPU_DRAW_PIC = 2,
	JZ_IPU_DRAW_COVER = 3,
	JZ_IPU_DRAW_REGION_COUNT = 4
};
struct JzIpuDrawRegionState {
	IMPRgnHandle handle;
	bool configured;
	bool visible;
	int width;
	int height;
};
static JzIpuDrawRegionState gIpuDrawRegion[MAX_STREAM_CNT][JZ_IPU_DRAW_REGION_COUNT] = {};
static bool gIspOsdVisible[JZ_ISP_OSD_CHANNELS][6] = {{false}};
static bool gIspOsdConfigured[JZ_ISP_OSD_CHANNELS][6] = {{false}};
enum {
	JZ_IPU_OSD_TIMESTAMP = 0,
	JZ_IPU_OSD_FPS = 1,
	JZ_IPU_OSD_BITRATE = 2,
	JZ_IPU_OSD_STRING = 3,
	JZ_IPU_OSD_REGION_COUNT = 4
};
static bool gIpuOsdVisible[MAX_STREAM_CNT][JZ_IPU_OSD_REGION_COUNT] = {{false}};
static pthread_mutex_t g_osd_state_mutex = PTHREAD_MUTEX_INITIALIZER;

/* Console statistics are independent from the OSD visibility state.  OSD
 * FPS/bitrate are opt-in, while the serial diagnostics remain enabled by
 * default and can be silenced with the matching CLI command. */
static bool gConsoleFpsEnabled[MAX_STREAM_CNT] = {
	true, true, true, true, true, true,
	true, true, true, true, true, true
};
static bool gConsoleBitrateEnabled[MAX_STREAM_CNT] = {
	true, true, true, true, true, true,
	true, true, true, true, true, true
};

struct JzOsdStateSnapshot {
	bool timestamp;
	bool fps;
	bool bitrate;
	bool string;
	char text[gStringOSDSize];
};

static void __jz_osd_snapshot(int stream, JzOsdStateSnapshot *snapshot)
{
	if (snapshot == NULL || !validStreamIndex(stream))
		return;
	pthread_mutex_lock(&g_osd_state_mutex);
	snapshot->timestamp = gTimeStampEn && VideoInput::fontIsOn[stream];
	snapshot->fps = gFPSShowEn && FPSShowIsOn[stream];
	snapshot->bitrate = gBitrateShowEn && BitrateShowIsOn[stream];
	snapshot->string = gStringOSDEn[stream] && gStringOSD[0] != '\0';
	strncpy(snapshot->text, gStringOSD, sizeof(snapshot->text) - 1);
	snapshot->text[sizeof(snapshot->text) - 1] = '\0';
	pthread_mutex_unlock(&g_osd_state_mutex);
}

static bool __jz_is_main_channel(int stream)
{
	return stream == 0 || stream == 3 || stream == 6 || stream == 9;
}

static bool __jz_is_direct_main_channel(int stream)
{
	int sensor;
	if (!__jz_is_main_channel(stream))
		return false;
	sensor = stream / 3;
	return sensor < gconf_sensor_num && sensor < gconf_direct_mode;
}

static bool __jz_is_inject_source_channel(int stream)
{
#ifdef CARRIER_ENABLE_FRAME_INJECT_YUV
	return stream == CARRIER_FRAME_INJECT_SOURCE_CHANNEL;
#else
	(void)stream;
	return false;
#endif
}

static bool __jz_is_isp_osd_channel(int stream)
{
	return __jz_is_main_channel(stream) && !gconf_main_ipuosd &&
		!__jz_is_inject_source_channel(stream);
}

static bool __jz_is_ipu_osd_channel(int stream)
{
	/* The third FrameSource output is a raw/algorithm-only path.  It is
	 * intentionally not connected to an encoder or an OSD group, matching the
	 * legacy carrier-server pipeline. */
	if (stream == 2 || stream == 5 || stream == 8 || stream == 11)
		return false;
	if (stream == 1 || stream == 4 || stream == 7 || stream == 10)
		return true;
	return __jz_is_main_channel(stream) &&
		(gconf_main_ipuosd || __jz_is_inject_source_channel(stream)) &&
		gconf_direct_mode == 0;
}

static bool __jz_ipu_osd_channel_enabled(int stream)
{
	int sensor;
	int output;
	if (!validStreamIndex(stream))
		return false;
	sensor = stream / 3;
	output = stream % 3;
	if (sensor >= gconf_sensor_num)
		return false;
	if (output == 0)
		return true;
	if (output == 2)
		return false;
#ifndef SEC_STREAM
	if (output == 1)
		return false;
#endif
#ifndef THR_STREAM
	if (output == 2)
		return false;
#endif
	return true;
}

/* The update threads are created only when their backend owns at least one
 * initialized channel.  This avoids an idle ISPOSD/IPUOSD polling thread when
 * the selected configuration uses the other backend exclusively. */
static bool __jz_has_isposd_backend(void)
{
	for (int sensor = 0; sensor < gconf_sensor_num && sensor < JZ_ISP_OSD_CHANNELS; ++sensor) {
		int isp = sensor;
		if (__jz_is_isp_osd_channel(sensor * 3) && g_isp_osd_timehandle[isp] >= 0)
			return true;
	}
	return false;
}

static bool __jz_has_ipuosd_backend(void)
{
	for (int stream = 0; stream < MAX_STREAM_CNT; ++stream) {
		if (gIpuOsdGroupCreated[stream])
			return true;
	}
	return false;
}

static int __jz_isp_index_for_stream(int stream)
{
	switch (stream) {
	case 0: return 0;
	case 3: return 1;
	case 6: return 2;
	case 9: return 3;
	default: return -1;
	}
}

static int __jz_stream_width(int stream)
{
	switch (stream) {
	case 0: return gconf_Main_VideoWidth;
	case 1: return gconf_Second_VideoWidth;
	case 2: return gconf_Thrid_VideoWidth;
	case 3: return gconf_Sec_Main_VideoWidth;
	case 4: return gconf_Sec_Second_VideoWidth;
	case 5: return gconf_Sec_Thrid_VideoWidth;
	case 6: return gconf_Thr_Main_VideoWidth;
	case 7: return gconf_Thr_Second_VideoWidth;
	case 8: return gconf_Thr_Thrid_VideoWidth;
	case 9: return gconf_Fou_Main_VideoWidth;
	case 10: return gconf_Fou_Second_VideoWidth;
	case 11: return gconf_Fou_Thrid_VideoWidth;
	default: return gconf_Main_VideoWidth;
	}
}

static int __jz_stream_height(int stream)
{
	switch (stream) {
	case 0: return gconf_Main_VideoHeight;
	case 1: return gconf_Second_VideoHeight;
	case 2: return gconf_Thrid_VideoHeight;
	case 3: return gconf_Sec_Main_VideoHeight;
	case 4: return gconf_Sec_Second_VideoHeight;
	case 5: return gconf_Sec_Thrid_VideoHeight;
	case 6: return gconf_Thr_Main_VideoHeight;
	case 7: return gconf_Thr_Second_VideoHeight;
	case 8: return gconf_Thr_Thrid_VideoHeight;
	case 9: return gconf_Fou_Main_VideoHeight;
	case 10: return gconf_Fou_Second_VideoHeight;
	case 11: return gconf_Fou_Thrid_VideoHeight;
	default: return gconf_Main_VideoHeight;
	}
}

static int __jz_osd_text_top(int stream, int slot, int fontHeight)
{
	int height = __jz_stream_height(stream);
	int gap = 8;
	if (height > 0) {
		int available = (height - 8 - 4 * fontHeight) / 3;
		if (available < 1)
			available = 1;
		if (gap > available)
			gap = available;
	}
	int top = 8 + slot * (fontHeight + gap);
	if (height > 0 && top + fontHeight > height)
		top = height - fontHeight;
	return top < 0 ? 0 : top;
}

static int __jz_isposd_text_len(int stream, const char *text)
{
	int width = __jz_stream_width(stream);
	int available = width > 10 ? (width - 10) / gBgramapWidthMax : 1;
	int length = text == NULL ? 0 : (int)strlen(text);
	if (available < 1)
		available = 1;
	if (available > gStringOSDSize)
		available = gStringOSDSize;
	return length < available ? length : available;
}

static bool __jz_isposd_set_visible(int isp, int slot, int handle, bool show)
{
	bool changed;
	if (isp < 0 || isp >= JZ_ISP_OSD_CHANNELS || slot < 0 || slot >= 6 || handle < 0) {
		IMP_LOG_ERR(TAG, "%s(%d): invalid isp=%d slot=%d handle=%d\n",
			__func__, __LINE__, isp, slot, handle);
		return false;
	}
	pthread_mutex_lock(&g_osd_state_mutex);
	changed = gIspOsdVisible[isp][slot] != show;
	pthread_mutex_unlock(&g_osd_state_mutex);
	if (!changed)
		return true;
	if (IMP_ISP_Tuning_ShowOsdRgn(isp, handle, show ? 1 : 0) < 0) {
		IMP_LOG_ERR(TAG, "ISP OSD visibility update failed: isp=%d slot=%d\n", isp, slot);
		return false;
	}
	pthread_mutex_lock(&g_osd_state_mutex);
	gIspOsdVisible[isp][slot] = show;
	pthread_mutex_unlock(&g_osd_state_mutex);
	return true;
}

/* Encoder param */
int encH264SaveChnNum = 3;

extern int VideoOsdReadInit(void);
extern int Osd_show_fixed_text(int hand, char * text, int encode_flag,unsigned int color,unsigned char *pdata);
extern "C" int IMP_FrameSource_SetDirectMode(int direct_mode);

int VideoInput::bUseMixFigure = 0;
int VideoInput::isvfd = -1;
int VideoInput::permPoint[MAX_PERM_NUM] = {0};
int VideoInput::permLastTime = 0;
int VideoInput::ivsOsd0StartCnt = 0;
double VideoInput::gFps[MAX_STREAM_CNT] = {0.0, 0.0};
double VideoInput::gBitRate[MAX_STREAM_CNT] = {0.0, 0.0};
void *VideoInput::fisheye_handle = NULL;

sem_t semRgnTimeThread, semRgnIVSThread;
pthread_t VideoInput::ispTuneTid = -1;
#ifdef CARRIER_ENABLE_CLI
pthread_t VideoInput::cmdTid = -1;
#endif
#ifdef CARRIER_ENABLE_CLI
static int cmd_thread_started = 0;
#endif
static int isp_tuning_thread_started = 0;
Boolean VideoInput::fOsdAvailable = True; //IPUOSD和ISPOSD总开关
/* Keep encoder statistics and their OSD regions disabled until showfps or
 * showbitrate is explicitly requested through CLI. */
Boolean VideoInput::fpsIsOn[MAX_STREAM_CNT] = {
	false, false, false,
	false, false, false,
	false, false, false,
	false, false, false
};
Boolean VideoInput::fontIsOn[MAX_STREAM_CNT] = {
	true, true, false,
	true, true, false,
	true, true, false,
	true, true, false
};
Boolean VideoInput::coverIsOn[MAX_STREAM_CNT] = {false, false, false, false, false, false, false, false, false, false, false, false};
Boolean VideoInput::ivsIsOn[IVS_INGENIC_END] = {False};
Boolean VideoInput::IsOn3d[MAX_STREAM_CNT] = {False, False};

#if defined(CARRIER_ENABLE_JPEG) || defined(CARRIER_ENABLE_FRAME_INJECT_YUV)
/* Serialize diagnostic GetFrame users. JPEG always reads CHN0, while Inject
 * reads the main channel selected at build time. */
static pthread_mutex_t g_frame_capture_mutex = PTHREAD_MUTEX_INITIALIZER;
#endif
IMPRgnHandle VideoInput::ivsRgnHandler[MAX_IVS_OSD_REGION] = {INVHANDLE};
Boolean VideoInput::roiIsOn = False;
Boolean VideoInput::sdcIsOn = False;
Boolean VideoInput::fHaveInitialized = False;
Boolean VideoInput::fHavedeInitialized = False;
Boolean VideoInput::b_dynamic_mode = 0;

IMPCell VideoInput::secondLastPrev = {NR_MAX_DEVICES, -1, -1};

#define NO_STREAM_OFF

static bool g_frame_source_created[MAX_STREAM_CNT] = {false};
static bool g_frame_source_enabled[MAX_STREAM_CNT] = {false};
static bool g_encoder_group_created[MAX_STREAM_CNT] = {false};
static bool g_encoder_channel_created[MAX_STREAM_CNT] = {false};
static bool g_encoder_channel_registered[MAX_STREAM_CNT] = {false};
static unsigned int g_stream_get_fail_count[MAX_STREAM_CNT] = {0};

/* Bound diagnostics that run per frame: log the first occurrence and then every
 * 100th, so a persistent anomaly stays visible without flooding the log. */
static unsigned int g_packet_anomaly_count[MAX_STREAM_CNT] = {0};

static bool __jz_should_log_packet_anomaly(int stream)
{
	unsigned int count;

	if (!validStreamIndex(stream))
		return true;
	count = ++g_packet_anomaly_count[stream];
	return count == 1 || (count % 100) == 0;
}
#ifdef CARRIER_ENABLE_FRAME_INJECT_YUV
/* CHN12 is an internal external-injection buffer channel. It is not an RTSP
 * stream and remains separate from the selected source/encoder channel. */
#define JZ_INJECT_FS_CHANNEL 12
static bool g_inject_channel_enabled = false;
#endif

static int __jz_framesource_create_channel(int channel, IMPFSChnAttr *attr)
{
	int ret;
	if (!validStreamIndex(channel) || attr == NULL) {
		IMP_LOG_ERR(TAG, "%s(%d): invalid channel=%d or null attr\n",
			__func__, __LINE__, channel);
		return -1;
	}
	ret = IMP_FrameSource_CreateChn(channel, attr);
	if (ret == 0)
		g_frame_source_created[channel] = true;
	return ret;
}

static int framesource_init(IMPFSChnAttr *imp_chn_attr)
{
	int ret, i;
	IMPFSChnAttr imp_chn_attr_check;

	//channel 0
	ret = __jz_framesource_create_channel(0, imp_chn_attr);
	if(ret < 0){
		IMP_LOG_ERR(TAG, "IMP_FrameSource_CreateChn(chn%d) error!\n", 0);
		return -1;
	}

	ret = IMP_FrameSource_SetChnAttr(0, imp_chn_attr);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_FrameSource_SetChnAttr(%d) error: %d\n", 0, ret);
		return -1;
	}

	/* Check channel i attr */
	ret = IMP_FrameSource_GetChnAttr(0, &imp_chn_attr_check);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_FrameSource_GetChnAttr(%d) error: %d\n", 0, ret);
		return -1;
	}

#ifdef SEC_STREAM
	//channel 1
	ret = __jz_framesource_create_channel(1, imp_chn_attr+1);
	if(ret < 0){
		IMP_LOG_ERR(TAG, "IMP_FrameSource_CreateChn(chn%d) error!\n", 1);
		return -1;
	}

	ret = IMP_FrameSource_SetChnAttr(1, imp_chn_attr+1);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_FrameSource_SetChnAttr(%d) error: %d\n", 1, ret);
		return -1;
	}

	/* Check channel i attr */
	ret = IMP_FrameSource_GetChnAttr(1, &imp_chn_attr_check);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_FrameSource_GetChnAttr(%d) error: %d\n", 1, ret);
		return -1;
	}
#endif

#ifdef THR_STREAM
	//channel 2
	ret = __jz_framesource_create_channel(2, imp_chn_attr+2);
	if(ret < 0){
		IMP_LOG_ERR(TAG, "IMP_FrameSource_CreateChn(chn%d) error!\n", 2);
		return -1;
	}

	ret = IMP_FrameSource_SetChnAttr(2, imp_chn_attr+2);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_FrameSource_SetChnAttr(%d) error: %d\n", 1, ret);
		return -1;
	}

	/* Check channel i attr */
	ret = IMP_FrameSource_GetChnAttr(2, &imp_chn_attr_check);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_FrameSource_GetChnAttr(%d) error: %d\n", 1, ret);
		return -1;
	}
#endif

	if (gconf_sensor_num > 1) {
		//channel 3
		ret = __jz_framesource_create_channel(3, imp_chn_attr + 3);
		if(ret < 0){
			IMP_LOG_ERR(TAG, "IMP_FrameSource_CreateChn(chn%d) error!\n", 3);
			return -1;
		}

		ret = IMP_FrameSource_SetChnAttr(3, imp_chn_attr + 3);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_SetChnAttr(%d) error: %d\n", 3, ret);
			return -1;
		}

		/* Check channel i attr */
		memset(&imp_chn_attr_check, 0, sizeof(IMPFSChnAttr));
		ret = IMP_FrameSource_GetChnAttr(3, &imp_chn_attr_check);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_GetChnAttr(%d) error: %d\n", 3, ret);
			return -1;
		}

#ifdef SEC_STREAM
		//channel 4
		ret = __jz_framesource_create_channel(4, imp_chn_attr+4);
		if(ret < 0){
			IMP_LOG_ERR(TAG, "IMP_FrameSource_CreateChn(chn%d) error!\n", 4);
			return -1;
		}

		ret = IMP_FrameSource_SetChnAttr(4, imp_chn_attr+4);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_SetChnAttr(%d) error: %d\n", 4, ret);
			return -1;
		}

		/* Check channel i attr */
		memset(&imp_chn_attr_check, 0, sizeof(IMPFSChnAttr));
		ret = IMP_FrameSource_GetChnAttr(4, &imp_chn_attr_check);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_GetChnAttr(%d) error: %d\n", 4, ret);
			return -1;
		}
#endif

#ifdef THR_STREAM
		//channel 5
		ret = __jz_framesource_create_channel(5, imp_chn_attr+5);
		if(ret < 0){
			IMP_LOG_ERR(TAG, "IMP_FrameSource_CreateChn(chn%d) error!\n", 5);
			return -1;
		}

		ret = IMP_FrameSource_SetChnAttr(5, imp_chn_attr+5);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_SetChnAttr(%d) error: %d\n", 5, ret);
			return -1;
		}

		/* Check channel i attr */
		memset(&imp_chn_attr_check, 0, sizeof(IMPFSChnAttr));
		ret = IMP_FrameSource_GetChnAttr(5, &imp_chn_attr_check);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_GetChnAttr(%d) error: %d\n", 5, ret);
			return -1;
		}
#endif
	}

	if (gconf_sensor_num > 2) {
		//channel 6
		ret = __jz_framesource_create_channel(6, imp_chn_attr + 6);
		if(ret < 0){
			IMP_LOG_ERR(TAG, "IMP_FrameSource_CreateChn(chn%d) error!\n", 6);
			return -1;
		}
		ret = IMP_FrameSource_SetChnAttr(6, imp_chn_attr + 6);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_SetChnAttr(%d) error: %d\n", 6, ret);
			return -1;
		}
		/* Check channel i attr */
		memset(&imp_chn_attr_check, 0, sizeof(IMPFSChnAttr));
		ret = IMP_FrameSource_GetChnAttr(6, &imp_chn_attr_check);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_GetChnAttr(%d) error: %d\n", 6, ret);
			return -1;
		}
#ifdef SEC_STREAM
		//channel 7
		ret = __jz_framesource_create_channel(7, imp_chn_attr+7);
		if(ret < 0){
			IMP_LOG_ERR(TAG, "IMP_FrameSource_CreateChn(chn%d) error!\n", 7);
			return -1;
		}

		ret = IMP_FrameSource_SetChnAttr(7, imp_chn_attr+7);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_SetChnAttr(%d) error: %d\n", 7, ret);
			return -1;
		}

		/* Check channel i attr */
		memset(&imp_chn_attr_check, 0, sizeof(IMPFSChnAttr));
		ret = IMP_FrameSource_GetChnAttr(7, &imp_chn_attr_check);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_GetChnAttr(%d) error: %d\n", 7, ret);
			return -1;
		}
#endif
#ifdef THR_STREAM
		//channel 8
		ret = __jz_framesource_create_channel(8, imp_chn_attr+8);
		if(ret < 0){
			IMP_LOG_ERR(TAG, "IMP_FrameSource_CreateChn(chn%d) error!\n", 8);
			return -1;
		}

		ret = IMP_FrameSource_SetChnAttr(8, imp_chn_attr+8);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_SetChnAttr(%d) error: %d\n", 8, ret);
			return -1;
		}

		/* Check channel i attr */
		memset(&imp_chn_attr_check, 0, sizeof(IMPFSChnAttr));
		ret = IMP_FrameSource_GetChnAttr(8, &imp_chn_attr_check);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_GetChnAttr(%d) error: %d\n", 8, ret);
			return -1;
		}
#endif
	}
	if (gconf_sensor_num > 3) {
		//channel 9
		ret = __jz_framesource_create_channel(9, imp_chn_attr + 9);
		if(ret < 0){
			IMP_LOG_ERR(TAG, "IMP_FrameSource_CreateChn(chn%d) error!\n", 9);
			return -1;
		}

		ret = IMP_FrameSource_SetChnAttr(9, imp_chn_attr + 9);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_SetChnAttr(%d) error: %d\n", 9, ret);
			return -1;
		}

		/* Check channel i attr */
		memset(&imp_chn_attr_check, 0, sizeof(IMPFSChnAttr));
		ret = IMP_FrameSource_GetChnAttr(9, &imp_chn_attr_check);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_GetChnAttr(%d) error: %d\n", 9, ret);
			return -1;
		}

#ifdef SEC_STREAM
		//channel 10
		ret = __jz_framesource_create_channel(10, imp_chn_attr+10);
		if(ret < 0){
			IMP_LOG_ERR(TAG, "IMP_FrameSource_CreateChn(chn%d) error!\n", 10);
			return -1;
		}

		ret = IMP_FrameSource_SetChnAttr(10, imp_chn_attr+10);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_SetChnAttr(%d) error: %d\n", 10, ret);
			return -1;
		}

		/* Check channel i attr */
		memset(&imp_chn_attr_check, 0, sizeof(IMPFSChnAttr));
		ret = IMP_FrameSource_GetChnAttr(10, &imp_chn_attr_check);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_GetChnAttr(%d) error: %d\n", 10, ret);
			return -1;
		}
#endif

#ifdef THR_STREAM
		//channel 11
		ret = __jz_framesource_create_channel(11, imp_chn_attr+11);
		if(ret < 0){
			IMP_LOG_ERR(TAG, "IMP_FrameSource_CreateChn(chn%d) error!\n", 11);
			return -1;
		}

		ret = IMP_FrameSource_SetChnAttr(11, imp_chn_attr+11);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_SetChnAttr(%d) error: %d\n", 11, ret);
			return -1;
		}

		/* Check channel i attr */
		memset(&imp_chn_attr_check, 0, sizeof(IMPFSChnAttr));
		ret = IMP_FrameSource_GetChnAttr(11, &imp_chn_attr_check);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_GetChnAttr(%d) error: %d\n", 11, ret);
			return -1;
		}
#endif
	}
	return 0;
}

static int framesource_deinit(void)
{
	int first_error = 0;
	for (int channel = MAX_STREAM_CNT - 1; channel >= 0; --channel) {
		if (!g_frame_source_created[channel])
			continue;
		int ret = IMP_FrameSource_DestroyChn(channel);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_DestroyChn(%d) error: %d\n", channel, ret);
			if (first_error == 0)
				first_error = ret;
			continue;
		}
		g_frame_source_created[channel] = false;
		g_frame_source_enabled[channel] = false;
	}
	return first_error;
}

static unsigned int encoder_buf_size_for_bitrate(int width, int height, int outBitRate)
{
	const unsigned int minBufSize = 150000;
	unsigned int bufSize;

	if (outBitRate <= 0) {
		return minBufSize;
	}

	// 不足 1080p 按约 1.5 秒码率容量，1080p 及以上按约 2 秒码率容量。
	if (width < 1080 || height < 1080) {
		bufSize = (unsigned int)((unsigned long)outBitRate * 3 * 1024 / 16);
	} else {
		bufSize = (unsigned int)((unsigned long)outBitRate * 2 * 1024 / 8);
	}

	return bufSize > minBufSize ? bufSize : minBufSize;
}

static int encoder_param_defalt(IMPEncoderCHNAttr *chnAttr, IMPPayloadType encType, IMPEncoderRcMode rcMode,
									int w, int h, int outFrmRateNum, int outFrmRateDen, int outBitRate)
{
    int ret = 0;
	IMPEncoderAttr *enc_attr;
	IMPEncoderRcAttr *rc_attr;

    memset(chnAttr, 0, sizeof(IMPEncoderCHNAttr));
	enc_attr = &chnAttr->encAttr;
    if ((encType < PT_JPEG) || (encType > PT_H265)) {
		IMP_LOG_ERR(TAG, "unsupported encode type:%d, we only support avc, hevc and jpeg type\n", encType);
		return -1;
    }

	enc_attr->enType = encType;
	enc_attr->bufSize = encoder_buf_size_for_bitrate(w, h, outBitRate);

	enc_attr->profile = 1;
	enc_attr->picWidth = w;
	enc_attr->picHeight = h;
	if (encType == PT_H264) {
		rc_attr = &chnAttr->rcAttr;
		rc_attr->outFrmRate.frmRateNum = outFrmRateNum;
		rc_attr->outFrmRate.frmRateDen = outFrmRateDen;
		rc_attr->maxGop = 2 * rc_attr->outFrmRate.frmRateNum / rc_attr->outFrmRate.frmRateDen;

		if (rcMode == ENC_RC_MODE_FIXQP) {
			rc_attr->attrRcMode.rcMode = ENC_RC_MODE_FIXQP;
			rc_attr->attrRcMode.attrH264FixQp.IQp = encodeQP;
			rc_attr->attrRcMode.attrH264FixQp.PQp = encodeQP;
			rc_attr->attrRcMode.attrH264FixQp.blkQpEn = 0;
		} else if (rcMode == ENC_RC_MODE_CBR) {
			rc_attr->attrRcMode.rcMode = ENC_RC_MODE_CBR;
			rc_attr->attrRcMode.attrH264Cbr.maxQp = 45;
			rc_attr->attrRcMode.attrH264Cbr.minQp = 15;
			rc_attr->attrRcMode.attrH264Cbr.blkQpEn = 0;
			rc_attr->attrRcMode.attrH264Cbr.initialQp = 35;
			rc_attr->attrRcMode.attrH264Cbr.maxIQp = 45;
			rc_attr->attrRcMode.attrH264Cbr.minIQp = 15;
			rc_attr->attrRcMode.attrH264Cbr.outBitRate = outBitRate;
			rc_attr->attrRcMode.attrH264Cbr.iBiasLvl = 0;
			rc_attr->attrRcMode.attrH264Cbr.IPfrmQPDelta = 8;
			rc_attr->attrRcMode.attrH264Cbr.PPfrmQPDelta = 8;
			rc_attr->attrRcMode.attrH264Cbr.staticTime = 2;
			rc_attr->attrRcMode.attrH264Cbr.flucLvl = 2;
			rc_attr->attrRcMode.attrH264Cbr.qualityLvl = 3;
			rc_attr->attrRcMode.attrH264Cbr.maxIprop = 100;
			rc_attr->attrRcMode.attrH264Cbr.minIprop = 1;
			rc_attr->attrRcMode.attrH264Cbr.maxIPictureSize = rc_attr->attrRcMode.attrH264Cbr.outBitRate * 6 / 5;
			rc_attr->attrRcMode.attrH264Cbr.maxPPictureSize = rc_attr->attrRcMode.attrH264Cbr.maxIPictureSize * 3 / 5;
		} else if (rcMode == ENC_RC_MODE_VBR) {
			rc_attr->attrRcMode.rcMode = ENC_RC_MODE_VBR;
			rc_attr->attrRcMode.attrH264Vbr.maxQp = 45;
			rc_attr->attrRcMode.attrH264Vbr.minQp = 15;
			rc_attr->attrRcMode.attrH264Vbr.blkQpEn = 0;
			rc_attr->attrRcMode.attrH264Vbr.initialQp = 35;
			rc_attr->attrRcMode.attrH264Vbr.maxIQp = 45;
			rc_attr->attrRcMode.attrH264Vbr.minIQp = 15;
			rc_attr->attrRcMode.attrH264Vbr.maxBitRate = outBitRate;
			rc_attr->attrRcMode.attrH264Vbr.iBiasLvl = 0;
			rc_attr->attrRcMode.attrH264Vbr.changePos = 80;
			rc_attr->attrRcMode.attrH264Vbr.staticTime = 2;
			rc_attr->attrRcMode.attrH264Vbr.qualityLvl = 6;
			rc_attr->attrRcMode.attrH264Vbr.maxIprop = 100;
			rc_attr->attrRcMode.attrH264Vbr.minIprop = 1;
			rc_attr->attrRcMode.attrH264Vbr.maxIPictureSize = rc_attr->attrRcMode.attrH264Vbr.maxBitRate * 6 / 5;
			rc_attr->attrRcMode.attrH264Vbr.maxPPictureSize = rc_attr->attrRcMode.attrH264Vbr.maxIPictureSize * 3 / 5;
		} else if (rcMode == ENC_RC_MODE_SMART) {
			rc_attr->attrRcMode.rcMode = ENC_RC_MODE_SMART;
			rc_attr->attrRcMode.attrH264Smart.maxQp = 45;
			rc_attr->attrRcMode.attrH264Smart.minQp = 15;
			rc_attr->attrRcMode.attrH264Smart.blkQpEn = 0;
			rc_attr->attrRcMode.attrH264Smart.initialQp = 35;
			rc_attr->attrRcMode.attrH264Smart.maxIQp = 45;
			rc_attr->attrRcMode.attrH264Smart.minIQp = 15;
			rc_attr->attrRcMode.attrH264Smart.maxBitRate = outBitRate;
			rc_attr->attrRcMode.attrH264Smart.iBiasLvl = 0;
			rc_attr->attrRcMode.attrH264Smart.changePos = 80;
			rc_attr->attrRcMode.attrH264Smart.staticTime = 2;
			rc_attr->attrRcMode.attrH264Smart.qualityLvl = 6;
			rc_attr->attrRcMode.attrH264Smart.maxIprop = 100;
			rc_attr->attrRcMode.attrH264Smart.minIprop = 1;
			rc_attr->attrRcMode.attrH264Smart.minStillRate = 25;
			rc_attr->attrRcMode.attrH264Smart.maxStillQp = 35;
			rc_attr->attrRcMode.attrH264Smart.superSmartEn = 0;
			rc_attr->attrRcMode.attrH264Smart.supSmtStillLvl = 5;
			rc_attr->attrRcMode.attrH264Smart.supSmtStillRateLvl = 2;
			rc_attr->attrRcMode.attrH264Smart.maxSupSmtStillRate = 20;
			rc_attr->attrRcMode.attrH264Smart.maxIPictureSize = rc_attr->attrRcMode.attrH264Smart.maxBitRate * 6 / 5;
			rc_attr->attrRcMode.attrH264Smart.maxPPictureSize = rc_attr->attrRcMode.attrH264Smart.maxIPictureSize * 3 / 5;
		} else if (rcMode == ENC_RC_MODE_CVBR) {
			rc_attr->attrRcMode.rcMode = ENC_RC_MODE_CVBR;
			rc_attr->attrRcMode.attrH264CVbr.maxQp = 45;
			rc_attr->attrRcMode.attrH264CVbr.minQp = 15;
			rc_attr->attrRcMode.attrH264CVbr.blkQpEn = 0;
			rc_attr->attrRcMode.attrH264CVbr.initialQp = 35;
			rc_attr->attrRcMode.attrH264CVbr.maxIQp = 45;
			rc_attr->attrRcMode.attrH264CVbr.minIQp = 15;
			rc_attr->attrRcMode.attrH264CVbr.maxBitRate = outBitRate;
			rc_attr->attrRcMode.attrH264CVbr.longMaxBitRate = rc_attr->attrRcMode.attrH264CVbr.maxBitRate * 4 / 5;
			rc_attr->attrRcMode.attrH264CVbr.longMinBitRate = rc_attr->attrRcMode.attrH264CVbr.maxBitRate * 3 / 5;
			rc_attr->attrRcMode.attrH264CVbr.iBiasLvl = 0;
			rc_attr->attrRcMode.attrH264CVbr.changePos = 80;
			rc_attr->attrRcMode.attrH264CVbr.shortStatTime = 2;
			rc_attr->attrRcMode.attrH264CVbr.longStatTime = 60;
			rc_attr->attrRcMode.attrH264CVbr.qualityLvl = 6;
			rc_attr->attrRcMode.attrH264CVbr.maxIprop = 100;
			rc_attr->attrRcMode.attrH264CVbr.minIprop = 1;
			rc_attr->attrRcMode.attrH264CVbr.extraBitRate = 5;
			rc_attr->attrRcMode.attrH264CVbr.maxIPictureSize = rc_attr->attrRcMode.attrH264CVbr.maxBitRate * 6 / 5;
			rc_attr->attrRcMode.attrH264CVbr.maxPPictureSize = rc_attr->attrRcMode.attrH264CVbr.maxIPictureSize * 3 / 5;
		} else if (rcMode == ENC_RC_MODE_AVBR){
			rc_attr->attrRcMode.rcMode = ENC_RC_MODE_AVBR;
			rc_attr->attrRcMode.attrH264AVbr.maxQp = 45;
			rc_attr->attrRcMode.attrH264AVbr.minQp = 15;
			rc_attr->attrRcMode.attrH264AVbr.blkQpEn = 0;
			rc_attr->attrRcMode.attrH264AVbr.initialQp = 35;
			rc_attr->attrRcMode.attrH264AVbr.maxIQp = 45;
			rc_attr->attrRcMode.attrH264AVbr.minIQp = 15;
			rc_attr->attrRcMode.attrH264AVbr.maxBitRate = outBitRate;
			rc_attr->attrRcMode.attrH264AVbr.iBiasLvl = 0;
			rc_attr->attrRcMode.attrH264AVbr.changePos = 80;
			rc_attr->attrRcMode.attrH264AVbr.staticTime = 2;
			rc_attr->attrRcMode.attrH264AVbr.qualityLvl = 6;
			rc_attr->attrRcMode.attrH264AVbr.maxIprop = 100;
			rc_attr->attrRcMode.attrH264AVbr.minIprop = 1;
			rc_attr->attrRcMode.attrH264AVbr.minStillRate = 25;
			rc_attr->attrRcMode.attrH264AVbr.maxStillQp = 35;
			rc_attr->attrRcMode.attrH264AVbr.maxIPictureSize = rc_attr->attrRcMode.attrH264AVbr.maxBitRate * 6 / 5;
			rc_attr->attrRcMode.attrH264AVbr.maxPPictureSize = rc_attr->attrRcMode.attrH264AVbr.maxIPictureSize * 3 / 5;
		} else {
			IMP_LOG_ERR(TAG, "rcMode error!\n");
			return -1;
		}
	} else if (encType == PT_H265) {
		rc_attr = &chnAttr->rcAttr;
		rc_attr->outFrmRate.frmRateNum = outFrmRateNum;
		rc_attr->outFrmRate.frmRateDen = outFrmRateDen;
		rc_attr->maxGop = 2 * rc_attr->outFrmRate.frmRateNum / rc_attr->outFrmRate.frmRateDen;

		if (rcMode == ENC_RC_MODE_FIXQP) {
			rc_attr->attrRcMode.rcMode = ENC_RC_MODE_FIXQP;
			rc_attr->attrRcMode.attrH265FixQp.IQp = encodeQP;
			rc_attr->attrRcMode.attrH265FixQp.PQp = encodeQP;
			rc_attr->attrRcMode.attrH265FixQp.blkQpEn = 0;
		} else if (rcMode == ENC_RC_MODE_CBR) {
			rc_attr->attrRcMode.rcMode = ENC_RC_MODE_CBR;
			rc_attr->attrRcMode.attrH265Cbr.maxQp = 45;
			rc_attr->attrRcMode.attrH265Cbr.minQp = 15;
			rc_attr->attrRcMode.attrH265Cbr.blkQpEn = 0;
			rc_attr->attrRcMode.attrH265Cbr.initialQp = 35;
			rc_attr->attrRcMode.attrH265Cbr.maxIQp = 45;
			rc_attr->attrRcMode.attrH265Cbr.minIQp = 15;
			rc_attr->attrRcMode.attrH265Cbr.outBitRate = outBitRate;
			rc_attr->attrRcMode.attrH265Cbr.iBiasLvl = 0;
			rc_attr->attrRcMode.attrH265Cbr.IPfrmQPDelta = 8;
			rc_attr->attrRcMode.attrH265Cbr.PPfrmQPDelta = 8;
			rc_attr->attrRcMode.attrH265Cbr.staticTime = 2;
			rc_attr->attrRcMode.attrH265Cbr.flucLvl = 2;
			rc_attr->attrRcMode.attrH265Cbr.qualityLvl = 3;
			rc_attr->attrRcMode.attrH265Cbr.maxIprop = 100;
			rc_attr->attrRcMode.attrH265Cbr.minIprop = 1;
			rc_attr->attrRcMode.attrH265Cbr.maxIPictureSize = rc_attr->attrRcMode.attrH265Cbr.outBitRate * 6 / 5;
			rc_attr->attrRcMode.attrH265Cbr.maxPPictureSize = rc_attr->attrRcMode.attrH265Cbr.maxIPictureSize * 3 / 5;
		} else if (rcMode == ENC_RC_MODE_VBR) {
			rc_attr->attrRcMode.rcMode = ENC_RC_MODE_VBR;
			rc_attr->attrRcMode.attrH265Vbr.maxQp = 45;
			rc_attr->attrRcMode.attrH265Vbr.minQp = 15;
			rc_attr->attrRcMode.attrH265Vbr.blkQpEn = 0;
			rc_attr->attrRcMode.attrH265Vbr.initialQp = 35;
			rc_attr->attrRcMode.attrH265Vbr.maxIQp = 45;
			rc_attr->attrRcMode.attrH265Vbr.minIQp = 15;
			rc_attr->attrRcMode.attrH265Vbr.maxBitRate = outBitRate;
			rc_attr->attrRcMode.attrH265Vbr.iBiasLvl = 0;
			rc_attr->attrRcMode.attrH265Vbr.changePos = 80;
			rc_attr->attrRcMode.attrH265Vbr.staticTime = 2;
			rc_attr->attrRcMode.attrH265Vbr.qualityLvl = 6;
			rc_attr->attrRcMode.attrH265Vbr.maxIprop = 100;
			rc_attr->attrRcMode.attrH265Vbr.minIprop = 1;
			rc_attr->attrRcMode.attrH265Vbr.maxIPictureSize = rc_attr->attrRcMode.attrH265Vbr.maxBitRate * 6 / 5;
			rc_attr->attrRcMode.attrH265Vbr.maxPPictureSize = rc_attr->attrRcMode.attrH265Vbr.maxIPictureSize * 3 / 5;
		} else if (rcMode == ENC_RC_MODE_SMART) {
			rc_attr->attrRcMode.rcMode = ENC_RC_MODE_SMART;
			rc_attr->attrRcMode.attrH265Smart.maxQp = 45;
			rc_attr->attrRcMode.attrH265Smart.minQp = 15;
			rc_attr->attrRcMode.attrH265Smart.blkQpEn = 0;
			rc_attr->attrRcMode.attrH265Smart.initialQp = 35;
			rc_attr->attrRcMode.attrH265Smart.maxIQp = 45;
			rc_attr->attrRcMode.attrH265Smart.minIQp = 15;
			rc_attr->attrRcMode.attrH265Smart.maxBitRate = outBitRate;
			rc_attr->attrRcMode.attrH265Smart.iBiasLvl = 0;
			rc_attr->attrRcMode.attrH265Smart.changePos = 80;
			rc_attr->attrRcMode.attrH265Smart.staticTime = 2;
			rc_attr->attrRcMode.attrH265Smart.qualityLvl = 6;
			rc_attr->attrRcMode.attrH265Smart.maxIprop = 100;
			rc_attr->attrRcMode.attrH265Smart.minIprop = 1;
			rc_attr->attrRcMode.attrH265Smart.minStillRate = 25;
			rc_attr->attrRcMode.attrH265Smart.maxStillQp = 35;
			rc_attr->attrRcMode.attrH265Smart.superSmartEn = 0;
			rc_attr->attrRcMode.attrH265Smart.supSmtStillLvl = 5;
			rc_attr->attrRcMode.attrH265Smart.supSmtStillRateLvl = 2;
			rc_attr->attrRcMode.attrH265Smart.maxSupSmtStillRate = 20;
			rc_attr->attrRcMode.attrH265Smart.maxIPictureSize = rc_attr->attrRcMode.attrH265Smart.maxBitRate * 6 / 5;
			rc_attr->attrRcMode.attrH265Smart.maxPPictureSize = rc_attr->attrRcMode.attrH265Smart.maxIPictureSize * 3 / 5;
		} else if (rcMode == ENC_RC_MODE_CVBR) {
			rc_attr->attrRcMode.rcMode = ENC_RC_MODE_CVBR;
			rc_attr->attrRcMode.attrH265CVbr.maxQp = 45;
			rc_attr->attrRcMode.attrH265CVbr.minQp = 15;
			rc_attr->attrRcMode.attrH265CVbr.blkQpEn = 0;
			rc_attr->attrRcMode.attrH265CVbr.initialQp = 35;
			rc_attr->attrRcMode.attrH265CVbr.maxIQp = 45;
			rc_attr->attrRcMode.attrH265CVbr.minIQp = 15;
			rc_attr->attrRcMode.attrH265CVbr.maxBitRate = outBitRate;
			rc_attr->attrRcMode.attrH265CVbr.longMaxBitRate = rc_attr->attrRcMode.attrH265CVbr.maxBitRate * 4 / 5;
			rc_attr->attrRcMode.attrH265CVbr.longMinBitRate = rc_attr->attrRcMode.attrH265CVbr.maxBitRate * 3 / 5;
			rc_attr->attrRcMode.attrH265CVbr.iBiasLvl = 0;
			rc_attr->attrRcMode.attrH265CVbr.changePos = 80;
			rc_attr->attrRcMode.attrH265CVbr.shortStatTime = 2;
			rc_attr->attrRcMode.attrH265CVbr.longStatTime = 60;
			rc_attr->attrRcMode.attrH265CVbr.qualityLvl = 6;
			rc_attr->attrRcMode.attrH265CVbr.maxIprop = 100;
			rc_attr->attrRcMode.attrH265CVbr.minIprop = 1;
			rc_attr->attrRcMode.attrH265CVbr.extraBitRate = 5;
			rc_attr->attrRcMode.attrH265CVbr.maxIPictureSize = rc_attr->attrRcMode.attrH265CVbr.maxBitRate * 6 / 5;
			rc_attr->attrRcMode.attrH265CVbr.maxPPictureSize = rc_attr->attrRcMode.attrH265CVbr.maxIPictureSize * 3 / 5;
		} else if (rcMode == ENC_RC_MODE_AVBR) {
			rc_attr->attrRcMode.rcMode = ENC_RC_MODE_AVBR;
			rc_attr->attrRcMode.attrH265AVbr.maxQp = 45;
			rc_attr->attrRcMode.attrH265AVbr.minQp = 15;
			rc_attr->attrRcMode.attrH265AVbr.blkQpEn = 0;
			rc_attr->attrRcMode.attrH265AVbr.initialQp = 35;
			rc_attr->attrRcMode.attrH265AVbr.maxIQp = 45;
			rc_attr->attrRcMode.attrH265AVbr.minIQp = 15;
			rc_attr->attrRcMode.attrH265AVbr.maxBitRate = outBitRate;
			rc_attr->attrRcMode.attrH265AVbr.iBiasLvl = 0;
			rc_attr->attrRcMode.attrH265AVbr.changePos = 80;
			rc_attr->attrRcMode.attrH265AVbr.staticTime = 2;
			rc_attr->attrRcMode.attrH265AVbr.qualityLvl = 6;
			rc_attr->attrRcMode.attrH265AVbr.maxIprop = 100;
			rc_attr->attrRcMode.attrH265AVbr.minIprop = 1;
			rc_attr->attrRcMode.attrH265AVbr.minStillRate = 25;
			rc_attr->attrRcMode.attrH265AVbr.maxStillQp = 35;
			rc_attr->attrRcMode.attrH265AVbr.maxIPictureSize = rc_attr->attrRcMode.attrH265AVbr.maxBitRate * 6 / 5;
			rc_attr->attrRcMode.attrH265AVbr.maxPPictureSize = rc_attr->attrRcMode.attrH265AVbr.maxIPictureSize * 3 / 5;
		} else {
			IMP_LOG_ERR(TAG, "rcMode error!\n");
			return -1;
		}
	}

	if (encType == PT_JPEG) {
		rcMode = ENC_RC_MODE_FIXQP;
		rc_attr = &chnAttr->rcAttr;
		rc_attr->attrRcMode.rcMode = ENC_RC_MODE_FIXQP;
		rc_attr->attrRcMode.attrJPEGFixQp.qp = 40;
    }

    if ((rcMode < ENC_RC_MODE_FIXQP) || (rcMode > ENC_RC_MODE_INV)) {
		IMP_LOG_ERR(TAG, "unsupported rcmode:%d, we only support fixqp, cbr, vbr, inv\n", rcMode);
		return -1;
    }
    return 0;
}

static int encoder_init(void)
{
	int ret, i, chnCnt = 0;
	int chnNum = 0, grpNum = 0;
	IMPEncoderCHNAttr chnAttr;
	int width = 0;
	int height = 0;

	if (gconf_sensor_num == 1)
		chnCnt = 3;
	if (gconf_sensor_num > 1)
		chnCnt = 6;
	if (gconf_sensor_num > 2)
		chnCnt = 9;
	if (gconf_sensor_num > 3)
		chnCnt = 12;

	for (i = 0; i < chnCnt; i++) {
		switch (i) {
			case 0: /* main-0 h264 or h265 */
				width = gconf_Main_VideoWidth;
				height = gconf_Main_VideoHeight;
				encoder_param_defalt(&chnAttr, gconf_Main_PayLoad, gconf_defRC, width,
						height, gconf_FPS_Num, gconf_FPS_Den, videoBitrate);
				printf("chn : %d, direct_mode: %d, ivdc: %d\n", i, gconf_direct_mode,
					__jz_is_direct_main_channel(i) ? 1 : 0);
				chnAttr.bEnableIvdc = __jz_is_direct_main_channel(i);
				chnNum = grpNum = 0;
				break;
#ifdef SEC_STREAM
			case 1: /* main-1 h264 or h265 */
				width = gconf_Second_VideoWidth;
				height = gconf_Second_VideoHeight;
				encoder_param_defalt(&chnAttr, gconf_Second_PayLoad, gconf_defRC, width,
						height, gconf_FPS_Num, gconf_FPS_Den, videoBitrate);
				chnNum = grpNum = 1;
				break;
#endif
			/* CHN2 is a FrameSource-only third output; it has no Encoder. */
			case 3: /* main-3 h264 or h265 */
				width = gconf_Sec_Main_VideoWidth;
				height = gconf_Sec_Main_VideoHeight;
				encoder_param_defalt(&chnAttr, gconf_Sec_Main_PayLoad, gconf_defRC, width,
						height, gconf_Sec_FPS_Num, gconf_FPS_Den, videoBitrate);
				printf("chn : %d, direct_mode: %d, ivdc: %d\n", i, gconf_direct_mode,
					__jz_is_direct_main_channel(i) ? 1 : 0);
				chnAttr.bEnableIvdc = __jz_is_direct_main_channel(i);
				chnNum = grpNum = 3;
				break;
#ifdef SEC_STREAM
			case 4: /* main-4 h264 or h265 */
				width = gconf_Sec_Second_VideoWidth;
				height = gconf_Sec_Second_VideoHeight;
				encoder_param_defalt(&chnAttr, gconf_Sec_Second_PayLoad, gconf_defRC, width,
						height, gconf_Sec_FPS_Num, gconf_FPS_Den, videoBitrate);
				chnNum = grpNum = 4;
				break;
#endif
			/* CHN5 is a FrameSource-only third output; it has no Encoder. */
			case 6: /* main-6 h264 or h265 */
				width = gconf_Thr_Main_VideoWidth;
				height = gconf_Thr_Main_VideoHeight;
				encoder_param_defalt(&chnAttr, gconf_Thr_Main_PayLoad, gconf_defRC, width,
						height, gconf_Thr_FPS_Num, gconf_FPS_Den, videoBitrate);
				printf("chn : %d, direct_mode: %d, ivdc: %d\n", i, gconf_direct_mode,
					__jz_is_direct_main_channel(i) ? 1 : 0);
				chnAttr.bEnableIvdc = __jz_is_direct_main_channel(i);
				chnNum = grpNum = 6;
				break;
#ifdef SEC_STREAM
			case 7: /* main-7 h264 or h265 */
				width = gconf_Thr_Second_VideoWidth;
				height = gconf_Thr_Second_VideoHeight;
				encoder_param_defalt(&chnAttr, gconf_Thr_Second_PayLoad, gconf_defRC, width,
						height, gconf_Thr_FPS_Num, gconf_FPS_Den, videoBitrate);
				chnNum = grpNum = 7;
				break;
#endif
			/* CHN8 is a FrameSource-only third output; it has no Encoder. */
			case 9: /* main-9 h264 or h265 */
				width = gconf_Fou_Main_VideoWidth;
				height = gconf_Fou_Main_VideoHeight;
				encoder_param_defalt(&chnAttr, gconf_Fou_Main_PayLoad, gconf_defRC, width,
						height, gconf_Fou_FPS_Num, gconf_FPS_Den, videoBitrate);
				printf("chn : %d, direct_mode: %d, ivdc: %d\n", i, gconf_direct_mode,
					__jz_is_direct_main_channel(i) ? 1 : 0);
				chnAttr.bEnableIvdc = __jz_is_direct_main_channel(i);
				chnNum = grpNum = 9;
				break;
#ifdef SEC_STREAM
			case 10: /* main-10 h264 or h265 */
				width = gconf_Fou_Second_VideoWidth;
				height = gconf_Fou_Second_VideoHeight;
				encoder_param_defalt(&chnAttr, gconf_Fou_Second_PayLoad, gconf_defRC, width,
						height, gconf_Fou_FPS_Num, gconf_FPS_Den, videoBitrate);
				chnNum = grpNum = 10;
				break;
#endif
			/* CHN11 is a FrameSource-only third output; it has no Encoder. */
			default:
				continue;
		}

		/* Creat Encoder Group */
		ret = IMP_Encoder_CreateGroup(grpNum);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_Encoder_CreateGroup(%d) error: %d\n", grpNum, ret);
			return -1;
		}
		g_encoder_group_created[grpNum] = true;

		ret = IMP_Encoder_SetMaxStreamCnt(chnNum, gconf_stream);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_Encoder_SetMaxStreamCnt(%d, %d) error: %d\n",
				chnNum, gconf_stream, ret);
			return -1;
		}
		/* Create Channel */
		ret = IMP_Encoder_CreateChn(chnNum, &chnAttr);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_Encoder_CreateChn(%d) error: %d\n", chnNum, ret);
			return -1;
		}
		g_encoder_channel_created[chnNum] = true;

		int stream_cnt = 0;
		IMP_Encoder_GetMaxStreamCnt(chnNum, &stream_cnt);
		printf("(%d)nrvbs=%d, stream=%d\n", chnNum, gconf_nrvbs, stream_cnt);

		/* Resigter Channel */
		ret = IMP_Encoder_RegisterChn(grpNum, chnNum);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_Encoder_RegisterChn(%d, %d) error: %d\n", grpNum, chnNum, ret);
			return -1;
		}
		g_encoder_channel_registered[chnNum] = true;
	}

	return 0;
}

static int encoder_deinit(void)
{
	int first_error = 0;
	for (int channel = MAX_STREAM_CNT - 1; channel >= 0; --channel) {
		int ret;
		if (g_encoder_channel_registered[channel]) {
			ret = IMP_Encoder_UnRegisterChn(channel);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "IMP_Encoder_UnRegisterChn(%d) error: %d\n", channel, ret);
				if (first_error == 0)
					first_error = ret;
			} else {
				g_encoder_channel_registered[channel] = false;
			}
		}
		if (g_encoder_channel_created[channel]) {
			ret = IMP_Encoder_DestroyChn(channel);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "IMP_Encoder_DestroyChn(%d) error: %d\n", channel, ret);
				if (first_error == 0)
					first_error = ret;
			} else {
				g_encoder_channel_created[channel] = false;
			}
		}
		if (g_encoder_group_created[channel]) {
			ret = IMP_Encoder_DestroyGroup(channel);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "IMP_Encoder_DestroyGroup(%d) error: %d\n", channel, ret);
				if (first_error == 0)
					first_error = ret;
			} else {
				g_encoder_group_created[channel] = false;
			}
		}
	}
	return first_error;
}
static int ImpStopKerEnc(int nr_chn)
{
	int ret = 0, i = 0;
	/* Stop KerEnc */

	ret = IMP_Encoder_KernEnc_Stop();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "KernEnc stop failed\n");
		return -1;
	}

	if (gconf_sensor_num > 1) {
		/* Each active sensor main channel owns an encoder kernel context.  In
		 * partial multi-sensor IVDC mode, only the first direct-mode channels
		 * are active; ordinary multi-sensor zero-latency uses all sensors. */
		int main_channel_count = gconf_direct_mode > 0 ?
			gconf_direct_mode : gconf_sensor_num;
		if (main_channel_count > gconf_sensor_num)
			main_channel_count = gconf_sensor_num;
		for (i = 0; i < main_channel_count; ++i) {
			int main_channel = i * 3;
			ret = IMP_Encoder_KernEnc_Release(main_channel);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "IMP_Encoder_KernEnc_Release(%d) error: %d\n",
					main_channel, ret);
				return -1;
			}
		}
	} else {
		for (i = 0; i < nr_chn; i++) {
			ret = IMP_Encoder_KernEnc_Release(i);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "IMP_Encoder_KernEnc_Release(%d) error: %d\n", ret, i);
				return -1;
			}
		}
	}

	return 0;
}

static int ImpStreamOn()
{
	int first_error = 0;
	for (int channel = 0; channel < MAX_STREAM_CNT; ++channel) {
		if (!g_frame_source_created[channel])
			continue;
		int ret = IMP_FrameSource_EnableChn(channel);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_EnableChn(%d) error: %d\n", channel, ret);
			first_error = ret;
			break;
		}
		g_frame_source_enabled[channel] = true;
		{
			IMPFSChnAttr attr;
			memset(&attr, 0, sizeof(attr));
			int attr_ret = IMP_FrameSource_GetChnAttr(channel, &attr);
			IMP_LOG_INFO(TAG,
				"framesource streamOn chn=%d direct_mode=%d attr=%d "
				"size=%ux%u fps=%u/%u nrVBs=%u type=%d\n",
				channel, gconf_direct_mode, attr_ret, attr.picWidth,
				attr.picHeight, attr.outFrmRateNum, attr.outFrmRateDen,
				attr.nrVBs, attr.type);
		}
	}
#ifdef CARRIER_ENABLE_FRAME_INJECT_YUV
	if (first_error == 0) {
		int ret = IMP_FrameSource_ExternInject_EnableChn(JZ_INJECT_FS_CHANNEL);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_ExternInject_EnableChn(%d) error: %d\n",
				JZ_INJECT_FS_CHANNEL, ret);
			first_error = ret;
		} else {
			g_inject_channel_enabled = true;
		}
	}
#endif
	return first_error;
}

static bool __jz_any_framesource_enabled(void)
{
	for (int channel = 0; channel < MAX_STREAM_CNT; ++channel) {
		if (g_frame_source_enabled[channel])
			return true;
	}
#ifdef CARRIER_ENABLE_FRAME_INJECT_YUV
	return g_inject_channel_enabled;
#else
	return false;
#endif
}

static int ImpStreamOff()
{
	int first_error = 0;
#ifdef CARRIER_ENABLE_FRAME_INJECT_YUV
	if (g_inject_channel_enabled) {
		int ret = IMP_FrameSource_ExternInject_DisableChn(JZ_INJECT_FS_CHANNEL);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_ExternInject_DisableChn(%d) error: %d\n",
				JZ_INJECT_FS_CHANNEL, ret);
			first_error = ret;
		} else {
			g_inject_channel_enabled = false;
		}
	}
#endif
	for (int channel = MAX_STREAM_CNT - 1; channel >= 0; --channel) {
		if (!g_frame_source_enabled[channel])
			continue;
		int ret = IMP_FrameSource_DisableChn(channel);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_DisableChn(%d) error: %d\n", channel, ret);
			if (first_error == 0)
				first_error = ret;
		} else {
			g_frame_source_enabled[channel] = false;
		}
	}
	return first_error;
}

#ifdef CARRIER_ENABLE_FRAME_INJECT_YUV
#ifndef CARRIER_FRAME_INJECT_SAVE_DIR
#define CARRIER_FRAME_INJECT_SAVE_DIR "/tmp"
#endif
static bool g_inject_channel_created = false;
static pthread_t g_inject_tid;
static volatile bool g_inject_running = false;
static pthread_mutex_t g_inject_config_mutex = PTHREAD_MUTEX_INITIALIZER;
static int64_t g_inject_last_saved_timestamp = -1;
static int64_t g_inject_capture_start_timestamp = -1;
/* NV12 and encoded-stream capture are explicitly opt-in through injectsave:on. */
static bool g_inject_save_enabled = false;
static unsigned int g_inject_save_count = 1;
static unsigned int g_inject_saved_count = 0;
static unsigned int g_inject_encoded_saved_count = 0;
static unsigned int g_inject_save_generation = 0;
static char g_inject_save_dir[PATH_MAX] = CARRIER_FRAME_INJECT_SAVE_DIR;
static char g_inject_encoded_save_path[PATH_MAX] = {0};
static int g_inject_encoded_payload = -1;

/* g_inject_config_mutex must be held by the caller. */
static void __jz_inject_reset_capture_locked(void)
{
	g_inject_last_saved_timestamp = -1;
	g_inject_capture_start_timestamp = -1;
	g_inject_saved_count = 0;
	g_inject_encoded_saved_count = 0;
	g_inject_encoded_save_path[0] = '\0';
	g_inject_encoded_payload = -1;
}

/* Defined with the other IPUOSD helpers below. In Inject mode this is the only
 * timestamp writer for the selected main channel and runs before QueueBuffer. */
static int __jz_ipuosd_write_frame_timestamp(int stream, int64_t timestamp,
	uint64_t update_interval_us);

static unsigned int __jz_inject_source_fps_num(void)
{
	switch (JZ_INJECT_SOURCE_CHANNEL / 3) {
	case 0: return gconf_FPS_Num;
	case 1: return gconf_Sec_FPS_Num;
	case 2: return gconf_Thr_FPS_Num;
	case 3: return gconf_Fou_FPS_Num;
	default: return gconf_FPS_Num;
	}
}

static int __jz_inject_write_all(int fd, const unsigned char *data, uint32_t size)
{
	uint32_t left = size;
	ssize_t written;

	while (left > 0) {
		written = write(fd, data, left);
		if (written < 0 && errno == EINTR)
			continue;
		if (written <= 0) {
			IMP_LOG_ERR(TAG, "%s(%d): write(fd=%d, left=%u) failed: written=%ld, %s\n",
				__func__, __LINE__, fd, left, (long)written,
				written < 0 ? strerror(errno) : "short write");
			return -1;
		}
		data += written;
		left -= (uint32_t)written;
	}
	return 0;
}

static int __jz_inject_write_file(const IMPFrameInfo *frame)
{
	char path[PATH_MAX];
	char save_dir[PATH_MAX];
	int fd;
	const unsigned char *data;
	uint32_t y_size;
	uint32_t uv_offset;
	uint32_t uv_size;
	unsigned int save_count;
	unsigned int save_index;
	unsigned int generation;

	/* PRJ009's FrameSource reports the NV12 buffer as PIX_FMT_YUV420P
	 * (value 0) in IMPFrameInfo even though the channel is configured as
	 * PIX_FMT_NV12.  The SDK inject sample treats the returned buffer as
	 * semiplanar NV12, so accept both enum values here. */
	if (frame == NULL || frame->virAddr == 0 || frame->size == 0 ||
		(frame->pixfmt != PIX_FMT_NV12 && frame->pixfmt != PIX_FMT_YUV420P)) {
		IMP_LOG_ERR(TAG, "%s(%d): invalid frame for NV12 save\n", __func__, __LINE__);
		return -1;
	}
	if (frame->width == 0 || frame->height == 0 ||
		(frame->width & 1) != 0 || (frame->height & 1) != 0) {
		IMP_LOG_ERR(TAG, "%s(%d): invalid frame size %ux%u for NV12 save\n",
			__func__, __LINE__, (unsigned int)frame->width, (unsigned int)frame->height);
		return -1;
	}
	y_size = frame->width * frame->height;
	uv_offset = frame->width * ((frame->height + 15) & ~15U);
	uv_size = y_size / 2;
	if (y_size > frame->size || uv_offset > frame->size ||
		uv_size > frame->size - uv_offset) {
		IMP_LOG_ERR(TAG, "%s(%d): NV12 layout exceeds buffer: y=%u uv_off=%u uv=%u size=%u\n",
			__func__, __LINE__, y_size, uv_offset, uv_size,
			(unsigned int)frame->size);
		return -1;
	}
	/* Saving is bounded by injectcnt. The production default is one frame. */
	pthread_mutex_lock(&g_inject_config_mutex);
	if (!g_inject_save_enabled) {
		pthread_mutex_unlock(&g_inject_config_mutex);
		return 0;
	}
	save_count = g_inject_save_count;
	strncpy(save_dir, g_inject_save_dir, sizeof(save_dir) - 1);
	save_dir[sizeof(save_dir) - 1] = '\0';
	if (g_inject_saved_count >= save_count) {
		pthread_mutex_unlock(&g_inject_config_mutex);
		return 0;
	}
	save_index = g_inject_saved_count++;
	generation = g_inject_save_generation;
	if (snprintf(path, sizeof(path), "%s/%lld-%u-g%u.nv12", save_dir,
			(long long)frame->timeStamp, save_index, generation) >= (int)sizeof(path)) {
		g_inject_saved_count--;
		pthread_mutex_unlock(&g_inject_config_mutex);
		IMP_LOG_ERR(TAG, "inject frame path is too long\n");
		return -1;
	}
	pthread_mutex_unlock(&g_inject_config_mutex);

	fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_SYNC, 0644);
	if (fd < 0) {
		IMP_LOG_ERR(TAG, "open %s failed: %s\n", path, strerror(errno));
		goto rollback;
	}
	data = (const unsigned char *)(uintptr_t)frame->virAddr;
	if (__jz_inject_write_all(fd, data, y_size) < 0) {
		IMP_LOG_ERR(TAG, "write %s Y failed: %s\n", path, strerror(errno));
		goto close_partial;
	}
	data += uv_offset;
	if (__jz_inject_write_all(fd, data, uv_size) < 0) {
		IMP_LOG_ERR(TAG, "write %s UV failed: %s\n", path, strerror(errno));
		goto close_partial;
	}
	if (fsync(fd) < 0) {
		IMP_LOG_ERR(TAG, "fsync %s failed: %s\n", path, strerror(errno));
		goto close_partial;
	}
	close(fd);

	pthread_mutex_lock(&g_inject_config_mutex);
	if (generation == g_inject_save_generation)
		g_inject_last_saved_timestamp = frame->timeStamp;
	pthread_mutex_unlock(&g_inject_config_mutex);
	return 1;

close_partial:
	close(fd);
	if (unlink(path) < 0)
		IMP_LOG_WARN(TAG, "unlink partial %s failed: %s\n", path, strerror(errno));
rollback:
	pthread_mutex_lock(&g_inject_config_mutex);
	if (generation == g_inject_save_generation &&
		g_inject_saved_count == save_index + 1)
		g_inject_saved_count--;
	pthread_mutex_unlock(&g_inject_config_mutex);
	return -1;
}

static void __jz_inject_mark_capture_start(int64_t timestamp)
{
	pthread_mutex_lock(&g_inject_config_mutex);
	if (g_inject_save_enabled && g_inject_capture_start_timestamp < 0)
		g_inject_capture_start_timestamp = timestamp;
	pthread_mutex_unlock(&g_inject_config_mutex);
}

static int __jz_inject_write_encoded_frame(const IMPEncoderStream *stream,
	int64_t timestamp, IMPPayloadType payload)
{
	char path[PATH_MAX];
	char save_dir[PATH_MAX];
	const char *extension;
	unsigned int target_count;
	unsigned int save_index;
	unsigned int generation;
	int fd = -1;
	int open_flags;
	int ret = -1;
	off_t original_size = -1;
	bool new_file;

	if (stream == NULL || stream->pack == NULL || stream->packCount == 0 ||
		(payload != PT_H264 && payload != PT_H265)) {
		IMP_LOG_ERR(TAG, "%s(%d): invalid encoded stream or payload=%d\n",
			__func__, __LINE__, (int)payload);
		return -1;
	}
	extension = payload == PT_H264 ? "h264" : "h265";

	pthread_mutex_lock(&g_inject_config_mutex);
	target_count = g_inject_save_count * 5U;
	if (!g_inject_save_enabled || g_inject_capture_start_timestamp < 0 ||
		timestamp < g_inject_capture_start_timestamp ||
		g_inject_encoded_saved_count >= target_count) {
		pthread_mutex_unlock(&g_inject_config_mutex);
		return 0;
	}
	strncpy(save_dir, g_inject_save_dir, sizeof(save_dir) - 1);
	save_dir[sizeof(save_dir) - 1] = '\0';
	generation = g_inject_save_generation;
	save_index = g_inject_encoded_saved_count;
	if (save_index == 0) {
		if (snprintf(path, sizeof(path), "%s/%lld-g%u.%s", save_dir,
				(long long)g_inject_capture_start_timestamp, generation,
				extension) >= (int)sizeof(path)) {
			pthread_mutex_unlock(&g_inject_config_mutex);
			IMP_LOG_ERR(TAG, "inject encoded stream path is too long\n");
			return -1;
		}
		strncpy(g_inject_encoded_save_path, path,
			sizeof(g_inject_encoded_save_path) - 1);
		g_inject_encoded_save_path[sizeof(g_inject_encoded_save_path) - 1] = '\0';
		g_inject_encoded_payload = (int)payload;
	} else {
		if (g_inject_encoded_payload != (int)payload ||
			g_inject_encoded_save_path[0] == '\0') {
			pthread_mutex_unlock(&g_inject_config_mutex);
			IMP_LOG_ERR(TAG, "inject encoder payload changed during capture\n");
			return -1;
		}
		strncpy(path, g_inject_encoded_save_path, sizeof(path) - 1);
		path[sizeof(path) - 1] = '\0';
	}
	g_inject_encoded_saved_count++;
	pthread_mutex_unlock(&g_inject_config_mutex);

	new_file = save_index == 0;
	open_flags = O_WRONLY | O_SYNC;
	open_flags |= new_file ? (O_CREAT | O_EXCL) : O_APPEND;
	fd = open(path, open_flags, 0644);
	if (fd < 0) {
		IMP_LOG_ERR(TAG, "open %s failed: %s\n", path, strerror(errno));
		goto rollback;
	}
	original_size = lseek(fd, 0, SEEK_END);
	if (original_size < 0) {
		IMP_LOG_ERR(TAG, "seek %s failed: %s\n", path, strerror(errno));
		goto close_partial;
	}
	for (uint32_t i = 0; i < stream->packCount; ++i) {
		const IMPEncoderPack *pack = &stream->pack[i];
		if (pack->length == 0)
			continue;
		if (pack->virAddr == 0 || __jz_inject_write_all(fd,
				(const unsigned char *)(uintptr_t)pack->virAddr, pack->length) < 0) {
			IMP_LOG_ERR(TAG, "write %s pack %u failed: %s\n", path, i, strerror(errno));
			goto close_partial;
		}
	}
	if (fsync(fd) < 0) {
		IMP_LOG_ERR(TAG, "fsync %s failed: %s\n", path, strerror(errno));
		goto close_partial;
	}
	close(fd);
	return 0;

close_partial:
	if (original_size >= 0 && ftruncate(fd, original_size) < 0)
		IMP_LOG_WARN(TAG, "truncate partial frame from %s failed: %s\n",
			path, strerror(errno));
	(void)fsync(fd);
	close(fd);
	if (new_file && original_size == 0 && unlink(path) < 0)
		IMP_LOG_WARN(TAG, "unlink empty %s failed: %s\n", path, strerror(errno));
rollback:
	pthread_mutex_lock(&g_inject_config_mutex);
	if (generation == g_inject_save_generation) {
		if (g_inject_encoded_saved_count == save_index + 1)
			g_inject_encoded_saved_count--;
		if (new_file && g_inject_encoded_saved_count == 0) {
			g_inject_encoded_save_path[0] = '\0';
			g_inject_encoded_payload = -1;
		}
	}
	pthread_mutex_unlock(&g_inject_config_mutex);
	return ret;
}

static int __jz_inject_copy_nv12(const IMPFrameInfo *source, IMPFrameInfo *destination)
{
	uint32_t source_y_size;
	uint32_t destination_y_size;
	uint32_t source_uv_offset;
	uint32_t destination_uv_offset;
	uint32_t uv_size;

	if (source == NULL || destination == NULL || source->virAddr == 0 ||
		destination->virAddr == 0 ||
		(source->pixfmt != PIX_FMT_NV12 && source->pixfmt != PIX_FMT_YUV420P) ||
		(destination->pixfmt != PIX_FMT_NV12 && destination->pixfmt != PIX_FMT_YUV420P) ||
		source->width != destination->width ||
		source->height != destination->height) {
		IMP_LOG_ERR(TAG, "inject frame format mismatch: src=%ux%u/%u dst=%ux%u/%u\n",
			source ? source->width : 0, source ? source->height : 0,
			source ? source->pixfmt : 0, destination ? destination->width : 0,
			destination ? destination->height : 0, destination ? destination->pixfmt : 0);
		return -1;
	}

	source_y_size = source->width * source->height;
	destination_y_size = destination->width * destination->height;
	source_uv_offset = ((source->height + 15) & ~15U) * source->width;
	destination_uv_offset = ((destination->height + 15) & ~15U) * destination->width;
	uv_size = source->width * source->height / 2;
	if (source_y_size > source->size || source_uv_offset > source->size ||
		uv_size > source->size - source_uv_offset || destination_y_size > destination->size ||
		destination_uv_offset > destination->size ||
		uv_size > destination->size - destination_uv_offset) {
		IMP_LOG_ERR(TAG, "inject frame buffer too small: src_size=%u dst_size=%u\n",
			source->size, destination->size);
		return -1;
	}

	memcpy((void *)(uintptr_t)destination->virAddr,
		(void *)(uintptr_t)source->virAddr, source_y_size);
	memcpy((unsigned char *)(uintptr_t)destination->virAddr + destination_uv_offset,
		(unsigned char *)(uintptr_t)source->virAddr + source_uv_offset, uv_size);
	return 0;
}

static void __jz_inject_release_source_frame(IMPFrameInfo **frame)
{
	int ret;

	if (frame == NULL || *frame == NULL)
		return;
	ret = IMP_FrameSource_ReleaseFrame(JZ_INJECT_SOURCE_CHANNEL, *frame);
	if (ret < 0)
		IMP_LOG_ERR(TAG, "IMP_FrameSource_ReleaseFrame(%d) failed: %d\n",
			JZ_INJECT_SOURCE_CHANNEL, ret);
	*frame = NULL;
}

static void *__jz_inject_thread(void *arg)
{
	(void)arg;
	while (g_inject_running) {
		IMPFrameInfo *source_frame = NULL;
		IMPFrameInfo *inject_frame = NULL;
		pthread_mutex_lock(&g_frame_capture_mutex);
		int ret = IMP_FrameSource_GetFrame(JZ_INJECT_SOURCE_CHANNEL, &source_frame);
		if (ret < 0 || source_frame == NULL) {
			pthread_mutex_unlock(&g_frame_capture_mutex);
			usleep(5000);
			continue;
		}

		ret = IMP_FrameSource_DequeueBuffer(JZ_INJECT_FS_CHANNEL, &inject_frame);
		if (ret < 0 || inject_frame == NULL) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_DequeueBuffer(%d) failed: %d\n",
				JZ_INJECT_FS_CHANNEL, ret);
			__jz_inject_release_source_frame(&source_frame);
			pthread_mutex_unlock(&g_frame_capture_mutex);
			usleep(1000);
			continue;
		}

		if (__jz_inject_copy_nv12(source_frame, inject_frame) < 0) {
			memset((void *)(uintptr_t)inject_frame->virAddr, 0, inject_frame->size);
		}
		/* Update the timestamp Region while this source frame is still the
		 * frame being copied.  QueueBuffer is deliberately after this call so
		 * the encoder cannot consume a frame with the previous OSD text. */
		if (__jz_ipuosd_write_frame_timestamp(JZ_INJECT_SOURCE_CHANNEL,
				source_frame->timeStamp, 0) < 0)
			IMP_LOG_WARN(TAG, "write CHN%d inject raw frame timestamp=%lld failed\n",
				JZ_INJECT_SOURCE_CHANNEL, (long long)source_frame->timeStamp);
		inject_frame->timeStamp = source_frame->timeStamp;
		/* DequeueBuffer and QueueBuffer are a strict pair. If QueueBuffer fails,
		 * return the dequeued external frame through ReleaseFrame so it does not
		 * permanently reduce the free-buffer semaphore. */
		ret = IMP_FrameSource_QueueBuffer(JZ_INJECT_FS_CHANNEL, inject_frame);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_QueueBuffer(%d) failed: %d\n",
				JZ_INJECT_FS_CHANNEL, ret);
			IMP_FrameSource_ReleaseFrame(JZ_INJECT_FS_CHANNEL, inject_frame);
		} else {
			/* The frame is now accepted by the Inject channel.  Save only this
			 * successful input so every NV12 file has a corresponding encoded
			 * frame candidate.  The source frame is still held at this point. */
			int save_ret = __jz_inject_write_file(source_frame);
			if (save_ret > 0)
				__jz_inject_mark_capture_start(source_frame->timeStamp);
			else if (save_ret < 0)
				IMP_LOG_ERR(TAG, "save CHN%d frame timestamp=%lld failed\n",
					JZ_INJECT_SOURCE_CHANNEL, (long long)source_frame->timeStamp);
		}

		__jz_inject_release_source_frame(&source_frame);
		pthread_mutex_unlock(&g_frame_capture_mutex);
	}
	return NULL;
}

static int __jz_inject_create_channel(void)
{
	IMPFSChnAttr attr;
	memset(&attr, 0, sizeof(attr));
	attr.i2dattr.i2d_enable = 0;
	attr.pixFmt = PIX_FMT_NV12;
	attr.outFrmRateNum = __jz_inject_source_fps_num();
	attr.outFrmRateDen = gconf_FPS_Den;
	/* A 4K NV12 frame is about 12.4 MiB.  This board has a 64 MiB
	 * continuous pool, so three inject buffers cannot coexist with ISP,
	 * encoder and OSD allocations.  The worker uses one dequeued buffer at a
	 * time and returns it before the next frame, therefore one buffer is
	 * sufficient and leaves the required headroom. */
	attr.nrVBs = 1;
	attr.type = FS_INJ_CHANNEL;
	attr.scaler.enable = 0;
	attr.crop.enable = 0;
	attr.picWidth = __jz_stream_width(JZ_INJECT_SOURCE_CHANNEL);
	attr.picHeight = __jz_stream_height(JZ_INJECT_SOURCE_CHANNEL);
	IMP_LOG_INFO(TAG,
		"Inject pipeline: source CHN%d -> external FS CHN%d -> encoder CHN%d, %ux%u@%u/%u\n",
		JZ_INJECT_SOURCE_CHANNEL, JZ_INJECT_FS_CHANNEL, JZ_INJECT_SOURCE_CHANNEL,
		attr.picWidth, attr.picHeight, attr.outFrmRateNum, attr.outFrmRateDen);
	if (IMP_FrameSource_ExternInject_CreateChn(JZ_INJECT_FS_CHANNEL, &attr) < 0) {
		IMP_LOG_ERR(TAG, "IMP_FrameSource_ExternInject_CreateChn(%d) failed\n",
			JZ_INJECT_FS_CHANNEL);
		return -1;
	}
	g_inject_channel_created = true;
	return 0;
}

static int __jz_inject_start(void)
{
	if (!g_inject_channel_created) {
		IMP_LOG_ERR(TAG, "%s(%d): inject channel not created\n", __func__, __LINE__);
		return -1;
	}
	/* Use one copy-depth buffer. Two 4K buffers plus a user staging buffer
	 * exceed the PRJ009's 64 MB runtime budget; no-copy depth is incompatible
	 * with the current firmware's physical-buffer QBUF state machine. */
	int ret = IMP_FrameSource_SetFrameDepth(JZ_INJECT_SOURCE_CHANNEL, 1);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_FrameSource_SetFrameDepth(%d,1) failed: %d\n",
			JZ_INJECT_SOURCE_CHANNEL, ret);
		return -1;
	}
	g_inject_running = true;
	if (pthread_create(&g_inject_tid, NULL, __jz_inject_thread, NULL) != 0) {
		g_inject_running = false;
		if (IMP_FrameSource_SetFrameDepth(JZ_INJECT_SOURCE_CHANNEL, 0) < 0)
			IMP_LOG_WARN(TAG, "%s(%d): SetFrameDepth(chn=%d,0) rollback failed\n",
				__func__, __LINE__, JZ_INJECT_SOURCE_CHANNEL);
		IMP_LOG_ERR(TAG, "pthread_create inject thread failed\n");
		return -1;
	}
	return 0;
}

static void __jz_inject_stop(void)
{
	if (g_inject_running) {
		g_inject_running = false;
		/* The worker may still own a GetFrame() buffer.  Join it before
		 * changing the source depth so the SDK cannot invalidate that buffer
		 * while the worker is copying or releasing it. */
		pthread_join(g_inject_tid, NULL);
		if (IMP_FrameSource_SetFrameDepth(JZ_INJECT_SOURCE_CHANNEL, 0) < 0)
			IMP_LOG_ERR(TAG, "IMP_FrameSource_SetFrameDepth(%d,0) failed while stopping inject\n",
				JZ_INJECT_SOURCE_CHANNEL);
	}
}

static void __jz_inject_destroy_channel(void)
{
	if (g_inject_channel_created) {
		if (IMP_FrameSource_ExternInject_DestroyChn(JZ_INJECT_FS_CHANNEL) < 0)
			IMP_LOG_ERR(TAG, "IMP_FrameSource_ExternInject_DestroyChn(%d) failed\n",
				JZ_INJECT_FS_CHANNEL);
		g_inject_channel_created = false;
	}
}
#endif
extern "C" {
	extern int IMP_OSD_SetPoolSize(int size);
}

/* 在 IMP_ISP_AddSensor 之前下发 WDR 使能；失败只记录，由调用方决定是否继续。
 * SDK 约束：IMP_ISP_WDR_ENABLE 首次调用必须先于 AddSensor。 */
static void EnableWdr(IMPVI_NUM vi, const char *label)
{
	IMPISPTuningOpsMode mode = IMPISP_TUNING_OPS_MODE_ENABLE;
	int ret = IMP_ISP_WDR_ENABLE(vi, &mode);

	if (ret < 0) {
		IMP_LOG_ERR(TAG, "%s(%d): IMP_ISP_WDR_ENABLE(%s) failed: %d\n",
			__func__, __LINE__, label, ret);
		return;
	}
	IMP_LOG_INFO(TAG, "%s(%d): IMP_ISP_WDR_ENABLE(%s) ok\n",
		__func__, __LINE__, label);
}

/* WDR 生效确认：IMP_ISP_WDR_ENABLE_GET 要求 EnableTuning 已调用，所以只能在
 * ISP 初始化尾部回读。ISP 侧没进 WDR 时这里报 ERR，避免只看使能返回值误判。 */
static void LogWdrState(IMPVI_NUM vi, const char *label)
{
	IMPISPTuningOpsMode mode = IMPISP_TUNING_OPS_MODE_DISABLE;
	IMPISPWdrOutputMode out = IMPISP_WDR_OUTPUT_MODE_FUS_12BIT_FRAME;
	int ret = IMP_ISP_WDR_ENABLE_GET(vi, &mode);

	if (ret < 0) {
		IMP_LOG_ERR(TAG, "%s(%d): IMP_ISP_WDR_ENABLE_GET(%s) failed: %d\n",
			__func__, __LINE__, label, ret);
		return;
	}
	if (mode != IMPISP_TUNING_OPS_MODE_ENABLE) {
		IMP_LOG_ERR(TAG, "%s(%d): %s WDR not enabled, isp enable=%d (check --wdrN against --sbootN)\n",
			__func__, __LINE__, label, mode);
		return;
	}
	ret = IMP_ISP_Tuning_GetWdrOutputMode(vi, &out);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "%s(%d): IMP_ISP_Tuning_GetWdrOutputMode(%s) failed: %d\n",
			__func__, __LINE__, label, ret);
		return;
	}
	IMP_LOG_INFO(TAG, "%s(%d): %s WDR enabled, output mode=%d\n",
		__func__, __LINE__, label, out);
}

static int ImpSystemInit()
{
	/* Sensor0/2 use the first interface group (--vi); sensor1/3 use the
	 * second group (--vi1). Each group is configured consistently as MIPI or
	 * DVP, so mixed group selection remains deterministic. */
	int ret = 0;
	IMPSensorInfo sensor_info;
	IMPSensorInfo sensor_info1;
	IMPSensorInfo sensor_info2;
	IMPSensorInfo sensor_info3;

	memset(&sensor_info,  0, sizeof(IMPSensorInfo));
	memset(&sensor_info1, 0, sizeof(IMPSensorInfo));
	memset(&sensor_info2,  0, sizeof(IMPSensorInfo));
	memset(&sensor_info3, 0, sizeof(IMPSensorInfo));

	strcpy(sensor_info.name, gconf_Sensor_Name);
	sensor_info.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C;
	strcpy(sensor_info.i2c.type, gconf_Sensor_Name);
	sensor_info.i2c.addr = gconf_i2c_addr;
	sensor_info.default_boot = gconf_default_boot;
	sensor_info.sensor_id  = 0;

#define GET_BOARD_CFG(idx, member, def_val) \
    (gconf_board_gpio[idx].member >= 0 ? gconf_board_gpio[idx].member : (def_val))

	if(gconf_vi_interface == 0) {
		// mipi
		sensor_info.i2c.i2c_adapter_id = GET_BOARD_CFG(0, i2c_index, 0);
		sensor_info.rst_gpio = GET_BOARD_CFG(0, reset_gpio, GPIO_PA(20));
		sensor_info.pwdn_gpio = GET_BOARD_CFG(0, pwdn_gpio, -1);
		sensor_info.power_gpio = -1;
		sensor_info.switch_gpio = GET_BOARD_CFG(0, switch_gpio, GPIO_PA(25));
		sensor_info.switch_gpio_state = 0;
		sensor_info.video_interface = IMPISP_SENSOR_VI_MIPI_CSI0;
		sensor_info.mclk = (IMPSensorMclk)GET_BOARD_CFG(0, mclk_index, IMPISP_SENSOR_MCLK0);
	} else {
		// dvp
		sensor_info.i2c.i2c_adapter_id =  GET_BOARD_CFG(0, i2c_index, 1);
		sensor_info.rst_gpio = GET_BOARD_CFG(0, reset_gpio, GPIO_PB(17));
		sensor_info.pwdn_gpio = GET_BOARD_CFG(0, pwdn_gpio, -1);
		sensor_info.power_gpio = -1;
		sensor_info.switch_gpio = GET_BOARD_CFG(0, switch_gpio ,GPIO_PA(25));
		sensor_info.switch_gpio_state = 0;
		sensor_info.video_interface = IMPISP_SENSOR_VI_DVP;
		sensor_info.mclk = (IMPSensorMclk)GET_BOARD_CFG(0, mclk_index, IMPISP_SENSOR_MCLK0);
	}

	// more sensor
	if(gconf_sensor_num > 1){
		strcpy(sensor_info1.name, gconf_Sensor_Name1);
		sensor_info1.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C;
		strcpy(sensor_info1.i2c.type, gconf_Sensor_Name1);
		sensor_info1.i2c.addr = gconf_i2c_addr1;
		sensor_info1.default_boot = gconf_default_boot1;
		sensor_info1.sensor_id = 1;
		/* Sensor1/3 share the second sensor interface.  --vi1 is the
		 * authoritative setting for this pair, independent of sensor0. */
		if(gconf_vi_interface1 == 0){
			// mipi
			sensor_info1.i2c.i2c_adapter_id = GET_BOARD_CFG(1, i2c_index, 1);
			sensor_info1.rst_gpio = GET_BOARD_CFG(1, reset_gpio, GPIO_PA(21));
			sensor_info1.pwdn_gpio = GET_BOARD_CFG(1, pwdn_gpio, -1);
			sensor_info1.power_gpio = -1;
			sensor_info1.switch_gpio = GET_BOARD_CFG(1, switch_gpio, GPIO_PA(26));
			sensor_info1.switch_gpio_state = 0;
			sensor_info1.video_interface = IMPISP_SENSOR_VI_MIPI_CSI1;
			sensor_info1.mclk = (IMPSensorMclk)GET_BOARD_CFG(1, mclk_index, IMPISP_SENSOR_MCLK1);
		} else {
			// dvp
			sensor_info1.i2c.i2c_adapter_id = GET_BOARD_CFG(1, i2c_index, 1);
			sensor_info1.rst_gpio = GET_BOARD_CFG(1, reset_gpio, GPIO_PB(27));
			sensor_info1.pwdn_gpio = GET_BOARD_CFG(1, pwdn_gpio, -1);
			sensor_info1.power_gpio = -1;
		    sensor_info1.switch_gpio = GET_BOARD_CFG(1, switch_gpio, GPIO_PA(26));
		    sensor_info1.switch_gpio_state = 0;
			sensor_info1.video_interface = IMPISP_SENSOR_VI_DVP;
			sensor_info1.mclk = (IMPSensorMclk)GET_BOARD_CFG(1, mclk_index, IMPISP_SENSOR_MCLK1);
		}
	}

	if(gconf_sensor_num > 2){
		strcpy(sensor_info2.name, gconf_Sensor_Name2);
		sensor_info2.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C;
		strcpy(sensor_info2.i2c.type, gconf_Sensor_Name2);
		sensor_info2.i2c.addr = gconf_i2c_addr2;
		sensor_info2.default_boot = gconf_default_boot2;
		sensor_info2.sensor_id = 2;
		/* Sensor0/2 share the first sensor interface. */
		if(gconf_vi_interface == 0){
			// mipi
			sensor_info2.i2c.i2c_adapter_id = GET_BOARD_CFG(2, i2c_index, 0);
			sensor_info2.rst_gpio = GET_BOARD_CFG(2, reset_gpio, -1);
			sensor_info2.pwdn_gpio = GET_BOARD_CFG(2, pwdn_gpio, -1);
			sensor_info2.power_gpio = -1;
			sensor_info2.switch_gpio = GET_BOARD_CFG(2, switch_gpio, GPIO_PA(25));
			sensor_info2.switch_gpio_state = 0;
			sensor_info2.video_interface = IMPISP_SENSOR_VI_MIPI_CSI0;
			sensor_info2.mclk =  (IMPSensorMclk)GET_BOARD_CFG(2, mclk_index, IMPISP_SENSOR_MCLK0);
		} else {
			sensor_info2.i2c.i2c_adapter_id = GET_BOARD_CFG(2, i2c_index, 1);
			sensor_info2.rst_gpio = GET_BOARD_CFG(2, reset_gpio, GPIO_PB(17));
			sensor_info2.pwdn_gpio = GET_BOARD_CFG(2, pwdn_gpio, -1);
			sensor_info2.power_gpio = -1;
			sensor_info2.switch_gpio = GET_BOARD_CFG(2, switch_gpio, GPIO_PA(25));
			sensor_info2.switch_gpio_state = 0;
			sensor_info2.video_interface = IMPISP_SENSOR_VI_DVP;
			sensor_info2.mclk = (IMPSensorMclk)GET_BOARD_CFG(2, mclk_index, IMPISP_SENSOR_MCLK0);
		}
	}

	if(gconf_sensor_num > 3){
		strcpy(sensor_info3.name, gconf_Sensor_Name3);
		sensor_info3.cbus_type = TX_SENSOR_CONTROL_INTERFACE_I2C;
		strcpy(sensor_info3.i2c.type, gconf_Sensor_Name3);
		sensor_info3.i2c.addr = gconf_i2c_addr3;
		sensor_info3.default_boot = gconf_default_boot3;
		sensor_info3.sensor_id = 3;
		/* Sensor1/3 share the second sensor interface. */
		if(gconf_vi_interface1 == 0){
			// mipi
			sensor_info3.i2c.i2c_adapter_id = GET_BOARD_CFG(3, i2c_index, 1);
			sensor_info3.rst_gpio =  GET_BOARD_CFG(3, reset_gpio, -1);
			sensor_info3.pwdn_gpio = GET_BOARD_CFG(3, pwdn_gpio, -1);
			sensor_info3.power_gpio = -1;
			sensor_info3.switch_gpio = GET_BOARD_CFG(3, switch_gpio, GPIO_PA(26));
			sensor_info3.switch_gpio_state = 0;
			sensor_info3.video_interface = IMPISP_SENSOR_VI_MIPI_CSI1;
			sensor_info3.mclk = (IMPSensorMclk)GET_BOARD_CFG(3, mclk_index, IMPISP_SENSOR_MCLK1);
		} else {
			sensor_info3.i2c.i2c_adapter_id = GET_BOARD_CFG(3, i2c_index, 1);
			sensor_info3.rst_gpio = GET_BOARD_CFG(3, reset_gpio, GPIO_PB(27));
			sensor_info3.pwdn_gpio = GET_BOARD_CFG(3, pwdn_gpio, -1);
			sensor_info3.power_gpio = -1;
			sensor_info3.switch_gpio = GET_BOARD_CFG(3, switch_gpio, GPIO_PA(26));
			sensor_info3.switch_gpio_state = 0;
			sensor_info3.video_interface = IMPISP_SENSOR_VI_DVP;
			sensor_info3.mclk = (IMPSensorMclk)GET_BOARD_CFG(3, mclk_index, IMPISP_SENSOR_MCLK1);
		}
	}

	memset(g_sensor_info_cache, 0, sizeof(g_sensor_info_cache));
	memcpy(&g_sensor_info_cache[0], &sensor_info, sizeof(IMPSensorInfo));
	if (gconf_sensor_num > 1)
		memcpy(&g_sensor_info_cache[1], &sensor_info1, sizeof(IMPSensorInfo));
	if (gconf_sensor_num > 2)
		memcpy(&g_sensor_info_cache[2], &sensor_info2, sizeof(IMPSensorInfo));
	if (gconf_sensor_num > 3)
		memcpy(&g_sensor_info_cache[3], &sensor_info3, sizeof(IMPSensorInfo));

	IMP_LOG_DBG(TAG, "ImpSystemInit start\n");
	/* The FrameSource direct mode is a driver-global setting.  Encoder
	 * attributes alone do not change it, and external injection requires
	 * mode 0 before IMP_System_Init creates the FrameSource instance. */
	#if 0
    if (sdk_is_init == 0) {
		ret = IMP_FrameSource_SetDirectMode(gconf_direct_mode);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_SetDirectMode(%d) failed: %d\n",
				gconf_direct_mode, ret);
			return -1;
		}
	}
    #endif
	/* 系统级初始化（ISP/传感器/System_Init/EnableTuning）只在首次执行。
	 * 热重建场景（sdk_is_init==1，Web 切分辨率）时系统已就绪，重复
	 * Open/AddSensor/EnableSensor/EnableTuning 会失败并触发反初始化。 */
	if (sdk_is_init == 0)
	{
	if(IMP_ISP_Open()){
		IMP_LOG_ERR(TAG, "failed to EmuISPOpen\n");
		return -1;
	}

	/* --wdr/--wdr1/--wdr2/--wdr3：在 AddSensor/EnableSensor 之前下发 WDR 使能，
	 * SDK 要求 WDR_ENABLE 首次调用必须在 AddSensor 之前，传感器按 WDR 时序启动。
	 * 使能失败只记录，不影响后续链路启动（非 WDR 型号传 1 时仍可出线性流）。 */
	if ((gconf_wdr1 != 0 && gconf_sensor_num <= 1) ||
		(gconf_wdr2 != 0 && gconf_sensor_num <= 2) ||
		(gconf_wdr3 != 0 && gconf_sensor_num <= 3))
		IMP_LOG_ERR(TAG, "%s(%d): --wdr1/2/3 given but that sensor is not enabled (sensornum=%d), skip wdr enable\n",
			__func__, __LINE__, gconf_sensor_num);

	if (gconf_wdr != 0)
		EnableWdr(IMPVI_MAIN, "sensor0");
	if (gconf_wdr1 != 0 && gconf_sensor_num > 1)
		EnableWdr(IMPVI_SEC, "sensor1");
	if (gconf_wdr2 != 0 && gconf_sensor_num > 2)
		EnableWdr(IMPVI_THR, "sensor2");
	if (gconf_wdr3 != 0 && gconf_sensor_num > 3)
		EnableWdr(IMPVI_FOUR, "sensor3");

	if (gconf_sensor_num > 1){
		IMPISPCameraInputMode sDualSensorMode;
		memset(&sDualSensorMode, 0x0, sizeof(IMPISPCameraInputMode));
		sDualSensorMode.sensor_num = (IMPISPSensorNum)gconf_sensor_num;
		if (IMP_ISP_SetCameraInputMode(&sDualSensorMode) != 0)
			IMP_LOG_ERR(TAG, "%s(%d): IMP_ISP_SetCameraInputMode(sensor_num=%d) failed\n",
				__func__, __LINE__, gconf_sensor_num);
	}

	ret = IMP_ISP_AddSensor(IMPVI_MAIN, &sensor_info);
	if(ret < 0){
		IMP_LOG_ERR(TAG, "failed to AddSensor\n");
		return -1;
	}

	if (gconf_sensor_num > 1) {
		ret = IMP_ISP_AddSensor(IMPVI_SEC, &sensor_info1);
		if(ret < 0){
			IMP_LOG_ERR(TAG, "failed to AddSensor\n");
			return -1;
		}
	}
	if (gconf_sensor_num > 2) {
		ret = IMP_ISP_AddSensor(IMPVI_THR, &sensor_info2);
		if(ret < 0){
			IMP_LOG_ERR(TAG, "failed to AddSensor\n");
			return -1;
		}
	}
	if (gconf_sensor_num > 3) {
		ret = IMP_ISP_AddSensor(IMPVI_FOUR, &sensor_info3);
		if(ret < 0){
			IMP_LOG_ERR(TAG, "failed to AddSensor\n");
			return -1;
		}
	}

	ret = IMP_ISP_EnableSensor(IMPVI_MAIN, &sensor_info);
	if(ret < 0){
		IMP_LOG_ERR(TAG, "failed to EnableSensor\n");
		return -1;
	}

	if (gconf_sensor_num > 1) {
		ret = IMP_ISP_EnableSensor(IMPVI_SEC, &sensor_info1);
		if(ret < 0){
			IMP_LOG_ERR(TAG, "failed to EnableSensor\n");
			return -1;
		}
	}
	if (gconf_sensor_num > 2) {
		ret = IMP_ISP_EnableSensor(IMPVI_THR, &sensor_info2);
		if(ret < 0){
			IMP_LOG_ERR(TAG, "failed to EnableSensor\n");
			return -1;
		}
	}
	if (gconf_sensor_num > 3) {
		ret = IMP_ISP_EnableSensor(IMPVI_FOUR, &sensor_info3);
		if(ret < 0){
			IMP_LOG_ERR(TAG, "failed to EnableSensor\n");
			return -1;
		}
	}

	if (IMP_System_Init() != 0)
		IMP_LOG_ERR(TAG, "%s(%d): IMP_System_Init failed, continue to EnableTuning\n",
			__func__, __LINE__);

	ret = IMP_ISP_EnableTuning();
	if(ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_ISP_EnableTuning error\n");
		return -1;
	}

	/* 回读确认 --wdrN 是否真的生效；EnableTuning 之前 SDK 不允许回读 */
	if (gconf_wdr != 0)
		LogWdrState(IMPVI_MAIN, "sensor0");
	if (gconf_wdr1 != 0 && gconf_sensor_num > 1)
		LogWdrState(IMPVI_SEC, "sensor1");
	if (gconf_wdr2 != 0 && gconf_sensor_num > 2)
		LogWdrState(IMPVI_THR, "sensor2");
	if (gconf_wdr3 != 0 && gconf_sensor_num > 3)
		LogWdrState(IMPVI_FOUR, "sensor3");
	}

	// set fps
	IMPISPSensorFps fps;
	fps.num = gconf_FPS_Num;
	fps.den = gconf_FPS_Den;
	ret = IMP_ISP_Tuning_SetSensorFPS(IMPVI_MAIN, &fps);
	if(ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetSensorFPS error\n");
		return -1;
	} else {
		IMP_LOG_INFO(TAG, "Set Sensor FPS = %d, DEN = %d\n", gconf_FPS_Num, gconf_FPS_Den);
	}
	if (gconf_sensor_num > 1) {
		fps.num = gconf_Sec_FPS_Num;
		fps.den = gconf_FPS_Den;
		ret = IMP_ISP_Tuning_SetSensorFPS(IMPVI_SEC, &fps);
		if(ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetSensorFPS error\n");
			return -1;
		} else {
			IMP_LOG_INFO(TAG, "Set Sensor FPS = %d, DEN = %d\n", gconf_Sec_FPS_Num, gconf_FPS_Den);
		}
	}
	if (gconf_sensor_num > 2) {
		fps.num = gconf_Thr_FPS_Num;
		fps.den = gconf_FPS_Den;
		ret = IMP_ISP_Tuning_SetSensorFPS(IMPVI_THR, &fps);
		if(ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetSensorFPS error\n");
			return -1;
		} else {
			IMP_LOG_INFO(TAG, "Set Sensor FPS = %d, DEN = %d\n", gconf_Thr_FPS_Num, gconf_FPS_Den);
		}
	}
	if (gconf_sensor_num > 3) {
		fps.num = gconf_Fou_FPS_Num;
		fps.den = gconf_FPS_Den;
		ret = IMP_ISP_Tuning_SetSensorFPS(IMPVI_FOUR, &fps);
		if(ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetSensorFPS error\n");
			return -1;
		} else {
			IMP_LOG_INFO(TAG, "Set Sensor FPS = %d, DEN = %d\n", gconf_Fou_FPS_Num, gconf_FPS_Den);
		}
	}

	IMP_LOG_DBG(TAG, "ImpSystemInit success\n");

	return 0;
}

static int ImpSystemDeInit()
{
	/*
	   the code below based on this
	   dual 2 mipi sensor
	   vi  0
	   vi1 0
	   dual 1 dvp 1 mipi sensor
	   vi  1
	   vi1 0
	   */
	int ret = 0;

	ret = IMP_ISP_DisableSensor(IMPVI_MAIN);
	if(ret < 0){
		IMP_LOG_ERR(TAG, "failed to DisableSensor\n");
		return -1;
	}

	if (gconf_sensor_num > 1) {
		if(IMP_ISP_DisableSensor(IMPVI_SEC) < 0){
		    IMP_LOG_ERR(TAG, "failed to DisableSensor\n");
		    return -1;
		}
	}
	if (gconf_sensor_num > 2) {
		if(IMP_ISP_DisableSensor(IMPVI_THR) < 0){
		    IMP_LOG_ERR(TAG, "failed to DisableSensor\n");
		    return -1;
		}
	}
	if (gconf_sensor_num > 3) {
		if(IMP_ISP_DisableSensor(IMPVI_FOUR) < 0){
		    IMP_LOG_ERR(TAG, "failed to DisbaleSensor\n");
		    return -1;
		}
	}
	if(IMP_ISP_DelSensor(IMPVI_MAIN, &g_sensor_info_cache[0]) < 0){

		IMP_LOG_ERR(TAG, "failed to DelSensor\n");
		return -1;
	}

	if (gconf_sensor_num > 1) {
		if(IMP_ISP_DelSensor(IMPVI_SEC, &g_sensor_info_cache[1]) < 0){
			IMP_LOG_ERR(TAG, "failed to DelSensor\n");
		    return -1;
		}
	}
	if (gconf_sensor_num > 2) {
		if(IMP_ISP_DelSensor(IMPVI_THR, &g_sensor_info_cache[2]) < 0){
			IMP_LOG_ERR(TAG, "failed to DelSensor\n");
			return  -1;
		}
	}
	if (gconf_sensor_num > 3) {
		if(IMP_ISP_DelSensor(IMPVI_FOUR, &g_sensor_info_cache[3]) < 0){
			IMP_LOG_ERR(TAG, "failed to DelSensor\n");
			return -1;
		}
	}

    if(sdk_is_init == 0)
	{
        if (IMP_System_Exit() < 0) {
			IMP_LOG_ERR(TAG, "%s(%d): IMP_System_Exit failed\n", __func__, __LINE__);
			return -1;
		}
    }
	if(IMP_ISP_DisableTuning() < 0) {
		IMP_LOG_ERR(TAG, "IMP_ISP_DisableTuning error\n");
		return -1;
	}

    if(IMP_ISP_Close()){
		IMP_LOG_ERR(TAG, "failed to open ISP\n");
		return -1;
	}

	IMP_LOG_DBG(TAG, "ImpSystemInit success\n");

	return ret;
}
static void TextDataFill(void *data, int stride_chars, int text_len, const char *DataStr)
{
	int i, j;
	int penpos_t = 0;
	int fontadv = 0;
	void *dataData = NULL;
	if (data == NULL || DataStr == NULL || stride_chars <= 0 || text_len <= 0)
		return;
	for (i = 0; i < text_len; i++){
		int glyph_index = -1;
		if (DataStr[i] >= '0' && DataStr[i] <= '9')
			glyph_index = DataStr[i] - '0';
		else if (DataStr[i] == '-')
			glyph_index = 10;
		else if (DataStr[i] == ' ')
			glyph_index = 11;
		else if (DataStr[i] == ':')
			glyph_index = 12;
		else if (DataStr[i] == '.')
			glyph_index = 13;
		else if (DataStr[i] >= 'A' && DataStr[i] <= 'Z')
			glyph_index = 14 + (DataStr[i] - 'A');
		else if (DataStr[i] >= 'a' && DataStr[i] <= 'z')
			glyph_index = 40 + (DataStr[i] - 'a');
		if (glyph_index < 0)
			continue;
		dataData = (void *)gBgramap[glyph_index].pdata;
		fontadv = gBgramap[glyph_index].width;
		penpos_t += fontadv;

		for (j = 0; j < gBgramapHight; j++){
			memcpy((void *)((uint32_t *)data + j * stride_chars * gBgramapWidthMax + penpos_t - fontadv),
					(void *)((uint32_t *)dataData + j * fontadv), fontadv * sizeof(uint32_t));
		}
	}
}

static void __jz_isposd_update_text(int stream, int slot, int handle,
	void *data, int dataSize, const char *text)
{
	int isp = __jz_isp_index_for_stream(stream);
	char clipped[gStringOSDSize];
	bool configured;
	int len;
	int capacity;
	int glyph_size = gBgramapHight * gBgramapWidthMax * (int)sizeof(uint32_t);
	IMPIspOsdAttrAsm attr;
	if (isp < 0 || isp >= JZ_ISP_OSD_CHANNELS || handle < 0 || data == NULL ||
		text == NULL || text[0] == '\0')
		return;
	memset(clipped, 0, sizeof(clipped));
	len = __jz_isposd_text_len(stream, text);
	if (len <= 0)
		return;
	capacity = glyph_size > 0 ? dataSize / glyph_size : 0;
	if (capacity > 0 && __jz_stream_width(stream) > 10) {
		int frame_capacity = (__jz_stream_width(stream) - 10) / gBgramapWidthMax;
		if (frame_capacity > 0 && capacity > frame_capacity)
			capacity = frame_capacity;
	}
	if (capacity < 1)
		return;
	if (len > capacity)
		len = capacity;
	memcpy(clipped, text, (size_t)len);
	memset(data, 0, (size_t)dataSize);
	TextDataFill(data, capacity, len, clipped);
	memset(&attr, 0, sizeof(attr));
	attr.type = ISP_OSD_REG_PIC;
	attr.stsinglepicAttr.chnOSDAttr.osd_argb_type = IMP_ISP_ARGB_TYPE_BGRA;
	attr.stsinglepicAttr.chnOSDAttr.osd_pixel_alpha_disable = IMPISP_TUNING_OPS_MODE_DISABLE;
	attr.stsinglepicAttr.pic.pinum = handle;
	attr.stsinglepicAttr.chnOSDAttr.osd_group = 1;
	attr.stsinglepicAttr.chnOSDAttr.osd_overlap = 0;
	attr.stsinglepicAttr.pic.osd_enable = 1;
	attr.stsinglepicAttr.pic.osd_left = 10;
	attr.stsinglepicAttr.pic.osd_top = __jz_osd_text_top(stream, slot, gBgramapHight);
	attr.stsinglepicAttr.pic.osd_width = gBgramapWidthMax * capacity;
	attr.stsinglepicAttr.pic.osd_height = gBgramapHight;
	attr.stsinglepicAttr.pic.osd_image = (char *)data;
	attr.stsinglepicAttr.chnOSDAttr.osd_type = IMP_ISP_PIC_ARGB_8888;
	attr.stsinglepicAttr.pic.osd_stride = gBgramapWidthMax * capacity * 4;
	pthread_mutex_lock(&g_osd_state_mutex);
	configured = gIspOsdConfigured[isp][slot];
	pthread_mutex_unlock(&g_osd_state_mutex);
	if (!configured) {
		if (IMP_ISP_Tuning_SetOsdRgnAttr(isp, handle, &attr) < 0) {
			IMP_LOG_ERR(TAG, "configure ISP text OSD failed: isp=%d slot=%d\n",
				isp, slot);
			return;
		}
		pthread_mutex_lock(&g_osd_state_mutex);
		gIspOsdConfigured[isp][slot] = true;
		pthread_mutex_unlock(&g_osd_state_mutex);
	} else if (IMP_OSD_UpdateRgnAttrData_ISP(isp, handle, &attr) < 0) {
		IMP_LOG_ERR(TAG, "update ISP text OSD data failed: isp=%d slot=%d\n",
			isp, slot);
		return;
	}
	/* Show performs overlap adjustment and re-applies every Region in the ISP
	 * group. Keep it off the 500 ms content-update path. */
	if (!__jz_isposd_set_visible(isp, slot, handle, true))
		return;
}

static void __jz_isposd_update_timestamp(int stream)
{
	char text[timeStampDataLen];
	time_t now = time(NULL);
	struct tm now_tm;
	if (localtime_r(&now, &now_tm) == NULL)
		return;
	memset(text, 0, sizeof(text));
	strftime(text, sizeof(text), "%Y-%m-%d %H:%M:%S", &now_tm);
	__jz_isposd_update_text(stream, 0, g_isp_osd_timehandle[__jz_isp_index_for_stream(stream)],
		timeStampData, timeStampDatasize, text);
}

static void __jz_isposd_hide_timestamp(int stream)
{
	int isp = __jz_isp_index_for_stream(stream);
	if (isp >= 0)
		__jz_isposd_set_visible(isp, 0, g_isp_osd_timehandle[isp], false);
}

static void __jz_isposd_update_fps(int stream)
{
	char text[32];
	int isp = __jz_isp_index_for_stream(stream);
	if (isp < 0)
		return;
	snprintf(text, sizeof(text), "FPS:%0.2f", VideoInput::gFps[stream]);
	__jz_isposd_update_text(stream, 1, g_isp_osd_fpshandle[isp],
		fpsStampData, fpsStampDatasize, text);
}

static void __jz_isposd_hide_fps(int stream)
{
	int isp = __jz_isp_index_for_stream(stream);
	if (isp >= 0)
		__jz_isposd_set_visible(isp, 1, g_isp_osd_fpshandle[isp], false);
}

static void __jz_isposd_update_bitrate(int stream)
{
	char text[32];
	int isp = __jz_isp_index_for_stream(stream);
	if (isp < 0)
		return;
	snprintf(text, sizeof(text), "RATE:%0.2fKB", VideoInput::gBitRate[stream] / 8);
	__jz_isposd_update_text(stream, 2, g_isp_osd_bitratehandle[isp],
		bitrateStampData, bitrateStampDatasize, text);
}

static void __jz_isposd_hide_bitrate(int stream)
{
	int isp = __jz_isp_index_for_stream(stream);
	if (isp >= 0)
		__jz_isposd_set_visible(isp, 2, g_isp_osd_bitratehandle[isp], false);
}

static void __jz_isposd_drawstring(int stream)
{
	int isp = __jz_isp_index_for_stream(stream);
	char text[gStringOSDSize];
	if (isp < 0)
		return;
	pthread_mutex_lock(&g_osd_state_mutex);
	strncpy(text, gStringOSD, sizeof(text) - 1);
	text[sizeof(text) - 1] = '\0';
	pthread_mutex_unlock(&g_osd_state_mutex);
	__jz_isposd_update_text(stream, 3, g_isp_osd_stringhandle[isp],
		StringStampData, StringStampDatasize, text);
}

static void __jz_isposd_hide_string(int stream)
{
	int isp = __jz_isp_index_for_stream(stream);
	if (isp >= 0)
		__jz_isposd_set_visible(isp, 3, g_isp_osd_stringhandle[isp], false);
}

static void __attribute__((unused)) __jz_isposd_drawline(int stream)
{
	int isp = __jz_isp_index_for_stream(stream);
	int width = __jz_stream_width(stream);
	int height = __jz_stream_height(stream);
	IMPOSDRgnAttr attr;
	if (isp < 0 || width <= 20 || height <= 20)
		return;
	memset(&attr, 0, sizeof(attr));
	attr.type = OSD_REG_ISP_LINE_RECT;
	attr.osdispdraw.stDrawAttr.pinum = 0;
	attr.osdispdraw.stDrawAttr.type = IMP_ISP_DRAW_LINE;
	attr.osdispdraw.stDrawAttr.color_type = IMPISP_MASK_TYPE_YUV;
	attr.osdispdraw.stDrawAttr.cfg.line.enable = 1;
	attr.osdispdraw.stDrawAttr.cfg.line.startx = 10;
	attr.osdispdraw.stDrawAttr.cfg.line.starty = 10;
	attr.osdispdraw.stDrawAttr.cfg.line.endx = width - 10;
	attr.osdispdraw.stDrawAttr.cfg.line.endy = 10;
	attr.osdispdraw.stDrawAttr.cfg.line.width = 5;
	attr.osdispdraw.stDrawAttr.cfg.line.alpha = 4;
	if (IMP_OSD_SetRgnAttr_ISP(isp, &attr, 0) < 0)
		IMP_LOG_ERR(TAG, "draw ISP line failed: stream=%d\n", stream);
}

static void __attribute__((unused)) __jz_isposd_drawrect(int stream)
{
	int isp = __jz_isp_index_for_stream(stream);
	int width = __jz_stream_width(stream);
	int height = __jz_stream_height(stream);
	IMPOSDRgnAttr attr;
	if (isp < 0 || width <= 20 || height <= 20)
		return;
	memset(&attr, 0, sizeof(attr));
	attr.type = OSD_REG_ISP_LINE_RECT;
	attr.osdispdraw.stDrawAttr.pinum = 1;
	attr.osdispdraw.stDrawAttr.type = IMP_ISP_DRAW_WIND;
	attr.osdispdraw.stDrawAttr.color_type = IMPISP_MASK_TYPE_YUV;
	attr.osdispdraw.stDrawAttr.cfg.wind.enable = 1;
	attr.osdispdraw.stDrawAttr.cfg.wind.left = width / 2;
	attr.osdispdraw.stDrawAttr.cfg.wind.top = height / 3;
	attr.osdispdraw.stDrawAttr.cfg.wind.width = width / 3;
	attr.osdispdraw.stDrawAttr.cfg.wind.height = height / 3;
	attr.osdispdraw.stDrawAttr.cfg.wind.line_width = 3;
	attr.osdispdraw.stDrawAttr.cfg.wind.alpha = 4;
	if (IMP_OSD_SetRgnAttr_ISP(isp, &attr, 0) < 0)
		IMP_LOG_ERR(TAG, "draw ISP rect failed: stream=%d\n", stream);
}

static void __jz_isposd_drawcover(int stream)
{
	int isp = __jz_isp_index_for_stream(stream);
	int width = __jz_stream_width(stream);
	int height = __jz_stream_height(stream);
	IMPOSDRgnAttr attr;
	bool changed;
	if (isp < 0 || width <= 20 || height <= 20)
		return;
	pthread_mutex_lock(&g_osd_state_mutex);
	changed = !gIspOsdVisible[isp][4];
	if (changed)
		gIspOsdVisible[isp][4] = true;
	pthread_mutex_unlock(&g_osd_state_mutex);
	if (!changed)
		return;
	memset(&attr, 0, sizeof(attr));
	attr.type = OSD_REG_ISP_COVER;
	attr.osdispdraw.stCoverAttr.chx = 0;
	attr.osdispdraw.stCoverAttr.pinum = 0;
	attr.osdispdraw.stCoverAttr.mask_en = 1;
	attr.osdispdraw.stCoverAttr.mask_pos_left = width > 310 ? width - 310 : 0;
	attr.osdispdraw.stCoverAttr.mask_pos_top = height > 110 ? height - 110 : 0;
	attr.osdispdraw.stCoverAttr.mask_width = width > 310 ? 300 : width;
	attr.osdispdraw.stCoverAttr.mask_height = height > 110 ? 100 : height;
	attr.osdispdraw.stCoverAttr.mask_type = IMPISP_MASK_TYPE_RGB;
	attr.osdispdraw.stCoverAttr.mask_value.argb.b_value = 255;
	if (IMP_OSD_SetRgnAttr_ISP(isp, &attr, 0) < 0)
		IMP_LOG_ERR(TAG, "draw ISP cover failed: stream=%d\n", stream);
}

static void __jz_isposd_hidecover(int stream)
{
	int isp = __jz_isp_index_for_stream(stream);
	IMPOSDRgnAttr attr;
	bool changed;
	if (isp < 0)
		return;
	pthread_mutex_lock(&g_osd_state_mutex);
	changed = gIspOsdVisible[isp][4];
	if (changed)
		gIspOsdVisible[isp][4] = false;
	pthread_mutex_unlock(&g_osd_state_mutex);
	if (!changed)
		return;
	memset(&attr, 0, sizeof(attr));
	attr.type = OSD_REG_ISP_COVER;
	attr.osdispdraw.stCoverAttr.chx = 0;
	attr.osdispdraw.stCoverAttr.pinum = 0;
	attr.osdispdraw.stCoverAttr.mask_en = 0;
	if (IMP_OSD_SetRgnAttr_ISP(isp, &attr, 0) < 0)
		IMP_LOG_ERR(TAG, "hide ISP cover failed: stream=%d\n", stream);
}

static void __jz_isposd_update(int stream)
{
	if (!__jz_is_main_channel(stream) || !validStreamIndex(stream))
		return;
	JzOsdStateSnapshot snapshot;
	memset(&snapshot, 0, sizeof(snapshot));
	__jz_osd_snapshot(stream, &snapshot);
	if (snapshot.timestamp)
		__jz_isposd_update_timestamp(stream);
	else
		__jz_isposd_hide_timestamp(stream);

	if (snapshot.fps)
		__jz_isposd_update_fps(stream);
	else
		__jz_isposd_hide_fps(stream);
	if (snapshot.bitrate)
		__jz_isposd_update_bitrate(stream);
	else
		__jz_isposd_hide_bitrate(stream);

	if (snapshot.string)
		__jz_isposd_drawstring(stream);
	else
		__jz_isposd_hide_string(stream);

	if (VideoInput::coverIsOn[stream])
		__jz_isposd_drawcover(stream);
	else
		__jz_isposd_hidecover(stream);

}

static void *ISPOSD(void *arg)
{
	(void)arg;
	prctl(PR_SET_NAME, (unsigned long)"carrier-isposd");
	while (isisposd){
		for (int sensor = 0; sensor < gconf_sensor_num && sensor < JZ_ISP_OSD_CHANNELS; ++sensor) {
			int stream = sensor * 3;
			if (__jz_is_isp_osd_channel(stream))
				__jz_isposd_update(stream);
		}
		msleep(500);
	}
	return NULL;
}

static int __jz_isposd_deinit(int isp);

static int __jz_isposd_init(int isp)
{
	int ret = 0;
	int *handles[4];
	size_t handle_count;
	size_t i;
	/* ISPOSD 图片节点：T32P=8、T33=4。不再创建 logo 区域，固定 4 个
	 * 区域（time/string/fps/bitrate）可在 T33 上正常工作。 */
	if (isp < 0 || isp >= JZ_ISP_OSD_CHANNELS) {
		IMP_LOG_ERR(TAG, "%s(%d): invalid isp=%d (valid 0-%d)\n",
			__func__, __LINE__, isp, JZ_ISP_OSD_CHANNELS - 1);
		return -1;
	}
	/* 热重建（Web 切分辨率）会再次进入本函数：先归还上次占用的区域
	 * 节点，否则 ISPOSD freerlist 被占满导致 CreateOsdRgn 失败。 */
	__jz_isposd_deinit(isp);
	pthread_mutex_lock(&g_osd_state_mutex);
	memset(gIspOsdVisible[isp], 0, sizeof(gIspOsdVisible[isp]));
	memset(gIspOsdConfigured[isp], 0, sizeof(gIspOsdConfigured[isp]));
	pthread_mutex_unlock(&g_osd_state_mutex);
	handles[0] = &g_isp_osd_timehandle[isp];
	handles[1] = &g_isp_osd_stringhandle[isp];
	handles[2] = &g_isp_osd_fpshandle[isp];
	handles[3] = &g_isp_osd_bitratehandle[isp];
	handle_count = sizeof(handles) / sizeof(handles[0]);
	for (i = 0; i < handle_count; ++i) {
		*handles[i] = IMP_ISP_Tuning_CreateOsdRgn(isp, NULL);
		if (*handles[i] < 0) {
			IMP_LOG_ERR(TAG, "[%s][%d]IMP_ISP_Tuning_CreateOsdRgn err\n",
				__func__, __LINE__);
			while (i > 0) {
				--i;
				IMP_ISP_Tuning_DestroyOsdRgn(isp, *handles[i]);
				*handles[i] = -1;
			}
			*handles[i] = -1;
			return -1;
		}
	}
	return ret;
}

static int __jz_isposd_deinit(int isp)
{
	int ret = 0;
	if (isp < 0 || isp >= JZ_ISP_OSD_CHANNELS) {
		IMP_LOG_ERR(TAG, "%s(%d): invalid isp=%d (valid 0-%d)\n",
			__func__, __LINE__, isp, JZ_ISP_OSD_CHANNELS - 1);
		return -1;
	}
	pthread_mutex_lock(&g_osd_state_mutex);
	memset(gIspOsdVisible[isp], 0, sizeof(gIspOsdVisible[isp]));
	memset(gIspOsdConfigured[isp], 0, sizeof(gIspOsdConfigured[isp]));
	pthread_mutex_unlock(&g_osd_state_mutex);
	if (g_isp_osd_timehandle[isp] >= 0) {
		if (IMP_ISP_Tuning_DestroyOsdRgn(isp, g_isp_osd_timehandle[isp]) < 0)
			IMP_LOG_ERR(TAG, "%s(%d): destroy ISPOSD time rgn isp=%d handle=%d failed\n",
				__func__, __LINE__, isp, g_isp_osd_timehandle[isp]);
		g_isp_osd_timehandle[isp] = -1;
	}
	if (g_isp_osd_stringhandle[isp] >= 0) {
		if (IMP_ISP_Tuning_DestroyOsdRgn(isp, g_isp_osd_stringhandle[isp]) < 0)
			IMP_LOG_ERR(TAG, "%s(%d): destroy ISPOSD string rgn isp=%d handle=%d failed\n",
				__func__, __LINE__, isp, g_isp_osd_stringhandle[isp]);
		g_isp_osd_stringhandle[isp] = -1;
	}
	if (g_isp_osd_fpshandle[isp] >= 0) {
		if (IMP_ISP_Tuning_DestroyOsdRgn(isp, g_isp_osd_fpshandle[isp]) < 0)
			IMP_LOG_ERR(TAG, "%s(%d): destroy ISPOSD fps rgn isp=%d handle=%d failed\n",
				__func__, __LINE__, isp, g_isp_osd_fpshandle[isp]);
		g_isp_osd_fpshandle[isp] = -1;
	}
	if (g_isp_osd_bitratehandle[isp] >= 0) {
		if (IMP_ISP_Tuning_DestroyOsdRgn(isp, g_isp_osd_bitratehandle[isp]) < 0)
			IMP_LOG_ERR(TAG, "%s(%d): destroy ISPOSD bitrate rgn isp=%d handle=%d failed\n",
				__func__, __LINE__, isp, g_isp_osd_bitratehandle[isp]);
		g_isp_osd_bitratehandle[isp] = -1;
	}
	return ret;
}

static void __jz_ipuosd_deinit_channel(int stream, const IMPCell *encoder);
static void __jz_ipuosd_show(int stream, bool show_timestamp, bool show_fps,
	bool show_bitrate, bool show_string);

/* Text regions are created lazily. Timestamp is enabled by default, while
 * FPS, bitrate and user string regions are allocated only when requested. */
static int __jz_ipuosd_create_text_region(int stream, int region)
{
	OSDStringShow **target;
	int width;
	int height;
	int font_height;
	int line_gap;
	int gap;
	int y;
	int font_num;

	if (!validStreamIndex(stream) || region < 0 || region >= JZ_IPU_OSD_REGION_COUNT ||
		!gIpuOsdGroupCreated[stream]) {
		IMP_LOG_ERR(TAG, "%s(%d): invalid stream=%d region=%d group_created=%d\n",
			__func__, __LINE__, stream, region,
			validStreamIndex(stream) ? gIpuOsdGroupCreated[stream] : 0);
		return -1;
	}
	switch (region) {
	case JZ_IPU_OSD_TIMESTAMP:
		target = &gOSDTimeStampByStream[stream];
		break;
	case JZ_IPU_OSD_FPS:
		target = &gOSDFPSShowByStream[stream];
		break;
	case JZ_IPU_OSD_BITRATE:
		target = &gOSDRATEShowByStream[stream];
		break;
	case JZ_IPU_OSD_STRING:
		target = &gOSDStringShowByStream[stream];
		break;
	default:
		IMP_LOG_ERR(TAG, "%s(%d): unknown text region=%d stream=%d\n",
			__func__, __LINE__, region, stream);
		return -1;
	}
	if (*target != NULL)
		return 0;

	width = __jz_stream_width(stream);
	height = __jz_stream_height(stream);
	font_height = __jz_is_main_channel(stream) ? gBgramapHight : gBgramapHight_sec;
	line_gap = __jz_is_main_channel(stream) ? 8 : 4;
	gap = line_gap;
	if (height > 0) {
		int available_gap = (height - 8 - JZ_IPU_OSD_REGION_COUNT * font_height) /
			(JZ_IPU_OSD_REGION_COUNT - 1);
		if (available_gap < 1)
			available_gap = 1;
		if (gap > available_gap)
			gap = available_gap;
	}
	y = 8 + region * (font_height + gap);
	if (height > 0 && y + font_height > height)
		y = height - font_height;
	if (y < 0)
		y = 0;
	font_num = region == JZ_IPU_OSD_STRING ? gStringOSDSize : 20;
	*target = new OSDStringShow(stream, 8, y, font_num, width, height, 0, 0xff, region);
	if (*target == NULL || (*target)->OSDSetRgnParam() < 0) {
		IMP_LOG_ERR(TAG, "%s(%d): create text region stream=%d region=%d failed\n",
			__func__, __LINE__, stream, region);
		delete *target;
		*target = NULL;
		return -1;
	}
	return 0;
}

static int __jz_ipuosd_init_channel(int stream, const IMPCell *encoder)
{
	if (!__jz_is_ipu_osd_channel(stream) || !validStreamIndex(stream))
		return 0;
	for (int i = 0; i < JZ_IPU_DRAW_REGION_COUNT; ++i) {
		gIpuDrawRegion[stream][i].handle = INVHANDLE;
		gIpuDrawRegion[stream][i].configured = false;
		gIpuDrawRegion[stream][i].visible = false;
		gIpuDrawRegion[stream][i].width = 0;
		gIpuDrawRegion[stream][i].height = 0;
	}
	if (IMP_OSD_CreateGroup(stream) < 0) {
		IMP_LOG_ERR(TAG, "IMP_OSD_CreateGroup(%d) failed\n", stream);
		return -1;
	}
	gIpuOsdGroupCreated[stream] = true;
	IMPCell osdcell = {DEV_ID_OSD, stream, 0};
	if (IMP_OSD_AttachToGroup(&osdcell, (IMPCell *)encoder) < 0) {
		IMP_LOG_ERR(TAG, "IMP_OSD_AttachToGroup(stream=%d) failed\n", stream);
		if (IMP_OSD_DestroyGroup(stream) < 0)
			IMP_LOG_WARN(TAG, "%s(%d): rollback DestroyGroup(stream=%d) failed\n",
				__func__, __LINE__, stream);
		gIpuOsdGroupCreated[stream] = false;
		return -1;
	}

	/* Timestamp is the only default text region. Other text regions are
	 * allocated by __jz_ipuosd_show() when their state becomes visible. */
	if (__jz_ipuosd_create_text_region(stream, JZ_IPU_OSD_TIMESTAMP) < 0) {
		IMP_LOG_ERR(TAG, "%s(%d): create timestamp region stream=%d failed, rollback\n",
			__func__, __LINE__, stream);
		__jz_ipuosd_deinit_channel(stream, encoder);
		return -1;
	}
	/* IMP_OSD_Start is required after the group regions are registered.  The
	 * legacy schedule thread is intentionally disabled in this build, so it
	 * cannot start IPU OSD on our behalf. */
	if (IMP_OSD_Start(stream) < 0) {
		IMP_LOG_ERR(TAG, "IMP_OSD_Start(%d) failed\n", stream);
		__jz_ipuosd_deinit_channel(stream, encoder);
		return -1;
	}
	gIpuOsdGroupStarted[stream] = true;
	pthread_mutex_lock(&g_osd_state_mutex);
	memset(gIpuOsdVisible[stream], 0, sizeof(gIpuOsdVisible[stream]));
	pthread_mutex_unlock(&g_osd_state_mutex);
	JzOsdStateSnapshot snapshot;
	memset(&snapshot, 0, sizeof(snapshot));
	__jz_osd_snapshot(stream, &snapshot);
	__jz_ipuosd_show(stream, snapshot.timestamp, snapshot.fps, snapshot.bitrate, snapshot.string);
	return 0;
}

static void __jz_ipuosd_deinit_channel(int stream, const IMPCell *encoder)
{
	int i;
	if (!validStreamIndex(stream))
		return;
	if (gIpuOsdGroupStarted[stream]) {
		if (IMP_OSD_Stop(stream) < 0)
			IMP_LOG_WARN(TAG, "IMP_OSD_Stop(%d) failed\n", stream);
		gIpuOsdGroupStarted[stream] = false;
	}
	for (i = 0; i < JZ_IPU_DRAW_REGION_COUNT; ++i) {
		JzIpuDrawRegionState *state = &gIpuDrawRegion[stream][i];
		if (state->handle == INVHANDLE)
			continue;
		if (state->visible)
			(void)IMP_OSD_ShowRgn(state->handle, stream, 0);
		if (IMP_OSD_UnRegisterRgn(state->handle, stream) < 0)
			IMP_LOG_WARN(TAG, "IMP_OSD_UnRegisterRgn stream=%d draw_region=%d failed\n", stream, i);
		IMP_OSD_DestroyRgn(state->handle);
		state->handle = INVHANDLE;
		state->configured = false;
		state->visible = false;
	}
	delete gOSDTimeStampByStream[stream];
	delete gOSDFPSShowByStream[stream];
	delete gOSDRATEShowByStream[stream];
	delete gOSDStringShowByStream[stream];
	gOSDTimeStampByStream[stream] = NULL;
	gOSDFPSShowByStream[stream] = NULL;
	gOSDRATEShowByStream[stream] = NULL;
	gOSDStringShowByStream[stream] = NULL;
	if (gIpuOsdGroupCreated[stream]) {
		IMPCell osdcell = {DEV_ID_OSD, stream, 0};
		if (IMP_System_UnBind(&osdcell, (IMPCell *)encoder) < 0)
			IMP_LOG_WARN(TAG, "%s(%d): IMP_System_UnBind(stream=%d) failed\n",
				__func__, __LINE__, stream);
		if (IMP_OSD_DestroyGroup(stream) < 0)
			IMP_LOG_WARN(TAG, "%s(%d): IMP_OSD_DestroyGroup(stream=%d) failed\n",
				__func__, __LINE__, stream);
		gIpuOsdGroupCreated[stream] = false;
	}
}

static void __jz_ipuosd_write_clock(int stream)
{
	char text[32];
	time_t now = time(NULL);
	struct tm *date = localtime(&now);
	if (!date || !gOSDTimeStampByStream[stream])
		return;
	strftime(text, sizeof(text), "%Y-%m-%d %H:%M:%S", date);
	gOSDTimeStampByStream[stream]->StringWrite(text);
}

#ifdef CARRIER_ENABLE_FRAME_INJECT_YUV
static int __jz_ipuosd_write_frame_timestamp(int stream, int64_t timestamp,
	uint64_t update_interval_us)
{
	static int64_t last_timestamp[MAX_STREAM_CNT] = {0};
	JzOsdStateSnapshot snapshot;
	char text[timeStampDataLen];

	if (!validStreamIndex(stream) || timestamp < 0 ||
		!gIpuOsdGroupCreated[stream] || gOSDTimeStampByStream[stream] == NULL) {
		if (__jz_should_log_packet_anomaly(stream))
			IMP_LOG_ERR(TAG, "%s(%d): stream=%d not ready for timestamp, timestamp=%lld\n",
				__func__, __LINE__, stream, (long long)timestamp);
		return -1;
	}
	memset(&snapshot, 0, sizeof(snapshot));
	__jz_osd_snapshot(stream, &snapshot);
	if (!snapshot.timestamp)
		return 0;
	/* update_interval_us == 0 means update every injected frame. */
	if (update_interval_us > 0 && last_timestamp[stream] > 0 &&
		timestamp >= last_timestamp[stream] &&
		(uint64_t)(timestamp - last_timestamp[stream]) < update_interval_us)
		return 0;

	/* Display the exact FrameSource timestamp used by this injected YUV frame.
	 * timeStampDataLen is 20: 19 int64 digits plus the terminating NUL. */
	int length = snprintf(text, sizeof(text), "%lld", (long long)timestamp);
	if (length < 0 || length >= (int)sizeof(text)) {
		IMP_LOG_ERR(TAG, "%s(%d): stream=%d timestamp text overflow: len=%d buf=%u\n",
			__func__, __LINE__, stream, length, (unsigned int)sizeof(text));
		return -1;
	}
	if (gOSDTimeStampByStream[stream]->StringWrite(text) < 0) {
		IMP_LOG_ERR(TAG, "%s(%d): stream=%d write timestamp text '%s' failed\n",
			__func__, __LINE__, stream, text);
		return -1;
	}
	last_timestamp[stream] = timestamp;
	return 0;
}
#endif

static int __jz_ipuosd_configure_draw_region(int stream, int region)
{
	JzIpuDrawRegionState *state;
	IMPOSDRgnAttr attr;
	IMPOSDGrpRgnAttr group_attr;
	int width;
	int height;
	int margin;
	int left;
	int top;
	int right;
	int bottom;

	if (!validStreamIndex(stream) || region < 0 || region >= JZ_IPU_DRAW_REGION_COUNT ||
		!gIpuOsdGroupCreated[stream]) {
		IMP_LOG_ERR(TAG, "%s(%d): invalid stream=%d region=%d group_created=%d\n",
			__func__, __LINE__, stream, region,
			validStreamIndex(stream) ? gIpuOsdGroupCreated[stream] : 0);
		return -1;
	}
	width = __jz_stream_width(stream);
	height = __jz_stream_height(stream);
	if (width <= 1 || height <= 1) {
		IMP_LOG_ERR(TAG, "%s(%d): stream=%d invalid size %dx%d for draw region=%d\n",
			__func__, __LINE__, stream, width, height, region);
		return -1;
	}
	state = &gIpuDrawRegion[stream][region];
	if (state->handle == INVHANDLE) {
		state->handle = IMP_OSD_CreateRgn(NULL);
		if (state->handle == INVHANDLE) {
			IMP_LOG_ERR(TAG, "%s(%d): IMP_OSD_CreateRgn stream=%d region=%d failed\n",
				__func__, __LINE__, stream, region);
			return -1;
		}
		if (IMP_OSD_RegisterRgn(state->handle, stream, NULL) < 0) {
			IMP_LOG_ERR(TAG, "%s(%d): IMP_OSD_RegisterRgn stream=%d region=%d failed\n",
				__func__, __LINE__, stream, region);
			IMP_OSD_DestroyRgn(state->handle);
			state->handle = INVHANDLE;
			return -1;
		}
		memset(&group_attr, 0, sizeof(group_attr));
		group_attr.show = 0;
		group_attr.gAlphaEn = 0;
		group_attr.fgAlhpa = 0xff;
		group_attr.layer = 4 + region;
		if (IMP_OSD_SetGrpRgnAttr(state->handle, stream, &group_attr) < 0) {
			IMP_LOG_ERR(TAG, "%s(%d): IMP_OSD_SetGrpRgnAttr stream=%d region=%d failed\n",
				__func__, __LINE__, stream, region);
			if (IMP_OSD_UnRegisterRgn(state->handle, stream) < 0)
				IMP_LOG_WARN(TAG, "%s(%d): rollback UnRegisterRgn stream=%d region=%d failed\n",
					__func__, __LINE__, stream, region);
			IMP_OSD_DestroyRgn(state->handle);
			state->handle = INVHANDLE;
			return -1;
		}
	}
	if (state->configured && state->width == width && state->height == height)
		return 0;

	memset(&attr, 0, sizeof(attr));
	margin = width > 32 ? width / 16 : 1;
	left = margin;
	top = margin;
	right = width > margin + 1 ? width - margin - 1 : width - 1;
	bottom = height > margin + 1 ? height - margin - 1 : height - 1;
	switch (region) {
	case JZ_IPU_DRAW_LINE:
		attr.type = OSD_REG_HORIZONTAL_LINE;
		attr.rect.p0.x = left;
		attr.rect.p0.y = height / 2;
		attr.rect.p1.x = right;
		attr.rect.p1.y = attr.rect.p0.y;
		attr.fmt = PIX_FMT_MONOWHITE;
		attr.data.lineRectData.color = OSD_IPU_GREEN;
		attr.data.lineRectData.linewidth = width > 128 ? 4 : 2;
		break;
	case JZ_IPU_DRAW_RECT:
		left = width / 4;
		top = height / 4;
		right = width > 4 ? (width * 3) / 4 - 1 : width - 1;
		bottom = height > 4 ? (height * 3) / 4 - 1 : height - 1;
		if (right < left)
			right = left;
		if (bottom < top)
			bottom = top;
		attr.type = OSD_REG_RECT;
		attr.rect.p0.x = left;
		attr.rect.p0.y = top;
		attr.rect.p1.x = right;
		attr.rect.p1.y = bottom;
		attr.fmt = PIX_FMT_MONOWHITE;
		attr.data.lineRectData.color = OSD_IPU_RED;
		attr.data.lineRectData.linewidth = width > 128 ? 4 : 2;
		break;
	case JZ_IPU_DRAW_COVER:
		left = width > 320 ? width - 320 : 0;
		top = height > 120 ? height - 120 : 0;
		right = width - 1;
		bottom = height - 1;
		attr.type = OSD_REG_COVER;
		attr.rect.p0.x = left;
		attr.rect.p0.y = top;
		attr.rect.p1.x = right;
		attr.rect.p1.y = bottom;
		attr.fmt = PIX_FMT_BGRA;
		attr.data.coverData.color = OSD_IPU_BLUE;
		break;
	default:
		IMP_LOG_ERR(TAG, "%s(%d): unknown draw region=%d stream=%d\n",
			__func__, __LINE__, region, stream);
		return -1;
	}
	if (IMP_OSD_SetRgnAttr(state->handle, &attr) < 0) {
		IMP_LOG_ERR(TAG, "%s(%d): IMP_OSD_SetRgnAttr stream=%d region=%d (type=%d) failed\n",
			__func__, __LINE__, stream, region, (int)attr.type);
		return -1;
	}
	state->configured = true;
	state->width = width;
	state->height = height;
	return 0;
}

static int __jz_ipuosd_set_draw_visible(int stream, int region, bool show)
{
	JzIpuDrawRegionState *state;
	if (__jz_ipuosd_configure_draw_region(stream, region) < 0) {
		IMP_LOG_ERR(TAG, "%s(%d): configure draw region stream=%d region=%d failed\n",
			__func__, __LINE__, stream, region);
		return -1;
	}
	state = &gIpuDrawRegion[stream][region];
	if (state->visible == show)
		return 0;
	if (IMP_OSD_ShowRgn(state->handle, stream, show ? 1 : 0) < 0) {
		IMP_LOG_ERR(TAG, "%s(%d): IMP_OSD_ShowRgn stream=%d region=%d show=%d failed\n",
			__func__, __LINE__, stream, region, show ? 1 : 0);
		return -1;
	}
	state->visible = show;
	return 0;
}

static int __jz_ipuosd_hide_draw_region(int stream, int region)
{
	JzIpuDrawRegionState *state;
	if (!validStreamIndex(stream) || region < 0 || region >= JZ_IPU_DRAW_REGION_COUNT) {
		IMP_LOG_ERR(TAG, "%s(%d): invalid stream=%d region=%d\n",
			__func__, __LINE__, stream, region);
		return -1;
	}
	state = &gIpuDrawRegion[stream][region];
	if (state->handle == INVHANDLE || !state->visible)
		return 0;
	if (IMP_OSD_ShowRgn(state->handle, stream, 0) < 0) {
		IMP_LOG_ERR(TAG, "%s(%d): IMP_OSD_ShowRgn(hide) stream=%d region=%d failed\n",
			__func__, __LINE__, stream, region);
		return -1;
	}
	state->visible = false;
	return 0;
}

/* Each IPU primitive owns one lazy Region. Geometry is recalculated only when
 * the channel dimensions change, and visibility updates are de-duplicated. */
static int __attribute__((unused)) __jz_ipuosd_drawline(int stream)
{
	return __jz_ipuosd_set_draw_visible(stream, JZ_IPU_DRAW_LINE, true);
}

static int __attribute__((unused)) __jz_ipuosd_drawrect(int stream)
{
	return __jz_ipuosd_set_draw_visible(stream, JZ_IPU_DRAW_RECT, true);
}

static int __jz_ipuosd_drawcover(int stream)
{
	return __jz_ipuosd_set_draw_visible(stream, JZ_IPU_DRAW_COVER, true);
}

static int __jz_ipuosd_hidecover(int stream)
{
	return __jz_ipuosd_hide_draw_region(stream, JZ_IPU_DRAW_COVER);
}

static void __jz_ipuosd_write_stats(int stream, const JzOsdStateSnapshot *snapshot)
{
	char fps[48];
	char rate[48];
	if (!validStreamIndex(stream) || snapshot == NULL)
		return;
	if (snapshot->fps && gOSDFPSShowByStream[stream]) {
		snprintf(fps, sizeof(fps), "FPS:%0.2f", VideoInput::gFps[stream]);
		gOSDFPSShowByStream[stream]->StringWrite(fps);
	}
	if (snapshot->bitrate && gOSDRATEShowByStream[stream]) {
		snprintf(rate, sizeof(rate), "RATE:%0.2fKB", VideoInput::gBitRate[stream] / 8);
		gOSDRATEShowByStream[stream]->StringWrite(rate);
	}
}

static int __jz_ipuosd_drawstring(int stream, const char *text)
{
	if (!validStreamIndex(stream) || text == NULL || text[0] == '\0' ||
		__jz_ipuosd_create_text_region(stream, JZ_IPU_OSD_STRING) < 0) {
		IMP_LOG_ERR(TAG, "%s(%d): invalid text or region for stream=%d\n",
			__func__, __LINE__, stream);
		return -1;
	}
	return gOSDStringShowByStream[stream]->StringWrite(text);
}

static void __jz_ipuosd_show(int stream, bool show_timestamp, bool show_fps, bool show_bitrate, bool show_string)
{
	const bool desired[JZ_IPU_OSD_REGION_COUNT] = {
		show_timestamp, show_fps, show_bitrate, show_string
	};
	if (!validStreamIndex(stream))
		return;
	for (int i = 0; i < JZ_IPU_OSD_REGION_COUNT; ++i) {
		if (desired[i] && __jz_ipuosd_create_text_region(stream, i) < 0)
			IMP_LOG_ERR(TAG, "create IPU OSD text region failed: stream=%d region=%d\n",
				stream, i);
	}
	OSDStringShow *regions[JZ_IPU_OSD_REGION_COUNT] = {
		gOSDTimeStampByStream[stream], gOSDFPSShowByStream[stream],
		gOSDRATEShowByStream[stream], gOSDStringShowByStream[stream]
	};
	bool changed[JZ_IPU_OSD_REGION_COUNT] = {false, false, false, false};
	pthread_mutex_lock(&g_osd_state_mutex);
	for (int i = 0; i < JZ_IPU_OSD_REGION_COUNT; ++i) {
		changed[i] = gIpuOsdVisible[stream][i] != desired[i];
		if (changed[i])
			gIpuOsdVisible[stream][i] = desired[i];
	}
	pthread_mutex_unlock(&g_osd_state_mutex);
	for (int i = 0; i < JZ_IPU_OSD_REGION_COUNT; ++i) {
		if (changed[i] && regions[i] != NULL && regions[i]->rgnHandler != INVHANDLE &&
			IMP_OSD_ShowRgn(regions[i]->rgnHandler, stream, desired[i] ? 1 : 0) < 0)
			IMP_LOG_ERR(TAG, "IMP_OSD_ShowRgn stream=%d region=%d failed\n", stream, i);
	}
}

#ifdef PERSONVEH
static void *personveh_thread(void *arg)
{
	prctl(PR_SET_NAME, (unsigned long)"personveh_thread");
	int ret = 0;
	int i = 0, j = 0, z = 0, m = 0;
	IMPOSDRgnAttr attr;
	int w = 0, h = 0;
	int chn = 2;
	int width = 0, height = 0;
	width = (chn == 1) ? gconf_Second_VideoWidth : gconf_Thrid_VideoWidth;
	height = (chn == 1) ? gconf_Second_VideoHeight : gconf_Thrid_VideoHeight;
	IMPFrameInfo *sframe = NULL;
	PersonvehFrameGrabber frame_grabber;

	uint32_t multiobjectdet_ver = multiobjectdet_get_version_info();
	if(multiobjectdet_ver != MULTIOBJECTDET_VERSION_NUM){
		printf("The version numbers of head file and lib do not match, head file version: %08x, lib version: %08x\n", MULTIOBJECTDET_VERSION_NUM, multiobjectdet_ver);
		return NULL;
	}

	IMPIVSInterface *interface = NULL;
	multiobjectdet_param_output_t *result={0};
	multiobjectdet_param_input_t param={0};

	memset(&param, 0, sizeof(multiobjectdet_param_input_t));
	param.frameInfo.width = width;
	param.frameInfo.height = height;

	param.skip_num = 0;
	param.max_multiobject_box = 100;
	for (int i=0; i<4; i++){
		param.sense[i] = 3;
	}
	param.detdist = -1;
	param.det_size = 640;

	param.switch_track = false;
	if (param.switch_track){
		param.track_lifecycle = 30;
	}

	param.enable_move = false;
	param.open_move_filter = false;
	if (param.enable_move || param.open_move_filter){
		param.move_sense=2;
		param.move_min_h=20;
		param.move_min_w=20;
		param.move_sldwin_size=4;
		param.move_ids_size=2;
		param.move_ids[0]=0;
		param.move_ids[1]=1;
	}

	param.check_model = true;

	param.model_path[0] = "./model/personvehicleDet-800K.mgk";
	param.model_type = "personvehicleDet-800K";

	param.ptime = false;
	param.switch_stop_det = false;
	param.fast_update_params = false;

	param.hotmap = false;
	if (param.hotmap){
		param.hot_w = 60;
		param.hot_h = 34;
	}

	param.enable_perm = false;
	if(param.enable_perm){
		param.switch_track = true;
		param.permcnt = 7;
		int perm_index = 0;
		param.perms[perm_index].pcnt=4;
		param.perms[perm_index].mod=0;
		param.perms[perm_index].p = (IVSPoint *)malloc(param.perms[perm_index].pcnt* sizeof(IVSPoint));
		param.perms[perm_index].p[0].x= 0;
		param.perms[perm_index].p[0].y= 0;
		param.perms[perm_index].p[1].x= 500;//param.frameInfo.width / 2;
		param.perms[perm_index].p[1].y= 0;
		param.perms[perm_index].p[2].x= 500;//param.frameInfo.width / 2;
		param.perms[perm_index].p[2].y= param.frameInfo.height - 1;
		param.perms[perm_index].p[3].x= 0;
		param.perms[perm_index].p[3].y= param.frameInfo.height - 1;

		perm_index = 1;
		param.perms[perm_index].pcnt=4;
		param.perms[perm_index].mod=0;
		param.perms[perm_index].p = (IVSPoint *)malloc(param.perms[perm_index].pcnt* sizeof(IVSPoint));
		param.perms[perm_index].p[0].x= 0;
		param.perms[perm_index].p[0].y= 0;
		param.perms[perm_index].p[1].x= 500;//param.frameInfo.width / 2;
		param.perms[perm_index].p[1].y= 0;
		param.perms[perm_index].p[2].x= 500;//param.frameInfo.width / 2;
		param.perms[perm_index].p[2].y= param.frameInfo.height - 1;
		param.perms[perm_index].p[3].x= 0;
		param.perms[perm_index].p[3].y= param.frameInfo.height - 1;

		perm_index = 2;
		param.perms[perm_index].pcnt=4;
		param.perms[perm_index].mod=0;
		param.perms[perm_index].p = (IVSPoint *)malloc(param.perms[perm_index].pcnt* sizeof(IVSPoint));
		param.perms[perm_index].p[0].x= 0;
		param.perms[perm_index].p[0].y= 0;
		param.perms[perm_index].p[1].x= 500;//param.frameInfo.width / 2;
		param.perms[perm_index].p[1].y= 0;
		param.perms[perm_index].p[2].x= 500;//param.frameInfo.width / 2;
		param.perms[perm_index].p[2].y= param.frameInfo.height - 1;
		param.perms[perm_index].p[3].x= 0;
		param.perms[perm_index].p[3].y= param.frameInfo.height - 1;

		perm_index = 3;
		param.perms[perm_index].mod=1;
		param.perms[perm_index].r.ul.x = 0;
		param.perms[perm_index].r.ul.y = 0;
		param.perms[perm_index].r.br.x = 500;//param.frameInfo.width / 2;
		param.perms[perm_index].r.br.y = param.frameInfo.height - 1;

		perm_index = 4;
		param.perms[perm_index].mod=1;
		param.perms[perm_index].r.ul.x = 500;
		param.perms[perm_index].r.ul.y = 0;
		param.perms[perm_index].r.br.x = 620;//param.frameInfo.width / 2;
		param.perms[perm_index].r.br.y = param.frameInfo.height - 1;

		perm_index = 5;
		param.perms[perm_index].pcnt=2;
		param.perms[perm_index].mod=2;
		param.perms[perm_index].p = (IVSPoint *)malloc(param.perms[perm_index].pcnt* sizeof(IVSPoint));
		param.perms[perm_index].p[0].x= 400;
		param.perms[perm_index].p[0].y= 1;
		param.perms[perm_index].p[1].x= 400;
		param.perms[perm_index].p[1].y= height-1;

		perm_index = 6;
		param.perms[perm_index].pcnt=2;
		param.perms[perm_index].mod=2;
		param.perms[perm_index].p = (IVSPoint *)malloc(param.perms[perm_index].pcnt* sizeof(IVSPoint));
		param.perms[perm_index].p[0].x= 400;
		param.perms[perm_index].p[0].y= 1;
		param.perms[perm_index].p[1].x= 400;
		param.perms[perm_index].p[1].y= height-1;
	}

	interface = MultiobjectDetInterfaceInit(&param);
	if (interface == NULL) {
		IMP_LOG_ERR(TAG, "interface_err(%d)\n", __LINE__);
		return NULL;
	}

    ret = interface->init(interface);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "interface_init_err(%d)\n", __LINE__);
		return NULL;
	}

	ret = frame_grabber.init(chn, width, height);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "personveh frame grabber init failed\n");
		return NULL;
	}

    uint64_t frame_count = 0;           // 总帧数计数器
    int  fps = 0;                   // 当前帧率
    uint64_t last_fps_time = 0;         // 上次更新FPS的时间戳
    uint64_t current_time = 0;          // 当前时间戳
    uint64_t frame_start_time = 0;      // 帧处理开始时间
    uint64_t frame_end_time = 0;        // 帧处理结束时间
    uint64_t frame_process_time = 0;    // 帧处理耗时

    // 获取初始时间
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    last_fps_time = (uint64_t)ts.tv_sec * 1000 + (uint64_t)ts.tv_nsec / 1000000;
	while(isivs) {
		ret = frame_grabber.grab(&sframe);
		if (ret < 0) {
			printf("%d get frame failed try again\n", chn);
			usleep(30*1000);
			continue;
		}
		usleep(50);
#if 0
		/* write file */
		static int write_flag = 20;
		if(1 == write_flag) {
			FILE *file = fopen("output.nv12", "w");
			if (file == NULL) {
				printf("Error opening file !\n");
				return NULL;
			}

			// 将buf的内容/写入文件
			size_t written = fwrite((void *)sframe->virAddr, sizeof(char), sframe->size, file);
			if (written < sframe->size) {
				printf("Error writing to file ! \n");
				fclose(file);
				return NULL;
			}

			// 关闭文件
			if (fclose(file) != 0) {
				printf("Error closing file ! \n");
				return NULL;
			}

		}
		write_flag--;
#endif

        clock_gettime(CLOCK_MONOTONIC, &ts);
        frame_start_time = (uint64_t)ts.tv_sec * 1000 + (uint64_t)ts.tv_nsec / 1000000;

		ret = interface->preProcessSync(interface, sframe);
		if(ret < 0){
			if (ret < 0)
				IMP_LOG_ERR(TAG, "preProcessSync_err\n");
			frame_grabber.release();
			return NULL;
		}
		ret = interface->processAsync(interface, sframe);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "processAsync_err\n");
			frame_grabber.release();
			return NULL;
		}
		ret = interface->getResult(interface, (void **)&result);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "getResult_err\n");
			frame_grabber.release();
			return NULL;
		}

		multiobjectdet_param_output_t* r = (multiobjectdet_param_output_t*)result;
		//printf("r->count %d\n", r->count);

		if (isisposd) {
			int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
			for(int m = 0; m < 20; m++) {
				attr.type = OSD_REG_ISP_LINE_RECT;
				attr.osdispdraw.stDrawAttr.pinum = m;
				attr.osdispdraw.stDrawAttr.type = IMP_ISP_DRAW_WIND;
				attr.osdispdraw.stDrawAttr.color_type = IMPISP_MASK_TYPE_YUV;
				attr.osdispdraw.stDrawAttr.cfg.wind.enable = 0;
				attr.osdispdraw.stDrawAttr.cfg.wind.left = x0;
				attr.osdispdraw.stDrawAttr.cfg.wind.top = y0;
				attr.osdispdraw.stDrawAttr.cfg.wind.width = w;
				attr.osdispdraw.stDrawAttr.cfg.wind.height = h;
				attr.osdispdraw.stDrawAttr.cfg.wind.color.ayuv.y_value = 0;
				attr.osdispdraw.stDrawAttr.cfg.wind.color.ayuv.u_value = 255;
				attr.osdispdraw.stDrawAttr.cfg.wind.color.ayuv.v_value = 0;
				attr.osdispdraw.stDrawAttr.cfg.wind.line_width = 3;
				attr.osdispdraw.stDrawAttr.cfg.wind.alpha = 4;

				if ((m < 10) && (chn == 2 || chn ==1))
				{
					ret = IMP_OSD_SetRgnAttr_ISP(0, &attr, 0);
					if (ret < 0){
						IMP_LOG_ERR(TAG, "[%s][%d]IMP_OSD_SetRgnAttr_ISP error\n", __func__, __LINE__);
					}

				}
				else if ((m >= 10) && (chn == 5))
				{
					ret = IMP_OSD_SetRgnAttr_ISP(1, &attr, 0);
					if (ret < 0){
						IMP_LOG_ERR(TAG, "[%s][%d]IMP_OSD_SetRgnAttr_ISP error\n", __func__, __LINE__);
					}
				}
			}

			for (i=0; i < r->count; i++){
				int track_id = r->multiobject[i].track_id;
				int class_id = r->multiobject[i].class_id;
				float confidence = r->multiobject[i].confidence;
				IVSRect* rect = &r->multiobject[i].show_box;

				if (chn == 2 || chn == 1 ) {
					x0 = (gconf_Main_VideoWidth * rect->ul.x ) / width;
					y0 = (gconf_Main_VideoHeight * rect->ul.y ) / height;
					x1 = (gconf_Main_VideoWidth * rect->br.x ) / width;
					y1 = (gconf_Main_VideoHeight * rect->br.y ) / height;
				} else if (chn == 5) {
					x0 = (gconf_Sec_Main_VideoWidth * rect->ul.x ) / gconf_Sec_Thrid_VideoWidth ;
					y0 = (gconf_Sec_Main_VideoHeight * rect->ul.y) / gconf_Sec_Thrid_VideoWidth ;
					x1 = (gconf_Sec_Main_VideoWidth * rect->br.x) / gconf_Sec_Thrid_VideoWidth ;
					y1 = (gconf_Sec_Main_VideoHeight * rect->br.y ) / gconf_Sec_Thrid_VideoWidth ;
				}
				//printf("personvehiclepet location: trackID[%d], classID[%d], confidence[%f], [%d, %d, %d, %d] \n", track_id, class_id, confidence, x0, y0, x1, y1);
				w = x1 - x0; h = y1 - y0;
				attr.type = OSD_REG_ISP_LINE_RECT;
				attr.osdispdraw.stDrawAttr.pinum = i;
				attr.osdispdraw.stDrawAttr.type = IMP_ISP_DRAW_WIND;
				attr.osdispdraw.stDrawAttr.color_type = IMPISP_MASK_TYPE_YUV;
				attr.osdispdraw.stDrawAttr.cfg.wind.enable = 1;
				attr.osdispdraw.stDrawAttr.cfg.wind.left = x0;
				attr.osdispdraw.stDrawAttr.cfg.wind.top = y0;
				attr.osdispdraw.stDrawAttr.cfg.wind.width = w;
				attr.osdispdraw.stDrawAttr.cfg.wind.height = h;
				attr.osdispdraw.stDrawAttr.cfg.wind.color.ayuv.y_value = 0;
				attr.osdispdraw.stDrawAttr.cfg.wind.color.ayuv.u_value = 255;
				attr.osdispdraw.stDrawAttr.cfg.wind.color.ayuv.v_value = 0;
				attr.osdispdraw.stDrawAttr.cfg.wind.line_width = 3;
				attr.osdispdraw.stDrawAttr.cfg.wind.alpha = 4;
				attr.osdispdraw.stDrawAttr.cfg.wind.msk_en = 0;
				if (chn == 2 || chn ==1)
				{
					ret = IMP_OSD_SetRgnAttr_ISP(0, &attr, 0);
					if (ret < 0){
						IMP_LOG_ERR(TAG, "[%s][%d]IMP_OSD_SetRgnAttr_ISP error\n", __func__, __LINE__);
					}
				}
				else if (chn == 5)
				{
					ret = IMP_OSD_SetRgnAttr_ISP(1, &attr, 0);
					if (ret < 0){
						IMP_LOG_ERR(TAG, "[%s][%d]IMP_OSD_SetRgnAttr_ISP error\n", __func__, __LINE__);
					}
				}
			}
		}
		//printf("isperson: %d\n\n", r->isperson);
		ret = interface->releaseResult(interface, (void **)&result);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "releaseResult_err\n");
			frame_grabber.release();
			return NULL;
		}
		frame_grabber.release();

//		if (gconf_sensor_num > 1)
//			chn = (chn == 2) ? 5 : 2;

        //----------------------------------------------------------------//
        // 记录帧结束时间并计算处理耗时
        clock_gettime(CLOCK_MONOTONIC, &ts);
        frame_end_time = (uint64_t)ts.tv_sec * 1000 + (uint64_t)ts.tv_nsec / 1000000;
        frame_process_time = frame_end_time - frame_start_time;

         // 更新总帧数
        frame_count++;
         // 每秒钟更新一次FPS计算
         current_time = frame_end_time;
         if (current_time - last_fps_time >= 5000)
         {  // 1000毫秒 = 1秒
          // 计算实际帧率
          fps = frame_count * 1000 / (current_time - last_fps_time);
          ivsfps = fps; // 提供给webserver 获取算法帧率
          frame_count = 0;
          last_fps_time = current_time;
          // 输出帧率信息（可替换为日志或UI更新）
          //printf("FPS: %d  ivsfps= %d (Processing Time: %llu ms)\n",
                 //fps, ivsfps,(unsigned long long)frame_process_time);
         }

	}
    //算法退出时要把最后一帧清掉 不然画面一直会有最有一个框
    memset(&attr,0,sizeof(IMPOSDRgnAttr));
    IMP_OSD_SetRgnAttr_ISP(0, &attr, 0);
    IMP_OSD_SetRgnAttr_ISP(1, &attr, 0);

    ivsfps=0;

	frame_grabber.deinit();
    interface->exit(interface);
	//PersonvehicleDetInterfaceExit(interface);
    MultiobjectDetInterfaceExit(interface);
	if(param.enable_perm)
	{
		free(param.perms[0].p);
		free(param.perms[1].p);
		free(param.perms[2].p);
		free(param.perms[5].p);
		free(param.perms[6].p);
	}
	return NULL;

}
#endif

pthread_t personveh_tid;
pthread_t osd_tid;
static int osd_thread_started = 0;
static pthread_t ipu_osd_tid;
static int ipu_osd_thread_started = 0;
static int isipu_osd = 1;
static bool g_imp_system_ready = false;
static bool g_imp_framesource_ready = false;
static bool g_imp_encoder_ready = false;
static bool g_imp_stream_ready = false;
static bool g_imp_osd_data_ready = false;
static bool g_imp_encoder_bind_ready[MAX_STREAM_CNT] = {false};
static bool g_imp_encoder_recv_started[MAX_STREAM_CNT] = {false};

static void *__jz_ipuosd_thread(void *arg)
{
	(void) arg;
	prctl(PR_SET_NAME, (unsigned long)"carrier-ipuosd");
	while (isipu_osd) {
		for (int stream = 0; stream < MAX_STREAM_CNT; ++stream) {
			if (!gIpuOsdGroupCreated[stream])
				continue;
			JzOsdStateSnapshot snapshot;
			memset(&snapshot, 0, sizeof(snapshot));
			__jz_osd_snapshot(stream, &snapshot);
			/* Timestamp visibility is per encoded stream.  CHN2/5/8/11 have no
			 * OSD group and are therefore skipped by this loop. */
			if (snapshot.timestamp) {
#ifdef CARRIER_ENABLE_FRAME_INJECT_YUV
				/* The selected main channel is updated synchronously before
				 * QueueBuffer. The periodic worker must never overwrite it. */
				if (stream != JZ_INJECT_SOURCE_CHANNEL)
#endif
					__jz_ipuosd_write_clock(stream);
			}
			if (snapshot.string)
					(void)__jz_ipuosd_drawstring(stream, snapshot.text);
			if (VideoInput::coverIsOn[stream])
				(void)__jz_ipuosd_drawcover(stream);
			else
				(void)__jz_ipuosd_hidecover(stream);
			__jz_ipuosd_show(stream, snapshot.timestamp, snapshot.fps,
				snapshot.bitrate, snapshot.string);
			if (snapshot.fps || snapshot.bitrate)
				__jz_ipuosd_write_stats(stream, &snapshot);
		}
		msleep(500);
	}
	return NULL;
}

static int datainit(void)
{
	timeStampDatasize = timeStampDataLen * gBgramapHight * gBgramapWidthMax * sizeof(uint32_t);
	fpsStampDatasize = fpsStampDataLen * gBgramapHight * gBgramapWidthMax * sizeof(uint32_t);
	bitrateStampDatasize = fpsStampDataLen * gBgramapHight * gBgramapWidthMax * sizeof(uint32_t);
	StringStampDatasize = (gStringOSDSize - 1) * gBgramapHight * gBgramapWidthMax * sizeof(uint32_t);
	timeStampData = malloc(timeStampDatasize);
	fpsStampData = malloc(fpsStampDatasize);
	bitrateStampData = malloc(bitrateStampDatasize);
	StringStampData = malloc(StringStampDatasize);
	if (timeStampData == NULL || fpsStampData == NULL || bitrateStampData == NULL || StringStampData == NULL) {
		IMP_LOG_ERR(TAG, "ISP OSD data buffer allocation failed\n");
		free(timeStampData);
		free(fpsStampData);
		free(bitrateStampData);
		free(StringStampData);
		timeStampData = NULL;
		fpsStampData = NULL;
		bitrateStampData = NULL;
		StringStampData = NULL;
		return -1;
	}
	return 0;
}

static int datadeinit(void)
{
	free(timeStampData);
	free(fpsStampData);
	free(bitrateStampData);
	free(StringStampData);
	timeStampData = NULL;
	fpsStampData = NULL;
	bitrateStampData = NULL;
	StringStampData = NULL;
	timeStampDatasize = 0;
	fpsStampDatasize = 0;
	bitrateStampDatasize = 0;
	StringStampDatasize = 0;
	return 0;
}

static size_t __jz_ipuosd_pool_size(void)
{
	int sensor_count = gconf_sensor_num;
	if (sensor_count < 1)
		sensor_count = 1;
	if (sensor_count > JZ_ISP_OSD_CHANNELS)
		sensor_count = JZ_ISP_OSD_CHANNELS;
	/* IMPU OSD uses one shared pool. Reserve 512 KiB per configured sensor,
	 * yielding 512 KiB/1 MiB/1.5 MiB/2 MiB for 1..4 cameras. */
	return (size_t)sensor_count * 512u * 1024u;
}

static int imp_init(void)
{
	int ret, i;
	/* 热重建（Web 切分辨率/码流类型通过 rtsp_proc 重建 VideoInput 触发）：
	 * 系统层已就绪（sdk_is_init==1），先把旧通道层拆干净再用新参数重建。
	 * 必须同时解绑 FS→Encoder，否则 SDK 内残留 bind 关系会导致重建 bind
	 * 失败；绝不能调 IMP_System_Exit（EncoderExit 会注销全部 DBG 调试注册，
	 * 导致 impdbg 所有命令报 used=0）。
	 * 拆通道必须在本函数开头的 memset 标志之前，否则标志被清零后
	 * encoder_deinit/framesource_deinit 会认为没有通道可拆。 */
	if (sdk_is_init != 0) {
		if (g_imp_stream_ready || __jz_any_framesource_enabled())
			(void)ImpStreamOff();
		if (g_imp_encoder_ready) {
			for (i = 0; i < MAX_STREAM_CNT; ++i) {
				IMPCell source;
				IMPCell encoder = {DEV_ID_ENC, i, 0};
				if (!g_imp_encoder_bind_ready[i])
					continue;
				source = (IMPCell){DEV_ID_FS, i, 0};
#ifdef CARRIER_ENABLE_FRAME_INJECT_YUV
				if (i == JZ_INJECT_SOURCE_CHANNEL)
					source.groupID = JZ_INJECT_FS_CHANNEL;
#endif
				(void)IMP_System_UnBind(&source, &encoder);
				g_imp_encoder_bind_ready[i] = false;
			}
			(void)encoder_deinit();
		}
		if (g_imp_framesource_ready)
			(void)framesource_deinit();
	}

	memset(g_frame_source_created, 0, sizeof(g_frame_source_created));
	memset(g_frame_source_enabled, 0, sizeof(g_frame_source_enabled));
	memset(g_encoder_group_created, 0, sizeof(g_encoder_group_created));
	memset(g_encoder_channel_created, 0, sizeof(g_encoder_channel_created));
	memset(g_encoder_channel_registered, 0, sizeof(g_encoder_channel_registered));
	memset(g_stream_get_fail_count, 0, sizeof(g_stream_get_fail_count));
#ifdef CARRIER_ENABLE_FRAME_INJECT_YUV
	g_inject_channel_enabled = false;
#endif
	memset(g_imp_encoder_bind_ready, 0, sizeof(g_imp_encoder_bind_ready));
	memset(g_imp_encoder_recv_started, 0, sizeof(g_imp_encoder_recv_started));

	/* ISP/IPU OSD picture memory is a shared rmem pool. Size it from the actual
	 * sensor count and enabled ISP paths instead of relying on a fixed value:
	 * timestamp/FPS/bitrate/string per ISP channel, and one Web API reserved
	 * string region per sensor when the Web server is enabled. */
	size_t ipu_osd_pool_size = __jz_ipuosd_pool_size();
	size_t isp_osd_pool_size = 0;
	const size_t glyph_bytes = (size_t)gBgramapHight * gBgramapWidthMax * sizeof(uint32_t);
	for (i = 0; i < gconf_sensor_num && i < JZ_ISP_OSD_CHANNELS; ++i) {
		int stream = i * 3;
		if (__jz_is_isp_osd_channel(stream)) {
			isp_osd_pool_size += (size_t)(timeStampDataLen + 2 * fpsStampDataLen + gStringOSDSize - 1) * glyph_bytes;
		}
#ifdef WEB_SERVER
		isp_osd_pool_size += (size_t)55 * glyph_bytes;
#endif
	}
	if (isp_osd_pool_size < 512u * 1024u)
		isp_osd_pool_size = 512u * 1024u;
	/* Keep allocator blocks aligned while avoiding integer overflow in the SDK. */
	isp_osd_pool_size = (isp_osd_pool_size + 65535u) & ~(size_t)65535u;
	if (IMP_OSD_SetPoolSize((int)ipu_osd_pool_size) < 0)
		IMP_LOG_WARN(TAG, "%s(%d): IMP_OSD_SetPoolSize(%d) failed\n",
			__func__, __LINE__, (int)ipu_osd_pool_size);
	if (IMP_ISP_Tuning_SetOsdPoolSize((int)isp_osd_pool_size) < 0)
		IMP_LOG_WARN(TAG, "%s(%d): IMP_ISP_Tuning_SetOsdPoolSize(%d) failed\n",
			__func__, __LINE__, (int)isp_osd_pool_size);
	IMP_LOG_INFO(TAG, "OSD pools: IPU=%u KiB, ISP=%u KiB, sensors=%d\n",
		(unsigned int)(ipu_osd_pool_size / 1024u),
		(unsigned int)(isp_osd_pool_size / 1024u), gconf_sensor_num);
	/* MultiSectionMode 必须在首次 IMP_System_Init 之前设置；热重建时 SDK
	 * 已锁定该设置，重复调用会报 "must call ... before IMP_System_Init"。 */
	if (sdk_is_init == 0)
	{
	if (IMP_Encoder_SetMultiSectionMode(1, 100, 2) < 0)
		IMP_LOG_WARN(TAG, "%s(%d): IMP_Encoder_SetMultiSectionMode failed\n",
			__func__, __LINE__);
	if (IMP_Encoder_SetJpegMultiSectionMode(1, 50, 2) < 0)
		IMP_LOG_WARN(TAG, "%s(%d): IMP_Encoder_SetJpegMultiSectionMode failed\n",
			__func__, __LINE__);
	}
	/* System init */
	g_imp_system_ready = true;
	ret = ImpSystemInit();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_System_Init() failed\n");
		return -1;
	}

	/* FrameSource init */
	IMPFSChnAttr imp_chn_attr[12];

	memset(imp_chn_attr, 0, sizeof(imp_chn_attr));
	//chn0
	imp_chn_attr[0].pixFmt = PIX_FMT_NV12;
	imp_chn_attr[0].outFrmRateNum = gconf_FPS_Num;
	imp_chn_attr[0].outFrmRateDen = gconf_FPS_Den;
	imp_chn_attr[0].nrVBs = gconf_nrvbs;
	imp_chn_attr[0].type = FS_PHY_CHANNEL;
	imp_chn_attr[0].fcrop.enable = 0;
	//imp_chn_attr[0].crop.enable = gconf_Main_VideoWidth_ori != gconf_Main_VideoWidth;
	imp_chn_attr[0].crop.enable = 0;
	imp_chn_attr[0].crop.left = (gconf_Main_VideoWidth_ori-gconf_Main_VideoWidth)/2;
	imp_chn_attr[0].crop.top = (gconf_Main_VideoHeight_ori-gconf_Main_VideoHeight)/2;
	imp_chn_attr[0].crop.width = gconf_Main_VideoWidth;
	imp_chn_attr[0].crop.height = gconf_Main_VideoHeight;
	imp_chn_attr[0].scaler.enable = 1;
	imp_chn_attr[0].scaler.outwidth = gconf_Main_VideoWidth;
	imp_chn_attr[0].scaler.outheight = gconf_Main_VideoHeight;
	imp_chn_attr[0].picWidth = gconf_Main_VideoWidth;
	imp_chn_attr[0].picHeight = gconf_Main_VideoHeight;

#ifdef SEC_STREAM
	//chn1
	imp_chn_attr[1].pixFmt = PIX_FMT_NV12;
	imp_chn_attr[1].outFrmRateNum = gconf_FPS_Num;
	imp_chn_attr[1].outFrmRateDen = gconf_FPS_Den;
	imp_chn_attr[1].type = FS_PHY_CHANNEL;
	imp_chn_attr[1].nrVBs = gconf_nrvbs;
	imp_chn_attr[1].fcrop.enable = 0;
	imp_chn_attr[1].crop.enable = 0;
	imp_chn_attr[1].crop.left = (gconf_Main_VideoWidth_ori-gconf_Main_VideoWidth)/2;
	imp_chn_attr[1].crop.top = (gconf_Main_VideoHeight_ori-gconf_Main_VideoHeight)/2;
	imp_chn_attr[1].crop.width = gconf_Main_VideoWidth;
	imp_chn_attr[1].crop.height = gconf_Main_VideoHeight;
	imp_chn_attr[1].scaler.enable = 1;
	imp_chn_attr[1].scaler.outwidth = gconf_Second_VideoWidth;
	imp_chn_attr[1].scaler.outheight = gconf_Second_VideoHeight;
	imp_chn_attr[1].picWidth = gconf_Second_VideoWidth;
	imp_chn_attr[1].picHeight = gconf_Second_VideoHeight;
#endif

#ifdef THR_STREAM
	//chn2
	imp_chn_attr[2].pixFmt = PIX_FMT_NV12;
	imp_chn_attr[2].outFrmRateNum = gconf_FPS_Num;
	imp_chn_attr[2].outFrmRateDen = gconf_FPS_Den;
	imp_chn_attr[2].type = FS_PHY_CHANNEL;
	imp_chn_attr[2].nrVBs = 1;
	imp_chn_attr[2].fcrop.enable = 0;
	imp_chn_attr[2].crop.enable = 0;
	imp_chn_attr[2].crop.left = (gconf_Main_VideoWidth_ori-gconf_Main_VideoWidth)/2;
	imp_chn_attr[2].crop.top = (gconf_Main_VideoHeight_ori-gconf_Main_VideoHeight)/2;
	imp_chn_attr[2].crop.width = gconf_Thrid_VideoWidth;
	imp_chn_attr[2].crop.height = gconf_Thrid_VideoHeight;
	imp_chn_attr[2].scaler.enable = 1;
	imp_chn_attr[2].scaler.outwidth = gconf_Thrid_VideoWidth;
	imp_chn_attr[2].scaler.outheight = gconf_Thrid_VideoHeight;
	imp_chn_attr[2].picWidth = gconf_Thrid_VideoWidth;
	imp_chn_attr[2].picHeight = gconf_Thrid_VideoHeight;
#endif

	// more sensor
	if (gconf_sensor_num > 1){
		imp_chn_attr[3].pixFmt = PIX_FMT_NV12;
		imp_chn_attr[3].outFrmRateNum = gconf_Sec_FPS_Num;
		imp_chn_attr[3].outFrmRateDen = gconf_FPS_Den;
		imp_chn_attr[3].nrVBs = gconf_nrvbs;
		imp_chn_attr[3].type = FS_PHY_CHANNEL;

		imp_chn_attr[3].fcrop.enable = 0;
		imp_chn_attr[3].crop.enable = 0;
		imp_chn_attr[3].crop.left = (gconf_Sec_Main_VideoWidth_ori-gconf_Sec_Main_VideoWidth)/2;
		imp_chn_attr[3].crop.top = (gconf_Sec_Main_VideoHeight_ori-gconf_Sec_Main_VideoHeight)/2;
		imp_chn_attr[3].crop.width = gconf_Sec_Main_VideoWidth;
		imp_chn_attr[3].crop.height = gconf_Sec_Main_VideoHeight;

		imp_chn_attr[3].scaler.enable = 1;
		imp_chn_attr[3].scaler.outwidth = gconf_Sec_Main_VideoWidth;
		imp_chn_attr[3].scaler.outheight = gconf_Sec_Main_VideoHeight;

		imp_chn_attr[3].picWidth = gconf_Sec_Main_VideoWidth;
		imp_chn_attr[3].picHeight = gconf_Sec_Main_VideoHeight;

#ifdef SEC_STREAM
		//chn4
		imp_chn_attr[4].pixFmt = PIX_FMT_NV12;
		imp_chn_attr[4].outFrmRateNum = gconf_Sec_FPS_Num;
		imp_chn_attr[4].outFrmRateDen = gconf_FPS_Den;
		imp_chn_attr[4].type = FS_PHY_CHANNEL;
		imp_chn_attr[4].nrVBs = gconf_nrvbs;
		imp_chn_attr[4].fcrop.enable = 0;
		imp_chn_attr[4].crop.enable = 0;
		imp_chn_attr[4].crop.left = (gconf_Sec_Main_VideoWidth_ori-gconf_Sec_Main_VideoWidth)/2;
		imp_chn_attr[4].crop.top = (gconf_Sec_Main_VideoHeight_ori-gconf_Sec_Main_VideoHeight)/2;
		imp_chn_attr[4].crop.width = gconf_Sec_Main_VideoWidth;
		imp_chn_attr[4].crop.height = gconf_Sec_Main_VideoHeight;
		imp_chn_attr[4].scaler.enable = 1;
		imp_chn_attr[4].scaler.outwidth = gconf_Sec_Second_VideoWidth;
		imp_chn_attr[4].scaler.outheight = gconf_Sec_Second_VideoHeight;
		imp_chn_attr[4].picWidth = gconf_Sec_Second_VideoWidth;
		imp_chn_attr[4].picHeight = gconf_Sec_Second_VideoHeight;
#endif
#ifdef THR_STREAM
	//chn5
	imp_chn_attr[5].pixFmt = PIX_FMT_NV12;
	imp_chn_attr[5].outFrmRateNum = gconf_Sec_FPS_Num;
	imp_chn_attr[5].outFrmRateDen = gconf_FPS_Den;
	imp_chn_attr[5].type = FS_PHY_CHANNEL;
	imp_chn_attr[5].nrVBs = 1;
	imp_chn_attr[5].fcrop.enable = 0;
	imp_chn_attr[5].crop.enable = 0;
	imp_chn_attr[5].crop.left = (gconf_Sec_Main_VideoWidth_ori-gconf_Sec_Main_VideoWidth)/2;
	imp_chn_attr[5].crop.top = (gconf_Sec_Main_VideoHeight_ori-gconf_Sec_Main_VideoHeight)/2;
	imp_chn_attr[5].crop.width = gconf_Sec_Thrid_VideoWidth;
	imp_chn_attr[5].crop.height = gconf_Sec_Thrid_VideoHeight;
	imp_chn_attr[5].scaler.enable = 1;
	imp_chn_attr[5].scaler.outwidth = gconf_Sec_Thrid_VideoWidth;
	imp_chn_attr[5].scaler.outheight = gconf_Sec_Thrid_VideoHeight;
	imp_chn_attr[5].picWidth = gconf_Sec_Thrid_VideoWidth;
	imp_chn_attr[5].picHeight = gconf_Sec_Thrid_VideoHeight;
#endif
	}
	if (gconf_sensor_num > 2){
		imp_chn_attr[6].pixFmt = PIX_FMT_NV12;
		imp_chn_attr[6].outFrmRateNum = gconf_Thr_FPS_Num;
		imp_chn_attr[6].outFrmRateDen = gconf_FPS_Den;
		imp_chn_attr[6].nrVBs = gconf_nrvbs;
		imp_chn_attr[6].type = FS_PHY_CHANNEL;

		imp_chn_attr[6].fcrop.enable = 0;
		imp_chn_attr[6].crop.enable = 0;
		imp_chn_attr[6].crop.left = (gconf_Thr_Main_VideoWidth_ori-gconf_Thr_Main_VideoWidth)/2;
		imp_chn_attr[6].crop.top = (gconf_Thr_Main_VideoHeight_ori-gconf_Thr_Main_VideoHeight)/2;
		imp_chn_attr[6].crop.width = gconf_Thr_Main_VideoWidth;
		imp_chn_attr[6].crop.height = gconf_Thr_Main_VideoHeight;

		imp_chn_attr[6].scaler.enable = 1;
		imp_chn_attr[6].scaler.outwidth = gconf_Thr_Main_VideoWidth;
		imp_chn_attr[6].scaler.outheight = gconf_Thr_Main_VideoHeight;

		imp_chn_attr[6].picWidth = gconf_Thr_Main_VideoWidth;
		imp_chn_attr[6].picHeight = gconf_Thr_Main_VideoHeight;
#ifdef SEC_STREAM
		//chn7
		imp_chn_attr[7].pixFmt = PIX_FMT_NV12;
		imp_chn_attr[7].outFrmRateNum = gconf_Thr_FPS_Num;
		imp_chn_attr[7].outFrmRateDen = gconf_FPS_Den;
		imp_chn_attr[7].type = FS_PHY_CHANNEL;
		imp_chn_attr[7].nrVBs = gconf_nrvbs;
		imp_chn_attr[7].fcrop.enable = 0;
		imp_chn_attr[7].crop.enable = 0;
		imp_chn_attr[7].crop.left = (gconf_Thr_Main_VideoWidth_ori-gconf_Thr_Main_VideoWidth)/2;
		imp_chn_attr[7].crop.top = (gconf_Thr_Main_VideoHeight_ori-gconf_Thr_Main_VideoHeight)/2;
		imp_chn_attr[7].crop.width = gconf_Thr_Main_VideoWidth;
		imp_chn_attr[7].crop.height = gconf_Thr_Main_VideoHeight;
		imp_chn_attr[7].scaler.enable = 1;
		imp_chn_attr[7].scaler.outwidth = gconf_Thr_Second_VideoWidth;
		imp_chn_attr[7].scaler.outheight = gconf_Thr_Second_VideoHeight;
		imp_chn_attr[7].picWidth = gconf_Thr_Second_VideoWidth;
		imp_chn_attr[7].picHeight = gconf_Thr_Second_VideoHeight;
#endif
#ifdef THR_STREAM
	//chn8
	imp_chn_attr[8].pixFmt = PIX_FMT_NV12;
	imp_chn_attr[8].outFrmRateNum = gconf_Thr_FPS_Num;
	imp_chn_attr[8].outFrmRateDen = gconf_FPS_Den;
	imp_chn_attr[8].type = FS_PHY_CHANNEL;
	imp_chn_attr[8].nrVBs = 1;
	imp_chn_attr[8].fcrop.enable = 0;
	imp_chn_attr[8].crop.enable = 0;
	imp_chn_attr[8].crop.left = (gconf_Thr_Main_VideoWidth_ori-gconf_Thr_Main_VideoWidth)/2;
	imp_chn_attr[8].crop.top = (gconf_Thr_Main_VideoHeight_ori-gconf_Thr_Main_VideoHeight)/2;
	imp_chn_attr[8].crop.width = gconf_Thr_Thrid_VideoWidth;
	imp_chn_attr[8].crop.height = gconf_Thr_Thrid_VideoHeight;
	imp_chn_attr[8].scaler.enable = 1;
	imp_chn_attr[8].scaler.outwidth = gconf_Thr_Thrid_VideoWidth;
	imp_chn_attr[8].scaler.outheight = gconf_Thr_Thrid_VideoHeight;
	imp_chn_attr[8].picWidth = gconf_Thr_Thrid_VideoWidth;
	imp_chn_attr[8].picHeight = gconf_Thr_Thrid_VideoHeight;
#endif
	}
	if (gconf_sensor_num > 3){
		imp_chn_attr[9].pixFmt = PIX_FMT_NV12;
		imp_chn_attr[9].outFrmRateNum = gconf_Fou_FPS_Num;
		imp_chn_attr[9].outFrmRateDen = gconf_FPS_Den;
		imp_chn_attr[9].nrVBs = gconf_nrvbs;
		imp_chn_attr[9].type = FS_PHY_CHANNEL;

		imp_chn_attr[9].fcrop.enable = 0;
		imp_chn_attr[9].crop.enable = 0;
		imp_chn_attr[9].crop.left = (gconf_Fou_Main_VideoWidth_ori-gconf_Fou_Main_VideoWidth)/2;
		imp_chn_attr[9].crop.top = (gconf_Fou_Main_VideoHeight_ori-gconf_Fou_Main_VideoHeight)/2;
		imp_chn_attr[9].crop.width = gconf_Fou_Main_VideoWidth;
		imp_chn_attr[9].crop.height = gconf_Fou_Main_VideoHeight;

		imp_chn_attr[9].scaler.enable = 1;
		imp_chn_attr[9].scaler.outwidth = gconf_Fou_Main_VideoWidth;
		imp_chn_attr[9].scaler.outheight = gconf_Fou_Main_VideoHeight;

		imp_chn_attr[9].picWidth = gconf_Fou_Main_VideoWidth;
		imp_chn_attr[9].picHeight = gconf_Fou_Main_VideoHeight;
#ifdef SEC_STREAM
		//chn10
		imp_chn_attr[10].pixFmt = PIX_FMT_NV12;
		imp_chn_attr[10].outFrmRateNum = gconf_Fou_FPS_Num;
		imp_chn_attr[10].outFrmRateDen = gconf_FPS_Den;
		imp_chn_attr[10].type = FS_PHY_CHANNEL;
		imp_chn_attr[10].nrVBs = gconf_nrvbs;
		imp_chn_attr[10].fcrop.enable = 0;
		imp_chn_attr[10].crop.enable = 0;
		imp_chn_attr[10].crop.left = (gconf_Fou_Main_VideoWidth_ori-gconf_Fou_Main_VideoWidth)/2;
		imp_chn_attr[10].crop.top = (gconf_Fou_Main_VideoHeight_ori-gconf_Fou_Main_VideoHeight)/2;
		imp_chn_attr[10].crop.width = gconf_Fou_Main_VideoWidth;
		imp_chn_attr[10].crop.height = gconf_Fou_Main_VideoHeight;
		imp_chn_attr[10].scaler.enable = 1;
		imp_chn_attr[10].scaler.outwidth = gconf_Fou_Second_VideoWidth;
		imp_chn_attr[10].scaler.outheight = gconf_Fou_Second_VideoHeight;
		imp_chn_attr[10].picWidth = gconf_Fou_Second_VideoWidth;
		imp_chn_attr[10].picHeight = gconf_Fou_Second_VideoHeight;
#endif
#ifdef THR_STREAM
	//chn11
	imp_chn_attr[11].pixFmt = PIX_FMT_NV12;
	imp_chn_attr[11].outFrmRateNum = gconf_Fou_FPS_Num;
	imp_chn_attr[11].outFrmRateDen = gconf_FPS_Den;
	imp_chn_attr[11].type = FS_PHY_CHANNEL;
	imp_chn_attr[11].nrVBs = 1;
	imp_chn_attr[11].fcrop.enable = 0;
	imp_chn_attr[11].crop.enable = 0;
	imp_chn_attr[11].crop.left = (gconf_Thr_Main_VideoWidth_ori-gconf_Thr_Main_VideoWidth)/2;
	imp_chn_attr[11].crop.top = (gconf_Thr_Main_VideoHeight_ori-gconf_Thr_Main_VideoHeight)/2;
	imp_chn_attr[11].crop.width = gconf_Thr_Thrid_VideoWidth;
	imp_chn_attr[11].crop.height = gconf_Thr_Thrid_VideoHeight;
	imp_chn_attr[11].scaler.enable = 1;
	imp_chn_attr[11].scaler.outwidth = gconf_Thr_Thrid_VideoWidth;
	imp_chn_attr[11].scaler.outheight = gconf_Thr_Thrid_VideoHeight;
	imp_chn_attr[11].picWidth = gconf_Thr_Thrid_VideoWidth;
	imp_chn_attr[11].picHeight = gconf_Thr_Thrid_VideoHeight;
#endif
	}

	g_imp_framesource_ready = true;
	ret = framesource_init(imp_chn_attr);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "FrameSource init failed\n");
		return -1;
	}

	/* Encoder init */
	g_imp_encoder_ready = true;
	ret = encoder_init();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "Encoder init failed\n");
		return -1;
	}

#ifdef CARRIER_ENABLE_FRAME_INJECT_YUV
	if (gconf_direct_mode != 0) {
		IMP_LOG_ERR(TAG, "frame inject requires direct_mode=0\n");
		return -1;
	}
	ret = __jz_inject_create_channel();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "__jz_inject_create_channel failed: %d\n", ret);
		return -1;
	}
#endif

	/* Bind */
	IMPCell framesource_chn0_output0 = {DEV_ID_FS, 0, 0};
	IMPCell framesource_chn1 = {DEV_ID_FS, 1, 0};
	IMPCell framesource_chn3 = {DEV_ID_FS, 3, 0};
	IMPCell framesource_chn4 = {DEV_ID_FS, 4, 0};
	IMPCell framesource_chn6 = {DEV_ID_FS, 6, 0};
	IMPCell framesource_chn7 = {DEV_ID_FS, 7, 0};
	IMPCell framesource_chn9 = {DEV_ID_FS, 9, 0};
	IMPCell framesource_chn10 = {DEV_ID_FS, 10, 0};
	IMPCell *framesource_main[4] = {
		&framesource_chn0_output0, &framesource_chn3,
		&framesource_chn6, &framesource_chn9
	};
#ifdef CARRIER_ENABLE_FRAME_INJECT_YUV
	IMPCell framesource_inject = {DEV_ID_FS, JZ_INJECT_FS_CHANNEL, 0};
	framesource_main[JZ_INJECT_SOURCE_CHANNEL / 3] = &framesource_inject;
#endif

	IMPCell encoder0 = {DEV_ID_ENC, 0, 0};
	IMPCell encoder1 = {DEV_ID_ENC, 1, 0};
	IMPCell encoder3 = {DEV_ID_ENC, 3, 0};
	IMPCell encoder4 = {DEV_ID_ENC, 4, 0};
	IMPCell encoder6 = {DEV_ID_ENC, 6, 0};
	IMPCell encoder7 = {DEV_ID_ENC, 7, 0};
	IMPCell encoder9 = {DEV_ID_ENC, 9, 0};
	IMPCell encoder10 = {DEV_ID_ENC, 10, 0};

	ret = IMP_System_Bind(framesource_main[0], &encoder0);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_System_Bind(sensor0/main source=%d, encoder0) failed\n",
			framesource_main[0]->groupID);
		return ret;
	}
	g_imp_encoder_bind_ready[0] = true;
	#ifdef SEC_STREAM
	ret = IMP_System_Bind(&framesource_chn1, &encoder1);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_System_Bind(&framesource_chn1_output0, &encoder1) failed...\n");
		return ret;
	}
	g_imp_encoder_bind_ready[1] = true;
#endif
	if (gconf_sensor_num > 1) {
		ret = IMP_System_Bind(framesource_main[1], &encoder3);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_System_Bind(sensor1/main source=%d, encoder3) failed\n",
				framesource_main[1]->groupID);
			return ret;
		}
		g_imp_encoder_bind_ready[3] = true;
#ifdef SEC_STREAM
		ret = IMP_System_Bind(&framesource_chn4, &encoder4);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_System_Bind(&framesource_chn4_output0, &encoder4) failed...\n");
			return ret;
		}
		g_imp_encoder_bind_ready[4] = true;
#endif
	}
	if (gconf_sensor_num > 2) {
		ret = IMP_System_Bind(framesource_main[2], &encoder6);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_System_Bind(sensor2/main source=%d, encoder6) failed\n",
				framesource_main[2]->groupID);
			return ret;
		}
		g_imp_encoder_bind_ready[6] = true;
#ifdef SEC_STREAM
		ret = IMP_System_Bind(&framesource_chn7, &encoder7);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_System_Bind(&framesource_chn7_output0, &encoder7) failed...\n");
			return ret;
		}
		g_imp_encoder_bind_ready[7] = true;
#endif
	}
	if (gconf_sensor_num > 3) {
		ret = IMP_System_Bind(framesource_main[3], &encoder9);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_System_Bind(sensor3/main source=%d, encoder9) failed\n",
				framesource_main[3]->groupID);
			return ret;
		}
		g_imp_encoder_bind_ready[9] = true;
#ifdef SEC_STREAM
		ret = IMP_System_Bind(&framesource_chn10, &encoder10);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_System_Bind(&framesource_chn10_output0, &encoder10) failed...\n");
			return ret;
		}
		g_imp_encoder_bind_ready[10] = true;
#endif
	}

	/* Internal ISP OSD buffers are needed only when at least one main channel
	 * uses ISPOSD. IPU-only configurations do not reserve this extra heap. */
	bool need_isp_osd_data = false;
	for (i = 0; i < gconf_sensor_num && i < JZ_ISP_OSD_CHANNELS; ++i) {
		if (__jz_is_isp_osd_channel(i * 3)) {
			need_isp_osd_data = true;
			break;
		}
	}
	if (need_isp_osd_data) {
		ret = datainit();//初始化数据
		if (ret < 0){
			IMP_LOG_ERR(TAG, "osd datainit isp failed\n");
			return -1;
		}
		g_imp_osd_data_ready = true;
	}

	for (i = 0; i < gconf_sensor_num && i < JZ_ISP_OSD_CHANNELS; ++i) {
		int stream = i * 3;
		if (__jz_is_isp_osd_channel(stream)) {
			ret = __jz_isposd_init(i);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "ISP OSD init failed for stream %d\n", stream);
				return -1;
			}
		}
	}

	if (VideoInput::fOsdAvailable) {
		IMPCell encoder_cells[MAX_STREAM_CNT];
		memset(encoder_cells, 0, sizeof(encoder_cells));
		encoder_cells[0] = encoder0;
		encoder_cells[1] = encoder1;
		encoder_cells[3] = encoder3;
		encoder_cells[4] = encoder4;
		encoder_cells[6] = encoder6;
		encoder_cells[7] = encoder7;
		encoder_cells[9] = encoder9;
		encoder_cells[10] = encoder10;
		for (i = 0; i < MAX_STREAM_CNT; ++i) {
			if (!validStreamIndex(i) || !__jz_ipu_osd_channel_enabled(i))
				continue;
			ret = __jz_ipuosd_init_channel(i, &encoder_cells[i]);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "IPU OSD init failed for stream %d\n", i);
				return -1;
			}
		}
	}

	if(g_imp_encoder_ready && gconf_zrt_mode == 1){
        ret = ImpStopKerEnc(2);
        if (ret < 0) {
            IMP_LOG_ERR(TAG, "ImpStopKerEnc failed\n");
        }
    }

	#ifdef NO_STREAM_OFF
	/* void omd_test_thread(void); */
	/* omd_test_thread(); */
	#if !defined(CARRIER_ENABLE_FRAME_INJECT_YUV) || CARRIER_FRAME_INJECT_SOURCE_CHANNEL != 0
	if (IMP_FrameSource_SetFrameDepth(0, 0) < 0)
		IMP_LOG_WARN(TAG, "%s(%d): IMP_FrameSource_SetFrameDepth(0,0) failed\n",
			__func__, __LINE__);
	#endif
	ret = ImpStreamOn();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "ImpStreamOn failed\n");
		return -1;
	}
	g_imp_stream_ready = true;
#endif

#ifdef PERSONVEH
    if (isivs)
    {
	    pthread_create(&personveh_tid, NULL, personveh_thread, NULL);
	    pthread_detach(personveh_tid);
    }
#endif

	if (g_imp_encoder_ready && VideoInput::fOsdAvailable) {
		/* Start only the workers that have an initialized backend.  In an
		 * all-IPU configuration there is no reason to keep an idle ISPOSD
		 * polling thread alive, and vice versa. */
		if (__jz_has_isposd_backend()) {
			isisposd = 1;
			ret = pthread_create(&osd_tid, NULL, ISPOSD, NULL);
			if (ret != 0) {
				IMP_LOG_ERR(TAG, "pthread_create ISPOSD failed: %d\n", ret);
				return -1;
			}
			osd_thread_started = 1;
		} else {
			isisposd = 0;
		}
		if (__jz_has_ipuosd_backend()) {
			isipu_osd = 1;
			ret = pthread_create(&ipu_osd_tid, NULL, __jz_ipuosd_thread, NULL);
			if (ret != 0) {
				IMP_LOG_ERR(TAG, "pthread_create IPU OSD thread failed: %d\n", ret);
				return -1;
			}
			ipu_osd_thread_started = 1;
		} else {
			isipu_osd = 0;
		}
	}

#ifdef CARRIER_ENABLE_FRAME_INJECT_YUV
	ret = __jz_inject_start();
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "__jz_inject_start failed: %d\n", ret);
		return -1;
	}
#endif
	return 0;
}

void ivs_init(void)
{
#ifdef PERSONVEH
   pthread_create(&personveh_tid, NULL, personveh_thread, NULL);
   pthread_detach(personveh_tid);
#endif

}

static int imp_deinit(void)
{
	int ret, i;
	bool stream_stopped = false;

#ifdef PERSONVEH
    //算法线程已经设置分离了  不需要jion
    //pthread_join(personveh_tid, NULL);
#endif
	    isisposd =0;
    if (osd_thread_started) {
        ret = pthread_join(osd_tid, NULL);
	        if (ret != 0) {
	            IMP_LOG_ERR(TAG, "pthread_join ISPOSD failed: %d\n", ret);
	            ret = 0;
        }
	        osd_thread_started = 0;
	    }
	    isipu_osd = 0;
	    if (ipu_osd_thread_started) {
	        ret = pthread_join(ipu_osd_tid, NULL);
	            if (ret != 0) {
	                IMP_LOG_ERR(TAG, "pthread_join IPU OSD failed: %d\n", ret);
	                ret = 0;
	        }
	        ipu_osd_thread_started = 0;
	    }
#ifdef WEB_SERVER
	/* 正常退出（sdk_is_init==0）才停 Web；热重建（sdk_is_init==1）必须保留
	 * Web 常驻——否则切分辨率时 webserver_deinit 会把 mongoose 服务停掉，
	 * 网页立即打不开（mg_mgr_free）。OSD WebSocket 状态由热重建重建。 */
	if (sdk_is_init == 0) {
		(void)webserver_deinit();
	}
#endif
    if(gconf_zrt_mode == 1){
        ret = ImpStopKerEnc(2);
        if (ret < 0) {
            IMP_LOG_ERR(TAG, "ImpStopKerEnc failed\n");
        }
	    }

#ifdef CARRIER_ENABLE_FRAME_INJECT_YUV
	__jz_inject_stop();
#endif

#ifdef NO_STREAM_OFF
	/* Disabling an active FrameSource channel also removes its SDK observer.
	 * Do this before any explicit unbind; unbinding first makes the subsequent
	 * DisableChn report a misleading "Can't find observer" error. */
	if (g_imp_stream_ready || __jz_any_framesource_enabled()) {
		ret = ImpStreamOff();
		if (ret < 0)
			IMP_LOG_ERR(TAG, "ImpStreamOff failed\n");
		stream_stopped = true;
		g_imp_stream_ready = false;
	}
#endif

	if (g_imp_encoder_ready) {
	for (i = 0; i < MAX_STREAM_CNT; ++i) {
		if (!g_imp_encoder_recv_started[i])
			continue;
		ret = IMP_Encoder_StopRecvPic(i);
		if (ret < 0)
			IMP_LOG_ERR(TAG, "IMP_Encoder_StopRecvPic(%d) failed during deinit: %d\n", i, ret);
		else
			g_imp_encoder_recv_started[i] = false;
	}
	/* A partially initialized pipeline may not have entered ImpStreamOn(), so
	 * its bindings still need an explicit rollback. */
	if (!stream_stopped) {
		for (i = 0; i < MAX_STREAM_CNT; ++i) {
			IMPCell source;
			IMPCell encoder = {DEV_ID_ENC, i, 0};
			if (!g_imp_encoder_bind_ready[i])
				continue;
			source = (IMPCell){DEV_ID_FS, i, 0};
#ifdef CARRIER_ENABLE_FRAME_INJECT_YUV
			if (i == JZ_INJECT_SOURCE_CHANNEL)
				source.groupID = JZ_INJECT_FS_CHANNEL;
#endif
			ret = IMP_System_UnBind(&source, &encoder);
			if (ret < 0)
				IMP_LOG_ERR(TAG, "IMP_System_UnBind(fs=%d, enc=%d) failed: %d\n",
					source.groupID, i, ret);
		}
	}
	for (i = 0; i < MAX_STREAM_CNT; ++i) {
		g_imp_encoder_bind_ready[i] = false;
		g_imp_encoder_recv_started[i] = false;
	}
	}

#ifdef CARRIER_ENABLE_FRAME_INJECT_YUV
	__jz_inject_destroy_channel();
#endif

	if (g_imp_encoder_ready && VideoInput::fOsdAvailable) {
		IMPCell encoder_cells[MAX_STREAM_CNT];
		memset(encoder_cells, 0, sizeof(encoder_cells));
		for (i = 0; i < MAX_STREAM_CNT; ++i)
			encoder_cells[i] = (IMPCell){DEV_ID_ENC, i, 0};
		for (i = 0; i < MAX_STREAM_CNT; ++i) {
			if (__jz_ipu_osd_channel_enabled(i) && gIpuOsdGroupCreated[i])
				__jz_ipuosd_deinit_channel(i, &encoder_cells[i]);
		}
	}
	for (i = 0; i < JZ_ISP_OSD_CHANNELS; ++i) {
		if (__jz_is_isp_osd_channel(i * 3))
			__jz_isposd_deinit(i);
	}

	if (g_imp_osd_data_ready) {
		ret = datadeinit();//反初始化数据
		if (ret < 0){
			IMP_LOG_ERR(TAG, "osd datadeinit isp failed\n");
			ret = 0;
		}
		g_imp_osd_data_ready = false;
	}

	/* Encoder init */
	if (g_imp_encoder_ready) {
		ret = encoder_deinit();
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "Encoder init failed\n");
			ret = 0;
		}
		g_imp_encoder_ready = false;
	}

	if (g_imp_framesource_ready) {
		ret = framesource_deinit();
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "FrameSource init failed\n");
			ret = 0;
		}
		g_imp_framesource_ready = false;
	}

	/* System init */
	/* 热重建（sdk_is_init==1，Web 切分辨率）时保留系统层：只拆通道层。
	 * ImpSystemDeInit → IMP_System_Exit → EncoderExit 会注销全部 DBG
	 * 调试注册（dsys_func_unregister），导致 impdbg 所有命令 used=0。 */
	if (g_imp_system_ready && sdk_is_init == 0) {
		ret = ImpSystemDeInit();
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_System_Init() failed\n");
			ret = 0;
		}
		g_imp_system_ready = false;
	}
	g_imp_stream_ready = false;

	return 0;
}

#ifdef CARRIER_ENABLE_CLI
static int takePicture(void)
{
	#ifndef CARRIER_ENABLE_JPEG
	IMP_LOG_ERR(TAG, "JPEG snapshot is disabled in this build\n");
	return -1;
	#else
	int ret = -1;
	int snap_fd = -1;
	int stream_length = 0;
	bool depth_changed = false;
	IMPFrameInfo *frame = NULL;
	uint8_t *jpeg_buf = NULL;
	char snap_path[PATH_MAX];
	time_t now;
	struct tm now_tm;
	char now_str[32];
	size_t jpeg_capacity;

	pthread_mutex_lock(&g_frame_capture_mutex);
	/* GetFrame requires a positive copy depth unless the inject worker already
	 * owns that depth. The worker and this CLI path are serialized by the same
	 * mutex, so every successful GetFrame has exactly one ReleaseFrame. */
#if !defined(CARRIER_ENABLE_FRAME_INJECT_YUV) || CARRIER_FRAME_INJECT_SOURCE_CHANNEL != 0
	ret = IMP_FrameSource_SetFrameDepth(0, 1);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_FrameSource_SetFrameDepth(0,1) failed: %d\n", ret);
		goto cleanup;
	}
	depth_changed = true;
#endif

	ret = IMP_FrameSource_GetFrame(0, &frame);
	if (ret < 0 || frame == NULL) {
		IMP_LOG_ERR(TAG, "IMP_FrameSource_GetFrame(0) failed: %d\n", ret);
		ret = -1;
		goto cleanup;
	}
	if (frame->virAddr == 0 || frame->width == 0 || frame->height == 0 ||
		(frame->width & 15) != 0 || (frame->height & 1) != 0 ||
		(frame->pixfmt != PIX_FMT_NV12 && frame->pixfmt != PIX_FMT_YUV420P)) {
		IMP_LOG_ERR(TAG, "unsupported JPEG source frame: %ux%u fmt=%u addr=0x%x\n",
			frame->width, frame->height, frame->pixfmt, frame->virAddr);
		ret = -1;
		goto cleanup;
	}

	/* JPEG output is substantially smaller than the NV12 source. Keeping the
	 * destination at one luma plane avoids reserving another 12.4 MiB on the
	 * 64 MiB PRJ009 while still covering the observed 4K output (~2.6 MiB). */
	jpeg_capacity = (size_t)frame->width * frame->height;
	if (jpeg_capacity > (size_t)INT_MAX) {
		IMP_LOG_ERR(TAG, "JPEG buffer size is too large: %lu\n",
			(unsigned long)jpeg_capacity);
		ret = -1;
		goto cleanup;
	}
	jpeg_buf = (uint8_t *)malloc(jpeg_capacity);
	if (jpeg_buf == NULL) {
		IMP_LOG_ERR(TAG, "malloc JPEG buffer (%lu) failed\n",
			(unsigned long)jpeg_capacity);
		ret = -1;
		goto cleanup;
	}

	ret = IMP_Encoder_InputJpege((uint8_t *)(uintptr_t)frame->virAddr,
		jpeg_buf, (int)frame->width, (int)frame->height, 25, &stream_length);
	if (ret < 0 || stream_length <= 0 || (size_t)stream_length > jpeg_capacity) {
		IMP_LOG_ERR(TAG, "IMP_Encoder_InputJpege failed: ret=%d length=%d\n",
			ret, stream_length);
		ret = -1;
		goto cleanup;
	}

	time(&now);
	if (localtime_r(&now, &now_tm) == NULL ||
		strftime(now_str, sizeof(now_str), "%Y%m%d%H%M%S", &now_tm) == 0 ||
		snprintf(snap_path, sizeof(snap_path), "%s/snap-%s.jpg", gconf_snapPath,
			now_str) >= (int)sizeof(snap_path)) {
		IMP_LOG_ERR(TAG, "invalid JPEG snapshot path\n");
		ret = -1;
		goto cleanup;
	}

	snap_fd = open(snap_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (snap_fd < 0) {
		IMP_LOG_ERR(TAG, "open %s failed: %s\n", snap_path, strerror(errno));
		ret = -1;
		goto cleanup;
	}
	{
		const uint8_t *data = jpeg_buf;
		int left = stream_length;
		while (left > 0) {
			ssize_t written = write(snap_fd, data, (size_t)left);
			if (written < 0 && errno == EINTR)
				continue;
			if (written <= 0) {
				IMP_LOG_ERR(TAG, "write %s failed: %s\n", snap_path, strerror(errno));
				ret = -1;
				goto cleanup;
			}
			data += written;
			left -= (int)written;
		}
	}
	if (fsync(snap_fd) < 0)
		IMP_LOG_WARN(TAG, "fsync %s failed: %s\n", snap_path, strerror(errno));
	ret = 0;
	IMP_LOG_INFO(TAG, "Save snap to:%s (%d bytes)\n", snap_path, stream_length);

cleanup:
	if (snap_fd >= 0)
		close(snap_fd);
	free(jpeg_buf);
	if (frame != NULL) {
		int release_ret = IMP_FrameSource_ReleaseFrame(0, frame);
		if (release_ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_ReleaseFrame(0) failed: %d\n", release_ret);
			ret = -1;
		}
	}
#if !defined(CARRIER_ENABLE_FRAME_INJECT_YUV) || CARRIER_FRAME_INJECT_SOURCE_CHANNEL != 0
	if (depth_changed) {
		int depth_ret = IMP_FrameSource_SetFrameDepth(0, 0);
		if (depth_ret < 0) {
			IMP_LOG_ERR(TAG, "IMP_FrameSource_SetFrameDepth(0,0) failed: %d\n", depth_ret);
			ret = -1;
		}
	}
#endif
	pthread_mutex_unlock(&g_frame_capture_mutex);
	return ret;
	#endif
}
#endif

void *changeRcModeThread(void *p)
{
	int ret = -1;
	VideoInput *v = (VideoInput *)p;
	ret = v->changeRcModeThread1();
	return (void *)ret;
}

int VideoInput::changeRcModeThread1(void)
{
#ifdef TEST_RCMODE_CHANGE
	int ret = 0;
	IMPEncoderRcMode mode[] = {IMP_ENC_RC_MODE_FIXQP, IMP_ENC_RC_MODE_CBR, IMP_ENC_RC_MODE_VBR, IMP_ENC_RC_MODE_CAPPED_VBR, IMP_ENC_RC_MODE_CAPPED_QUALITY};
	int encChnId = streamNum == 0 ? 0 : 1;
	IMPEncoderAttrRcMode rcMode;
	int targetBitRate = (streamNum == 0) ? videoBitrate : videoBitrate / 4;
	int delta = 0;
	int sign = 0;
	prctl(PR_SET_NAME, "carrier_ischangeRcMo");

	while (ischangeRcModeThread1) {
		sleep(10);
		srandom(time(NULL));
		rcMode.rcMode = mode[random() % 4];
		sign = (random() % 2 == 0) ? -1 : 1;
		delta = sign * (random() % 5);
		targetBitRate = targetBitRate > 100 ? targetBitRate : 100;
		targetBitRate += (sign * 50);
		printf("%s(%d):stream=%d, rcMode.rcMode=%d, delta=%d, targetBitRate=%d\n", __func__, __LINE__, streamNum, rcMode.rcMode, delta, targetBitRate);

		switch (rcMode.rcMode) {
		case IMP_ENC_RC_MODE_FIXQP:
			rcMode.attrFixQp.iInitialQP = 35;
			break;
		case IMP_ENC_RC_MODE_CBR:
			rcMode.attrCbr.uTargetBitRate = targetBitRate;
			rcMode.attrCbr.iInitialQP = -1;
			rcMode.attrCbr.iMinQP = 15 + delta;
			rcMode.attrCbr.iMaxQP = 51 + delta;
			rcMode.attrCbr.iIPDelta = -1 + delta;
			rcMode.attrCbr.iPBDelta = -1 + delta;
			rcMode.attrCbr.eRcOptions = IMP_ENC_RC_SCN_CHG_RES | IMP_ENC_RC_OPT_SC_PREVENTION;
			rcMode.attrCbr.uMaxPictureSize = targetBitRate * 3 / 2;
			break;
		case IMP_ENC_RC_MODE_VBR:
			rcMode.attrVbr.uTargetBitRate = targetBitRate;
			rcMode.attrVbr.uMaxBitRate = targetBitRate * 2;
			rcMode.attrVbr.iInitialQP = -1;
			rcMode.attrVbr.iMinQP = 15 + delta;
			rcMode.attrVbr.iMaxQP = 51 + delta;
			rcMode.attrVbr.iIPDelta = -1 + delta;
			rcMode.attrVbr.iPBDelta = -1 + delta;
			rcMode.attrVbr.eRcOptions = IMP_ENC_RC_SCN_CHG_RES | IMP_ENC_RC_OPT_SC_PREVENTION;
			rcMode.attrVbr.uMaxPictureSize = targetBitRate * 3 / 2;
			break;
		case IMP_ENC_RC_MODE_CAPPED_VBR:
			rcMode.attrCappedVbr.uTargetBitRate = targetBitRate;
			rcMode.attrCappedVbr.uMaxBitRate = targetBitRate * 2;
			rcMode.attrCappedVbr.iInitialQP = -1;
			rcMode.attrCappedVbr.iMinQP = 15 + delta;
			rcMode.attrCappedVbr.iMaxQP = 51 + delta;
			rcMode.attrCappedVbr.iIPDelta = -1 + delta;
			rcMode.attrCappedVbr.iPBDelta = -1 + delta;
			rcMode.attrCappedVbr.eRcOptions = IMP_ENC_RC_SCN_CHG_RES | IMP_ENC_RC_OPT_SC_PREVENTION;
			rcMode.attrCappedVbr.uMaxPictureSize = targetBitRate * 3 / 2;
			rcMode.attrCappedVbr.uMaxPSNR = 42 + delta;
			break;
		case IMP_ENC_RC_MODE_CAPPED_QUALITY:
			rcMode.attrCappedQuality.uTargetBitRate = targetBitRate;
			rcMode.attrCappedQuality.uMaxBitRate = targetBitRate * 2;
			rcMode.attrCappedQuality.iInitialQP = -1;
			rcMode.attrCappedQuality.iMinQP = 15 + delta;
			rcMode.attrCappedQuality.iMaxQP = 51 + delta;
			rcMode.attrCappedQuality.iIPDelta = -1 + delta;
			rcMode.attrCappedQuality.iPBDelta = -1 + delta;
			rcMode.attrCappedQuality.eRcOptions = IMP_ENC_RC_SCN_CHG_RES | IMP_ENC_RC_OPT_SC_PREVENTION;
			rcMode.attrCappedQuality.uMaxPictureSize = targetBitRate * 3 / 2;
			rcMode.attrCappedQuality.uMaxPSNR = 42 + delta;
			break;
		case IMP_ENC_RC_MODE_INVALID:
			IMP_LOG_ERR(TAG, "unsupported rcmode:%d, we only support fixqp, cbr vbr and capped vbr\n", rcMode);
			return -1;
		}

		ret = IMP_Encoder_SetChnAttrRcMode(encChnId, &rcMode);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "SetChnAttrRcMode failed:%d\n", rcMode.rcMode);
			return -1;
		}
	}
#endif

	return 0;
}
VideoInput* VideoInput::createNew(UsageEnvironment& env, int streamNum, IMPPayloadType profile) {
	if (!validStreamIndex(streamNum)) {
		IMP_LOG_ERR(TAG, "createNew chn=%d FAIL: invalid streamNum, valid range 0-%d\n", streamNum, MAX_STREAM_CNT - 1);
		env << "invalid streamNum=" << streamNum << ", valid range 0-" << (MAX_STREAM_CNT - 1) << "\n";
		return NULL;
	}

	if (!fHaveInitialized) {
		IMP_LOG_INFO(TAG, "createNew chn=%d: first-time initialize begin\n", streamNum);
		if (!initialize(env)) {
			IMP_LOG_ERR(TAG, "createNew chn=%d FAIL: initialize (imp_init) failed\n", streamNum);
			return NULL;
		}
		fHaveInitialized = True;
		IMP_LOG_INFO(TAG, "createNew chn=%d: initialize done\n", streamNum);
	}

	VideoInput *videoInput = new VideoInput(env, streamNum, profile);
	if (videoInput == NULL) {
		IMP_LOG_ERR(TAG, "createNew chn=%d FAIL: out of memory (new VideoInput)\n", streamNum);
	}
	return videoInput;
}

VideoInput::VideoInput(UsageEnvironment& env, int streamNum, IMPPayloadType profile)
	: Medium(env), fVideoSource(NULL), fpsIsStart(False), roiIsStart(False), sdcIsStart(False), nrFrmFps(0),
		  totalLenFps(0), startTimeFps(0), streamNum(streamNum), changRcMOdeTid(-1),
		  ivsTid(-1), orgfrmRate(gconf_FPS_Num), hasSkipFrame(false),
		  curPackIndex(0), streamFrameHeld(false), streamFrameTimestamp(0),
		  lastStreamTimestamp(-1), streamTimestampOffsetUs(0),
		  streamTimestampOffsetReady(false), payLoad(profile) {
	int ret;

	memset(ivsIsStart, 0, sizeof(ivsIsStart));

	ret = pthread_create(&changRcMOdeTid, NULL, changeRcModeThread, this);
	if (ret != 0) {
		env << "create scedule thread of stream=" << streamNum << " profile=" << profile << " failed: " << ret << "\n";
		IMP_LOG_ERR(TAG, "%s(%d): pthread_create changeRcModeThread chn=%d failed: %d, abort\n",
			__func__, __LINE__, streamNum, ret);
		abort();
	}
}

VideoInput::~VideoInput() {
	int ret;

	// 停止并释放视频源
	if (fVideoSource != NULL) {
		Medium::close(fVideoSource);
		fVideoSource = NULL;
	}

	// 停止并释放 ROI、SDC 等资源。
	if (roiIsStart) {
		// 释放ROI资源的代码
		roiIsStart = false;
	}
	if (sdcIsStart) {
		// 释放SDC资源的代码
		sdcIsStart = false;
	}

	// 停止并销毁码率控制模式更改线程。
	// 注意：ischangeRcModeThread1 是全局变量（所有 VideoInput 共享），
	// 不能拿它判断本对象是否需要 join——第一个 VideoInput 析构把它置 0
	// 后，其余 VideoInput 的 changRcMode 线程会漏 join 导致 pthread 资源
	// 泄漏（反复热重建后线程/内存累积，最终 pthread_create 返回 EAGAIN）。
	// 改为每个对象用自己的 changRcMOdeTid 判断并 join。
	if (changRcMOdeTid != (pthread_t)-1) {
		ischangeRcModeThread1 = 0;   // 全局退出标志（写一次即可）
		pthread_join(changRcMOdeTid, NULL);
		changRcMOdeTid = (pthread_t)-1;
	}

	isivs=0;

	if (fHavedeInitialized == false)
	{
#ifdef CARRIER_ENABLE_CLI
		if (gconf_cli == true) {
			iscmd =0;
			if (cmd_thread_started) {
				ret = pthread_join(cmdTid, NULL);
				if (ret != 0)
					IMP_LOG_ERR(TAG, "pthread_join cmdListenThread failed: %d\n", ret);
				cmd_thread_started = 0;
			}
			gconf_cli = 0;
		}
#endif
		if (gconf_isp_tuning_thread == true) {
			isispautotuning =0;
			if (isp_tuning_thread_started) {
				ret = pthread_join(ispTuneTid, NULL);
				if (ret != 0)
					IMP_LOG_ERR(TAG, "pthread_join isp tuning thread failed: %d\n", ret);
				isp_tuning_thread_started = 0;
			}
		}
		imp_deinit();
		fHaveInitialized = false;
		fHavedeInitialized =true;
	}
}

extern "C" {
	int IMP_FrameSource_EnableChnUndistort(int chnNum, void *handle);
	int IMP_FrameSource_DisableChnUndistort(int chnNum);
}

#ifdef CARRIER_ENABLE_CLI
#if 0 /* legacy RC file parser; retained only as source history */
void dump_rc(IMPEncoderRcAttr *rc_attr)
{
	if (rc_attr->attrRcMode.rcMode == ENC_RC_MODE_FIXQP) {
		printf("IQp = %d\n", rc_attr->attrRcMode.attrH264FixQp.IQp);
		printf("PQp = %d\n", rc_attr->attrRcMode.attrH264FixQp.PQp);
	} else if (rc_attr->attrRcMode.rcMode == ENC_RC_MODE_CBR) {
		printf("maxQp = %d\n",                rc_attr->attrRcMode.attrH264Cbr.maxQp);
		printf("minQp = %d\n",                rc_attr->attrRcMode.attrH264Cbr.minQp);
		printf("blkQpEn = %d\n",              rc_attr->attrRcMode.attrH264Cbr.blkQpEn);
		printf("initialQp = %d\n",            rc_attr->attrRcMode.attrH264Cbr.initialQp);
		printf("maxIQp = %d\n",               rc_attr->attrRcMode.attrH264Cbr.maxIQp);
		printf("minIQp = %d\n",               rc_attr->attrRcMode.attrH264Cbr.minIQp);
		printf("outBitRate = %d\n",           rc_attr->attrRcMode.attrH264Cbr.outBitRate);
		printf("iBiasLvl = %d\n",             rc_attr->attrRcMode.attrH264Cbr.iBiasLvl);
		printf("IPfrmQPDelta = %d\n",         rc_attr->attrRcMode.attrH264Cbr.IPfrmQPDelta);
		printf("PPfrmQPDelta = %d\n",         rc_attr->attrRcMode.attrH264Cbr.PPfrmQPDelta);
		printf("staticTime = %d\n",           rc_attr->attrRcMode.attrH264Cbr.staticTime);
		printf("flucLvl = %d\n",              rc_attr->attrRcMode.attrH264Cbr.flucLvl);
		printf("qualityLvl = %d\n",           rc_attr->attrRcMode.attrH264Cbr.qualityLvl);
		printf("maxIprop = %d\n",             rc_attr->attrRcMode.attrH264Cbr.maxIprop);
		printf("minIprop = %d\n",             rc_attr->attrRcMode.attrH264Cbr.minIprop);
		printf("maxIPictureSize = %d\n",      rc_attr->attrRcMode.attrH264Cbr.maxIPictureSize);
		printf("maxPPictureSize = %d\n",      rc_attr->attrRcMode.attrH264Cbr.maxPPictureSize);
	} else if (rc_attr->attrRcMode.rcMode == ENC_RC_MODE_VBR) {
		printf("maxQp = %d\n",                rc_attr->attrRcMode.attrH264Vbr.maxQp);
		printf("minQp = %d\n",                rc_attr->attrRcMode.attrH264Vbr.minQp);
		printf("blkQpEn = %d\n",              rc_attr->attrRcMode.attrH264Vbr.blkQpEn);
		printf("initialQp = %d\n",            rc_attr->attrRcMode.attrH264Vbr.initialQp);
		printf("maxIQp = %d\n",               rc_attr->attrRcMode.attrH264Vbr.maxIQp);
		printf("minIQp = %d\n",               rc_attr->attrRcMode.attrH264Vbr.minIQp);
		printf("maxBitRate = %d\n",           rc_attr->attrRcMode.attrH264Vbr.maxBitRate);
		printf("iBiasLvl = %d\n",             rc_attr->attrRcMode.attrH264Vbr.iBiasLvl);
		printf("changePos = %d\n",            rc_attr->attrRcMode.attrH264Vbr.changePos);
		printf("staticTime = %d\n",           rc_attr->attrRcMode.attrH264Vbr.staticTime);
		printf("qualityLvl = %d\n",           rc_attr->attrRcMode.attrH264Vbr.qualityLvl);
		printf("maxIprop = %d\n",             rc_attr->attrRcMode.attrH264Vbr.maxIprop);
		printf("minIprop = %d\n",             rc_attr->attrRcMode.attrH264Vbr.minIprop);
		printf("maxIPictureSize = %d\n",      rc_attr->attrRcMode.attrH264Vbr.maxIPictureSize);
		printf("maxPPictureSize = %d\n",      rc_attr->attrRcMode.attrH264Vbr.maxPPictureSize);
	} else if (rc_attr->attrRcMode.rcMode == ENC_RC_MODE_SMART) {
		printf("maxQp = %d\n",                rc_attr->attrRcMode.attrH264Smart.maxQp);
		printf("minQp = %d\n",                rc_attr->attrRcMode.attrH264Smart.minQp);
		printf("blkQpEn = %d\n",              rc_attr->attrRcMode.attrH264Smart.blkQpEn);
		printf("initialQp = %d\n",            rc_attr->attrRcMode.attrH264Smart.initialQp);
		printf("maxIQp = %d\n",               rc_attr->attrRcMode.attrH264Smart.maxIQp);
		printf("minIQp = %d\n",               rc_attr->attrRcMode.attrH264Smart.minIQp);
		printf("maxBitRate = %d\n",           rc_attr->attrRcMode.attrH264Smart.maxBitRate);
		printf("iBiasLvl = %d\n",             rc_attr->attrRcMode.attrH264Smart.iBiasLvl);
		printf("changePos = %d\n",            rc_attr->attrRcMode.attrH264Smart.changePos);
		printf("staticTime = %d\n",           rc_attr->attrRcMode.attrH264Smart.staticTime);
		printf("qualityLvl = %d\n",           rc_attr->attrRcMode.attrH264Smart.qualityLvl);
		printf("maxIprop = %d\n",             rc_attr->attrRcMode.attrH264Smart.maxIprop);
		printf("minIprop = %d\n",             rc_attr->attrRcMode.attrH264Smart.minIprop);
		printf("minStillRate = %d\n",         rc_attr->attrRcMode.attrH264Smart.minStillRate);
		printf("maxStillQp = %d\n",           rc_attr->attrRcMode.attrH264Smart.maxStillQp);
		printf("superSmartEn = %d\n",         rc_attr->attrRcMode.attrH264Smart.superSmartEn);
		printf("supSmtStillLvl = %d\n",       rc_attr->attrRcMode.attrH264Smart.supSmtStillLvl);
		printf("supSmtStillRateLvl = %d\n",   rc_attr->attrRcMode.attrH264Smart.supSmtStillRateLvl);
		printf("maxSupSmtStillRate = %d\n",   rc_attr->attrRcMode.attrH264Smart.maxSupSmtStillRate);
		printf("maxIPictureSize = %d\n",      rc_attr->attrRcMode.attrH264Smart.maxIPictureSize);
		printf("maxPPictureSize = %d\n",      rc_attr->attrRcMode.attrH264Smart.maxPPictureSize);
	} else if (rc_attr->attrRcMode.rcMode == ENC_RC_MODE_CVBR) {
		printf("maxQp = %d\n",                rc_attr->attrRcMode.attrH264CVbr.maxQp);
		printf("minQp = %d\n",                rc_attr->attrRcMode.attrH264CVbr.minQp);
		printf("blkQpEn = %d\n",              rc_attr->attrRcMode.attrH264CVbr.blkQpEn);
		printf("initialQp = %d\n",            rc_attr->attrRcMode.attrH264CVbr.initialQp);
		printf("maxIQp = %d\n",               rc_attr->attrRcMode.attrH264CVbr.maxIQp);
		printf("minIQp = %d\n",               rc_attr->attrRcMode.attrH264CVbr.minIQp);
		printf("maxBitRate = %d\n",           rc_attr->attrRcMode.attrH264CVbr.maxBitRate);
		printf("longMaxBitRate = %d\n",       rc_attr->attrRcMode.attrH264CVbr.longMaxBitRate);
		printf("longMinBitRate = %d\n",       rc_attr->attrRcMode.attrH264CVbr.longMinBitRate);
		printf("iBiasLvl = %d\n",             rc_attr->attrRcMode.attrH264CVbr.iBiasLvl);
		printf("changePos = %d\n",            rc_attr->attrRcMode.attrH264CVbr.changePos);
		printf("shortStatTime = %d\n",        rc_attr->attrRcMode.attrH264CVbr.shortStatTime);
		printf("longStatTime = %d\n",         rc_attr->attrRcMode.attrH264CVbr.longStatTime);
		printf("qualityLvl = %d\n",           rc_attr->attrRcMode.attrH264CVbr.qualityLvl);
		printf("maxIprop = %d\n",             rc_attr->attrRcMode.attrH264CVbr.maxIprop);
		printf("minIprop = %d\n",             rc_attr->attrRcMode.attrH264CVbr.minIprop);
		printf("extraBitRate = %d\n",         rc_attr->attrRcMode.attrH264CVbr.extraBitRate);
		printf("maxIPictureSize = %d\n",      rc_attr->attrRcMode.attrH264CVbr.maxIPictureSize);
		printf("maxPPictureSize = %d\n",      rc_attr->attrRcMode.attrH264CVbr.maxPPictureSize);
	} else if (rc_attr->attrRcMode.rcMode == ENC_RC_MODE_AVBR) {
		printf("maxQp = %d\n",                rc_attr->attrRcMode.attrH264AVbr.maxQp);
		printf("minQp = %d\n",                rc_attr->attrRcMode.attrH264AVbr.minQp);
		printf("blkQpEn = %d\n",              rc_attr->attrRcMode.attrH264AVbr.blkQpEn);
		printf("initialQp = %d\n",            rc_attr->attrRcMode.attrH264AVbr.initialQp);
		printf("maxIQp = %d\n",               rc_attr->attrRcMode.attrH264AVbr.maxIQp);
		printf("minIQp = %d\n",               rc_attr->attrRcMode.attrH264AVbr.minIQp);
		printf("maxBitRate = %d\n",           rc_attr->attrRcMode.attrH264AVbr.maxBitRate);
		printf("iBiasLvl = %d\n",             rc_attr->attrRcMode.attrH264AVbr.iBiasLvl);
		printf("changePos = %d\n",            rc_attr->attrRcMode.attrH264AVbr.changePos);
		printf("staticTime = %d\n",           rc_attr->attrRcMode.attrH264AVbr.staticTime);
		printf("qualityLvl = %d\n",           rc_attr->attrRcMode.attrH264AVbr.qualityLvl);
		printf("maxIprop = %d\n",             rc_attr->attrRcMode.attrH264AVbr.maxIprop);
		printf("minIprop = %d\n",             rc_attr->attrRcMode.attrH264AVbr.minIprop);
		printf("minStillRate = %d\n",         rc_attr->attrRcMode.attrH264AVbr.minStillRate);
		printf("maxStillQp = %d\n",           rc_attr->attrRcMode.attrH264AVbr.maxStillQp);
		printf("maxIPictureSize = %d\n",      rc_attr->attrRcMode.attrH264AVbr.maxIPictureSize);
		printf("maxPPictureSize = %d\n",      rc_attr->attrRcMode.attrH264AVbr.maxPPictureSize);
	} else {
		printf("Unkown rc mode %d\n", rc_attr->attrRcMode.rcMode);
	}
	return;
}

void change_rc_param()
{
	FILE *conf_file = NULL;
	IMPEncoderRcAttr rc_attr;
	int ret = 0;
	int chnNum = 0;

	conf_file = fopen("/tmp/rc.config", "r");
	if (!conf_file) {
		printf("Can't find /tmp/rc.config\n");
		return;
	}

	char str0[256];
	char str[256];
	char rc[256];
	int var_d=0, var_h=0;
	int bError;
	int IQp=0,PQp=0,BQp=0,blkQpEn=0,maxQp=0,minQp=0,initialQp=0,maxIQp=0,minIQp=0,outBitRate=0,iBiasLvl=0,IPfrmQPDelta=0,PPfrmQPDelta=0,staticTime=0,flucLvl=0,qualityLvl=0,maxIprop=0,minIprop=0,maxIPictureSize=0,maxPPictureSize=0,maxBitRate=0,changePos=0,minStillRate=0,maxStillQp=0,superSmartEn=0,supSmtStillLvl=0,supSmtStillRateLvl=0,maxSupSmtStillRate=0,longMaxBitRate=0,longMinBitRate=0,shortStatTime=0,longStatTime=0,extraBitRate=0;
#define GET_STR sscanf(str0, "%*[^=]=%s", str)
#define GET_VAR_D sscanf(str,"%d", &var_d)
#define GET_VAR_H sscanf(str,"%x", &var_h)
#define OPT_ENC(STR) else if(!memcmp(str0, STR, sizeof(STR)-1))
	while(NULL != fgets(str0, 256, conf_file)) {
		if (0);
		OPT_ENC("rcMode")	{ GET_STR;	strcpy(rc, str);}
		OPT_ENC("IQp")	{ GET_STR;	GET_VAR_D; IQp = var_d;}
		OPT_ENC("PQp")	{ GET_STR;	GET_VAR_D; PQp = var_d;}
		OPT_ENC("BQp")	{ GET_STR;	GET_VAR_D; BQp = var_d;}
		OPT_ENC("blkQpEn")	{ GET_STR;	GET_VAR_D; blkQpEn = var_d;}
		OPT_ENC("maxQp")	{ GET_STR;	GET_VAR_D; maxQp = var_d;}
		OPT_ENC("minQp")	{ GET_STR;	GET_VAR_D; minQp = var_d;}
		OPT_ENC("initialQp")	{ GET_STR;	GET_VAR_D; initialQp = var_d;}
		OPT_ENC("maxIQp")	{ GET_STR;	GET_VAR_D; maxIQp = var_d;}
		OPT_ENC("minIQp")	{ GET_STR;	GET_VAR_D; minIQp = var_d;}
		OPT_ENC("outBitRate")	{ GET_STR;	GET_VAR_D; outBitRate = var_d;}
		OPT_ENC("iBiasLvl")	{ GET_STR;	GET_VAR_D; iBiasLvl = var_d;}
		OPT_ENC("IPfrmQPDelta")	{ GET_STR;	GET_VAR_D; IPfrmQPDelta = var_d;}
		OPT_ENC("PPfrmQPDelta")	{ GET_STR;	GET_VAR_D; PPfrmQPDelta = var_d;}
		OPT_ENC("staticTime")	{ GET_STR;	GET_VAR_D; staticTime = var_d;}
		OPT_ENC("flucLvl")	{ GET_STR;	GET_VAR_D; flucLvl = var_d;}
		OPT_ENC("qualityLvl")	{ GET_STR;	GET_VAR_D; qualityLvl = var_d;}
		OPT_ENC("maxIprop")	{ GET_STR;	GET_VAR_D; maxIprop = var_d;}
		OPT_ENC("minIprop")	{ GET_STR;	GET_VAR_D; minIprop = var_d;}
		OPT_ENC("maxIPictureSize")	{ GET_STR;	GET_VAR_D; maxIPictureSize = var_d;}
		OPT_ENC("maxPPictureSize")	{ GET_STR;	GET_VAR_D; maxPPictureSize = var_d;}
		OPT_ENC("maxBitRate")	{ GET_STR;	GET_VAR_D; maxBitRate = var_d;}
		OPT_ENC("changePos")	{ GET_STR;	GET_VAR_D; changePos = var_d;}
		OPT_ENC("minStillRate")	{ GET_STR;	GET_VAR_D; minStillRate = var_d;}
		OPT_ENC("maxStillQp")	{ GET_STR;	GET_VAR_D; maxStillQp = var_d;}
		OPT_ENC("superSmartEn")	{ GET_STR;	GET_VAR_D; superSmartEn = var_d;}
		OPT_ENC("supSmtStillLvl")	{ GET_STR;	GET_VAR_D; supSmtStillLvl = var_d;}
		OPT_ENC("supSmtStillRateLvl")	{ GET_STR;	GET_VAR_D; supSmtStillRateLvl = var_d;}
		OPT_ENC("supSmtStillLvl")	{ GET_STR;	GET_VAR_D; supSmtStillLvl = var_d;}
		OPT_ENC("supSmtStillRateLvl")	{ GET_STR;	GET_VAR_D; supSmtStillRateLvl = var_d;}
		OPT_ENC("maxSupSmtStillRate")	{ GET_STR;	GET_VAR_D; maxSupSmtStillRate = var_d;}
		OPT_ENC("longMaxBitRate")	{ GET_STR;	GET_VAR_D; longMaxBitRate = var_d;}
		OPT_ENC("shortStatTime")	{ GET_STR;	GET_VAR_D; shortStatTime = var_d;}
		OPT_ENC("longStatTime")	{ GET_STR;	GET_VAR_D; longStatTime = var_d;}
		OPT_ENC("extraBitRate")	{ GET_STR;	GET_VAR_D; extraBitRate = var_d;}
	}
#undef GET_STR
#undef OPT_ENC
#undef GET_VAR_D
#undef GET_VAR_H
	fclose(conf_file);

	if (strcmp(rc, "FIXQP") == 0) {
		printf("Set RCmode = %s\n", rc);
		rc_attr.attrRcMode.rcMode = ENC_RC_MODE_FIXQP;
		rc_attr.attrRcMode.attrH264FixQp.IQp = IQp;
		rc_attr.attrRcMode.attrH264FixQp.PQp = PQp;
		rc_attr.attrRcMode.attrH264FixQp.blkQpEn = blkQpEn;
	} else if (strcmp(rc, "CBR") == 0) {
		printf("Set RCmode = %s\n", rc);
		rc_attr.attrRcMode.rcMode = ENC_RC_MODE_CBR;
		rc_attr.attrRcMode.attrH264Cbr.maxQp = maxQp;
		rc_attr.attrRcMode.attrH264Cbr.minQp = minQp;
		rc_attr.attrRcMode.attrH264Cbr.blkQpEn = blkQpEn;
		rc_attr.attrRcMode.attrH264Cbr.initialQp = initialQp;
		rc_attr.attrRcMode.attrH264Cbr.maxIQp = maxIQp;
		rc_attr.attrRcMode.attrH264Cbr.minIQp = minIQp;
		rc_attr.attrRcMode.attrH264Cbr.outBitRate = outBitRate;
		rc_attr.attrRcMode.attrH264Cbr.iBiasLvl = iBiasLvl;
		rc_attr.attrRcMode.attrH264Cbr.IPfrmQPDelta = IPfrmQPDelta;
		rc_attr.attrRcMode.attrH264Cbr.PPfrmQPDelta = PPfrmQPDelta;
		rc_attr.attrRcMode.attrH264Cbr.staticTime = staticTime;
		rc_attr.attrRcMode.attrH264Cbr.flucLvl = flucLvl;
		rc_attr.attrRcMode.attrH264Cbr.qualityLvl = qualityLvl;
		rc_attr.attrRcMode.attrH264Cbr.maxIprop = maxIprop;
		rc_attr.attrRcMode.attrH264Cbr.minIprop = minIprop;
		rc_attr.attrRcMode.attrH264Cbr.maxIPictureSize = maxIPictureSize;
		rc_attr.attrRcMode.attrH264Cbr.maxPPictureSize = maxPPictureSize;
	} else if (strcmp(rc, "VBR") == 0) {
		printf("Set RCmode = %s\n", rc);
		rc_attr.attrRcMode.rcMode = ENC_RC_MODE_VBR;
		rc_attr.attrRcMode.attrH264Vbr.maxQp = maxQp;
		rc_attr.attrRcMode.attrH264Vbr.minQp = minQp;
		rc_attr.attrRcMode.attrH264Vbr.blkQpEn = blkQpEn;
		rc_attr.attrRcMode.attrH264Vbr.initialQp = initialQp;
		rc_attr.attrRcMode.attrH264Vbr.maxIQp = maxIQp;
		rc_attr.attrRcMode.attrH264Vbr.minIQp = minIQp;
		rc_attr.attrRcMode.attrH264Vbr.maxBitRate = maxBitRate;
		rc_attr.attrRcMode.attrH264Vbr.iBiasLvl = iBiasLvl;
		rc_attr.attrRcMode.attrH264Vbr.changePos = changePos;
		rc_attr.attrRcMode.attrH264Vbr.staticTime = staticTime;
		rc_attr.attrRcMode.attrH264Vbr.qualityLvl = qualityLvl;
		rc_attr.attrRcMode.attrH264Vbr.maxIprop = maxIprop;
		rc_attr.attrRcMode.attrH264Vbr.minIprop = minIprop;
		rc_attr.attrRcMode.attrH264Vbr.maxIPictureSize = maxIPictureSize;
		rc_attr.attrRcMode.attrH264Vbr.maxPPictureSize = maxPPictureSize;
	} else if (strcmp(rc, "SMART") == 0) {
		printf("Set RCmode = %s\n", rc);
		rc_attr.attrRcMode.rcMode = ENC_RC_MODE_SMART;
		rc_attr.attrRcMode.attrH264Smart.maxQp = maxQp;
		rc_attr.attrRcMode.attrH264Smart.minQp = minQp;
		rc_attr.attrRcMode.attrH264Smart.blkQpEn = blkQpEn;
		rc_attr.attrRcMode.attrH264Smart.initialQp = initialQp;
		rc_attr.attrRcMode.attrH264Smart.maxIQp = maxIQp;
		rc_attr.attrRcMode.attrH264Smart.minIQp = minIQp;
		rc_attr.attrRcMode.attrH264Smart.maxBitRate = maxBitRate;
		rc_attr.attrRcMode.attrH264Smart.iBiasLvl = iBiasLvl;
		rc_attr.attrRcMode.attrH264Smart.changePos = changePos;
		rc_attr.attrRcMode.attrH264Smart.staticTime = staticTime;
		rc_attr.attrRcMode.attrH264Smart.qualityLvl = qualityLvl;
		rc_attr.attrRcMode.attrH264Smart.maxIprop = maxIprop;
		rc_attr.attrRcMode.attrH264Smart.minIprop = minIprop;
		rc_attr.attrRcMode.attrH264Smart.minStillRate = minStillRate;
		rc_attr.attrRcMode.attrH264Smart.maxStillQp = maxStillQp;
		rc_attr.attrRcMode.attrH264Smart.superSmartEn = superSmartEn;
		rc_attr.attrRcMode.attrH264Smart.supSmtStillLvl = supSmtStillLvl;
		rc_attr.attrRcMode.attrH264Smart.supSmtStillRateLvl = supSmtStillRateLvl;
		rc_attr.attrRcMode.attrH264Smart.maxSupSmtStillRate = maxSupSmtStillRate;
		rc_attr.attrRcMode.attrH264Smart.maxIPictureSize = maxIPictureSize;
		rc_attr.attrRcMode.attrH264Smart.maxPPictureSize = maxPPictureSize;
	} else if (strcmp(rc, "CVBR") == 0) {
		printf("Set RCmode = %s\n", rc);
		rc_attr.attrRcMode.rcMode = ENC_RC_MODE_CVBR;
		rc_attr.attrRcMode.attrH264CVbr.maxQp = maxQp;
		rc_attr.attrRcMode.attrH264CVbr.minQp = minQp;
		rc_attr.attrRcMode.attrH264CVbr.blkQpEn = blkQpEn;
		rc_attr.attrRcMode.attrH264CVbr.initialQp = initialQp;
		rc_attr.attrRcMode.attrH264CVbr.maxIQp = maxIQp;
		rc_attr.attrRcMode.attrH264CVbr.minIQp = minIQp;
		rc_attr.attrRcMode.attrH264CVbr.maxBitRate = maxBitRate;
		rc_attr.attrRcMode.attrH264CVbr.longMaxBitRate = longMaxBitRate;
		rc_attr.attrRcMode.attrH264CVbr.longMinBitRate = longMinBitRate;
		rc_attr.attrRcMode.attrH264CVbr.iBiasLvl = iBiasLvl;
		rc_attr.attrRcMode.attrH264CVbr.changePos = changePos;
		rc_attr.attrRcMode.attrH264CVbr.shortStatTime = shortStatTime;
		rc_attr.attrRcMode.attrH264CVbr.longStatTime = longStatTime;
		rc_attr.attrRcMode.attrH264CVbr.qualityLvl = qualityLvl;
		rc_attr.attrRcMode.attrH264CVbr.maxIprop = maxIprop;
		rc_attr.attrRcMode.attrH264CVbr.minIprop = minIprop;
		rc_attr.attrRcMode.attrH264CVbr.extraBitRate = extraBitRate;
		rc_attr.attrRcMode.attrH264CVbr.maxIPictureSize = maxIPictureSize;
		rc_attr.attrRcMode.attrH264CVbr.maxPPictureSize = maxPPictureSize;
	} else if (strcmp(rc, "AVBR") == 0) {
		printf("Set RCmode = %s\n", rc);
		rc_attr.attrRcMode.rcMode = ENC_RC_MODE_AVBR;
		rc_attr.attrRcMode.attrH264AVbr.maxQp = maxQp;
		rc_attr.attrRcMode.attrH264AVbr.minQp = minQp;
		rc_attr.attrRcMode.attrH264AVbr.blkQpEn = blkQpEn;
		rc_attr.attrRcMode.attrH264AVbr.initialQp = initialQp;
		rc_attr.attrRcMode.attrH264AVbr.maxIQp = maxIQp;
		rc_attr.attrRcMode.attrH264AVbr.minIQp = minIQp;
		rc_attr.attrRcMode.attrH264AVbr.maxBitRate = maxBitRate;
		rc_attr.attrRcMode.attrH264AVbr.iBiasLvl = iBiasLvl;
		rc_attr.attrRcMode.attrH264AVbr.changePos = changePos;
		rc_attr.attrRcMode.attrH264AVbr.staticTime = staticTime;
		rc_attr.attrRcMode.attrH264AVbr.qualityLvl = qualityLvl;
		rc_attr.attrRcMode.attrH264AVbr.maxIprop = maxIprop;
		rc_attr.attrRcMode.attrH264AVbr.minIprop = minIprop;
		rc_attr.attrRcMode.attrH264AVbr.minStillRate = minStillRate;
		rc_attr.attrRcMode.attrH264AVbr.maxStillQp = maxStillQp;
		rc_attr.attrRcMode.attrH264AVbr.maxIPictureSize = maxIPictureSize;
		rc_attr.attrRcMode.attrH264AVbr.maxPPictureSize = maxPPictureSize;
	}
	dump_rc(&rc_attr);

	ret = IMP_Encoder_SetChnAttrRcMode(chnNum, &rc_attr.attrRcMode);
	if (ret != 0) {
		printf("IMP_Encoder_SetChnAttrRcMode error\n");
		return;
	}
	return;
}
#endif
#endif

#ifdef CARRIER_ENABLE_CLI
static bool parse_setfps_command(const char *cmd, int *sensor, IMPISPSensorFps *fps)
{
	char *end = NULL;
	long num;
	long den;
	const char *value;
	char sensor_char;

	if (cmd == NULL || sensor == NULL || fps == NULL ||
		strncmp(cmd, "setfps", 6) != 0 || cmd[6] < '0' || cmd[6] > '3' ||
		cmd[7] != ':')
		return false;
	sensor_char = cmd[6];
	value = cmd + 8;
	num = strtol(value, &end, 10);
	if (end == value || *end != 'x' || num <= 0)
		return false;
	value = end + 1;
	den = strtol(value, &end, 10);
	if (end == value || *end != '\0' || den <= 0 ||
		(unsigned long)num > UINT_MAX || (unsigned long)den > UINT_MAX)
		return false;
	*sensor = sensor_char - '0';
	fps->num = (unsigned int)num;
	fps->den = (unsigned int)den;
	return true;
}

#ifdef CARRIER_ENABLE_CLI
#define JZ_ENCODER_PARAM_MAX_FIELDS 96
#define JZ_ENCODER_PARAM_ALL MAX_STREAM_CNT
struct JzEncoderParamField {
	char key[64];
	long long value;
};

struct JzEncoderParamSet {
	JzEncoderParamField field[JZ_ENCODER_PARAM_MAX_FIELDS];
	unsigned int count;
};

static char *__jz_trim_text(char *text)
{
	char *end;
	if (text == NULL)
		return NULL;
	while (*text == ' ' || *text == '\t' || *text == '\r' || *text == '\n')
		++text;
	end = text + strlen(text);
	while (end > text && (end[-1] == ' ' || end[-1] == '\t' ||
		end[-1] == '\r' || end[-1] == '\n'))
		--end;
	*end = '\0';
	return text;
}

static int __jz_encoder_param_set(JzEncoderParamSet *set, const char *key,
	long long value)
{
	if (set == NULL || key == NULL || key[0] == '\0')
		return -1;
	for (unsigned int i = 0; i < set->count; ++i) {
		if (strcmp(set->field[i].key, key) == 0) {
			set->field[i].value = value;
			return 0;
		}
	}
	if (set->count >= JZ_ENCODER_PARAM_MAX_FIELDS)
		return -1;
	strncpy(set->field[set->count].key, key, sizeof(set->field[set->count].key) - 1);
	set->field[set->count].key[sizeof(set->field[set->count].key) - 1] = '\0';
	set->field[set->count].value = value;
	set->count++;
	return 0;
}

static bool __jz_encoder_param_get(const JzEncoderParamSet *set,
	const char *key, long long *value)
{
	if (set == NULL || key == NULL)
		return false;
	for (unsigned int i = 0; i < set->count; ++i) {
		if (strcmp(set->field[i].key, key) == 0) {
			if (value != NULL)
				*value = set->field[i].value;
			return true;
		}
	}
	return false;
}

static int __jz_encoder_param_parse_value(const char *text, long long *value)
{
	char *end = NULL;
	long long parsed;
	if (text == NULL || value == NULL || text[0] == '\0')
		return -1;
	if (strcasecmp(text, "true") == 0 || strcasecmp(text, "on") == 0) {
		*value = 1;
		return 0;
	}
	if (strcasecmp(text, "false") == 0 || strcasecmp(text, "off") == 0) {
		*value = 0;
		return 0;
	}
	parsed = strtoll(text, &end, 0);
	if (end == text || *end != '\0')
		return -1;
	*value = parsed;
	return 0;
}

static int __jz_encoder_param_parse_rc_mode(const char *text, long long *value)
{
	if (__jz_encoder_param_parse_value(text, value) == 0 &&
		*value >= ENC_RC_MODE_FIXQP && *value <= ENC_RC_MODE_QVBR)
		return 0;
	if (strcasecmp(text, "FIXQP") == 0 || strcasecmp(text, "FIX_QP") == 0)
		*value = ENC_RC_MODE_FIXQP;
	else if (strcasecmp(text, "CBR") == 0)
		*value = ENC_RC_MODE_CBR;
	else if (strcasecmp(text, "VBR") == 0)
		*value = ENC_RC_MODE_VBR;
	else if (strcasecmp(text, "SMART") == 0)
		*value = ENC_RC_MODE_SMART;
	else if (strcasecmp(text, "CVBR") == 0)
		*value = ENC_RC_MODE_CVBR;
	else if (strcasecmp(text, "AVBR") == 0)
		*value = ENC_RC_MODE_AVBR;
	else if (strcasecmp(text, "QVBR") == 0)
		*value = ENC_RC_MODE_QVBR;
	else
		return -1;
	return 0;
}

static int __jz_encoder_param_parse_file(const char *path,
	JzEncoderParamSet *sets, unsigned int *error_lines)
{
	FILE *fp;
	char line[256];
	unsigned int line_no = 0;
	unsigned int errors = 0;

	if (path == NULL || sets == NULL)
		return -1;
	fp = fopen(path, "r");
	if (fp == NULL) {
		IMP_LOG_ERR(TAG, "open encoder parameter file %s failed: %s\n", path, strerror(errno));
		return -1;
	}
	while (fgets(line, sizeof(line), fp) != NULL) {
		char *text;
		char *equal;
		char *scope;
		char *key;
		char *value_text;
		char *dot;
		char *end = NULL;
		long channel = JZ_ENCODER_PARAM_ALL;
		long long value;
		++line_no;
		text = __jz_trim_text(line);
		if (text == NULL || text[0] == '\0' || text[0] == '#' || text[0] == ';')
			continue;
		equal = strchr(text, '=');
		if (equal == NULL) {
			++errors;
			IMP_LOG_ERR(TAG, "encoderparamset line %u has no '='\n", line_no);
			continue;
		}
		*equal = '\0';
		scope = __jz_trim_text(text);
		value_text = __jz_trim_text(equal + 1);
		/* Drop an inline comment only when it is separated by whitespace. */
		for (char *comment = value_text; *comment != '\0'; ++comment) {
			if ((*comment == '#' || *comment == ';') &&
				(comment == value_text || comment[-1] == ' ' || comment[-1] == '\t')) {
				*comment = '\0';
				__jz_trim_text(value_text);
				break;
			}
		}
		dot = strchr(scope, '.');
		key = scope;
		if (dot != NULL) {
			*dot = '\0';
			key = __jz_trim_text(dot + 1);
			scope = __jz_trim_text(scope);
			if (strcasecmp(scope, "all") != 0) {
				if (strncasecmp(scope, "chn", 3) != 0)
					channel = -1;
				else {
					channel = strtol(scope + 3, &end, 10);
					if (end == scope + 3 || *end != '\0' || channel < 0 || channel >= MAX_STREAM_CNT)
						channel = -1;
				}
			}
		}
		if (channel < 0 || key == NULL || key[0] == '\0') {
			++errors;
			IMP_LOG_ERR(TAG, "encoderparamset line %u has invalid scope/key\n", line_no);
			continue;
		}
		if (strcmp(key, "fps") == 0) {
			char *slash = strchr(value_text, '/');
			if (slash == NULL) {
				++errors;
				IMP_LOG_ERR(TAG, "encoderparamset line %u fps must be NUM/DEN\n", line_no);
				continue;
			}
			*slash = '\0';
			if (__jz_encoder_param_parse_value(__jz_trim_text(value_text), &value) < 0 ||
				value <= 0 || __jz_encoder_param_set(&sets[channel], "fps_num", value) < 0 ||
				__jz_encoder_param_parse_value(__jz_trim_text(slash + 1), &value) < 0 ||
				value <= 0 || __jz_encoder_param_set(&sets[channel], "fps_den", value) < 0) {
				++errors;
				IMP_LOG_ERR(TAG, "encoderparamset line %u has invalid fps\n", line_no);
			}
			continue;
		}
		if (strcmp(key, "rc_mode") == 0) {
			if (__jz_encoder_param_parse_rc_mode(value_text, &value) < 0) {
				++errors;
				IMP_LOG_ERR(TAG, "encoderparamset line %u has invalid rc_mode\n", line_no);
				continue;
			}
		} else if (__jz_encoder_param_parse_value(value_text, &value) < 0) {
			++errors;
			IMP_LOG_ERR(TAG, "encoderparamset line %u has invalid value\n", line_no);
			continue;
		}
		if (__jz_encoder_param_set(&sets[channel], key, value) < 0) {
			++errors;
			IMP_LOG_ERR(TAG, "encoderparamset line %u has too many fields\n", line_no);
		}
	}
	fclose(fp);
	if (error_lines != NULL)
		*error_lines = errors;
	return errors == 0 ? 0 : -1;
}

#define JZ_RC_SET(obj, name, member, cast_type) \
	if (!matched && strcmp(key, name) == 0) { (obj).member = (cast_type)value; matched = true; }

static bool __jz_encoder_apply_rc_field(IMPEncoderAttrRcMode *rc,
	const char *key, long long value, IMPPayloadType payload)
{
	bool matched = false;
	if (rc == NULL || key == NULL)
		return false;
	if (payload == PT_JPEG)
		return false;
	if (rc->rcMode == ENC_RC_MODE_FIXQP) {
		if (payload == PT_H264) {
			JZ_RC_SET(rc->attrH264FixQp, "iqp", IQp, uint32_t);
			JZ_RC_SET(rc->attrH264FixQp, "pqp", PQp, uint32_t);
			JZ_RC_SET(rc->attrH264FixQp, "bqp", BQp, uint32_t);
			JZ_RC_SET(rc->attrH264FixQp, "blk_qp_en", blkQpEn, bool);
		} else {
			JZ_RC_SET(rc->attrH265FixQp, "iqp", IQp, uint32_t);
			JZ_RC_SET(rc->attrH265FixQp, "pqp", PQp, uint32_t);
			JZ_RC_SET(rc->attrH265FixQp, "bqp", BQp, uint32_t);
			JZ_RC_SET(rc->attrH265FixQp, "blk_qp_en", blkQpEn, bool);
		}
		return matched;
	}
	if (rc->rcMode == ENC_RC_MODE_QVBR) {
		if (payload == PT_H264) {
			JZ_RC_SET(rc->attrH264QVbr, "max_qp", maxQp, uint8_t);
			JZ_RC_SET(rc->attrH264QVbr, "min_qp", minQp, uint8_t);
			JZ_RC_SET(rc->attrH264QVbr, "initial_qp", initialQp, uint8_t);
			JZ_RC_SET(rc->attrH264QVbr, "max_i_qp", maxIQp, uint8_t);
			JZ_RC_SET(rc->attrH264QVbr, "min_i_qp", minIQp, uint8_t);
			JZ_RC_SET(rc->attrH264QVbr, "max_reencode_times", maxReEncodeTimes, uint8_t);
			JZ_RC_SET(rc->attrH264QVbr, "target_bitrate", targetBitrate, uint32_t);
			JZ_RC_SET(rc->attrH264QVbr, "i_bias_lvl", iBiasLvl, int8_t);
			JZ_RC_SET(rc->attrH264QVbr, "static_time", staticTime, uint32_t);
			JZ_RC_SET(rc->attrH264QVbr, "max_i_picture_size", maxIPictureSize, uint32_t);
			JZ_RC_SET(rc->attrH264QVbr, "max_p_picture_size", maxPPictureSize, uint32_t);
			JZ_RC_SET(rc->attrH264QVbr, "maxbr_pct", maxbrPct, uint16_t);
			JZ_RC_SET(rc->attrH264QVbr, "max_psnr", maxPsnr, uint16_t);
			JZ_RC_SET(rc->attrH264QVbr, "min_psnr", minPsnr, uint16_t);
			JZ_RC_SET(rc->attrH264QVbr, "target_psnr", targetPsnr, uint16_t);
		} else {
			JZ_RC_SET(rc->attrH265QVbr, "max_qp", maxQp, uint8_t);
			JZ_RC_SET(rc->attrH265QVbr, "min_qp", minQp, uint8_t);
			JZ_RC_SET(rc->attrH265QVbr, "initial_qp", initialQp, uint8_t);
			JZ_RC_SET(rc->attrH265QVbr, "max_i_qp", maxIQp, uint8_t);
			JZ_RC_SET(rc->attrH265QVbr, "min_i_qp", minIQp, uint8_t);
			JZ_RC_SET(rc->attrH265QVbr, "max_reencode_times", maxReEncodeTimes, uint8_t);
			JZ_RC_SET(rc->attrH265QVbr, "target_bitrate", targetBitrate, uint32_t);
			JZ_RC_SET(rc->attrH265QVbr, "i_bias_lvl", iBiasLvl, int8_t);
			JZ_RC_SET(rc->attrH265QVbr, "static_time", staticTime, uint32_t);
			JZ_RC_SET(rc->attrH265QVbr, "max_i_picture_size", maxIPictureSize, uint32_t);
			JZ_RC_SET(rc->attrH265QVbr, "max_p_picture_size", maxPPictureSize, uint32_t);
			JZ_RC_SET(rc->attrH265QVbr, "maxbr_pct", maxbrPct, uint16_t);
			JZ_RC_SET(rc->attrH265QVbr, "max_psnr", maxPsnr, uint16_t);
			JZ_RC_SET(rc->attrH265QVbr, "min_psnr", minPsnr, uint16_t);
			JZ_RC_SET(rc->attrH265QVbr, "target_psnr", targetPsnr, uint16_t);
		}
		return matched;
	}
	#define JZ_RC_NONFIX(obj) \
		JZ_RC_SET(obj, "max_qp", maxQp, uint8_t) \
		JZ_RC_SET(obj, "min_qp", minQp, uint8_t) \
		JZ_RC_SET(obj, "blk_qp_en", blkQpEn, bool) \
		JZ_RC_SET(obj, "initial_qp", initialQp, uint8_t) \
		JZ_RC_SET(obj, "max_i_qp", maxIQp, uint8_t) \
		JZ_RC_SET(obj, "min_i_qp", minIQp, uint8_t) \
		JZ_RC_SET(obj, "i_bias_lvl", iBiasLvl, int8_t) \
		JZ_RC_SET(obj, "quality_level", qualityLvl, uint32_t) \
		JZ_RC_SET(obj, "max_i_prop", maxIprop, uint32_t) \
		JZ_RC_SET(obj, "min_i_prop", minIprop, uint32_t) \
		JZ_RC_SET(obj, "max_i_picture_size", maxIPictureSize, uint32_t) \
		JZ_RC_SET(obj, "max_p_picture_size", maxPPictureSize, uint32_t)
	#define JZ_RC_CBR(obj) \
		JZ_RC_NONFIX(obj) \
		JZ_RC_SET(obj, "bitrate", outBitRate, uint32_t) \
		JZ_RC_SET(obj, "ip_qp_delta", IPfrmQPDelta, uint16_t) \
		JZ_RC_SET(obj, "pp_qp_delta", PPfrmQPDelta, uint16_t) \
		JZ_RC_SET(obj, "static_time", staticTime, uint32_t) \
		JZ_RC_SET(obj, "fluc_level", flucLvl, uint8_t)
	#define JZ_RC_VBR(obj) \
		JZ_RC_NONFIX(obj) \
		JZ_RC_SET(obj, "max_bitrate", maxBitRate, uint32_t) \
		JZ_RC_SET(obj, "change_pos", changePos, uint32_t) \
		JZ_RC_SET(obj, "static_time", staticTime, uint32_t)
	if (payload == PT_H264) {
		switch (rc->rcMode) {
		case ENC_RC_MODE_CBR: JZ_RC_CBR(rc->attrH264Cbr); break;
		case ENC_RC_MODE_VBR: JZ_RC_VBR(rc->attrH264Vbr); break;
		case ENC_RC_MODE_SMART:
			JZ_RC_VBR(rc->attrH264Smart);
			JZ_RC_SET(rc->attrH264Smart, "min_still_rate", minStillRate, uint8_t);
			JZ_RC_SET(rc->attrH264Smart, "max_still_qp", maxStillQp, uint8_t);
			JZ_RC_SET(rc->attrH264Smart, "super_smart_en", superSmartEn, bool);
			JZ_RC_SET(rc->attrH264Smart, "sup_smt_still_level", supSmtStillLvl, uint8_t);
			JZ_RC_SET(rc->attrH264Smart, "sup_smt_still_rate_level", supSmtStillRateLvl, uint8_t);
			JZ_RC_SET(rc->attrH264Smart, "sup_smt_max_still_rate", maxSupSmtStillRate, uint8_t);
			break;
		case ENC_RC_MODE_CVBR:
			JZ_RC_NONFIX(rc->attrH264CVbr);
			JZ_RC_SET(rc->attrH264CVbr, "max_bitrate", maxBitRate, uint32_t);
			JZ_RC_SET(rc->attrH264CVbr, "change_pos", changePos, uint32_t);
			JZ_RC_SET(rc->attrH264CVbr, "long_max_bitrate", longMaxBitRate, uint32_t);
			JZ_RC_SET(rc->attrH264CVbr, "long_min_bitrate", longMinBitRate, uint32_t);
			JZ_RC_SET(rc->attrH264CVbr, "short_stat_time", shortStatTime, uint32_t);
			JZ_RC_SET(rc->attrH264CVbr, "long_stat_time", longStatTime, uint32_t);
			JZ_RC_SET(rc->attrH264CVbr, "extra_bitrate", extraBitRate, uint16_t);
			break;
		case ENC_RC_MODE_AVBR:
			JZ_RC_VBR(rc->attrH264AVbr);
			JZ_RC_SET(rc->attrH264AVbr, "min_still_rate", minStillRate, uint8_t);
			JZ_RC_SET(rc->attrH264AVbr, "max_still_qp", maxStillQp, uint8_t);
			break;
		default: break;
		}
	} else {
		switch (rc->rcMode) {
		case ENC_RC_MODE_CBR: JZ_RC_CBR(rc->attrH265Cbr); break;
		case ENC_RC_MODE_VBR: JZ_RC_VBR(rc->attrH265Vbr); break;
		case ENC_RC_MODE_SMART:
			JZ_RC_VBR(rc->attrH265Smart);
			JZ_RC_SET(rc->attrH265Smart, "min_still_rate", minStillRate, uint8_t);
			JZ_RC_SET(rc->attrH265Smart, "max_still_qp", maxStillQp, uint8_t);
			JZ_RC_SET(rc->attrH265Smart, "super_smart_en", superSmartEn, bool);
			JZ_RC_SET(rc->attrH265Smart, "sup_smt_still_level", supSmtStillLvl, uint8_t);
			JZ_RC_SET(rc->attrH265Smart, "sup_smt_still_rate_level", supSmtStillRateLvl, uint8_t);
			JZ_RC_SET(rc->attrH265Smart, "sup_smt_max_still_rate", maxSupSmtStillRate, uint8_t);
			break;
		case ENC_RC_MODE_CVBR:
			JZ_RC_NONFIX(rc->attrH265CVbr);
			JZ_RC_SET(rc->attrH265CVbr, "max_bitrate", maxBitRate, uint32_t);
			JZ_RC_SET(rc->attrH265CVbr, "change_pos", changePos, uint32_t);
			JZ_RC_SET(rc->attrH265CVbr, "long_max_bitrate", longMaxBitRate, uint32_t);
			JZ_RC_SET(rc->attrH265CVbr, "long_min_bitrate", longMinBitRate, uint32_t);
			JZ_RC_SET(rc->attrH265CVbr, "short_stat_time", shortStatTime, uint32_t);
			JZ_RC_SET(rc->attrH265CVbr, "long_stat_time", longStatTime, uint32_t);
			JZ_RC_SET(rc->attrH265CVbr, "extra_bitrate", extraBitRate, uint16_t);
			break;
		case ENC_RC_MODE_AVBR:
			JZ_RC_VBR(rc->attrH265AVbr);
			JZ_RC_SET(rc->attrH265AVbr, "min_still_rate", minStillRate, uint8_t);
			JZ_RC_SET(rc->attrH265AVbr, "max_still_qp", maxStillQp, uint8_t);
			break;
		default: break;
		}
	}
	#undef JZ_RC_VBR
	#undef JZ_RC_CBR
	#undef JZ_RC_NONFIX
	return matched;
}

#undef JZ_RC_SET

static bool __jz_encoder_param_is_rc_key(const char *key)
{
	static const char *const keys[] = {
		"rc_mode", "iqp", "pqp", "bqp", "blk_qp_en", "max_qp", "min_qp",
		"initial_qp", "max_i_qp", "min_i_qp", "i_bias_lvl", "quality_level",
		"max_i_prop", "min_i_prop", "max_i_picture_size", "max_p_picture_size",
		"bitrate", "ip_qp_delta", "pp_qp_delta", "static_time", "fluc_level",
		"max_bitrate", "change_pos", "min_still_rate", "max_still_qp",
		"super_smart_en", "sup_smt_still_level", "sup_smt_still_rate_level",
		"sup_smt_max_still_rate", "long_max_bitrate", "long_min_bitrate",
		"short_stat_time", "long_stat_time", "extra_bitrate", "max_reencode_times",
		"target_bitrate", "maxbr_pct", "max_psnr", "min_psnr", "target_psnr"
	};
	for (unsigned int i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i)
		if (strcmp(key, keys[i]) == 0)
			return true;
	return false;
}

static long long __jz_encoder_current_bitrate(const IMPEncoderAttrRcMode *rc,
	IMPPayloadType payload, bool maximum)
{
	if (rc == NULL)
		return 0;
	if (payload == PT_H264) {
		switch (rc->rcMode) {
		case ENC_RC_MODE_CBR: return rc->attrH264Cbr.outBitRate;
		case ENC_RC_MODE_VBR: return rc->attrH264Vbr.maxBitRate;
		case ENC_RC_MODE_SMART: return rc->attrH264Smart.maxBitRate;
		case ENC_RC_MODE_CVBR: return maximum ? rc->attrH264CVbr.maxBitRate : rc->attrH264CVbr.longMinBitRate;
		case ENC_RC_MODE_AVBR: return rc->attrH264AVbr.maxBitRate;
		case ENC_RC_MODE_QVBR: return rc->attrH264QVbr.targetBitrate;
		default: return 0;
		}
	}
	switch (rc->rcMode) {
	case ENC_RC_MODE_CBR: return rc->attrH265Cbr.outBitRate;
	case ENC_RC_MODE_VBR: return rc->attrH265Vbr.maxBitRate;
	case ENC_RC_MODE_SMART: return rc->attrH265Smart.maxBitRate;
	case ENC_RC_MODE_CVBR: return maximum ? rc->attrH265CVbr.maxBitRate : rc->attrH265CVbr.longMinBitRate;
	case ENC_RC_MODE_AVBR: return rc->attrH265AVbr.maxBitRate;
	case ENC_RC_MODE_QVBR: return rc->attrH265QVbr.targetBitrate;
	default: return 0;
	}
}

static int __jz_encoder_apply_param_channel(int channel,
	const JzEncoderParamSet *params)
{
	IMPEncoderCHNAttr attr;
	IMPEncoderAttrRcMode rc;
	IMPPayloadType payload;
	long long value;
	int errors = 0;
	bool rc_changed = false;

	if (!validStreamIndex(channel) || params == NULL || !g_encoder_channel_created[channel])
		return 0;
	memset(&attr, 0, sizeof(attr));
	if (IMP_Encoder_GetChnAttr(channel, &attr) < 0) {
		IMP_LOG_ERR(TAG, "encoderparamset chn%d GetChnAttr failed\n", channel);
		return 1;
	}
	payload = attr.encAttr.enType;
	rc = attr.rcAttr.attrRcMode;
	if (__jz_encoder_param_get(params, "rc_mode", &value)) {
		if (value < ENC_RC_MODE_FIXQP || value > ENC_RC_MODE_QVBR || payload == PT_JPEG) {
			IMP_LOG_ERR(TAG, "encoderparamset chn%d invalid rc_mode=%lld\n", channel, value);
			errors++;
		} else if (value != rc.rcMode) {
			IMPEncoderCHNAttr defaults;
			IMPEncoderProfile profile = payload == PT_H264 ?
				IMP_ENC_PROFILE_AVC_MAIN : IMP_ENC_PROFILE_HEVC_MAIN;
			long long bitrate = __jz_encoder_current_bitrate(&rc, payload, true);
			if (bitrate <= 0)
				bitrate = videoBitrate;
			if (IMP_Encoder_SetDefaultParam(&defaults, profile, (IMPEncoderRcMode)value,
					(uint16_t)attr.encAttr.picWidth, (uint16_t)attr.encAttr.picHeight,
					attr.rcAttr.outFrmRate.frmRateNum, attr.rcAttr.outFrmRate.frmRateDen,
					attr.rcAttr.maxGop, attr.encAttr.bufSize, 35, (uint32_t)bitrate) < 0) {
				IMP_LOG_ERR(TAG, "encoderparamset chn%d cannot build defaults for rc_mode=%lld\n",
					channel, value);
				errors++;
			} else {
				rc = defaults.rcAttr.attrRcMode;
				rc_changed = true;
			}
		}
	}
	for (unsigned int i = 0; i < params->count; ++i) {
		const char *key = params->field[i].key;
		value = params->field[i].value;
		if (strcmp(key, "rc_mode") == 0) {
			continue;
		} else if (__jz_encoder_param_is_rc_key(key)) {
			if (!__jz_encoder_apply_rc_field(&rc, key, value, payload)) {
				/* The generic bitrate API below accepts these aliases for RC
				 * modes whose full RC structure uses a different field name. */
				if (strcmp(key, "target_bitrate") != 0 && strcmp(key, "max_bitrate") != 0) {
					IMP_LOG_ERR(TAG, "encoderparamset chn%d unsupported RC field '%s' for mode %d\n",
						channel, key, rc.rcMode);
					errors++;
				}
			} else {
				rc_changed = true;
			}
		}
	}
	if (rc_changed && payload != PT_JPEG && IMP_Encoder_SetChnAttrRcMode(channel, &rc) < 0) {
		IMP_LOG_ERR(TAG, "encoderparamset chn%d SetChnAttrRcMode failed\n", channel);
		errors++;
	}

	/* The following setters are intentionally grouped by SDK API. Each call
	 * reads the current value first when the file supplies only one side of a
	 * pair, so omitted fields are never zeroed accidentally. */
	if (__jz_encoder_param_get(params, "fps_num", &value) ||
		__jz_encoder_param_get(params, "fps_den", NULL)) {
		IMPEncoderFrmRate fps;
		long long num = 0;
		long long den = 0;
		bool has_num = __jz_encoder_param_get(params, "fps_num", &num);
		bool has_den = __jz_encoder_param_get(params, "fps_den", &den);
		if (!has_num || !has_den) {
			if (IMP_Encoder_GetChnFrmRate(channel, &fps) < 0) {
				errors++;
				memset(&fps, 0, sizeof(fps));
			} else {
				if (!has_num) num = fps.frmRateNum;
				if (!has_den) den = fps.frmRateDen;
			}
		}
		fps.frmRateNum = (uint32_t)num;
		fps.frmRateDen = (uint32_t)den;
		if (fps.frmRateNum == 0 || fps.frmRateDen == 0 ||
			IMP_Encoder_SetChnFrmRate(channel, &fps) < 0) {
			IMP_LOG_ERR(TAG, "encoderparamset chn%d SetChnFrmRate failed\n", channel);
			errors++;
		}
	}

	if (__jz_encoder_param_get(params, "target_bitrate", &value) ||
		__jz_encoder_param_get(params, "max_bitrate", &value)) {
		long long target = __jz_encoder_current_bitrate(&rc, payload, false);
		long long maximum = __jz_encoder_current_bitrate(&rc, payload, true);
		if (!__jz_encoder_param_get(params, "target_bitrate", &target))
			target = maximum;
		if (!__jz_encoder_param_get(params, "max_bitrate", &maximum))
			maximum = target;
		if (target <= 0) target = maximum;
		if (maximum <= 0) maximum = target;
		if (IMP_Encoder_SetChnBitRate(channel, (int)target, (int)maximum) < 0) {
			IMP_LOG_ERR(TAG, "encoderparamset chn%d SetChnBitRate failed\n", channel);
			errors++;
		}
	}

	if (__jz_encoder_param_get(params, "min_qp", &value) &&
		__jz_encoder_param_get(params, "max_qp", &value)) {
		long long min_qp, max_qp;
		__jz_encoder_param_get(params, "min_qp", &min_qp);
		__jz_encoder_param_get(params, "max_qp", &max_qp);
		if (IMP_Encoder_SetChnQpBounds(channel, (int)min_qp, (int)max_qp) < 0)
			errors++;
	}
	if (__jz_encoder_param_get(params, "min_qp_i", &value) ||
		__jz_encoder_param_get(params, "max_qp_i", &value) ||
		__jz_encoder_param_get(params, "min_qp_p", &value) ||
		__jz_encoder_param_get(params, "max_qp_p", &value)) {
		long long min_i, max_i, min_p, max_p;
		if (!__jz_encoder_param_get(params, "min_qp_i", &min_i) ||
			!__jz_encoder_param_get(params, "max_qp_i", &max_i) ||
			!__jz_encoder_param_get(params, "min_qp_p", &min_p) ||
			!__jz_encoder_param_get(params, "max_qp_p", &max_p)) {
			IMP_LOG_ERR(TAG, "encoderparamset chn%d per-frame QP requires min/max for I and P\n",
				channel);
			errors++;
		} else if (IMP_Encoder_SetChnQpBoundsPerFrame(channel, (int)min_i, (int)max_i,
				(int)min_p, (int)max_p) < 0) {
			errors++;
		}
	}
	if (__jz_encoder_param_get(params, "max_i_picture_size", &value) ||
		__jz_encoder_param_get(params, "max_p_picture_size", &value)) {
		long long max_i = 0, max_p = 0;
		__jz_encoder_param_get(params, "max_i_picture_size", &max_i);
		__jz_encoder_param_get(params, "max_p_picture_size", &max_p);
		if (max_i == 0) max_i = max_p;
		if (max_p == 0) max_p = max_i;
		if (max_i == 0 || IMP_Encoder_SetChnMaxPictureSize(channel, (uint32_t)max_i,
				(uint32_t)max_p) < 0)
			errors++;
	}
	if (__jz_encoder_param_get(params, "gop", &value)) {
		IMPEncoderGOPSizeCfg gop;
		gop.gopsize = (int)value;
		if (IMP_Encoder_SetGOPSize(channel, &gop) < 0)
			errors++;
	}
	if (__jz_encoder_param_get(params, "crop_enable", &value) ||
		__jz_encoder_param_get(params, "crop_x", &value) ||
		__jz_encoder_param_get(params, "crop_y", &value) ||
		__jz_encoder_param_get(params, "crop_w", &value) ||
		__jz_encoder_param_get(params, "crop_h", &value)) {
		IMPEncoderCropCfg crop;
		memset(&crop, 0, sizeof(crop));
		if (IMP_Encoder_GetChnCrop(channel, &crop) < 0)
			errors++;
		if (__jz_encoder_param_get(params, "crop_enable", &value)) crop.enable = value != 0;
		if (__jz_encoder_param_get(params, "crop_x", &value)) crop.x = (uint32_t)value;
		if (__jz_encoder_param_get(params, "crop_y", &value)) crop.y = (uint32_t)value;
		if (__jz_encoder_param_get(params, "crop_w", &value)) crop.w = (uint32_t)value;
		if (__jz_encoder_param_get(params, "crop_h", &value)) crop.h = (uint32_t)value;
		if (payload == PT_JPEG || IMP_Encoder_SetChnCrop(channel, &crop) < 0)
			errors++;
	}
	if (__jz_encoder_param_get(params, "frm_used_enable", &value) ||
		__jz_encoder_param_get(params, "frm_used_mode", &value) ||
		__jz_encoder_param_get(params, "frm_used_times", &value)) {
		IMPEncoderAttrFrmUsed used;
		memset(&used, 0, sizeof(used));
		(void)IMP_Encoder_GetChnFrmUsedMode(channel, &used);
		if (__jz_encoder_param_get(params, "frm_used_enable", &value)) used.enable = value != 0;
		if (__jz_encoder_param_get(params, "frm_used_mode", &value)) used.frmUsedMode = (EncFrmUsedMode)value;
		if (__jz_encoder_param_get(params, "frm_used_times", &value)) used.frmUsedTimes = (uint32_t)value;
		if (IMP_Encoder_SetChnFrmUsedMode(channel, &used) < 0)
			errors++;
	}
	if (__jz_encoder_param_get(params, "hskip_type", &value) ||
		__jz_encoder_param_get(params, "hskip_m", &value) ||
		__jz_encoder_param_get(params, "hskip_n", &value) ||
		__jz_encoder_param_get(params, "hskip_scene_cnt", &value) ||
		__jz_encoder_param_get(params, "hskip_scenecut", &value) ||
		__jz_encoder_param_get(params, "hskip_black_enhance", &value)) {
		IMPEncoderAttrHSkip skip;
		memset(&skip, 0, sizeof(skip));
		(void)IMP_Encoder_GetChnHSkip(channel, &skip);
		if (__jz_encoder_param_get(params, "hskip_type", &value)) skip.skipType = (IMPSkipType)value;
		if (__jz_encoder_param_get(params, "hskip_m", &value)) skip.m = (int)value;
		if (__jz_encoder_param_get(params, "hskip_n", &value)) skip.n = (int)value;
		if (__jz_encoder_param_get(params, "hskip_scene_cnt", &value)) skip.maxSameSceneCnt = (int)value;
		if (__jz_encoder_param_get(params, "hskip_scenecut", &value)) skip.bEnableScenecut = (int)value;
		if (__jz_encoder_param_get(params, "hskip_black_enhance", &value)) skip.bBlackEnhance = (int)value;
		if (IMP_Encoder_SetChnHSkip(channel, &skip) < 0)
			errors++;
	}

	if (__jz_encoder_param_get(params, "super_mode", &value) ||
		__jz_encoder_param_get(params, "super_i_bits", &value) ||
		__jz_encoder_param_get(params, "super_p_bits", &value) ||
		__jz_encoder_param_get(params, "super_b_bits", &value) ||
		__jz_encoder_param_get(params, "super_priority", &value) ||
		__jz_encoder_param_get(params, "super_max_reencode", &value)) {
		IMPEncoderSuperFrmCfg cfg;
		memset(&cfg, 0, sizeof(cfg));
		(void)IMP_Encoder_GetSuperFrameCfg(channel, &cfg);
		if (__jz_encoder_param_get(params, "super_mode", &value)) cfg.superFrmMode = (IMPEncoderSuperFrmMode)value;
		if (__jz_encoder_param_get(params, "super_i_bits", &value)) cfg.superIFrmBitsThr = (uint32_t)value;
		if (__jz_encoder_param_get(params, "super_p_bits", &value)) cfg.superPFrmBitsThr = (uint32_t)value;
		if (__jz_encoder_param_get(params, "super_b_bits", &value)) cfg.superBFrmBitsThr = (uint32_t)value;
		if (__jz_encoder_param_get(params, "super_priority", &value)) cfg.rcPriority = (IMPEncoderRcPriority)value;
		if (__jz_encoder_param_get(params, "super_max_reencode", &value)) cfg.maxReEncodeTimes = (uint8_t)value;
		if (IMP_Encoder_SetSuperFrameCfg(channel, &cfg) < 0)
			errors++;
	}
	if (payload == PT_H264 &&
		(__jz_encoder_param_get(params, "chroma_qp_offset", &value))) {
		IMPEncoderH264TransCfg cfg;
		memset(&cfg, 0, sizeof(cfg));
		(void)IMP_Encoder_GetH264TransCfg(channel, &cfg);
		cfg.chroma_qp_index_offset = (int)value;
		if (IMP_Encoder_SetH264TransCfg(channel, &cfg) < 0) errors++;
	} else if (payload == PT_H265 &&
		(__jz_encoder_param_get(params, "chroma_cr_qp_offset", &value) ||
		 __jz_encoder_param_get(params, "chroma_cb_qp_offset", &value))) {
		IMPEncoderH265TransCfg cfg;
		memset(&cfg, 0, sizeof(cfg));
		(void)IMP_Encoder_GetH265TransCfg(channel, &cfg);
		if (__jz_encoder_param_get(params, "chroma_cr_qp_offset", &value)) cfg.chroma_cr_qp_offset = (int)value;
		if (__jz_encoder_param_get(params, "chroma_cb_qp_offset", &value)) cfg.chroma_cb_qp_offset = (int)value;
		if (IMP_Encoder_SetH265TransCfg(channel, &cfg) < 0) errors++;
	}
	if (__jz_encoder_param_get(params, "qpg_mode", &value)) {
		IMPEncoderQpgMode mode = (IMPEncoderQpgMode)value;
		if (IMP_Encoder_SetQpgMode(channel, &mode) < 0) errors++;
	}
	if (__jz_encoder_param_get(params, "srd_enable", &value) ||
		__jz_encoder_param_get(params, "srd_level", &value)) {
		IMPEncoderSrdCfg cfg;
		memset(&cfg, 0, sizeof(cfg));
		(void)IMP_Encoder_GetSrdCfg(channel, &cfg);
		if (__jz_encoder_param_get(params, "srd_enable", &value)) cfg.enable = value != 0;
		if (__jz_encoder_param_get(params, "srd_level", &value)) cfg.level = (uint8_t)value;
		if (IMP_Encoder_SetSrdCfg(channel, &cfg) < 0) errors++;
	}
	if (__jz_encoder_param_get(params, "gdr_enable", &value) ||
		__jz_encoder_param_get(params, "gdr_cycle", &value) ||
		__jz_encoder_param_get(params, "gdr_frames", &value)) {
		IMPEncoderGDRCfg cfg;
		memset(&cfg, 0, sizeof(cfg));
		(void)IMP_Encoder_GetGDRCfg(channel, &cfg);
		if (__jz_encoder_param_get(params, "gdr_enable", &value)) cfg.enable = value != 0;
		if (__jz_encoder_param_get(params, "gdr_cycle", &value)) cfg.gdrCycle = (int)value;
		if (__jz_encoder_param_get(params, "gdr_frames", &value)) cfg.gdrFrames = (int)value;
		if (IMP_Encoder_SetGDRCfg(channel, &cfg) < 0) errors++;
	}
	if (__jz_encoder_param_get(params, "pskip_enable", &value) ||
		__jz_encoder_param_get(params, "pskip_max_frames", &value) ||
		__jz_encoder_param_get(params, "pskip_thr", &value)) {
		IMPEncoderPskipCfg cfg;
		memset(&cfg, 0, sizeof(cfg));
		(void)IMP_Encoder_GetPskipCfg(channel, &cfg);
		if (__jz_encoder_param_get(params, "pskip_enable", &value)) cfg.enable = value != 0;
		if (__jz_encoder_param_get(params, "pskip_max_frames", &value)) cfg.pskipMaxFrames = (int)value;
		if (__jz_encoder_param_get(params, "pskip_thr", &value)) cfg.pskipThr = (int)value;
		if (IMP_Encoder_SetPskipCfg(channel, &cfg) < 0) errors++;
	}
	if (__jz_encoder_param_get(params, "motion_enable", &value) ||
		__jz_encoder_param_get(params, "motion_level", &value)) {
		IMPEncoderMotionQuality cfg;
		memset(&cfg, 0, sizeof(cfg));
		(void)IMP_Encoder_GetMotionQuality(channel, &cfg);
		if (__jz_encoder_param_get(params, "motion_enable", &value)) cfg.enable = value != 0;
		if (__jz_encoder_param_get(params, "motion_level", &value)) cfg.level = (int)value;
		if (IMP_Encoder_SetMotionQuality(channel, &cfg) < 0) errors++;
	}
	if (__jz_encoder_param_get(params, "auto_vui", &value) &&
		IMP_Encoder_SetAutoVui(channel, value != 0) < 0)
		errors++;
	if (__jz_encoder_param_get(params, "jpeg_qp", &value) &&
		IMP_Encoder_SetJpegQp(channel, (int)value) < 0)
		errors++;

	for (unsigned int i = 0; i < params->count; ++i) {
		const char *key = params->field[i].key;
		if (__jz_encoder_param_is_rc_key(key) ||
			strcmp(key, "fps_num") == 0 || strcmp(key, "fps_den") == 0 ||
			strcmp(key, "fps") == 0 || strcmp(key, "target_bitrate") == 0 ||
			strcmp(key, "max_bitrate") == 0 || strcmp(key, "min_qp_i") == 0 ||
			strcmp(key, "max_qp_i") == 0 || strcmp(key, "min_qp_p") == 0 ||
			strcmp(key, "max_qp_p") == 0 || strcmp(key, "gop") == 0 ||
			strncmp(key, "super_", 6) == 0 || strncmp(key, "chroma_", 7) == 0 ||
			strncmp(key, "srd_", 4) == 0 || strncmp(key, "gdr_", 4) == 0 ||
			strncmp(key, "pskip_", 6) == 0 || strncmp(key, "motion_", 7) == 0 ||
			strcmp(key, "qpg_mode") == 0 || strcmp(key, "auto_vui") == 0 ||
			strcmp(key, "jpeg_qp") == 0 || strncmp(key, "crop_", 5) == 0 ||
			strncmp(key, "frm_used_", 9) == 0 || strncmp(key, "hskip_", 6) == 0)
			continue;
		IMP_LOG_WARN(TAG, "encoderparamset chn%d ignores creation-only/unknown field '%s'\n",
			channel, key);
	}
	return errors;
}

static int __jz_encoder_apply_param_file(const char *path,
	int *active_channels, int *failed_channels, unsigned int *parse_errors)
{
	JzEncoderParamSet sets[MAX_STREAM_CNT + 1];
	int active = 0;
	int failed = 0;
	unsigned int errors = 0;
	memset(sets, 0, sizeof(sets));
	if (__jz_encoder_param_parse_file(path, sets, &errors) < 0 && errors > 0)
		IMP_LOG_WARN(TAG, "encoderparamset parsed with %u invalid line(s)\n", errors);
	for (int channel = 0; channel < MAX_STREAM_CNT; ++channel) {
		JzEncoderParamSet merged;
		if (!g_encoder_channel_created[channel])
			continue;
		memset(&merged, 0, sizeof(merged));
		for (unsigned int i = 0; i < sets[JZ_ENCODER_PARAM_ALL].count; ++i)
			(void)__jz_encoder_param_set(&merged, sets[JZ_ENCODER_PARAM_ALL].field[i].key,
				sets[JZ_ENCODER_PARAM_ALL].field[i].value);
		for (unsigned int i = 0; i < sets[channel].count; ++i)
			(void)__jz_encoder_param_set(&merged, sets[channel].field[i].key,
				sets[channel].field[i].value);
		if (merged.count == 0)
			continue;
		++active;
		if (__jz_encoder_apply_param_channel(channel, &merged) != 0)
			++failed;
	}
	if (active_channels != NULL) *active_channels = active;
	if (failed_channels != NULL) *failed_channels = failed;
	if (parse_errors != NULL) *parse_errors = errors;
	return (active > 0 && failed == 0 && errors == 0) ? 0 : -1;
}
#endif

#ifdef CARRIER_ENABLE_FRAME_INJECT_YUV
static bool parse_inject_count_command(const char *cmd, unsigned int *count)
{
	char *end = NULL;
	unsigned long value;
	const char *prefix = "injectcnt:";
	const char *start;

	if (cmd == NULL || count == NULL || strncmp(cmd, prefix, strlen(prefix)) != 0)
		return false;
	start = cmd + strlen(prefix);
	value = strtoul(start, &end, 10);
	if (end == start || *end != '\0' || value == 0 || value > 100000UL)
		return false;
	*count = (unsigned int)value;
	return true;
}
#endif

#ifdef CARRIER_ENABLE_CLI
enum CliOsdChannelOperation {
	CLI_OSD_SHOW_TIMESTAMP = 0,
	CLI_OSD_HIDE_TIMESTAMP,
	CLI_OSD_SHOW_FPS,
	CLI_OSD_HIDE_FPS,
	CLI_OSD_SHOW_BITRATE,
	CLI_OSD_HIDE_BITRATE,
};

/* Return 1 when an OSD channel command prefix matched, even if its channel
 * suffix is malformed. This lets the CLI report a useful validation error. */
static int parse_osd_channel_command(const char *cmd, int *operation, int *stream)
{
	static const char *prefixes[] = {
		"showtimestamp:", "notimestamp:", "showfps:",
		"nofps:", "showbitrate:", "nobitrate:"
	};
	char *end = NULL;
	long value;
	int i;

	if (cmd == NULL || operation == NULL || stream == NULL)
		return 0;
	for (i = 0; i < (int)(sizeof(prefixes) / sizeof(prefixes[0])); ++i) {
		size_t prefix_len = strlen(prefixes[i]);
		const char *suffix;
		if (strncmp(cmd, prefixes[i], prefix_len) != 0)
			continue;
		*operation = i;
		*stream = -1;
		suffix = cmd + prefix_len;
		value = strtol(suffix, &end, 10);
		if (suffix != end && *end == '\0' && value >= 0 && value < MAX_STREAM_CNT)
			*stream = (int)value;
		return 1;
	}
	return 0;
}

template <typename StateType>
static bool any_active_osd_channel_state(const StateType *states)
{
	int stream;
	for (stream = 0; stream < MAX_STREAM_CNT; ++stream) {
		if (__jz_ipu_osd_channel_enabled(stream) && states[stream])
			return true;
	}
	return false;
}

static void set_osd_channel_state(int operation, int stream, bool enabled)
{
	pthread_mutex_lock(&g_osd_state_mutex);
	switch (operation) {
	case CLI_OSD_SHOW_TIMESTAMP:
	case CLI_OSD_HIDE_TIMESTAMP:
		VideoInput::fontIsOn[stream] = enabled;
		gTimeStampEn = any_active_osd_channel_state(VideoInput::fontIsOn);
		break;
	case CLI_OSD_SHOW_FPS:
	case CLI_OSD_HIDE_FPS:
		FPSShowIsOn[stream] = enabled;
		gConsoleFpsEnabled[stream] = enabled;
		/* FPS and bitrate share one encoder statistics accumulator. Keep it
		 * active regardless of OSD/console visibility so the latest values are
		 * immediately available when either output is enabled. */
		VideoInput::fpsIsOn[stream] = enabled || BitrateShowIsOn[stream];
		gFPSShowEn = any_active_osd_channel_state(FPSShowIsOn);
		break;
	case CLI_OSD_SHOW_BITRATE:
	case CLI_OSD_HIDE_BITRATE:
		BitrateShowIsOn[stream] = enabled;
		gConsoleBitrateEnabled[stream] = enabled;
		VideoInput::fpsIsOn[stream] = enabled || FPSShowIsOn[stream];
		gBitrateShowEn = any_active_osd_channel_state(BitrateShowIsOn);
		break;
	default:
		break;
	}
	pthread_mutex_unlock(&g_osd_state_mutex);
}
#endif

void *VideoInput::cmdListenThread(void *p)
{
	UsageEnvironment *env = (UsageEnvironment *)p;
	char cmd[64];
	int index = 0;
	unsigned int count = 0;

	while (iscmd) {
		printf("> ");
		if (fgets(cmd, 64, stdin) == NULL) {
			iscmd = 0;
			break;
		}
		cmd[strcspn(cmd, "\r\n")] = '\0';
		if (cmd[0] == '\0')
			continue;

		if (strcmp("help", cmd) == 0) {
			*env << "Usage: enter one command and press Enter\n\n";
			*env << "OSD (global, all active channels):\n";
			*env << "  showtimestamp       Enable timestamp OSD; example: showtimestamp\n";
			*env << "  notimestamp         Disable timestamp OSD; example: notimestamp\n";
			*env << "  showfps             Enable FPS OSD and serial FPS output; example: showfps\n";
			*env << "  nofps               Disable FPS OSD and serial FPS output; example: nofps\n";
			*env << "  showbitrate         Enable bitrate OSD and serial output; example: showbitrate\n";
			*env << "  nobitrate           Disable bitrate OSD and serial output; example: nobitrate\n\n";
			*env << "OSD (single channel, chn 0..11 and channel must be active):\n";
			*env << "  showtimestamp:<chn> Enable timestamp; example: showtimestamp:0\n";
			*env << "  notimestamp:<chn>  Disable timestamp; example: notimestamp:0\n";
			*env << "  showfps:<chn>      Enable FPS OSD and serial output; example: showfps:1\n";
			*env << "  nofps:<chn>        Disable FPS OSD and serial FPS output; example: nofps:1\n";
			*env << "  showbitrate:<chn>  Enable bitrate OSD and serial output; example: showbitrate:1\n";
			*env << "  nobitrate:<chn>    Disable bitrate OSD and serial output; example: nobitrate:1\n\n";
			*env << "Runtime control:\n";
			*env << "  setfps0/1/2/3:<num>x<den>  Set Sensor0..3 FPS; example: setfps0:30x1\n";
			*env << "  snap                 Capture one CHN0 JPEG (requires CARRIER_ENABLE_JPEG); example: snap\n";
			*env << "  encoderparamset      Apply /tmp/encoderparam.conf to active encoders; example: encoderparamset\n";
			*env << "                       File keys: all.<key>=value or chn0.<key>=value; chn overrides all\n";
		#ifdef CARRIER_ENABLE_FRAME_INJECT_YUV
			*env << "  Inject channel: CHN" << JZ_INJECT_SOURCE_CHANNEL << " (selected at build time)\n";
			*env << "  injectsave:on|off    Save N NV12 + 5*N encoded frames in one stream file; example: injectsave:on\n";
			*env << "  injectpath:<dir>     Set Inject capture directory; example: injectpath:/mnt\n";
			*env << "  injectcnt:<n>        Set NV12 count N (encoded count is 5*N); example: injectcnt:2\n";
			*env << "  injectstatus         Show NV12/encoded capture status; example: injectstatus\n";
		#endif
			*env << "  help                 Show this help; example: help\n";
			*env << "  exit                 Exit carrier-server; example: exit\n";
			} else if (strcmp("showtimestamp", cmd) == 0) {
				pthread_mutex_lock(&g_osd_state_mutex);
				gTimeStampEn = true;
				for (index = 0; index < MAX_STREAM_CNT; ++index)
					fontIsOn[index] = true;
				pthread_mutex_unlock(&g_osd_state_mutex);
			*env << "all timestamp OSD enabled\n";
			} else if (strcmp("notimestamp", cmd) == 0) {
				pthread_mutex_lock(&g_osd_state_mutex);
				gTimeStampEn = false;
			for (index = 0; index < MAX_STREAM_CNT; ++index)
					fontIsOn[index] = false;
				pthread_mutex_unlock(&g_osd_state_mutex);
			*env << "all timestamp OSD disabled\n";
			} else if (strcmp("showfps", cmd) == 0) {
			pthread_mutex_lock(&g_osd_state_mutex);
		gFPSShowEn = true;
			for (index = 0; index < MAX_STREAM_CNT; ++index) {
				FPSShowIsOn[index] = true;
				gConsoleFpsEnabled[index] = true;
				VideoInput::fpsIsOn[index] = true;
				}
				pthread_mutex_unlock(&g_osd_state_mutex);
			*env << "all FPS OSD and serial FPS output enabled\n";
			} else if (strcmp("nofps", cmd) == 0) {
				pthread_mutex_lock(&g_osd_state_mutex);
			gFPSShowEn = false;
			for (index = 0; index < MAX_STREAM_CNT; ++index) {
				FPSShowIsOn[index] = false;
				gConsoleFpsEnabled[index] = false;
				VideoInput::fpsIsOn[index] = BitrateShowIsOn[index];
				}
				pthread_mutex_unlock(&g_osd_state_mutex);
			*env << "all FPS OSD and serial FPS output disabled\n";
			} else if (strcmp("showbitrate", cmd) == 0) {
				pthread_mutex_lock(&g_osd_state_mutex);
			gBitrateShowEn = true;
				for (index = 0; index < MAX_STREAM_CNT; ++index) {
					BitrateShowIsOn[index] = true;
					gConsoleBitrateEnabled[index] = true;
					VideoInput::fpsIsOn[index] = true;
				}
				pthread_mutex_unlock(&g_osd_state_mutex);
			*env << "all bitrate OSD and serial output enabled\n";
			} else if (strcmp("nobitrate", cmd) == 0) {
				pthread_mutex_lock(&g_osd_state_mutex);
			gBitrateShowEn = false;
				for (index = 0; index < MAX_STREAM_CNT; ++index)
				{
					BitrateShowIsOn[index] = false;
					gConsoleBitrateEnabled[index] = false;
					VideoInput::fpsIsOn[index] = FPSShowIsOn[index];
				}
				pthread_mutex_unlock(&g_osd_state_mutex);
			*env << "all bitrate OSD and serial output disabled\n";
		} else {
			int osd_operation = -1;
			int osd_stream = -1;
			int osd_command = parse_osd_channel_command(cmd, &osd_operation, &osd_stream);
			if (osd_command) {
				if (osd_stream < 0 || !__jz_ipu_osd_channel_enabled(osd_stream)) {
					*env << "Invalid OSD channel; use an enabled channel in range 0-11\n";
				} else {
					const bool enabled = (osd_operation == CLI_OSD_SHOW_TIMESTAMP ||
						osd_operation == CLI_OSD_SHOW_FPS ||
						osd_operation == CLI_OSD_SHOW_BITRATE);
					set_osd_channel_state(osd_operation, osd_stream, enabled);
					if (osd_operation == CLI_OSD_SHOW_TIMESTAMP || osd_operation == CLI_OSD_HIDE_TIMESTAMP)
						*env << "channel " << osd_stream << " timestamp OSD " << (enabled ? "enabled" : "disabled") << "\n";
					else if (osd_operation == CLI_OSD_SHOW_FPS || osd_operation == CLI_OSD_HIDE_FPS)
						*env << "channel " << osd_stream << " FPS OSD and serial output " << (enabled ? "enabled" : "disabled") << "\n";
					else
						*env << "channel " << osd_stream << " bitrate OSD and serial output " << (enabled ? "enabled" : "disabled") << "\n";
				}
			}
			else if (strcmp("encoderparamset", cmd) == 0) {
				int active_channels = 0;
				int failed_channels = 0;
				unsigned int parse_errors = 0;
				int apply_ret = __jz_encoder_apply_param_file("/tmp/encoderparam.conf",
					&active_channels, &failed_channels, &parse_errors);
				*env << "encoderparamset: active=" << active_channels
					<< ", failed=" << failed_channels << ", parse_errors=" << parse_errors
					<< (apply_ret == 0 ? ", result=ok\n" : ", result=failed\n");
			}
		#ifdef CARRIER_ENABLE_FRAME_INJECT_YUV
			else if (strcmp("injectsave:on", cmd) == 0 || strcmp("injectsave:off", cmd) == 0) {
			pthread_mutex_lock(&g_inject_config_mutex);
			g_inject_save_enabled = strcmp("injectsave:on", cmd) == 0;
			/* Every toggle starts a distinct capture generation.  This prevents
			 * an in-flight writer from changing counters after the CLI starts or
				 * stops a new capture session. */
				g_inject_save_generation++;
				__jz_inject_reset_capture_locked();
			pthread_mutex_unlock(&g_inject_config_mutex);
			if (g_inject_save_enabled)
				(void)IMP_Encoder_RequestIDR(JZ_INJECT_SOURCE_CHANNEL);
			*env << (g_inject_save_enabled ?
				"Inject capture enabled (N NV12 + one 5*N-frame encoded stream file)\n" :
				"Inject capture disabled\n");
		} else if (strncmp("injectpath:", cmd, strlen("injectpath:")) == 0) {
			const char *path = cmd + strlen("injectpath:");
			if (*path == '\0' || strlen(path) >= sizeof(g_inject_save_dir)) {
				*env << "Invalid inject path\n";
				continue;
			}
			pthread_mutex_lock(&g_inject_config_mutex);
			strncpy(g_inject_save_dir, path, sizeof(g_inject_save_dir) - 1);
			g_inject_save_dir[sizeof(g_inject_save_dir) - 1] = '\0';
			g_inject_save_generation++;
			__jz_inject_reset_capture_locked();
			pthread_mutex_unlock(&g_inject_config_mutex);
			*env << "Inject capture directory set to " << path << "\n";
		} else if (parse_inject_count_command(cmd, &count)) {
			pthread_mutex_lock(&g_inject_config_mutex);
			g_inject_save_count = count;
			g_inject_save_generation++;
			__jz_inject_reset_capture_locked();
			pthread_mutex_unlock(&g_inject_config_mutex);
			*env << "Inject capture set to " << count << " NV12 and "
				<< count * 5U << " encoded frames in one stream file\n";
		} else if (strcmp("injectstatus", cmd) == 0) {
			bool enabled;
			unsigned int saved_count;
			unsigned int encoded_saved_count;
			int64_t start_timestamp;
			char path[PATH_MAX];
			char stream_path[PATH_MAX];
			char start_timestamp_text[32];
			pthread_mutex_lock(&g_inject_config_mutex);
			enabled = g_inject_save_enabled;
			count = g_inject_save_count;
			saved_count = g_inject_saved_count;
			encoded_saved_count = g_inject_encoded_saved_count;
			start_timestamp = g_inject_capture_start_timestamp;
			strncpy(path, g_inject_save_dir, sizeof(path) - 1);
			path[sizeof(path) - 1] = '\0';
			strncpy(stream_path, g_inject_encoded_save_path, sizeof(stream_path) - 1);
			stream_path[sizeof(stream_path) - 1] = '\0';
			pthread_mutex_unlock(&g_inject_config_mutex);
			snprintf(start_timestamp_text, sizeof(start_timestamp_text), "%lld",
				(long long)start_timestamp);
			*env << "Inject CHN" << JZ_INJECT_SOURCE_CHANNEL
				<< " capture=" << (enabled ? "on" : "off") << ", dir=" << path
				<< ", NV12=" << saved_count << "/" << count
				<< ", encoded=" << encoded_saved_count << "/" << count * 5U
				<< ", stream_file=" << (stream_path[0] ? stream_path : "pending")
				<< ", start_timestamp=" << start_timestamp_text << "\n";
		}
		#endif
			else if (strcmp("snap", cmd) == 0) {
				if (takePicture() < 0)
					*env << "JPEG snapshot failed or is disabled\n";
			} else {
				int sensor = -1;
				IMPISPSensorFps fps;
				if (parse_setfps_command(cmd, &sensor, &fps)) {
					IMPVI_NUM vi = (IMPVI_NUM)sensor;
					if (sensor >= gconf_sensor_num) {
						*env << "Invalid sensor index " << sensor << " for sensornum="
							<< gconf_sensor_num << "\n";
					} else if (IMP_ISP_Tuning_SetSensorFPS(vi, &fps) < 0) {
						*env << "Set sensor FPS failed\n";
					} else {
						*env << "Sensor" << sensor << " FPS set to " << fps.num << "x" << fps.den << "\n";
					}
				} else if (strncmp(cmd, "setfps", 6) == 0) {
					*env << "Invalid FPS format; use setfps0/1/2/3:<num>x<den>\n";
				} else if (strcmp("exit", cmd) == 0) {
					/* The command thread cannot join itself. Mark it stopped before
					 * entering the common teardown path. */
					iscmd = 0;
					cmd_thread_started = 0;
					gconf_cli = false;
					IMP_LOG_INFO(TAG, "%s(%d): CLI exit command received: imp_deinit then exit(0)\n",
						__func__, __LINE__);
					(void)imp_deinit();
					exit(0);
				} else {
					*env << "Unknown command " << cmd << ", enter 'help' to see usage\n";
				}
			}
	}
	}

	return NULL;
}
#endif

	/*
	- g_autoir_enable==1 且 sensor 阈值有效：自动日夜切换。
	- g_autoir_enable==0 或 sensor 禁用：线程空转，不干预 ISP 模式。
	- 循环周期是 usleep(40000)，约 40ms 一次。
	*/
void *VideoInput::ispAutoTuningThread(void *p)
{
	IMPISPRunningMode pmode;
	IMPISPAeOnlyReadAttr aeinfo;
	unsigned int rg_threshold = 0, bg_threshold = 0;
	unsigned int diff_rg = 0, diff_bg = 0;
	int night_cnt = 0, day_cnt = 0, ae_stage = 0;
	// 查表获取当前 sensor 阈值
	const autoir_threshold_t *thr = autoir_lookup(gconf_Sensor_Name);
	int disabled = (thr == NULL || thr->night_bv == -1);

	IMP_ISP_Tuning_GetISPRunningMode(IMPVI_MAIN, &pmode);
	if (pmode == IMPISP_RUNNING_MODE_DAY) {
		autoir_set_ircut(0);
	} else if (pmode == IMPISP_RUNNING_MODE_NIGHT) {
		autoir_set_ircut(1);
	}

	while (isispautotuning) {
		if (g_autoir_enable && !disabled) {
			// -------- 自动切换逻辑 --------
			if (IMP_ISP_Tuning_GetAeOnlyReadAttr(IMPVI_MAIN, &aeinfo) == 0) {
				autoir_bv = aeinfo.bv;
			}

			if (pmode == IMPISP_RUNNING_MODE_DAY) {
				if (autoir_bv < (unsigned int)thr->night_bv) {
					if (++night_cnt > AUTOIR_COUNT_LIMIT) {
						pmode = IMPISP_RUNNING_MODE_NIGHT;
						IMP_ISP_Tuning_SetISPRunningMode(IMPVI_MAIN, &pmode);
						autoir_set_ircut(1);
						usleep(1000000);
						do {
							usleep(100000);
							ae_stage = autoir_get_ae_stable_stage();
						} while (isispautotuning && ae_stage < 2);
						autoir_get_awb_statistics();
						rg_threshold = autoir_glo_rg;
						bg_threshold = autoir_glo_bg;
						night_cnt = 0;
					}
				} else {
					night_cnt = 0;
				}
			}

			if (pmode == IMPISP_RUNNING_MODE_NIGHT) {
				autoir_get_awb_statistics();
				diff_rg = (autoir_glo_rg > rg_threshold) ? (autoir_glo_rg - rg_threshold) : (rg_threshold - autoir_glo_rg);
				diff_bg = (autoir_glo_bg > bg_threshold) ? (autoir_glo_bg - bg_threshold) : (bg_threshold - autoir_glo_bg);
				if ((autoir_bv > (unsigned int)thr->day_bv && autoir_sat > (unsigned int)thr->sat &&
				     (diff_rg + diff_bg > (unsigned int)thr->rgb_diff || diff_bg > (unsigned int)thr->bg_diff)) ||
				    (autoir_sat > (unsigned int)(thr->sat + 14) &&
				     autoir_bv > (unsigned int)(thr->day_bv + 102400))) {
					if (++day_cnt > AUTOIR_COUNT_LIMIT) {
						autoir_set_ircut(0);
						pmode = IMPISP_RUNNING_MODE_DAY;
						IMP_ISP_Tuning_SetISPRunningMode(IMPVI_MAIN, &pmode);
						day_cnt = 0;
					}
				} else {
					day_cnt = 0;
				}
			}
		}
		// g_autoir_enable==0 或 disabled → 空转，不干预 ISP

		usleep(40000);
	}

	return NULL;
}
bool VideoInput::initialize(UsageEnvironment& env) {
	int ret;
	isivs =1;
	ischangeRcModeThread1 =1;
	#ifdef CARRIER_ENABLE_CLI
	iscmd=1;
	#endif
	isispautotuning=1;
	isisposd = VideoInput::fOsdAvailable;
	fHavedeInitialized =0;
	ret = imp_init();
	if (ret < 0) {
		/* imp_init owns all subsystem setup; use the same teardown path for
		 * every startup failure so a retry cannot inherit stale SDK state. */
		IMP_LOG_ERR(TAG, "%s(%d): imp_init failed: ret=%d, teardown and return false\n",
			__func__, __LINE__, ret);
		(void)imp_deinit();
		return false;
	}

	memset(ivsIsOn, 0, sizeof(ivsIsOn));
#ifdef CARRIER_ENABLE_CLI
	if (gconf_cli == true) {
		ret = pthread_create(&cmdTid, NULL, VideoInput::cmdListenThread, (void *)&env);
		if (ret != 0) {
			IMP_LOG_ERR(TAG, "pthread_create cmdListenThread failed: %d\n", ret);
			(void)imp_deinit();
			return false;
		}
		cmd_thread_started = 1;
	}
#endif

	if (gconf_isp_tuning_thread == true) {
		ret = pthread_create(&ispTuneTid, NULL, VideoInput::ispAutoTuningThread, NULL);
		if (ret != 0) {
			IMP_LOG_ERR(TAG, "pthread_create ispAutoTuningThread failed: %d\n", ret);
			(void)imp_deinit();
			return false;
		}
		isp_tuning_thread_started = 1;
	}

	return true;
}

FramedSource* VideoInput::videoSource() {
	/* 复用已有源：每次 SETUP 都 new 会让旧 source 及其 live555 eventTrigger
	 * 泄漏（触发器最多 32 个，耗尽后 createEventTrigger 返回 0，取流回调
	 * 永不触发，播放器收不到流反复重连 SETUP，形成 streamOn 刷屏循环）。
	 * 热重建时旧 source 由 VideoInput 析构释放（Medium::close）。 */
	if (fVideoSource != NULL) {
		return fVideoSource;
	}
	IMP_Encoder_FlushStream(streamNum);
	FramedSource* src = NULL;
	bool usable = true;
	if ((payLoad) == PT_H264) {
		H264VideoStreamSource* s = new H264VideoStreamSource(envir(), *this);
		usable = s->isUsable();
		src = s;
	} else if ((payLoad) == PT_H265) {
		H265VideoStreamSource* s = new H265VideoStreamSource(envir(), *this);
		usable = s->isUsable();
		src = s;
	}
	if (src != NULL && !usable) {
		/* 会话初始化失败（streamOn/注册失败）：销毁并返回 NULL，
		 * 让 live555 正常拒掉这次 SETUP；旧实现在 Source 构造里 abort()，
		 * 一个会话失败就把整个进程带走（现场表现为运行中退出且无日志）。 */
		IMP_LOG_ERR(TAG, "%s(%d): chn=%d source unusable, reject this SETUP\n",
			__func__, __LINE__, streamNum);
		Medium::close(src);
		return NULL;
	}
	fVideoSource = src;
	return fVideoSource;
}

int VideoInput::getStreamFd() const
{
	// 返回编码通道通知 FD，供 EncoderFdDispatcher 统一监听。
	int fd = IMP_Encoder_GetFd(streamNum);
	if (fd < 0) {
		IMP_LOG_ERR(TAG, "IMP_Encoder_GetFd(%d) failed\n", streamNum);
	}
	return fd;
}

int VideoInput::pollingStream(unsigned timeoutMsec)
{
	int ret = IMP_Encoder_PollingStream(streamNum, timeoutMsec);
	if (ret < 0)
		return ret;
	return 0;
}

int VideoInput::acquireStreamFrame()
{
	// 一次只持有一帧；上一帧未消费完时不重复 GetStream。
	if (streamFrameHeld) {
		if (__jz_should_log_packet_anomaly(streamNum))
			IMP_LOG_ERR(TAG, "%s(%d): chn=%d still holds the previous frame\n",
				__func__, __LINE__, streamNum);
		return -1;
	}

	// eventfd 只负责唤醒 dispatcher。SDK 的 poll_sem 仍必须先消费，
	// 否则在普通/多摄模式下可能出现 eventfd 已就绪但 GetStream 队列尚未
	// 同步，导致编码器看似没有收到帧。
	int poll_ret = pollingStream(10);
	if (poll_ret < 0) {
		IMPEncoderCHNStat stat;
		memset(&stat, 0, sizeof(stat));
		int query_ret = IMP_Encoder_Query(streamNum, &stat);
		unsigned int failures = validStreamIndex(streamNum) ?
			++g_stream_get_fail_count[streamNum] : 0;
		if (failures == 1 || (failures % 100) == 0) {
			IMP_LOG_ERR(TAG,
				"IMP_Encoder_PollingStream(%d) failed: ret=%d query=%d "
				"registered=%d leftPics=%u leftStreamFrames=%u "
				"leftStreamBytes=%u work_done=%u\n",
				streamNum, poll_ret, query_ret, stat.registered ? 1 : 0,
				stat.leftPics, stat.leftStreamFrames, stat.leftStreamBytes,
				stat.work_done);
		}
		/* eventfd 就绪但 poll_sem 尚未同步时 PollingStream 会超时，但
		 * GetStream 队列可能已经有帧（bak 架构直接 GetStream(block)）。
		 * 不在此 return，继续尝试非阻塞 GetStream，拿不到再失败走退避，
		 * 避免 dispatcher 对同一 FD 忙循环饿死其他编码通道。 */
	}

	// 由 Source 持有 frameLock 时调用；非阻塞，取不到就等 FD 电平再次通知。
	int ret = IMP_Encoder_GetStream(streamNum, &bitStream, 0);
	if (ret < 0) {
		IMPEncoderCHNStat stat;
		memset(&stat, 0, sizeof(stat));
		int query_ret = IMP_Encoder_Query(streamNum, &stat);
		unsigned int failures = validStreamIndex(streamNum) ?
			++g_stream_get_fail_count[streamNum] : 0;
		/* GetStream is intentionally non-blocking.  Keep the diagnostic bounded
		 * while retaining enough state to distinguish a missing upstream frame
		 * from a stale/invalid encoder notification. */
		if (failures == 1 || (failures % 100) == 0) {
			IMP_LOG_ERR(TAG,
				"IMP_Encoder_GetStream(%d) failed: ret=%d query=%d "
				"registered=%d leftPics=%u leftStreamFrames=%u "
				"leftStreamBytes=%u work_done=%u\n",
				streamNum, ret, query_ret, stat.registered ? 1 : 0,
				stat.leftPics, stat.leftStreamFrames, stat.leftStreamBytes,
				stat.work_done);
		}
		return -1;
	}
	if (validStreamIndex(streamNum))
		g_stream_get_fail_count[streamNum] = 0;

	curPackIndex = 0;
	/* Keep the raw SDK timestamp for Inject capture file correlation. RTP
	 * presentation time is converted separately because Live555 maps RTCP
	 * sender reports against the wall clock. */
	int64_t sourceFrameTimestamp = 0;
	if (bitStream.pack != NULL) {
		for (unsigned int i = 0; i < bitStream.packCount; ++i) {
			if (bitStream.pack[i].length > 4 && bitStream.pack[i].timestamp > 0) {
				sourceFrameTimestamp = bitStream.pack[i].timestamp;
				break;
			}
		}
	}
	struct timeval now;
	gettimeofday(&now, NULL);
	const int64_t wallClockUs = (int64_t)now.tv_sec * 1000000 + now.tv_usec;
	if (sourceFrameTimestamp > 0) {
		const int64_t rawClockUs = IMP_System_GetTimeStamp();
		const int64_t observedOffsetUs = wallClockUs -
			(rawClockUs >= 0 ? rawClockUs : sourceFrameTimestamp);
		/* carrier-server can start before ntpclient corrects CLOCK_REALTIME.
		 * Rebase after a wall-clock step instead of retaining a 1970-era offset
		 * for the lifetime of this VideoInput. Compare the two clocks directly;
		 * using a queued frame here would mistake encoder backlog for NTP drift. */
		if (!streamTimestampOffsetReady ||
			llabs(observedOffsetUs - streamTimestampOffsetUs) >
				JZ_RTP_WALLCLOCK_REBASE_THRESHOLD_US) {
			if (streamTimestampOffsetReady)
				IMP_LOG_INFO(TAG, "stream %d wall clock rebased by %lld us\n",
					streamNum,
					(long long)(observedOffsetUs - streamTimestampOffsetUs));
			streamTimestampOffsetUs = observedOffsetUs;
			streamTimestampOffsetReady = true;
		}
		streamFrameTimestamp = sourceFrameTimestamp + streamTimestampOffsetUs;
	} else {
		sourceFrameTimestamp = wallClockUs;
		streamFrameTimestamp = wallClockUs;
	}
#ifdef CARRIER_ENABLE_FRAME_INJECT_YUV
	if (streamNum == JZ_INJECT_SOURCE_CHANNEL && __jz_inject_write_encoded_frame(&bitStream,
			sourceFrameTimestamp, payLoad) < 0)
		IMP_LOG_ERR(TAG, "save CHN%d encoded frame timestamp=%lld failed\n",
			JZ_INJECT_SOURCE_CHANNEL, (long long)sourceFrameTimestamp);
#endif
	/* Protect the RTSP clock from a reset or an occasional encoder rollback. */
	if (lastStreamTimestamp >= 0 && streamFrameTimestamp <= lastStreamTimestamp)
		streamFrameTimestamp = lastStreamTimestamp + 1;
	lastStreamTimestamp = streamFrameTimestamp;
	streamFrameHeld = true;
	return 0;
}

int VideoInput::getStreamPacket(void* to, unsigned int* len,
		struct timeval* timestamp, unsigned fMaxSize)
{
	if (!streamFrameHeld) {
		if (__jz_should_log_packet_anomaly(streamNum))
			IMP_LOG_ERR(TAG, "%s(%d): chn=%d no held frame for packet request\n",
				__func__, __LINE__, streamNum);
		return STREAM_PACKET_ERROR;
	}

	// 跳过只有起始码、没有 NAL 负载的空 pack。
	while (curPackIndex < bitStream.packCount
			&& bitStream.pack[curPackIndex].length <= 4) {
		curPackIndex++;
	}
	if (curPackIndex >= bitStream.packCount) {
		// 整帧没有可用负载，释放后按错误返回。
		if (__jz_should_log_packet_anomaly(streamNum))
			IMP_LOG_ERR(TAG, "%s(%d): chn=%d frame has %u packs but no payload\n",
				__func__, __LINE__, streamNum, bitStream.packCount);
		streamFrameHeld = false;
		curPackIndex = 0;
		IMP_Encoder_ReleaseStream(streamNum, &bitStream);
		return STREAM_PACKET_ERROR;
	}

	unsigned int streamLen = bitStream.pack[curPackIndex].length - 4;
	if (streamLen > fMaxSize) {
		// 单个 NAL 超过 Live555 请求容量：释放整帧并请求 IDR。
		if (__jz_should_log_packet_anomaly(streamNum))
			IMP_LOG_ERR(TAG, "%s(%d): chn=%d NAL %u bytes exceeds RTSP buffer %u, request IDR\n",
				__func__, __LINE__, streamNum, bitStream.pack[curPackIndex].length,
				fMaxSize);
		streamFrameHeld = false;
		curPackIndex = 0;
		IMP_Encoder_ReleaseStream(streamNum, &bitStream);
		requestKeyFrame();
		*len = 0;
		return STREAM_PACKET_TOO_LARGE;
	}

	if (bitStream.pack[curPackIndex].virAddr == 0) {
		if (__jz_should_log_packet_anomaly(streamNum))
			IMP_LOG_ERR(TAG, "%s(%d): chn=%d pack %u has null virAddr\n",
				__func__, __LINE__, streamNum, curPackIndex);
		streamFrameHeld = false;
		curPackIndex = 0;
		IMP_Encoder_ReleaseStream(streamNum, &bitStream);
		return STREAM_PACKET_ERROR;
	}

	memcpy(to, (void *)(bitStream.pack[curPackIndex].virAddr + 4), streamLen);
	*len = streamLen;
	if (timestamp != NULL) {
		timestamp->tv_sec = (time_t)(streamFrameTimestamp / 1000000);
		timestamp->tv_usec = (suseconds_t)(streamFrameTimestamp % 1000000);
	}

	curPackIndex++;
	bool completeFrame = curPackIndex == bitStream.packCount;
	if (completeFrame) {
		// 最后一包发送完成后释放 SDK 帧，解除持帧状态。
		streamFrameHeld = false;
		curPackIndex = 0;
		IMP_Encoder_ReleaseStream(streamNum, &bitStream);
	}
	updateStreamStats(streamLen, completeFrame);
	return STREAM_PACKET_OK;
}

void VideoInput::releaseStreamFrame()
{
	if (!streamFrameHeld) {
		return;
	}
	streamFrameHeld = false;
	curPackIndex = 0;
	IMP_Encoder_ReleaseStream(streamNum, &bitStream);
}

bool VideoInput::heldStreamIsKeyFrame() const
{
	if (!streamFrameHeld) {
		return false;
	}
	for (unsigned int i = 0; i < bitStream.packCount; ++i) {
		const IMPEncoderPack *pack = &bitStream.pack[i];
		if (pack->virAddr == 0 || pack->length <= 4) {
			continue;
		}
		if (payLoad == PT_H264) {
			if (pack->dataType.h264Type == IMP_H264_NAL_SLICE_IDR) {
				return true;
			}
		} else if (payLoad == PT_H265) {
			/* CRA carries leading pictures and is not a safe restart point after
			 * prior references were discarded. RequestIDR produces 19 or 20. */
			if (pack->dataType.h265Type == IMP_H265_NAL_SLICE_IDR_W_RADL ||
				pack->dataType.h265Type == IMP_H265_NAL_SLICE_IDR_N_LP) {
				return true;
			}
		}
	}
	return false;
}

void VideoInput::updateStreamStats(unsigned int streamLen, bool completeFrame) {
	if (validStreamIndex(streamNum)) {
		if (fpsIsStart == False) {
			fpsIsStart = True;
			nrFrmFps = 0;
			totalLenFps = 0;
			startTimeFps = IMP_System_GetTimeStamp();
		}
		totalLenFps += streamLen;
		if (completeFrame) {
			nrFrmFps++;
		}
		if ((nrFrmFps > 0) && ((nrFrmFps % (gconf_FPS_Num * 2 / gconf_FPS_Den)) == 0)) {
			uint64_t now = IMP_System_GetTimeStamp();
			uint64_t elapsed = now - startTimeFps;

			double fps = nrFrmFps * 1000000. / (elapsed > 0 ? elapsed : 1);
			double kbitrate = (double)totalLenFps * 8  * 1000. / (elapsed > 0 ? elapsed : 1);

			bool print_fps;
			bool print_bitrate;
			pthread_mutex_lock(&g_osd_state_mutex);
			print_fps = gConsoleFpsEnabled[streamNum];
			print_bitrate = gConsoleBitrateEnabled[streamNum];
			pthread_mutex_unlock(&g_osd_state_mutex);
			if (print_fps || print_bitrate) {
				printf("\rstreamNum[%d]:", streamNum);
				if (print_fps)
					printf("FPS: %0.2f", fps);
				if (print_fps && print_bitrate)
					printf(",");
				if (print_bitrate)
					printf("Bitrate: %0.2f(kbps)", kbitrate);
				printf("\n");
				fflush(stdout);
			}
			gFps[streamNum] = fps;
			gBitRate[streamNum] = kbitrate;

			startTimeFps = now;
			totalLenFps = 0;
			nrFrmFps = 0;
		}
	} else if (fpsIsStart) {
		fpsIsStart = False;
	}
}

int VideoInput::requestKeyFrame(void)
{
	int ret = IMP_Encoder_RequestIDR(streamNum);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_Encoder_RequestIDR(%d) failed\n", streamNum);
	}
	return ret;
}

/* 排空旧帧的上界：最多 6 帧、每帧最多等 100ms。
 * streamOn() 跑在 live555 事件线程上；IMP_Encoder_GetStream() 在通道没有
 * 编码事件时会一直阻塞在条件变量上（imp_encoder.c: while(event_cnt<=0)
 * pthread_cond_wait），一旦卡死整个 RTSP 服务就不再 accept/回收连接
 * （实测表现为 CLOSE_WAIT 堆积 + SYN_RECV + OPTIONS 无响应，只能重启进程）。
 * 所以这里必须：先带超时等帧，等不到立即收手，绝不无条件调 GetStream。 */
#define JZ_DRAIN_MAX_FRAMES  6
#define JZ_DRAIN_WAIT_MS     100

int VideoInput::streamOn(void)
{
	IMP_Encoder_RequestIDR(streamNum);

	curPackIndex = 0;
	streamFrameHeld = false;

	// 清理上一次拉流可能残留、尚未释放的编码帧，避免新会话开始时
	// 编码缓冲区仍被旧帧占用。此处没有可用的 FD 等待上下文，因此保留
	// PollingStream -> GetStream -> ReleaseStream 清理流程。
	IMPEncoderStream tmpStream;
	IMPEncoderCHNStat tmpStat;
	memset(&tmpStat, 0, sizeof(tmpStat));
	if (IMP_Encoder_Query(streamNum, &tmpStat) < 0) {
		IMP_LOG_WARN(TAG, "%s(%d): IMP_Encoder_Query(%d) failed, skip drain\n",
			__func__, __LINE__, streamNum);
	} else if (tmpStat.leftStreamFrames > 0) {
		int left = (int)tmpStat.leftStreamFrames;
		if (left > JZ_DRAIN_MAX_FRAMES)
			left = JZ_DRAIN_MAX_FRAMES;
		int drained = 0;
		for (int i = 0; i < left; ++i) {
			if (IMP_Encoder_PollingStream(streamNum, JZ_DRAIN_WAIT_MS) < 0)
				break;              /* 等不到帧：立即收手，不再阻塞本线程 */
			if (IMP_Encoder_GetStream(streamNum, &tmpStream, false) < 0)
				continue;
			IMP_Encoder_ReleaseStream(streamNum, &tmpStream);
			drained++;
		}
		if (drained < left) {
			IMP_LOG_WARN(TAG,
				"%s(%d): drain chn=%d stopped early: drained=%d/%d (leftStreamFrames=%u)\n",
				__func__, __LINE__, streamNum, drained, left,
				tmpStat.leftStreamFrames);
		}
	}

	int ret = IMP_Encoder_StartRecvPic(streamNum);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_Encoder_StartRecvPic(%d) failed\n", streamNum);
		return -1;
	}
	g_imp_encoder_recv_started[streamNum] = true;
	{
		IMPEncoderCHNStat stat;
		memset(&stat, 0, sizeof(stat));
		int query_ret = IMP_Encoder_Query(streamNum, &stat);
		IMP_LOG_INFO(TAG,
			"encoder streamOn chn=%d direct_mode=%d query=%d "
			"registered=%d leftPics=%u leftStreamFrames=%u "
			"leftStreamBytes=%u work_done=%u fd=%d\n",
			streamNum, gconf_direct_mode, query_ret, stat.registered ? 1 : 0,
			stat.leftPics, stat.leftStreamFrames, stat.leftStreamBytes,
			stat.work_done, IMP_Encoder_GetFd(streamNum));
	}
#ifndef NO_STREAM_OFF
	ret = IMP_FrameSource_EnableChn(streamNum);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_FrameSource_EnableChn(%d) error: %d\n",
					streamNum, ret);
		return -1;
	}
#endif

	return 0;
}

int VideoInput::streamOff(void)
{
	if (validStreamIndex(streamNum))
		g_imp_encoder_recv_started[streamNum] = false;
	if (streamFrameHeld) {
		streamFrameHeld = false;
		curPackIndex = 0;
		IMP_Encoder_ReleaseStream(streamNum, &bitStream);
	}

#ifndef NO_STREAM_OFF
	int ret;
	ret = IMP_Encoder_StopRecvPic(streamNum);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_Encoder_StopRecvPic(%d) failed\n", streamNum);
		return -1;
	}

	ret = IMP_FrameSource_DisableChn(streamNum);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "IMP_FrameSource_DisableChn(%d) error: %d\n",
					streamNum, ret);
		return -1;
	}
#endif

	return 0;
}

int pause_stream = 0;
int VideoInput::setFrameSourceFormat(char *path, uint32_t format)
{
	int ret;
	FILE *fp;
	IMPFrameInfo *frame_bak;
	IMPFSChnAttr fs_chn_attr[2], fs_chn_attr_tmp;
	IMPISPTuningOpsMode mode;
	if(format <= PIX_FMT_RAW) {
		pause_stream = 1;

		switch(format) {
		case PIX_FMT_NV12:
			break;
		case PIX_FMT_RAW:
			fs_chn_attr_tmp.pixFmt = (IMPPixelFormat)format;
			fs_chn_attr_tmp.nrVBs = 1;
			fs_chn_attr_tmp.type = FS_PHY_CHANNEL;
			break;

		case PIX_FMT_UYVY422:
			fs_chn_attr_tmp.pixFmt = (IMPPixelFormat)format;
			fs_chn_attr_tmp.outFrmRateNum = gconf_FPS_Num;
			fs_chn_attr_tmp.outFrmRateDen = gconf_FPS_Den;
			fs_chn_attr_tmp.nrVBs = 1;
			fs_chn_attr_tmp.type = FS_PHY_CHANNEL;

			fs_chn_attr_tmp.crop.enable = 0;
			fs_chn_attr_tmp.scaler.enable = 0;

			fs_chn_attr_tmp.picWidth = gconf_Main_VideoWidth_ori;
			fs_chn_attr_tmp.picHeight = gconf_Main_VideoHeight_ori;
			break;
		case PIX_FMT_YUYV422:
			fs_chn_attr_tmp.pixFmt = (IMPPixelFormat)format;
			fs_chn_attr_tmp.outFrmRateNum = gconf_FPS_Num;
			fs_chn_attr_tmp.outFrmRateDen = gconf_FPS_Den;
			fs_chn_attr_tmp.nrVBs = 1;
			fs_chn_attr_tmp.type = FS_PHY_CHANNEL;

			fs_chn_attr_tmp.crop.enable = 0;

			fs_chn_attr_tmp.scaler.enable = 0;

			fs_chn_attr_tmp.picWidth = gconf_Main_VideoWidth_ori;
			fs_chn_attr_tmp.picHeight = gconf_Main_VideoHeight_ori;
			break;

		case PIX_FMT_RGB565BE:
			fs_chn_attr_tmp.pixFmt = (IMPPixelFormat)format;
			fs_chn_attr_tmp.outFrmRateNum = gconf_FPS_Num;
			fs_chn_attr_tmp.outFrmRateDen = gconf_FPS_Den;
			fs_chn_attr_tmp.nrVBs = 1;
			fs_chn_attr_tmp.type = FS_PHY_CHANNEL;

			fs_chn_attr_tmp.crop.enable = 0;

			fs_chn_attr_tmp.scaler.enable = 0;

			fs_chn_attr_tmp.picWidth = gconf_Main_VideoWidth_ori;
			fs_chn_attr_tmp.picHeight = gconf_Main_VideoHeight_ori;
			break;
		case PIX_FMT_BGR24:
			fs_chn_attr_tmp.pixFmt = (IMPPixelFormat)format;
			fs_chn_attr_tmp.outFrmRateNum = gconf_FPS_Num;
			fs_chn_attr_tmp.outFrmRateDen = gconf_FPS_Den;
			fs_chn_attr_tmp.nrVBs = 1;
			fs_chn_attr_tmp.type = FS_PHY_CHANNEL;

			fs_chn_attr_tmp.crop.enable = 0;

			fs_chn_attr_tmp.scaler.enable = 0;

			fs_chn_attr_tmp.picWidth = gconf_Main_VideoWidth_ori;
			fs_chn_attr_tmp.picHeight = gconf_Main_VideoHeight_ori;
			break;
		default:
			IMP_LOG_ERR(TAG, "not support the format !\n");
			break;
		}

		if(format != PIX_FMT_NV12) {
			ret = IMP_Encoder_StopRecvPic(0);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "%s(%d):IMP_Encoder_StopRecvPic failed\n", __func__, __LINE__);
				return -1;
			}

			ret = IMP_Encoder_StopRecvPic(1);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "%s(%d):IMP_Encoder_StopRecvPic failed\n", __func__, __LINE__);
				return -1;
			}

			ret = IMP_FrameSource_GetChnAttr(0, &fs_chn_attr[0]);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "%s(%d):IMP_FrameSource_GetChnAttr failed\n", __func__, __LINE__);
				return -1;
			}

			ret = IMP_FrameSource_GetChnAttr(1, &fs_chn_attr[1]);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "%s(%d):IMP_FrameSource_GetChnAttr failed\n", __func__, __LINE__);
				return -1;
			}

			ret = IMP_FrameSource_DisableChn(0);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "%s(%d):IMP_FrameSource_DisableChn failed\n", __func__, __LINE__);
				return -1;
			}

			ret = IMP_FrameSource_DisableChn(1);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "%s(%d):IMP_FrameSource_DisableChn failed\n", __func__, __LINE__);
				return -1;
			}
#if 0
			if(format == PIX_FMT_RAW) {
				mode = IMPISP_TUNING_OPS_MODE_DISABLE;
				ret = IMP_ISP_Tuning_SetISPBypass(IMPVI_MAIN, &mode);
				if (ret < 0) {
					IMP_LOG_ERR(TAG, "%s(%d):IMP_ISP_Tuning_SetISPBpass failed\n", __func__, __LINE__);
					return -1;
				}
			}
#endif
			ret = IMP_FrameSource_SetChnAttr(0, &fs_chn_attr_tmp);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "%s(%d):IMP_FrameSource_SetChnAttr failed\n", __func__, __LINE__);
				return -1;
			}

			ret = IMP_FrameSource_EnableChn(0);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "%s(%d):IMP_FrameSource_EnableChn failed\n", __func__, __LINE__);
				return -1;
			}
		}

		ret = IMP_FrameSource_SetFrameDepth(0, 1);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "%s(%d):IMP_FrameSource_SetFrameDepth failed\n", __func__, __LINE__);
			return -1;
		}

		ret = IMP_FrameSource_GetFrame(0, &frame_bak);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "%s(%d):IMP_FrameSource_GetFrame failed\n", __func__, __LINE__);
			return -1;
		}

		fp = fopen(path, "wb");
		if(fp == NULL) {
			IMP_LOG_ERR(TAG, "%s(%d):open error !\n", __func__, __LINE__);
			/* GetFrame and ReleaseFrame are a strict pair, including error
		 * paths after the frame has been acquired. */
			ret = IMP_FrameSource_ReleaseFrame(0, frame_bak);
			if (ret < 0)
				IMP_LOG_ERR(TAG, "%s(%d):IMP_FrameSource_ReleaseFrame failed\n",
					__func__, __LINE__);
			return -1;
		}

		if (fwrite((void *)frame_bak->virAddr, frame_bak->size, 1, fp) != 1)
			IMP_LOG_ERR(TAG, "%s(%d):write frame failed\n", __func__, __LINE__);

		fclose(fp);

		ret = IMP_FrameSource_ReleaseFrame(0, frame_bak);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "%s(%d):IMP_FrameSource_ReleaseFrame failed\n", __func__, __LINE__);
			return -1;
		}

		ret = IMP_FrameSource_SetFrameDepth(0, 0);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "%s(%d):IMP_FrameSource_SetFrameDepth failed\n", __func__, __LINE__);
			return -1;
		}

		if(format != PIX_FMT_NV12) {
			ret = IMP_FrameSource_DisableChn(0);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "%s(%d):IMP_FrameSource_DisableChn failed\n", __func__, __LINE__);
				return -1;
			}
#if 0
			if(format == PIX_FMT_RAW) {
				mode = IMPISP_TUNING_OPS_MODE_ENABLE;
				ret = IMP_ISP_Tuning_SetISPBypass(IMPVI_MAIN, &mode);
				if (ret < 0) {
					IMP_LOG_ERR(TAG, "%s(%d):IMP_ISP_Tuning_SetISPBpass failed\n", __func__, __LINE__);
					return -1;
				}
			}
#endif
			ret = IMP_FrameSource_SetChnAttr(0, &fs_chn_attr[0]);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "%s(%d):IMP_FrameSource_SetChnAttr failed\n", __func__, __LINE__);
				return -1;
			}

			ret = IMP_FrameSource_SetChnAttr(1, &fs_chn_attr[1]);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "%s(%d):IMP_FrameSource_SetChnAttr failed\n", __func__, __LINE__);
				return -1;
			}

			ret = IMP_FrameSource_EnableChn(0);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "%s(%d):IMP_FrameSource_EnableChn failed\n", __func__, __LINE__);
				return -1;
			}

			ret = IMP_FrameSource_EnableChn(1);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "%s(%d):IMP_FrameSource_EnableChn failed\n", __func__, __LINE__);
				return -1;
			}

			ret = IMP_Encoder_StartRecvPic(0);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "%s(%d):IMP_Encoder_StartRecvPic failed\n", __func__, __LINE__);
				return -1;
			}

			ret = IMP_Encoder_StartRecvPic(1);
			if (ret < 0) {
				IMP_LOG_ERR(TAG, "%s(%d):IMP_Encoder_StartRecvPic failed\n", __func__, __LINE__);
				return -1;
			}
		}
		pause_stream = 0;
	} else {
		/* JPEG no longer uses a permanently registered encoder channel. The
		 * supported explicit entry point is the CLI `snap` command, which calls
		 * IMP_Encoder_InputJpege on one CHN0 frame. */
		IMP_LOG_ERR(TAG, "format %u is not supported by setFrameSourceFormat; use CLI snap for JPEG\n",
			format);
		return -1;
	}

	return 0;
}
