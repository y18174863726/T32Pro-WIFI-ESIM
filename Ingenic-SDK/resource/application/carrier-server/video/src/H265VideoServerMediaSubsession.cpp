/*
 * Ingenic IMP RTSPServer subsession equal to H265VideoFileServerMediaSubsession.
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 * Author: Zoro <yakun.li@ingenic.com>
 */

#include "H265VideoServerMediaSubsession.hh"
#include "H265VideoRTPSink.hh"
#include "H265VideoStreamSource.hh"
#include "H265VideoStreamFramer.hh"
#include "H265VideoStreamDiscreteFramer.hh"
#include "CarrierStreamFramer.hh"
#include "ByteStreamFileSource.hh"
#include "VideoInput.hh"
#include "Options.hh"

class CarrierH265VideoRTPSink: public H265VideoRTPSink {
public:
  static CarrierH265VideoRTPSink* createNew(UsageEnvironment& env,
      Groupsock* groupsock, unsigned char payloadType) {
    return new CarrierH265VideoRTPSink(env, groupsock, payloadType);
  }

  unsigned currentTimestamp() const { return fCurrentTimestamp; }

protected:
  CarrierH265VideoRTPSink(UsageEnvironment& env, Groupsock* groupsock,
      unsigned char payloadType)
    : H265VideoRTPSink(env, groupsock, payloadType) {}
};

H265VideoServerMediaSubsession*
H265VideoServerMediaSubsession
::createNew(UsageEnvironment& env, VideoInput& videoInput, unsigned estimatedBitrate) {
	return new H265VideoServerMediaSubsession(env, videoInput, estimatedBitrate);
}

H265VideoServerMediaSubsession
::H265VideoServerMediaSubsession(UsageEnvironment& env, VideoInput& videoInput, unsigned estimatedBitrate)
	: OnDemandServerMediaSubsession(env, True/*reuse the first source*/),
	  fAuxSDPLine(NULL), fDoneFlag(0), fDummyRTPSink(NULL),
	  fVideoInput(videoInput), fRtpTimelineStarted(false),
	  fLastRtpInfoTimestamp(0) {
	fEstimatedKbps = (estimatedBitrate + 500)/1000;
}

H265VideoServerMediaSubsession
::~H265VideoServerMediaSubsession() {
  delete[] fAuxSDPLine;
}

void H265VideoServerMediaSubsession::startStream(
    unsigned clientSessionId, void* streamToken, TaskFunc* rtcpRRHandler,
    void* rtcpRRHandlerClientData, unsigned short& rtpSeqNum,
    unsigned& rtpTimestamp,
    ServerRequestAlternativeByteHandler* serverRequestAlternativeByteHandler,
    void* serverRequestAlternativeByteHandlerClientData) {
	/* With reuseFirstSource, a later PLAY may reuse the already-running source
	 * and therefore never re-enter doGetNextFrame()'s first-run branch. */
	StreamState* streamState = static_cast<StreamState*>(streamToken);
	Destinations* destinations = static_cast<Destinations*>(
		fDestinationsHashTable->Lookup((char const*)clientSessionId));
	H265VideoStreamSource* source =
		dynamic_cast<H265VideoStreamSource*>(fVideoInput.fVideoSource);
	/* Stop the shared sink before attaching a new destination. This clears any
	 * P-frame already buffered by Live555's fragmenter; source-side dropping
	 * alone cannot remove that buffered NAL. All destinations then resume on
	 * the same IDR and RTP timeline. */
	if (streamState != NULL)
		streamState->pause();
	if (source != NULL)
		source->prepareForClientStart();
	else
		(void)fVideoInput.requestKeyFrame();
	if (streamState != NULL) {
		streamState->startPlaying(destinations, clientSessionId,
			rtcpRRHandler, rtcpRRHandlerClientData,
			serverRequestAlternativeByteHandler,
			serverRequestAlternativeByteHandlerClientData);
		CarrierH265VideoRTPSink* sink =
			dynamic_cast<CarrierH265VideoRTPSink*>(streamState->rtpSink());
		if (sink != NULL) {
			const bool sinkHasSentFrame =
				sink->mostRecentPresentationTime().tv_sec != 0 ||
				sink->mostRecentPresentationTime().tv_usec != 0;
			rtpSeqNum = sink->currentSeqNo();
			if (!fRtpTimelineStarted || !sinkHasSentFrame) {
				fLastRtpInfoTimestamp = sink->presetNextTimestamp();
				fRtpTimelineStarted = true;
			} else {
				fLastRtpInfoTimestamp = sink->currentTimestamp();
			}
			rtpTimestamp = fLastRtpInfoTimestamp;
		}
	}
}

