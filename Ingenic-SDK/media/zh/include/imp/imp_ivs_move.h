/*
 * IMP移动侦测功能头文件。
 *
 * Copyright (C) 2016 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __IMP_IVS_MOVE_H__
#define __IMP_IVS_MOVE_H__

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

#define IMP_IVS_MOVE_MAX_ROI_CNT		52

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
 * 移动侦测算法的输入结构体
 */
typedef struct {
	int             sense[IMP_IVS_MOVE_MAX_ROI_CNT];   /**< 每个 ROI 的灵敏度；创建阶段当前按 0~4 处理，值越大越敏感 */
	int             skipFrameCnt;                      /**< 隔帧检测的个数，0 表示每帧都参与检测 */
	IMPFrameInfo    frameInfo;                         /**< 帧尺寸信息，只需要配置 width 和 height；算法按缩小一半后的尺寸建模 */
	IMPRect         roiRect[IMP_IVS_MOVE_MAX_ROI_CNT]; /**< 需要检测的 ROI 坐标；接口会按 frameInfo 边界裁剪 */
	int             roiRectCnt;                        /**< 生效 ROI 数量，范围为 [0, IMP_IVS_MOVE_MAX_ROI_CNT]；仅前 roiRectCnt 项有效，0 表示不检测 */
} IMP_IVS_MoveParam;

/**
 * 移动侦测算法的输出结构体
 */
typedef struct {
	int retRoi[IMP_IVS_MOVE_MAX_ROI_CNT];				/**< 区域检测结果，与 roiRect 一一对应；仅前 roiRectCnt 项有效，0 表示未检测到运动，1 表示检测到运动 */
} IMP_IVS_MoveOutput;

/**
 * 创建移动侦测接口资源
 *
 * @fn IMPIVSInterface *IMP_IVS_CreateMoveInterface(IMP_IVS_MoveParam *param);
 *
 * @param[in] param 移动侦测算法的输入结构体参数
 *
 * @retval 非NULL 成功,返回移动侦测算法接口指针句柄
 * @retval NULL 失败
 *
 * @remark 接口内部会复制 param，并将输入像素格式固定为 PIX_FMT_NV12。
 * IVS通道初始化后，算法内部维护6个结果槽；IMP_IVS_GetResult 返回其中一个内部结果指针，
 * IMP_IVS_ReleaseResult 对该算法当前不释放额外资源。
 *
 * @attention param 不能为空，且接口会直接解引用它。roiRectCnt 超出范围时按
 * [0, IMP_IVS_MOVE_MAX_ROI_CNT] 收敛；创建阶段 sense 会收敛到0~4。接口会把
 * param->frameInfo.height 向上按 16 对齐，并把对齐后的值写回 param 后再复制；
 * 如需保留原始高度，调用前备份该字段。
 */
IMPIVSInterface *IMP_IVS_CreateMoveInterface(IMP_IVS_MoveParam *param);

/**
 * 销毁移动侦测接口资源
 *
 * @fn void IMP_IVS_DestroyMoveInterface(IMPIVSInterface *moveInterface);
 *
 * @param[in] moveInterface 移动侦测算法接口指针句柄
 *
 * @retval 无返回值
 *
 * @attention 确认无 IVS 通道使用该接口后再销毁；接口仅释放接口对象本身。
 * @attention 典型顺序是先 @ref IMP_IVS_StopRecvPic、释放所有结果、@ref IMP_IVS_UnRegisterChn、
 * @ref IMP_IVS_DestroyChn，再调用本接口。销毁后 moveInterface 及其 param 指针均失效。
 */
void IMP_IVS_DestroyMoveInterface(IMPIVSInterface *moveInterface);

/**
 * @}
 */

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */
#endif /* __IMP_IVS_MOVE_H__ */
