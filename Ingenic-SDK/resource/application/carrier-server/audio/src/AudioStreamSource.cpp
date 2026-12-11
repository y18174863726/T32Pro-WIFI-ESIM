/*
 * Ingenic IMP RTSPServer AudioStreamSource
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 * Author: Zoro <yakun.li@ingenic.com>
 */

#include <errno.h>
#include <unistd.h>
#include <termios.h>
#include <stdio.h>
#include <signal.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <string.h>
#include <stdlib.h>

#include <imp/imp_log.h>
#include <imp/imp_common.h>
#include <imp/imp_system.h>
#include <imp/imp_utils.h>
#include <imp/imp_framesource.h>

#include "Options.hh"
#include "AudioStreamSource.hh"

static void* AudioCaptureThread(void *p);

/* 降低音频采集线程优先级，避免影响视频 RTP 发送。 */
static void set_audio_thread_nice(int niceValue)
{
	long tid = syscall(SYS_gettid);
	if (tid > 0) {
		setpriority(PRIO_PROCESS, (id_t)tid, niceValue);
	}
}

AudioStreamSource*
AudioStreamSource::createNew(UsageEnvironment& env, AudioInput& input)
{
	AudioStreamSource* newSource = new AudioStreamSource(env, input);

	return newSource;
}

AudioStreamSource::AudioStreamSource(UsageEnvironment& env, AudioInput& input)
	: FramedSource(env), eventTriggerId(0), threadStarted(false), frameReady(false),
	  stopping(false), fInput(input) {
	eventTriggerId = envir().taskScheduler().createEventTrigger(incomingDataHandler);

	sem_init(&asem, 0, 0);
	pthread_mutex_init(&frameLock, NULL);
	memset(&heldFrame, 0, sizeof(heldFrame));
#if defined(ENABLE_MERT_AEC) || defined(SPEECH_TEST)
	transformedFrameCapacity = 150000;
	transformedFrame = (unsigned char *)malloc(transformedFrameCapacity);
	transformedFrameLen = 0;
	memset(&transformedTimestamp, 0, sizeof(transformedTimestamp));
	if (transformedFrame == NULL)
		envir() << "Audio transformed frame buffer allocation failed\n";
#endif

	int error;
	error = pthread_create(&capture_tid, NULL, AudioCaptureThread, this);
	if (error) {
		envir() << "AudioCaptureThread create error:" << strerror(error);
	} else {
		threadStarted = true;
	}

	//fInput.streamOn();
}

static void* AudioCaptureThread(void *p) {
	AudioStreamSource *ass = (AudioStreamSource *)p;

	return ass->captureThreadMain();
}

void* AudioStreamSource::captureThreadMain() {
	int ret = -1;
	/* 音频采集线程低于视频出流优先级，防止次码流被抢占降帧。 */
	set_audio_thread_nice(5);
	ret = fInput.streamOn();
	if (ret < 0) {
		envir() << "Audio streamOn failed\n";
		return NULL;
	}
	while (1) {
		sem_wait(&asem);
		if (isStopping())
			break;

		int old_state;

		/* GetFrame and ReleaseFrame must remain paired in this worker. */
		pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &old_state);
		while (!isStopping()) {
			ret = fInput.pollingStream();
			if (ret == 0)
				break;
			envir() << "Audio Polling Timeout, retrying\n";
		}
		if (isStopping()) {
			pthread_setcancelstate(old_state, NULL);
			break;
		}
#if defined(ENABLE_MERT_AEC) || defined(SPEECH_TEST)
		if (transformedFrame == NULL) {
			pthread_setcancelstate(old_state, NULL);
			continue;
		}
		ret = fInput.getStream(transformedFrame, &transformedFrameLen,
				&transformedTimestamp, transformedFrameCapacity);
#else
		/* Fill the member object directly so ReleaseFrame receives the exact
		 * structure returned by the corresponding GetFrame call. */
		ret = fInput.acquireFrame(&heldFrame);
#endif

		pthread_setcancelstate(old_state, NULL);
		if (ret < 0) {
			continue;
		}
#if !defined(ENABLE_MERT_AEC) && !defined(SPEECH_TEST)
		if (heldFrame.virAddr == NULL || heldFrame.len <= 0) {
			envir() << "Audio capture returned invalid SDK frame\n";
			fInput.releaseFrame(&heldFrame);
			continue;
		}
#endif

		pthread_mutex_lock(&frameLock);
		if (stopping) {
			pthread_mutex_unlock(&frameLock);
#if !defined(ENABLE_MERT_AEC) && !defined(SPEECH_TEST)
			fInput.releaseFrame(&heldFrame);
#endif
			break;
		}
		frameReady = true;
		pthread_mutex_unlock(&frameLock);

		if (eventTriggerId != 0) {
			envir().taskScheduler().triggerEvent(eventTriggerId, this);
		}
	}

	return NULL;
}

