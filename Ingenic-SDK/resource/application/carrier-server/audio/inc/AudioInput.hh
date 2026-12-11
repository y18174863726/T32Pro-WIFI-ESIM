/*
 * Ingenic IMP RTSPServer AudioInput.hh
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 * Author: Zoro <yakun.li@ingenic.com>
 */

#ifndef __AUDIOINPUT_HH__
#define __AUDIOINPUT_HH__

using namespace std;

#include <pthread.h>
#include <MediaSink.hh>
#include <semaphore.h>
#include <imp/imp_audio.h>

class AudioInput: public Medium {
public:
  static AudioInput* createNew(UsageEnvironment& env, int streamNum = 0);
  FramedSource* audioSource();

  // 兼容旧调用：获取、拷贝并释放一帧 PCM。
  int getStream(void* to, unsigned int* len, struct timeval* timestamp, unsigned fMaxSize);
  // 独立采集线程使用。成功后 SDK 帧保持有效，必须调用 releaseFrame。
  int acquireFrame(IMPAudioFrame* frame);
  int releaseFrame(IMPAudioFrame* frame);
  void fillPresentationTime(unsigned int frameLen, struct timeval* timestamp);
  // 等待 AI 通道有一帧可取。
  int pollingStream(void);
  int streamOn(void);//audio
  int streamOff(void);//audio
  static void streamRecv(void);//audio
  static int chnID;
  static int devID;
  static int devIDr;
  static int ptfunc;

public:

  FramedSource* fAudioSource;

private:
  AudioInput(UsageEnvironment& env, int streamNum = 0);
  virtual ~AudioInput();
  static bool initialize(UsageEnvironment& env);//audio

private:
  static Boolean fHaveInitialized;//audio
  int streamNum;
  pthread_t scheduleTid_a;//audio
  bool mAudioStarted;
  // streamOn 成功但尚未首帧时，mAudioStarted 仍为 false；用于完整回收资源。
  bool mAudioResourceEnabled;
};

#endif
