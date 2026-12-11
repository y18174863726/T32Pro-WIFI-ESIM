/*
 * Shared IMP encoder-FD dispatcher.
 */

#ifndef ENCODERFDDISPATCHER_HH
#define ENCODERFDDISPATCHER_HH

#include <pthread.h>
#include <vector>

// 编码通道 FD 处理器接口。
// 每路 H.264/H.265 Source 都实现该接口，把自己的编码通道 FD 注册到全局调度器。
class EncoderFdHandler {
public:
  virtual ~EncoderFdHandler() {}
  // 返回本路编码通道对应的通知 FD。
  virtual int encoderFd() const = 0;
  // FD 可读时由 dispatcher 线程回调，在该线程内直接 GetStream 并发布一帧。
  virtual void encoderFdReady() = 0;
};

// 全局编码通道 FD 调度器（单例）。
// 用一个后台线程统一 poll 所有编码通道 FD，并直接替每路 Source 取流。
class EncoderFdDispatcher {
public:
  static EncoderFdDispatcher& instance();

  // 注册或注销一路编码通道 FD。
  bool addHandler(EncoderFdHandler* handler);
  void removeHandler(EncoderFdHandler* handler);
  // 暂时摘除该路 FD，停止监听；已持帧、停止取流或暂停时调用。
  void disarm(EncoderFdHandler* handler);
  // 幂等重新挂载该路 FD；发完一帧或恢复取流时调用。
  void rearm(EncoderFdHandler* handler);

private:
  struct Entry {
    EncoderFdHandler* handler;
    int fd;
    bool armed;
  };

  EncoderFdDispatcher();
  static void* threadMain(void* clientData);
  void run();
  // 通过管道唤醒阻塞在 poll() 上的调度线程，让 armed/注册状态变化立即生效。
  void wake();
  void consumeWake();
  // 返回当前仍处于 armed 状态的 FD 回调对象，否则返回 NULL。
  EncoderFdHandler* armedHandlerLocked(int fd) const;

private:
  pthread_t fThread;
  pthread_mutex_t fLock;
  pthread_cond_t fCond;      // 回调完成通知（removeHandler 等待用）
  int fWakePipe[2];
  bool fThreadStarted;
  std::vector<Entry> fEntries;
  // 当前正在回调的对象；removeHandler 发现要移除的对象正在回调时等待它完成，
  // 避免 dispatcher 线程在对象析构后调用 encoderFdReady()（use-after-free）。
  EncoderFdHandler* fBusyHandler;
};

#endif
