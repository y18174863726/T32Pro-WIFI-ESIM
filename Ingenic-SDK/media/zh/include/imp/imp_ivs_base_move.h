/*
 * IMP移动侦测功能头文件。
 *
 * Copyright (C) 2016 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __IMP_IVS_BASE_MOVE_H__
#define __IMP_IVS_BASE_MOVE_H__

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

#define IMP_IVS_MOVE_MAX_ROI_CNT	52

#include <imp/imp_ivs.h>

/**
 * @file
 * IMP IVS 移动侦测模块
 */

/**
 * @defgroup MoveDetection
 * @ingroup IMP_IVS
 * @brief 移动侦测接口
 * @{
 */

/**
 * 基本移动侦测算法的输入结构体
 */
typedef struct {
	int             skipFrameCnt;                       /**< 隔帧检测的个数，必须 >= 0；实际检测间隔为 skipFrameCnt + 1 */
	int             referenceNum;                      /**< 参考帧距离，表示相对于当前帧向前追溯的帧数，必须 > 0 */
	int             sadMode;                           /**< SAD 模式；接口仅支持 0，即按 8x8 块 输出结果图 */
	int             sense;                             /**< 灵敏度，范围 0~3，值越大越灵敏 */
	IMPFrameInfo    frameInfo;                         /**< 帧尺寸信息，只需要配置 width 和 height */

} IMP_IVS_BaseMoveParam;

/**
 * 基本移动侦测算法的输出结构体
 */
typedef struct {
	int ret;										/**< 检测返回值 */
	uint8_t* data;								/**< 结果图缓冲区，由算法内部维护；调用者不能释放，下一次复用同一结果槽后内容可能被覆盖 */
	int datalen;								/**< data 的 byte 长度；当前 8x8 模式下为每个 8x8 块 输出 1 byte */
	int64_t timeStamp;	/**< 帧时间戳，单位 us，继承自输入 frame */
} IMP_IVS_BaseMoveOutput;

/**
 * 创建移动侦测接口资源
 *
 * @fn IMPIVSInterface *IMP_IVS_CreateBaseMoveInterface(IMP_IVS_BaseMoveParam *param);
 *
 * @param[in] param 移动侦测算法的输入结构体参数
 *
 * @retval 非NULL 成功,返回移动侦测算法接口指针句柄
 * @retval NULL 失败
 *
 * @remark 接口内部会复制 param，并将输入像素格式固定为 PIX_FMT_NV12。
 * IVS通道初始化后，算法内部维护6个结果槽，每个槽的 data 长度按
 * frameInfo.width * frameInfo.height / 64 分配；IMP_IVS_GetResult 返回内部结果指针，
 * IMP_IVS_ReleaseResult 对该算法当前不释放额外资源。
 *
 * @attention param 不能为空，且接口会直接解引用它。skipFrameCnt 必须 >=0，
 * referenceNum 必须 >0，sadMode 当前仅支持0，sense 支持0~3。接口会把
 * param->frameInfo.height 向上按 16 对齐，并把对齐后的值写回 param 后再复制；
 * 如需保留原始高度，调用前备份该字段。
 */
IMPIVSInterface *IMP_IVS_CreateBaseMoveInterface(IMP_IVS_BaseMoveParam *param);

/**
 * 销毁移动侦测接口资源
 *
 * @fn void IMP_IVS_DestroyBaseMoveInterface(IMPIVSInterface *baseMoveInterface);
 *
 * @param[in] baseMoveInterface 移动侦测算法接口指针句柄
 *
 * @retval 无返回值
 *
 * @attention 确认无 IVS 通道使用该接口后再销毁；接口仅释放接口对象本身。
 * @attention 典型顺序是先 @ref IMP_IVS_StopRecvPic、释放所有结果、@ref IMP_IVS_UnRegisterChn、
 * @ref IMP_IVS_DestroyChn，再调用本接口。销毁后 baseMoveInterface 及其 param 指针均失效。
 */
void IMP_IVS_DestroyBaseMoveInterface(IMPIVSInterface *baseMoveInterface);


#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */
#endif /* __IMP_IVS_BASE_MOVE_H__ */
