/*
 * Ingenic IMP RTSPServer H265VideoStreamSource equal to H265VideoStreamFramer.
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 * Author: Zoro <yakun.li@ingenic.com>
 */

#ifndef H265VIDEOSTREAMSOURCE_HH
#define H265VIDEOSTREAMSOURCE_HH

#include <pthread.h>
#include <sys/time.h>
#include "EncoderFdDispatcher.hh"
#include "FramedSource.hh"
#include "VideoInput.hh"

class H265VideoStreamSource: public FramedSource, public EncoderFdHandler {
public:
  static H265VideoStreamSource* createNew(UsageEnvironment& env, VideoInput& input);
  H265VideoStreamSource(UsageEnvironment& env, VideoInput& input);
  // called only by createNew()
  virtual ~H265VideoStreamSource();
  virtual int encoderFd() const { return fEncoderFd; }
  // dispatcher 线程回调：GetStream(0) 并发布一帧。
  virtual void encoderFdReady();
  // 新 RTSP 客户端开始 PLAY 时，丢弃旧 GOP 并从下一个 IDR 起播。
  void prepareForClientStart();
  // streamOn + dispatcher 注册都成功才算可用；否则本次会话会被拒掉，
  // 但进程继续服务其他会话（旧实现在这里 abort() 会导致整进程退出）。
  bool isUsable() const { return fStreamOnOk && fRegistered; }

public:
  EventTriggerId eventTriggerId;


private:
  static void incomingDataHandler(void* clientData);
  void incomingDataHandler1();
  virtual void doGetNextFrame();
  virtual void doStopGettingFrames();
  int deliverNextPacket();
  // 等关键帧期间的 IDR 重发（节流，需在 frameLock 内调用）。
  void maybeReRequestKeyFrameLocked();

private:
  VideoInput& fInput;
  int fEncoderFd;
  // 保护 streamFrameHeld、curPackIndex、fConsumerWaiting、fDropUntilKeyFrame、
  // fGettingFrames 等跨线程状态。
  pthread_mutex_t frameLock;
  // Live555 当前正在等待数据。
  bool fConsumerWaiting;
  // 丢帧后丢弃非关键帧，直到收到关键帧。
  bool fDropUntilKeyFrame;
  // Live555 是否处于正常取流状态；停止或暂停时为 false。
  bool fGettingFrames;
  // streamOn / dispatcher 注册是否成功（失败时本会话不可用，见 isUsable()）。
  bool fStreamOnOk;
  bool fRegistered;
  // 等关键帧期间重发 IDR 的节流时间戳。
  struct timeval fLastIdrReq;
  // 起播准备（释放残留帧 + 请求 IDR）待 dispatcher 线程执行。
  // 这两步都是 SDK 调用，绝不能在 live555 线程里做（见 prepareForClientStart）。
  bool fPendingStartSdk;

protected:
  Boolean isH265VideoStreamFramer() const { return True; }
  unsigned maxFrameSize()  const { return 150000; }
};

#endif
