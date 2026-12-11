/*
 * IMP解码功能头文件。
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __IMP_DECODER_H__
#define __IMP_DECODER_H__

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

/**
 * @file
 * IMP解码器头文件
 */

/**
 * @defgroup IMP_Decoder
 * @ingroup imp
 * @brief 视频解码模块，当前只支持JPEG解码
 * @{
 */

/**
 * 定义解码器属性
 */
typedef struct {
	IMPPayloadType		decType;		/**< 输入码流类型，接口仅支持 PT_JPEG */
	uint32_t			maxWidth;		/**< 解码输出帧允许的最大宽度，用于内部缓冲区申请；创建时按16对齐配置JPEG解码器，按128对齐申请内部帧缓冲 */
	uint32_t			maxHeight;		/**< 解码输出帧允许的最大高度，用于内部缓冲区申请；创建时按8对齐配置JPEG解码器，按 maxHeight * 2 后16对齐申请内部帧缓冲 */
	IMPPixelFormat		pixelFormat;	/**< 解码输出帧像素格式；接口支持 BAYER_BGGR8/BAYER_RGGB8/BAYER_GBRG8/BAYER_GRBG8 */
	uint32_t			nrKeepStream;	/**< 解码器内部同时保留的码流/输出缓冲区个数，也决定可并发排队的在途解码任务数，必须大于0 */
	uint32_t			frmRateNum;		/**< 内部解码节拍的帧率分子，接口不能为0 */
	uint32_t			frmRateDen;		/**< 内部解码节拍的帧率分母；建议大于0，0会使内部tick线程无间隔轮询 */
} IMPDecoderAttr;

/**
 * 定义解码通道属性
 */
typedef struct {
	IMPDecoderAttr		decAttr;		/**< 解码器属性 */
} IMPDecoderCHNAttr;

/**
 * 定义解码帧数据属性
 */
typedef struct {
	int					i_payload;		/**< 输入码流长度，单位byte，必须大于0，且不能超过通道内部输入缓冲区大小 */
	uint8_t				*p_payload;		/**< 输入码流数据指针，SendStreamTimeout 会在返回前完成一次内部拷贝 */
	int64_t				timeStamp;		/**< 输入码流时间戳，单位us */
} IMPDecoderNal;

/**
 * 定义解码器码流属性
 */
typedef struct {
	IMPDecoderNal	decoderNal; /**< 解码帧数据结构体 */
} IMPDecoderStream;

/**
 * @fn int IMP_Decoder_CreateChn(int decChn, const IMPDecoderCHNAttr *attr)
 *
 * 创建解码通道
 *
 * @param[in] decChn 解码通道号,取值范围: [0, @ref NR_MAX_DEC_CHN - 1]
 * @param[in] attr 解码通道属性指针
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 当前仅支持JPEG解码；创建时会按 nrKeepStream 申请同数量的内部码流副本和输出帧缓冲区，并启动工作线程和tick线程。
 * @remark 内部单个输入码流/输出帧缓冲区大小为 ALIGN(maxWidth, 128) * ALIGN(maxHeight * 2, 16)。
 * @remark pixelFormat 需为接口支持的格式，nrKeepStream 和 frmRateNum 不能为0；frmRateDen 建议大于0。
 * @attention attr 必须有效；同一解码通道在销毁前不能重复创建。典型调用顺序为
 * IMP_Decoder_CreateChn -> IMP_Decoder_StartRecvPic -> IMP_Decoder_SendStreamTimeout
 * -> IMP_Decoder_PollingFrame -> IMP_Decoder_GetFrame -> IMP_Decoder_ReleaseFrame
 * -> IMP_Decoder_StopRecvPic -> IMP_Decoder_DestroyChn。
 */
int IMP_Decoder_CreateChn(int decChn, const IMPDecoderCHNAttr *attr);

/**
 * @fn int IMP_Decoder_DestroyChn(int decChn)
 *
 * 销毁解码通道
 *
 * @param[in] decChn 解码通道号,取值范围: [0, @ref NR_MAX_DEC_CHN - 1]
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 销毁时会终止内部线程并释放该通道持有的所有码流副本与输出帧缓冲区。
 * @attention 调用前应先停止接收，并归还所有通过 @ref IMP_Decoder_GetFrame
 * 获取的帧；调用后，之前获得的帧指针立即失效。
 */
int IMP_Decoder_DestroyChn(int decChn);

/**
 * @fn int IMP_Decoder_StartRecvPic(int decChn)
 *
 * 开启解码通道接收图像
 *
 * @param[in] decChn 解码通道号,取值范围: [0, @ref NR_MAX_DEC_CHN - 1]
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 开启后内部节拍线程才会按 frmRateNum / frmRateDen 调度解码任务。
 * @remark 重复调用只会再次设置接收标志，不会清空已有队列。
 *
 * @attention 如果通道未创建，则返回失败。调用前无需绑定系统链路；解码器通过
 * IMP_Decoder_SendStreamTimeout 主动送入JPEG码流。
 */
int IMP_Decoder_StartRecvPic(int decChn);

