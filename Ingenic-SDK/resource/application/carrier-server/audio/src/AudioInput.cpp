/*
 * Ingenic IMP RTSPServer AudioInput
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 * Author: Zoro <yakun.li@ingenic.com>
 */

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <linux/soundcard.h>
#include <sys/prctl.h>
#include <sys/ioctl.h>
#include <sys/resource.h>
#include <sys/syscall.h>

#include <imp/imp_log.h>
#include <imp/imp_common.h>
#include <imp/imp_system.h>
#include <imp/imp_utils.h>
#include <imp/imp_framesource.h>
#include <imp/imp_audio.h>

#ifdef ENABLE_MERT_AEC
#include "mert_aec_api.h"
#endif

#include "Options.hh"
#include "AudioInput.hh"
#include "AudioStreamSource.hh"

#define TAG 						"sample-RTSPServer"

#ifdef SPEECH_TEST
extern int speech_stop;
int StreamIsOn= 1;
void *pData = NULL;
#endif

/* Audio param */
struct audio_list {
	struct audio_list *next;
	char * buffer;
	char * buffer_backup;
	int count;
	int status;
	int size;
};
struct audio_list *head = NULL;
#define AUDIOBUFFERNUM		160

#ifdef ENABLE_MERT_AEC
#define AO_LOOP_PCM_PATH "./test_for_play.pcm"

static pthread_t gAoPlayTid;
static pthread_mutex_t gAoMutex = PTHREAD_MUTEX_INITIALIZER;
static int gAoThreadStarted = 0;
static int gAoStopThread = 0;
static int gAoEnabled = 0;
static int gAoFrameBytes = 0;
static int gMertRefEnabled = 0;

/* 降低音频/MERT 辅助线程优先级，优先保障视频 RTSP 调度。 */
static void set_current_thread_nice(int niceValue)
{
	long tid = syscall(SYS_gettid);
	if (tid > 0) {
		setpriority(PRIO_PROCESS, (id_t)tid, niceValue);
	}
}

static void ao_print_optional_warning(const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	printf("\033[31m");
	vprintf(fmt, ap);
	printf("\033[0m\n");
	va_end(ap);
}

static void *ao_playback_thread(void *arg)
{
	FILE *fp = (FILE *)arg;
	char *buf = NULL;
	IMPAudioFrame frm;
	int ret;
	int shouldStop;

	prctl(PR_SET_NAME, "ao_pcm_loop");
	/* AO 本地回放不是出流关键路径，优先级低于视频线程。 */
	set_current_thread_nice(5);
	buf = (char *)malloc(gAoFrameBytes);
	if (buf == NULL) {
		IMP_LOG_ERR(TAG, "AO playback buffer alloc failed, disable local playback.\n");
		fclose(fp);
		return NULL;
	}

	memset(&frm, 0, sizeof(frm));
	frm.virAddr = (uint32_t *)buf;
	frm.len = gAoFrameBytes;

	for (;;) {
		pthread_mutex_lock(&gAoMutex);
		shouldStop = gAoStopThread;
		pthread_mutex_unlock(&gAoMutex);
		if (shouldStop) {
			break;
		}

		size_t filled = 0;
		while (filled < (size_t)gAoFrameBytes) {
			size_t n = fread(buf + filled, 1, gAoFrameBytes - filled, fp);
			if (n > 0) {
				filled += n;
			}
			if (filled == (size_t)gAoFrameBytes) {
				break;
			}
			if (feof(fp)) {
				clearerr(fp);
				if (fseek(fp, 0, SEEK_SET) != 0) {
					IMP_LOG_ERR(TAG, "AO playback rewind failed, disable local playback.\n");
					goto out;
				}
				continue;
			}
			if (ferror(fp)) {
				IMP_LOG_ERR(TAG, "AO playback read failed, disable local playback.\n");
				goto out;
			}
		}

		ret = IMP_AO_SendFrame(AudioInput::devIDr, AudioInput::chnID, &frm, BLOCK);
		if (ret != 0) {
			IMP_LOG_ERR(TAG, "AO playback send frame failed, disable local playback.\n");
			break;
		}
	}

out:
	free(buf);
	fclose(fp);
	return NULL;
}

