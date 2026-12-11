/*
 * Ingenic IMP RTSPServer subsession equal to AudioFileServerMediaSubsession.
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 * Author: Zoro <yakun.li@ingenic.com>
 */

#include <stdio.h>
#include "AudioServerMediaSubsession.hh"
#include "AudioRTPSink.hh"
#include "ByteStreamFileSource.hh"
#include "AudioInput.hh"
#include "AudioRTPCommon.hh"

AudioServerMediaSubsession*
AudioServerMediaSubsession
::createNew(UsageEnvironment& env, AudioInput& audioInput, unsigned estimatedBitrate) {
	return new AudioServerMediaSubsession(env, audioInput, estimatedBitrate);
}

AudioServerMediaSubsession
::AudioServerMediaSubsession(UsageEnvironment& env, AudioInput& audioInput, unsigned estimatedBitrate)
	: OnDemandServerMediaSubsession(env, True/*reuse the first source*/),
	  fAudioInput(audioInput) {
	fEstimatedKbps = (estimatedBitrate + 500)/1000;
}

AudioServerMediaSubsession
::~AudioServerMediaSubsession() {
}

FramedSource* AudioServerMediaSubsession::createNewStreamSource(unsigned /*clientSessionId*/, unsigned& estBitrate) {
	estBitrate = fEstimatedKbps;

	return createAudioSource(envir(), fAudioInput.audioSource());
}

/* 显式覆写：会话拆除时走基类实现，确保本次会话的 source 被真正删除回收。 */
void AudioServerMediaSubsession::deleteStream(unsigned clientSessionId, void*& streamToken) {
	OnDemandServerMediaSubsession::deleteStream(clientSessionId, streamToken);
}

RTPSink* AudioServerMediaSubsession
::createNewRTPSink(Groupsock* rtpGroupsock,
		   unsigned char rtpPayloadTypeIfDynamic,
		   FramedSource* /*inputSource*/) {
	return createAudioRTPSink(envir(), rtpGroupsock, rtpPayloadTypeIfDynamic);
}
