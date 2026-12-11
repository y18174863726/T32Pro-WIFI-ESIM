/*
 * 载体专用 framer：析构时与上游 source 脱钩，不把上游一起关掉。
 *
 * 背景：live555 的 FramedFilter 析构会 Medium::close(fInputSource)，即"连带关闭上游"。
 * 但载体的上游 source（VideoInput::fVideoSource）是**跨会话长期复用**的、由 VideoInput
 * 拥有并负责释放的；一旦被 live555 连带关闭，随后任何仍持有它的 sink 链再取帧就是
 * use-after-free。
 *
 * 现场（10.3.50.32 / 10.3.50.33，同一时刻同一种崩溃）：
 *   崩点 FramedSource::getNextFrame() 里访问 this 的 UsageEnvironment 引用时，
 *   32 那台该位置已是 ASCII "1//:"（对象内存被回收后复用成了字符串缓冲），
 *   33 那台 env 的 vtable 槽读出 0x3fd00000（1021MB 野地址）→ jalr 跳过去。
 *   两台的 ra 都是 H264or5VideoStreamDiscreteFramer::doGetNextFrame()+0x38，
 *   即"framer 还活着、它手里的上游 source 已经死了"。
 *
 * live555 为这种所有权场景提供了 FramedFilter::detachInputSource()
 * （其头文件注释原文：Call before destruction if you want to prevent the destructor
 *  from closing the input source），它会先让上游 stopGettingFrames() 再摘掉引用。
 * 这里在析构里调用它，把上游的释放权交还 VideoInput。
 *
 * 这里必须在派生 framer 的析构函数体内调用；如果等到基类
 * FramedFilter::~FramedFilter() 才处理，基类已经执行 Medium::close()，
 * 上游 source 的悬空访问仍然会发生。
 *
 * 副作用（正向）：共享 source 不再随每个会话断开而被销毁重建，
 * 也避免了 VideoInput::videoSource() 注释里提到的 "每次 SETUP 都 new 会让
 * 旧 source 及其 live555 eventTrigger 泄漏" 那条路。
 */

#ifndef _CARRIER_STREAM_FRAMER_HH
#define _CARRIER_STREAM_FRAMER_HH

#include "H264VideoStreamDiscreteFramer.hh"
#include "H265VideoStreamDiscreteFramer.hh"

class CarrierH264StreamFramer: public H264VideoStreamDiscreteFramer {
protected:
  CarrierH264StreamFramer(UsageEnvironment& env, FramedSource* inputSource)
      : H264VideoStreamDiscreteFramer(env, inputSource) {}

public:
  static CarrierH264StreamFramer* createNew(UsageEnvironment& env,
                                            FramedSource* inputSource) {
    return new CarrierH264StreamFramer(env, inputSource);
  }

  virtual ~CarrierH264StreamFramer() { detachInputSource(); }
};

class CarrierH265StreamFramer: public H265VideoStreamDiscreteFramer {
protected:
  CarrierH265StreamFramer(UsageEnvironment& env, FramedSource* inputSource)
      : H265VideoStreamDiscreteFramer(env, inputSource) {}

public:
  static CarrierH265StreamFramer* createNew(UsageEnvironment& env,
                                            FramedSource* inputSource) {
    return new CarrierH265StreamFramer(env, inputSource);
  }

  virtual ~CarrierH265StreamFramer() { detachInputSource(); }
};

#endif