static int ao_loop_init(void)
{
	FILE *fp;
	IMPAudioIOAttr attr;
	int ret;
	int chnID = AudioInput::chnID;

	if (gAoThreadStarted || gAoEnabled) {
		return 0;
	}

	fp = fopen(AO_LOOP_PCM_PATH, "rb");
	if (fp == NULL) {
		ao_print_optional_warning("[WARN] optional AO playback file missing: %s", AO_LOOP_PCM_PATH);
		return -1;
	}

	attr.samplerate = AUDIO_SAMPLE_RATE_16000;
	attr.bitwidth = AUDIO_BIT_WIDTH_16;
	attr.soundmode = AUDIO_SOUND_MODE_MONO;
	attr.frmNum = 40;
	attr.numPerFrm = 640;
	attr.chnCnt = 1;

	ret = IMP_AO_SetPubAttr(AudioInput::devIDr, &attr);
	if (ret != 0) {
		IMP_LOG_ERR(TAG, "AO set attr failed.\n");
		fclose(fp);
		return -1;
	}

	ret = IMP_AO_Enable(AudioInput::devIDr);
	if (ret != 0) {
		IMP_LOG_ERR(TAG, "AO enable failed.\n");
		fclose(fp);
		return -1;
	}
	gAoEnabled = 1;

	ret = IMP_AO_EnableChn(AudioInput::devIDr, chnID);
	if (ret != 0) {
		IMP_LOG_ERR(TAG, "AO enable channel failed.\n");
		IMP_AO_Disable(AudioInput::devIDr);
		gAoEnabled = 0;
		fclose(fp);
		return -1;
	}

	gAoFrameBytes = attr.numPerFrm * 2;
	pthread_mutex_lock(&gAoMutex);
	gAoStopThread = 0;
	pthread_mutex_unlock(&gAoMutex);
	if (pthread_create(&gAoPlayTid, NULL, ao_playback_thread, fp) != 0) {
		IMP_LOG_ERR(TAG, "AO playback thread create failed.\n");
		IMP_AO_DisableChn(AudioInput::devIDr, chnID);
		IMP_AO_Disable(AudioInput::devIDr);
		gAoEnabled = 0;
		fclose(fp);
		return -1;
	}
	gAoThreadStarted = 1;
	return 0;
}

static void ao_loop_deinit(void)
{
	if (gAoThreadStarted) {
		pthread_mutex_lock(&gAoMutex);
		gAoStopThread = 1;
		pthread_mutex_unlock(&gAoMutex);
		pthread_join(gAoPlayTid, NULL);
		gAoThreadStarted = 0;
	}

	if (gAoEnabled) {
		IMP_AO_DisableChn(AudioInput::devIDr, AudioInput::chnID);
		IMP_AO_Disable(AudioInput::devIDr);
		gAoEnabled = 0;
	}
	gAoFrameBytes = 0;
}

#endif


#ifdef ENABLE_MERT_AEC
#define MERT_SAMPLE_TIME_MS 40
#define MERT_MEM_SIZE (1024 * 1024)
#ifndef MERT_MODEL_PATH
#define MERT_MODEL_PATH "./model/model.mgk"
#endif

static MertAecHandle *gMertHandle = NULL;
static short *gMertMicBuf = NULL;
static short *gMertRefBuf = NULL;
static short *gMertOutBuf = NULL;
/* 缓存最近一次 AEC 结果，RTSP 音频取帧时不等待 MERT 处理完成。 */
static short *gMertLastOutBuf = NULL;
static int gMertFrameSamples = 0;
static int gMertSkipFrames = 0;
static pthread_t gMertTid;
static pthread_mutex_t gMertMutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t gMertReqCond = PTHREAD_COND_INITIALIZER;
static int gMertThreadStarted = 0;
static int gMertStopThread = 0;
static int gMertRequestPending = 0;
static int gMertRequestSamples = 0;
static int gMertLastOutSamples = 0;
static int gMertLastOutReady = 0;
static const float gMertEqGainDb[20] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -2, -3, -3, -3, -3, -2, 0, 0};

