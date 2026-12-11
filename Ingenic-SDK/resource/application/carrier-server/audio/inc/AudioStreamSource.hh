/*
 * Ingenic IMP RTSPServer AudioStreamSource equal to AudioStreamFramer.
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 * Author: Zoro <yakun.li@ingenic.com>
 */

#ifndef H264VIDEOSTREAMSOURCE_HH
#define H264VIDEOSTREAMSOURCE_HH

#include <pthread.h>
#include <semaphore.h>
#include "FramedSource.hh"
#include "AudioInput.hh"

class AudioStreamSource: public FramedSource {
public:
  static AudioStreamSource* createNew(UsageEnvironment& env, AudioInput& input);
  void* captureThreadMain();
  AudioStreamSource(UsageEnvironment& env, AudioInput& input);
  // called only by createNew()
  virtual ~AudioStreamSource();

public:
  EventTriggerId eventTriggerId;


private:
  static void incomingDataHandler(void* clientData);
  void incomingDataHandler1();
  virtual void doGetNextFrame();
  bool isStopping();

private:
  pthread_t capture_tid;
  bool threadStarted;
  sem_t asem;
  pthread_mutex_t frameLock;
  bool frameReady;
  bool stopping;
  IMPAudioFrame heldFrame;
#if defined(ENABLE_MERT_AEC) || defined(SPEECH_TEST)
  /* Transforming modes need a copied output buffer; the default path holds
   * the SDK frame directly and does not allocate this staging buffer. */
  unsigned char* transformedFrame;
  unsigned int transformedFrameCapacity;
  unsigned int transformedFrameLen;
  struct timeval transformedTimestamp;
#endif
  AudioInput& fInput;

protected:
  //Boolean isAudioStreamFramer() const { return True; }
  //unsigned maxFrameSize()  const { return 150000; }
};

#endif