AudioStreamSource::~AudioStreamSource() {
	pthread_mutex_lock(&frameLock);
	stopping = true;
	pthread_mutex_unlock(&frameLock);
	if (threadStarted) {
		pthread_cancel(capture_tid);
		pthread_join(capture_tid, NULL);
		threadStarted = false;
	}
	envir().taskScheduler().deleteEventTrigger(eventTriggerId);
	eventTriggerId = 0;
	sem_destroy(&asem);
	pthread_mutex_lock(&frameLock);
#if !defined(ENABLE_MERT_AEC) && !defined(SPEECH_TEST)
	if (frameReady) {
		fInput.releaseFrame(&heldFrame);
		frameReady = false;
	}
#endif
	pthread_mutex_unlock(&frameLock);
	pthread_mutex_destroy(&frameLock);
#if defined(ENABLE_MERT_AEC) || defined(SPEECH_TEST)
	free(transformedFrame);
	transformedFrame = NULL;
#endif
	fInput.streamOff();
	fInput.fAudioSource = NULL;
}

void AudioStreamSource::incomingDataHandler(void* clientData) {
	((AudioStreamSource*)clientData)->incomingDataHandler1();
}

void AudioStreamSource::incomingDataHandler1() {
	pthread_mutex_lock(&frameLock);
	if (!frameReady || !isCurrentlyAwaitingData()) {
		pthread_mutex_unlock(&frameLock);
		return;
	}
	#if defined(ENABLE_MERT_AEC) || defined(SPEECH_TEST)
	unsigned int frameLen = transformedFrameLen;
	unsigned int copyLen = frameLen > fMaxSize ? fMaxSize : frameLen;
	memcpy((void *)fTo, transformedFrame, copyLen);
	fNumTruncatedBytes = frameLen - copyLen;
	fPresentationTime = transformedTimestamp;
#else
	unsigned int frameLen = heldFrame.len;
	unsigned int copyLen = frameLen > fMaxSize ? fMaxSize : frameLen;
	/* FramedSource requires the producer to fill Live555's destination buffer;
	 * this is the single unavoidable copy in the default audio path. */
	memcpy((void *)fTo, (void *)heldFrame.virAddr, copyLen);
	fInput.fillPresentationTime(frameLen, &fPresentationTime);
	fInput.releaseFrame(&heldFrame);
	fNumTruncatedBytes = frameLen - copyLen;
	#endif
	fFrameSize = copyLen;
	frameReady = false;
	pthread_mutex_unlock(&frameLock);
	afterGetting(this);
}

bool AudioStreamSource::isStopping() {
	pthread_mutex_lock(&frameLock);
	bool value = stopping;
	pthread_mutex_unlock(&frameLock);
	return value;
}

void AudioStreamSource::doGetNextFrame() {
	if (isStopping())
		return;
	pthread_mutex_lock(&frameLock);
	bool ready = frameReady;
	pthread_mutex_unlock(&frameLock);
	if (ready)
		envir().taskScheduler().triggerEvent(eventTriggerId, this);
	else
		sem_post(&asem);
}