static void *mert_worker_thread(void *arg)
{
	(void)arg;
	prctl(PR_SET_NAME, "mert_proc");
	/* MERT 作为后台异步处理，降低优先级避免抢占视频出流。 */
	set_current_thread_nice(10);
	pthread_mutex_lock(&gMertMutex);
	while (!gMertStopThread) {
		while (!gMertRequestPending && !gMertStopThread) {
			pthread_cond_wait(&gMertReqCond, &gMertMutex);
		}
		if (gMertStopThread) {
			gMertRequestPending = 0;
			break;
		}

		int sampleCount = gMertRequestSamples;
		pthread_mutex_unlock(&gMertMutex);
		if (gMertHandle != NULL && gMertOutBuf != NULL && gMertRefBuf != NULL) {
			mert_aec_process(gMertHandle, gMertMicBuf, gMertRefBuf, gMertOutBuf, sampleCount);
		}
		pthread_mutex_lock(&gMertMutex);
		if (gMertLastOutBuf != NULL && sampleCount <= gMertFrameSamples) {
			memcpy(gMertLastOutBuf, gMertOutBuf, sampleCount * sizeof(short));
			gMertLastOutSamples = sampleCount;
			gMertLastOutReady = 1;
		}
		gMertRequestPending = 0;
	}
	pthread_mutex_unlock(&gMertMutex);
	return NULL;
}

/* 提交当前 mic/ref 给 MERT 异步处理，并立即返回上一帧已完成结果。 */
static int mert_submit_async(short *mic, short *ref, short *out, int sampleCount)
{
	int hasOutput = 0;

	pthread_mutex_lock(&gMertMutex);
	if (gMertLastOutReady && gMertLastOutSamples == sampleCount) {
		memcpy(out, gMertLastOutBuf, sampleCount * sizeof(short));
		hasOutput = 1;
	}

	if (gMertRequestPending) {
		pthread_mutex_unlock(&gMertMutex);
		return hasOutput;
	}

	memcpy(gMertMicBuf, mic, sampleCount * sizeof(short));
	memcpy(gMertRefBuf, ref, sampleCount * sizeof(short));
	gMertRequestSamples = sampleCount;
	gMertRequestPending = 1;
	pthread_cond_signal(&gMertReqCond);
	pthread_mutex_unlock(&gMertMutex);
	return hasOutput;
}

static int mert_init(void)
{
	if (gMertHandle != NULL) {
		return 0;
	}

	gMertHandle = mert_aec_create(audioSamplingFrequency_t, 0.00f, (char *)MERT_MODEL_PATH, MERT_MEM_SIZE);
	if (gMertHandle == NULL) {
		IMP_LOG_ERR(TAG, "mert_aec_create failed, model: %s\n", MERT_MODEL_PATH);
		return -1;
	}

	gMertFrameSamples = audioSamplingFrequency_t * MERT_SAMPLE_TIME_MS / 1000;
	gMertMicBuf = (short *)malloc(gMertFrameSamples * sizeof(short));
	gMertRefBuf = (short *)malloc(gMertFrameSamples * sizeof(short));
	gMertOutBuf = (short *)malloc(gMertFrameSamples * sizeof(short));
	gMertLastOutBuf = (short *)malloc(gMertFrameSamples * sizeof(short));
	if (gMertMicBuf == NULL || gMertRefBuf == NULL || gMertOutBuf == NULL || gMertLastOutBuf == NULL) {
		IMP_LOG_ERR(TAG, "malloc mert buffers failed\n");
		free(gMertMicBuf);
		free(gMertRefBuf);
		free(gMertOutBuf);
		free(gMertLastOutBuf);
		gMertMicBuf = NULL;
		gMertRefBuf = NULL;
		gMertOutBuf = NULL;
		gMertLastOutBuf = NULL;
		mert_aec_free(gMertHandle);
		gMertHandle = NULL;
		return -1;
	}

	drc_param_t drc_param;
	drc_param.enable = 0;
	drc_param.thd_low = 500;
	drc_param.thd_high = 30000;
	drc_param.ratio = 0.7f;
	mert_aec_drc_set(gMertHandle, drc_param);

	eq_param_t eq_param;
	eq_param.enable = 0;
	eq_param.mode = 0;
	eq_param.band_num = 20;
	eq_param.freq_low = 600;
	eq_param.freq_high = 8000;
	eq_param.band_value = (float *)gMertEqGainDb;
	mert_aec_eq_set(gMertHandle, eq_param);

	agc_param_t agc_param;
	agc_param.enable = 1;
	agc_param.mode = 1;
	agc_param.gain_maxdb = 20;
	agc_param.target_dbfs = 3;
	agc_param.limi_enable = 1;
	mert_aec_agc_set(gMertHandle, agc_param);

	gMertSkipFrames = 10;
	gMertStopThread = 0;
	gMertRequestPending = 0;
	gMertRequestSamples = 0;
	gMertLastOutSamples = 0;
	gMertLastOutReady = 0;
	if (pthread_create(&gMertTid, NULL, mert_worker_thread, NULL) != 0) {
		IMP_LOG_ERR(TAG, "pthread_create mert worker failed\n");
		free(gMertMicBuf);
		free(gMertRefBuf);
		free(gMertOutBuf);
		free(gMertLastOutBuf);
		gMertMicBuf = NULL;
		gMertRefBuf = NULL;
		gMertOutBuf = NULL;
		gMertLastOutBuf = NULL;
		mert_aec_free(gMertHandle);
		gMertHandle = NULL;
		return -1;
	}
	gMertThreadStarted = 1;
	return 0;
}