/**
 * @fn int IMP_Decoder_StopRecvPic(int decChn)
 *
 * 停止解码通道接收图像
 *
 * @param[in] decChn 解码通道号,取值范围: [0, @ref NR_MAX_DEC_CHN - 1]
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 停止后仅关闭新的解码调度，不会销毁通道，也不会主动回收已排队的数据。
 * 已经进入busy/done队列的节点仍需要继续取出并Release，或在销毁通道时整体释放。
 *
 * @attention 如果通道未创建，则返回失败。停止后仍应继续释放已经通过
 * @ref IMP_Decoder_GetFrame 取出的帧；停止不等于销毁通道。
 */
int IMP_Decoder_StopRecvPic(int decChn);

/**
 * @fn int IMP_Decoder_SendStreamTimeout(int decChn, IMPDecoderStream *stream, uint32_t timeoutMsec)
 *
 * 发送需解码数据
 *
 * @param[in] decChn 解码通道号,取值范围: [0, @ref NR_MAX_DEC_CHN - 1]
 * @param[in] stream 需解码的数据流结构体指针，不能为NULL
 * @param[in] timeoutMsec 等待空闲输入缓冲区的超时时间，单位ms
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 接口会在返回前把 stream->decoderNal.p_payload 复制到通道内部缓冲区；返回后调用者可释放或复用输入码流缓冲。
 * @remark 成功返回只表示码流已排入内部busy队列，不表示已经完成解码；成功解码后，输出帧的时间戳继承自 stream->decoderNal.timeStamp。
 * @remark timeoutMsec 是等待空闲输入缓冲区的相对等待时间，单位ms；0表示不等待可用输入缓冲区。
 *
 * @attention 接口仅支持JPEG码流；应在IMP_Decoder_StartRecvPic后调用，否则码流会滞留在内部队列，直到缓存耗尽或重新开始接收；如果通道未创建，则返回失败。
 * @attention stream 和 stream->decoderNal.p_payload 必须有效；i_payload 不能超过创建通道时按 maxWidth/maxHeight 计算出的内部缓冲区大小，接口内部不会额外检查长度。
 */
int IMP_Decoder_SendStreamTimeout(int decChn, IMPDecoderStream *stream, uint32_t timeoutMsec);

/**
 * @fn int IMP_Decoder_PollingFrame(int decChn, uint32_t timeoutMsec)
 *
 * 轮询解码码流缓存
 *
 * @param[in] decChn 解码通道号,取值范围: [0, @ref NR_MAX_DEC_CHN - 1]
 * @param[in] timeoutMsec 超时时间 单位ms
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 成功返回后，可调用 @ref IMP_Decoder_GetFrame 获取对应输出帧。
 * @remark timeoutMsec 是等待已解码帧的相对等待时间，单位ms；0表示不等待已解码帧。
 * @remark 当前实现成功返回时会消费一个done信号；成功后应调用且只调用一次
 * @ref IMP_Decoder_GetFrame 取出对应帧。多线程同时轮询/取帧需要调用者自行串行化。
 *
 * @attention 如果通道未创建，则返回失败。成功返回会消费一次done信号，必须紧接着调用
 * @ref IMP_Decoder_GetFrame 获取对应帧；如果放弃取帧，后续轮询/取帧计数会失配。
 */
int IMP_Decoder_PollingFrame(int decChn, uint32_t timeoutMsec);

/**
 * @fn int IMP_Decoder_GetFrame(int decChn, IMPFrameInfo **frame)
 *
 * 获取解码码流
 *
 * @param[in] decChn 解码通道号,取值范围: [0, @ref NR_MAX_DEC_CHN - 1]
 * @param[out] frame 解码输出帧指针的输出参数
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 成功时 *frame 指向解码器内部维护的 IMPFrameInfo。
 * @remark 本接口不等待解码完成；应先调用 @ref IMP_Decoder_PollingFrame
 * 并确认成功，否则done队列为空时会返回失败。
 * @remark 接口返回的宽/高可能是对齐后的输出步幅/行数尺寸，不一定等于JPEG可视宽高。
 *
 * @attention frame 必须为有效输出指针；*frame 由解码器内部申请和复用，调用者不要自行释放；使用完成后必须通过同一通道调用 @ref IMP_Decoder_ReleaseFrame 归还原始指针。
 */
int IMP_Decoder_GetFrame(int decChn, IMPFrameInfo **frame);

/**
 * @fn int IMP_Decoder_ReleaseFrame(int decChn, IMPFrameInfo *frame)
 *
 * 释放码流缓存
 *
 * @param[in] decChn 解码通道号,取值范围: [0, @ref NR_MAX_DEC_CHN - 1]
 * @param[in] frame 解码码流结构体指针，不能为NULL
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remark 该接口将解码输出帧归还给解码通道复用，并释放一个空闲输入/输出缓冲槽位。
 *
 * @attention frame 必须是 @ref IMP_Decoder_GetFrame 返回的原始指针，且只能释放一次；传入NULL或其他指针的行为未定义。
 */
int IMP_Decoder_ReleaseFrame(int decChn, IMPFrameInfo *frame);

/**
 * @}
 */

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __IMP_DECODER_H__ */