static void afterPlayingDummy(void* clientData) {
  H265VideoServerMediaSubsession* subsess = (H265VideoServerMediaSubsession*)clientData;
  subsess->afterPlayingDummy1();
}

void H265VideoServerMediaSubsession::afterPlayingDummy1() {
  // Unschedule any pending 'checking' task:
  envir().taskScheduler().unscheduleDelayedTask(nextTask());
  // Signal the event loop that we're done:
  setDoneFlag();
}

static void checkForAuxSDPLine(void* clientData) {
  H265VideoServerMediaSubsession* subsess = (H265VideoServerMediaSubsession*)clientData;
  subsess->checkForAuxSDPLine1();
}

void H265VideoServerMediaSubsession::checkForAuxSDPLine1() {
  char const* dasl;
  if (fAuxSDPLine != NULL) {
    // Signal the event loop that we're done:
    setDoneFlag();
  } else if (fDummyRTPSink != NULL && (dasl = fDummyRTPSink->auxSDPLine()) != NULL) {
    fAuxSDPLine = strDup(dasl);
    fDummyRTPSink = NULL;

    // Signal the event loop that we're done:
    setDoneFlag();

  } else if (!fDoneFlag) {
    // try again after a brief delay:
    int uSecsToDelay = 100000; // 100 ms
    nextTask() = envir().taskScheduler().scheduleDelayedTask(uSecsToDelay,
			      (TaskFunc*)checkForAuxSDPLine, this);
  }
}

char const* H265VideoServerMediaSubsession::getAuxSDPLine(RTPSink* rtpSink, FramedSource* inputSource) {
  if (fAuxSDPLine != NULL) return fAuxSDPLine; // it's already been set up (for a previous client)

  if (fDummyRTPSink == NULL) { // we're not already setting it up for another, concurrent stream
    // Note: For H265 video files, the 'config' information ("profile-level-id" and "sprop-parameter-sets") isn't known
    // until we start reading the file.  This means that "rtpSink"s "auxSDPLine()" will be NULL initially,
    // and we need to start reading data from our file until this changes.
    fDummyRTPSink = rtpSink;

    // Start reading the file:
    fDummyRTPSink->startPlaying(*inputSource, afterPlayingDummy, this);

    // Check whether the sink's 'auxSDPLine()' is ready:
    checkForAuxSDPLine(this);
  }
  envir().taskScheduler().doEventLoop(&fDoneFlag);
  return fAuxSDPLine;
}

FramedSource* H265VideoServerMediaSubsession::createNewStreamSource(unsigned /*clientSessionId*/, unsigned& estBitrate) {
	estBitrate = fEstimatedKbps;
	fRtpTimelineStarted = false;
	fLastRtpInfoTimestamp = 0;

	// Create a framer for the Video Elementary Stream:
	FramedSource* src = fVideoInput.videoSource();
	if (src == NULL) {
		/* 源不可用（streamOn/注册失败）：返回 NULL，live555 会拒掉这次 SETUP，
		 * 而不是带着取不到帧的源进入 PLAY（旧实现此处会 abort 整个进程）。 */
		envir() << "createNewStreamSource: stream unavailable, reject SETUP\n";
		return NULL;
	}
	/* 用载体自己的 framer：上游 source 由 VideoInput 拥有并在会话间复用，
	 * 不能让 live555 的 FramedFilter 析构把它一起关掉（见 CarrierStreamFramer.hh）。 */
	return CarrierH265StreamFramer::createNew(envir(), src);
}

/* 显式覆写：会话拆除时走基类实现，确保本次会话的 source/framer 被真正删除回收。 */
void H265VideoServerMediaSubsession::deleteStream(unsigned clientSessionId, void*& streamToken) {
	OnDemandServerMediaSubsession::deleteStream(clientSessionId, streamToken);
}

RTPSink* H265VideoServerMediaSubsession
::createNewRTPSink(Groupsock* rtpGroupsock,
		   unsigned char rtpPayloadTypeIfDynamic,
		   FramedSource* /*inputSource*/) {
	OutPacketBuffer::increaseMaxSizeTo(gconf_Main_VideoWidth * gconf_Main_VideoHeight * 2);
	return CarrierH265VideoRTPSink::createNew(envir(), rtpGroupsock,
		rtpPayloadTypeIfDynamic);
}