static void mert_deinit(void)
{
	if (gMertThreadStarted) {
		pthread_mutex_lock(&gMertMutex);
		gMertStopThread = 1;
		gMertRequestPending = 0;
		pthread_cond_broadcast(&gMertReqCond);
		pthread_mutex_unlock(&gMertMutex);
		pthread_join(gMertTid, NULL);
		gMertThreadStarted = 0;
	}

	if (gMertHandle != NULL) {
		mert_aec_free(gMertHandle);
		gMertHandle = NULL;
	}

	free(gMertMicBuf);
	free(gMertRefBuf);
	free(gMertOutBuf);
	free(gMertLastOutBuf);
	gMertMicBuf = NULL;
	gMertRefBuf = NULL;
	gMertOutBuf = NULL;
	gMertLastOutBuf = NULL;
	gMertFrameSamples = 0;
	gMertSkipFrames = 0;
	gMertStopThread = 0;
	gMertRequestPending = 0;
	gMertRequestSamples = 0;
	gMertLastOutSamples = 0;
	gMertLastOutReady = 0;
	gMertRefEnabled = 0;
}

#endif

Boolean AudioInput::fHaveInitialized = False;//audio
int AudioInput::chnID = 0;
int AudioInput::devID = 1;
int AudioInput::devIDr = 0;
int AudioInput::ptfunc = 0;

static int audio_init(void)
{
	int ret;

	IMPAudioIOAttr attr;
	attr.samplerate = AUDIO_SAMPLE_RATE_16000;
	attr.bitwidth = AUDIO_BIT_WIDTH_16;
	attr.soundmode = AUDIO_SOUND_MODE_MONO;
	attr.frmNum = 40;
	attr.numPerFrm = 640;
	attr.chnCnt = 1;
	ret = IMP_AI_SetPubAttr(AudioInput::devID, &attr);
	if(ret != 0) {
		IMP_LOG_ERR(TAG, "set ai %d attr err: %d\n", AudioInput::devID, ret);
		return -1;
	}
	return 0;
}

static inline int close_stream_file(int fd)
{
	return close(fd);
}

AudioInput* AudioInput::createNew(UsageEnvironment& env, int streamNum) {
	if (!fHaveInitialized) {
		if (!initialize(env)) return NULL;
		fHaveInitialized = True;
	}

	AudioInput *audioInput = new AudioInput(env, streamNum);

	return audioInput;
}

AudioInput::AudioInput(UsageEnvironment& env, int streamNum)
	: Medium(env), fAudioSource(NULL), streamNum(streamNum),
	scheduleTid_a(-1), mAudioStarted(false), mAudioResourceEnabled(false) {
}

AudioInput::~AudioInput() {
}

int AudioInput::pollingStream(void)
{
#ifdef SPEECH_TEST
	if (speech_stop) {
		int ret;
		ret = IMP_AI_PollingFrame(devID, chnID, 1000);
		if (ret < 0) {
			IMP_LOG_ERR(TAG, "Audio Polling stream timeout\n");
			return -1;
		}
	} else {
		/*sleep();*/
	}
#else
	int ret;
	ret = IMP_AI_PollingFrame(devID, chnID, 1000);
	if (ret < 0) {
		IMP_LOG_ERR(TAG, "Audio Polling stream timeout\n");
		return -1;
	}

#endif
	mAudioStarted = true;
	return 0;
}

int AudioInput::acquireFrame(IMPAudioFrame* frame)
{
	if (frame == NULL)
		return -1;
	memset(frame, 0, sizeof(*frame));
	int ret = IMP_AI_GetFrame(devID, chnID, frame, BLOCK);
	if (ret != 0) {
		IMP_LOG_ERR(TAG, "Audio Get Frame Data error: %d\n", ret);
		return -1;
	}
	return 0;
}

int AudioInput::releaseFrame(IMPAudioFrame* frame)
{
	if (frame == NULL)
		return -1;
	int ret = IMP_AI_ReleaseFrame(devID, chnID, frame);
	if (ret != 0)
		IMP_LOG_ERR(TAG, "Audio release frame data error: %d\n", ret);
	return ret;
}

void AudioInput::fillPresentationTime(unsigned int frameLen, struct timeval* timestamp)
{
	if (timestamp == NULL)
		return;
	gettimeofday(timestamp, NULL);
	int timeinc = (int)frameLen * 1000 /
		audioNumChannels_t / (audioSamplingFrequency_t / 1000) / 2;
	while (timestamp->tv_usec < timeinc) {
		timestamp->tv_sec -= 1;
		timeinc -= 1000000;
	}
	timestamp->tv_usec -= timeinc;
}

bool AudioInput::initialize(UsageEnvironment& env) {
	int ret;

	ret = audio_init();
	if (ret < 0)
		return false;

	return true;
}

FramedSource* AudioInput::audioSource() {
	if (fAudioSource == NULL) {
		fAudioSource = new AudioStreamSource(envir(), *this);
	}
	return fAudioSource;
}

int AudioInput::getStream(void* to, unsigned int* len, struct timeval* timestamp, unsigned fMaxSize) {

		int ret;
		IMPAudioFrame frm;
#ifdef SPEECH_TEST
	if (speech_stop) {

		if (!StreamIsOn) {
			free(pData);
			pData = NULL;
			streamOn();
			StreamIsOn = 1;
		}

		ret = IMP_AI_GetFrame(devID, chnID, &frm, BLOCK);
		if(ret != 0) {
			printf("Audio Get Frame Data error\n");
			while(1);
			return -1;
		}

		memmove(to, frm.virAddr, frm.len);

		ret = IMP_AI_ReleaseFrame(devID, chnID, &frm);
		if(ret != 0) {
			IMP_LOG_ERR(TAG, "Audio release frame data error\n");
			return -1;
		}
		*len = frm.len;
	} else {

		if (StreamIsOn) {
			streamOff();
			StreamIsOn  = 0;
		}

		if (!pData){
			pData = malloc(640);
			memset(pData,0,640);
		}
		memmove(to, pData, 640);

		frm.len = 640;
		*len = frm.len;
	}

#else
#ifdef ENABLE_MERT_AEC
	IMPAudioFrame refFrm;
	memset(&refFrm, 0, sizeof(refFrm));
	ret = IMP_AI_GetFrameAndRef(devID, chnID, &frm, &refFrm, BLOCK);
	if(ret != 0) {
		IMP_LOG_ERR(TAG, "Audio Get Frame And Ref Data error\n");
		return -1;
	}

	if (gMertHandle != NULL && gMertOutBuf != NULL && gMertRefBuf != NULL) {
		int sampleCount = frm.len / sizeof(short);
		int refSampleCount = refFrm.len / sizeof(short);
		if (gMertSkipFrames > 0) {
			memmove(to, frm.virAddr, frm.len);
			gMertSkipFrames--;
		} else if (sampleCount > 0 && sampleCount <= gMertFrameSamples && refSampleCount == sampleCount && refFrm.len == frm.len) {
			ret = mert_submit_async((short *)frm.virAddr, (short *)refFrm.virAddr, (short *)to, sampleCount);
			if (ret == 0) {
				/* 还没有可用的 AEC 结果时，先回退使用当前原始 mic 数据。 */
				memmove(to, frm.virAddr, frm.len);
			}
		} else {
			IMP_LOG_ERR(TAG, "MERT ref frame size invalid, mic_samples=%d ref_samples=%d capacity=%d mic_len=%d ref_len=%d\n",
				sampleCount, refSampleCount, gMertFrameSamples, frm.len, refFrm.len);
			memmove(to, frm.virAddr, frm.len);
		}
		*len = frm.len;
	} else {
		memmove(to, frm.virAddr, frm.len);
		*len = frm.len;
	}

	ret = IMP_AI_ReleaseFrame(devID, chnID, &frm);
	if(ret != 0) {
		IMP_LOG_ERR(TAG, "Audio release frame data error\n");
		return -1;
	}
#else
	ret = IMP_AI_GetFrame(devID, chnID, &frm, BLOCK);
	if(ret != 0) {
		IMP_LOG_ERR(TAG, "Audio Get Frame Data error\n");
		return -1;
	}

	memmove(to, frm.virAddr, frm.len);
	*len = frm.len;

	ret = IMP_AI_ReleaseFrame(devID, chnID, &frm);
	if(ret != 0) {
		IMP_LOG_ERR(TAG, "Audio release frame data error\n");
		return -1;
	}
#endif

#endif
	int timeinc;
	gettimeofday(timestamp, NULL);

	/* PR#2665 fix from Robin
	 * Assuming audio format = AFMT_S16_LE
	 * Get the current time
	 * Substract the time increment of the audio oss buffer, which is equal to
	 * buffer_size / channel_number / sample_rate / sample_size ==> 400+ millisec
	 */
	timeinc = (*len) * 1000 / audioNumChannels_t / (audioSamplingFrequency_t/1000) / 2;
	while (timestamp->tv_usec < timeinc)
	{
		timestamp->tv_sec -= 1;
		timeinc -= 1000000;
	} timestamp->tv_usec -= timeinc;

	return 0;
}

int AudioInput::streamOn(void)
{
	int ret = -1;
	int chnID = 0;
	IMPAudioIChnParam chnParam;
	int chnEnabled = 0;
	int chnVol = 60;
	int chnGain = 23;

	ret = IMP_AI_Enable(devID);
	if(ret != 0) {
		IMP_LOG_ERR(TAG, "enable ai %d err\n", devID);
		return -1;
	}

	chnParam.usrFrmDepth = 40;
	chnParam.aecChn = AUDIO_AEC_CHANNEL_FIRST_LEFT;
	ret = IMP_AI_SetChnParam(devID, chnID, &chnParam);
	if(ret != 0) {
		IMP_LOG_ERR(TAG, "set ai %d channel %d attr err: %d\n", devID, chnID, ret);
		goto err_disable_dev;
	}

	ret = IMP_AI_EnableChn(devID, chnID);
	if(ret != 0) {
		IMP_LOG_ERR(TAG, "Audio Record enable channel failed\n");
		goto err_disable_dev;
	}
	chnEnabled = 1;

	/* Step 5: Set audio channel volume. */
	ret = IMP_AI_SetVol(devID, chnID, chnVol);
	if(ret != 0) {
		IMP_LOG_ERR(TAG, "Audio Record set volume failed\n");
		goto err_disable_chn;
	}

	ret = IMP_AI_SetGain(devID, chnID, chnGain);
	if(ret != 0) {
		IMP_LOG_ERR(TAG, "Audio Record set gain failed\n");
		goto err_disable_chn;
	}

#ifdef ENABLE_MERT_AEC
	mAudioStarted = false;
	ret = mert_init();
	if (ret != 0) {
		IMP_LOG_ERR(TAG, "MERT init failed\n");
		goto err_disable_chn;
	}
	ret = ao_loop_init();
	if (ret != 0) {
		IMP_LOG_ERR(TAG, "AO loop init failed\n");
		mert_deinit();
		goto err_disable_chn;
	}
	ret = IMP_AI_EnableAecRefFrame(devID, chnID, 0, 0);
	if (ret != 0) {
		IMP_LOG_ERR(TAG, "IMP_AI_EnableAecRefFrame failed\n");
		ao_loop_deinit();
		mert_deinit();
		goto err_disable_chn;
	}
	gMertRefEnabled = 1;
#endif
	/* 到这里 SDK 侧资源已真正起来（与是否收到首帧无关）：记下来供 streamOff 回收。 */
	mAudioResourceEnabled = true;
	return 0;

err_disable_chn:
	if (chnEnabled) {
		IMP_AI_DisableChn(devID, chnID);
	}
err_disable_dev:
	IMP_AI_Disable(devID);
	return -1;
}

int AudioInput::streamOff(void)
{
	int ret;

	/* 回收条件：只要通道真起来过（mAudioResourceEnabled）就必须回收；
	 * 首帧未到时 mAudioStarted 仍为 false，旧条件会漏回收本次会话的资源。 */
	if (!mAudioStarted && !mAudioResourceEnabled) {
		return 0;
	}
	mAudioStarted = false;

#ifdef ENABLE_MERT_AEC
	if (gMertRefEnabled) {
		ret = IMP_AI_DisableAecRefFrame(devID, chnID, 0, 0);
		if (ret != 0) {
			IMP_LOG_ERR(TAG, "IMP_AI_DisableAecRefFrame failed\n");
		}
		gMertRefEnabled = 0;
	}
	ao_loop_deinit();
	mert_deinit();
#endif

	ret = IMP_AI_DisableChn(devID, chnID);
	if(ret != 0) {
		IMP_LOG_ERR(TAG, "Audio channel disable error\n");
		return -1;
	}

	ret = IMP_AI_Disable(devID);
	if(ret != 0) {
		IMP_LOG_ERR(TAG, "Audio device disable error\n");
		return -1;
	}
	mAudioResourceEnabled = false;

#ifdef SPEECH_TEST
	if (pData)
		free(pData);
#endif

	return 0;
}

int init_list(int list_num)
{
	int i = 0;
	struct audio_list *prve_list = NULL;
	for (i = 0; i < list_num; i++) {
		struct audio_list *list = (struct audio_list *)malloc(sizeof(struct audio_list));
		if (list == NULL) {
			printf("malloc list error, num = %d\n", i);
			return -1;
		}
		list->buffer = (char *)malloc(sizeof(char) * 800);
		if (list->buffer == NULL) {
			printf("malloc list->buffer error, num = %d\n", i);
			return -1;
		}
		memset(list->buffer, 0, 800);
		list->buffer_backup = list->buffer;
		list->count = i;
		list->size = 0;
		list->status = 0;
		if (i == 0) {
			head = list;
			list->next = NULL;
		} else {
			prve_list->next = list;
			list->next = NULL;
		}
		if (i == (list_num - 1)) {
			list->next = head;
		}
		prve_list = list;
	}

	return 0;
}

void deinit_list(int list_num)
{
	struct audio_list * list = head;
	struct audio_list * list_n;
	int i = 0;
	for (i = 0; i < list_num; i++) {
		list_n = list->next;
		free(list->buffer);
		free(list);
		list = list_n;
	}
}

struct audio_list * find_free_list(int num)
{
	int i = 0;
	struct audio_list * list = head;
	for (i = 0; i < AUDIOBUFFERNUM; i++) {
		/*if (list->status == 0)*/
		if (list->count == num)
			break;
		list = list->next;
	}

	if (i == AUDIOBUFFERNUM) {
		printf("num=%d > max num!!!!\n", num);
		return NULL;
	}

	return list;
}

struct audio_list * find_used_list(int num)
{
	int i = 0;
	struct audio_list * list = head;
	for (i = 0; i < AUDIOBUFFERNUM; i++) {
		if (list->count == num)
			break;
		list = list->next;
	}
	if (i == AUDIOBUFFERNUM) {
		printf("audio list all free!!!\n");
		return NULL;
	}

	return list;
}

#if 0
void *audio_write_func(void * arg)
{
	//int size = -1;
	int ret = -1;
	static int found_used_list = 0;
	static int num_used_list = 0;
	struct audio_list *list  = NULL;
	struct audio_list *rlist = NULL;

	usleep(1000 * 1000 * 2);
	IMPAudioFrame frm;
	while(AudioInput::ptfunc) {
		if (!found_used_list) {
			list = find_used_list(num_used_list);
			if (list == NULL) {
				printf("can not find used list!!!\n");
			}
			if (list->status == 1) {
				found_used_list = 1;
				rlist = list;
			}
		}
		if (found_used_list == 1) {
			printf("P: node count = %d\n", rlist->count);
			frm.virAddr = (uint32_t *)rlist->buffer;
			frm.len = rlist->size;
			ret = IMP_AO_SendFrame(AudioInput::devIDr, AudioInput::chnID, &frm, BLOCK);
			if(ret != 0) {
				IMP_LOG_ERR(TAG, "send Frame Data error\n");
				return NULL;
			}
			rlist->status = 0;
			rlist->size   = 0;
			found_used_list = 0;
			num_used_list++;
			if (num_used_list == AUDIOBUFFERNUM)
				num_used_list = 0;
		}
	}
}
#endif

int sock;
void close_sock()
{
	close(sock);
}

void AudioInput::streamRecv(void)
{
	struct sockaddr_in toAddr;
	struct sockaddr_in fromAddr;
	//int recvLen;
	unsigned int addrLen;
	char recvBuffer[800];

	int ret = -1;
	//static int found_free_list = 0;
	/*
	 *ret = init_list(AUDIOBUFFERNUM);
	 *if (ret != 0) {
	 *    printf("init list error\n");
	 *    return;
	 *}
	 */

	sock = socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
	if(sock < 0)
	{
		printf("Socket create error.\r\n");
		exit(0);
	}
	memset(&fromAddr,0,sizeof(fromAddr));

	fromAddr.sin_family=AF_INET;
	fromAddr.sin_addr.s_addr=htonl(INADDR_ANY);
	fromAddr.sin_port = htons(40000);

	int opt = 1;
	setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (const void *)&opt, sizeof(opt));

	struct timeval tv_out;

	tv_out.tv_sec = 1;//wait 1''
	tv_out.tv_usec = 0;
	setsockopt(sock,SOL_SOCKET,SO_RCVTIMEO,&tv_out, sizeof(tv_out));

	if(bind(sock,(struct sockaddr*)&fromAddr,sizeof(fromAddr))<0)
	{
		printf("bind error.\r\n");
		close_sock();
		return;
	}

	IMPAudioIOAttr attr;
	attr.samplerate = AUDIO_SAMPLE_RATE_16000;
	attr.bitwidth = AUDIO_BIT_WIDTH_16;
	attr.soundmode = AUDIO_SOUND_MODE_MONO;
	attr.frmNum = 40;
	attr.numPerFrm = 320;
	attr.chnCnt = 1;
	ret = IMP_AO_SetPubAttr(devIDr, &attr);
	if(ret != 0) {
		IMP_LOG_ERR(TAG, "set ao %d attr err: %d\n", devIDr, ret);
		return;
	}

	ret = IMP_AO_Enable(devIDr);
	if(ret != 0) {
		IMP_LOG_ERR(TAG, "enable ao %d err\n", devIDr);
		return;
	}

	int chnID = 0;
	ret = IMP_AO_EnableChn(devIDr, chnID);
	if(ret != 0) {
		IMP_LOG_ERR(TAG, "Audio play enable channel failed\n");
		return;
	}

	/*
	 *pthread_t thread_id;
	 *if (pthread_create(&thread_id, NULL, audio_write_func, NULL) != 0) {
	 *    printf("Create thread error!\n");
	 *    exit(1);
	 *}
	 */

	ptfunc = 1;
	ret = IMP_AI_EnableAec(devID, chnID, 0, 0);
	if(ret != 0) {
		IMP_LOG_ERR(TAG, "Audio enable aec failed\n");
		return;
	}
	do {
		addrLen = sizeof(toAddr);
		int ss = 0;
recv_again:
		if (!AudioInput::ptfunc)
			break;

		if((ss = recvfrom(sock,recvBuffer, attr.numPerFrm * 2, 0, (struct sockaddr*)&toAddr,&addrLen))<0) {
			printf("recvfrom error.\r\n");
			if (!AudioInput::ptfunc)
				break;
			goto recv_again;
		}

		IMPAudioFrame frm;
		frm.virAddr = (uint32_t *)recvBuffer;
		frm.len = ss;
		ret = IMP_AO_SendFrame(AudioInput::devIDr, AudioInput::chnID, &frm, BLOCK);
		if(ret != 0) {
			printf("\n IMP_AO_SendFrame size = %d, ss = %d\n", frm.len, ss);
			IMP_LOG_ERR(TAG, "send Frame Data error\n");
			return;
		}
	} while(AudioInput::ptfunc);

	ret = IMP_AI_DisableAec(devID, chnID);
	if(ret != 0) {
		IMP_LOG_ERR(TAG, "Audio disable aec failed\n");
		return;
	}

	ret = IMP_AO_DisableChn(devIDr, chnID);
	if(ret != 0) {
		IMP_LOG_ERR(TAG, "Audio channel disable error\n");
		return;
	}

	ret = IMP_AO_Disable(devIDr);
	if(ret != 0) {
		IMP_LOG_ERR(TAG, "Audio device disable error\n");
		return;
	}
	close_sock();
	/*deinit_list(AUDIOBUFFERNUM);*/

	return;
}
