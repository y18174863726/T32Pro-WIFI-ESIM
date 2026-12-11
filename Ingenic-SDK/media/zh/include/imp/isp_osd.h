/*
 * 君正IMP ISPOSD方案。
 *
 * Copyright (C) 2021 Ingenic Semiconductor Co.,Ltd
 * 作者：Jim <jim.wang@ingenic.com>
 */

#include <stdio.h>
#include <string.h>
#include <semaphore.h>
#include <math.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#include <imp/imp_log.h>
#include <imp/imp_osd.h>
//#include <constraints.h>
#include <imp/imp_utils.h>

#ifndef __ISP_OSD_H__
#define __ISP_OSD_H__

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */


/**
 * @fn int IMP_OSD_Init_ISP(void);
 *
 * 初始化ISP OSD资源。
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 该初始化流程已集成在 @ref IMP_System_Init 中，通常无需用户手动调用。
 * @remarks 接口仅支持 PRJ007、PRJ008 和 PRJ009/PRJ010 平台，单路最多图片区域数
 * 分别为8、4、8个。
 *
 * @attention 该接口逐渐弃用；在不支持的CPU型号上会初始化失败。
 */
int IMP_OSD_Init_ISP(void);

/**
 * @fn int IMP_OSD_SetPoolSize_ISP(int size)
 *
 * 设置ISP OSD使用的rmem池大小。
 *
 * @param[in] size ISP OSD使用的rmem池大小，必须大于0
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 接口仅保存全局池大小配置，真正的内存申请发生在后续初始化/
 * 区域属性设置阶段。
 *
 * @attention 该接口逐渐弃用。应在 @ref IMP_OSD_Init_ISP 之前调用；若相关rmem池已经初始化，后续再修改此值不会调整已申请的池。
 */
int IMP_OSD_SetPoolSize_ISP(int size);

/**
 * @fn int IMP_OSD_CreateRgn_ISP(int chn,IMPIspOsdAttrAsm *pIspOsdAttr)
 *
 * 创建ISP OSD区域并返回区域句柄。
 *
 * @param[in] chn 需要创建ISP OSD的sensor标号。调用方必须限制为
 * 0 <= chn < MAXSUPCHNMUN。
 * @param[in] pIspOsdAttr 必须传 NULL，暂不支持在创建时直接下发属性
 *
 * @retval >=0 成功，返回区域句柄号
 * @retval <0 失败
 *
 * @remarks 每个通道可创建的区域数量受当前CPU型号限制；当空闲节点耗尽时创建失败。
 *
 * @attention 该接口逐渐弃用。创建成功后仍需调用
 * @ref IMP_OSD_SetRgnAttr_PicISP 配置区域属性。
 * @attention chn 必须满足 0 <= chn < MAXSUPCHNMUN；4或更大值不属于支持范围。
 */
int IMP_OSD_CreateRgn_ISP(int chn,IMPIspOsdAttrAsm *pIspOsdAttr);

/**
 * @fn int IMP_OSD_SetRgnAttr_PicISP(int chn,int handle, IMPIspOsdAttrAsm *pIspOsdAttr)
 *
 * 设置ISP OSD图片区域属性。
 *
 * @param[in] chn 需要设置ISP OSD的sensor标号。调用方必须限制为
 * 0 <= chn < MAXSUPCHNMUN。
 * @param[in] handle ISP OSD区域句柄
 * @param[in] pIspOsdAttr ISP OSD属性结构体，不能为空
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 接口仅支持 ISP_OSD_REG_PIC 类型，并会基于当前帧尺寸检查
 * top/left/width/height 是否越界。
 * @remarks osd_stride 和 osd_height 必须大于0，内部申请/拷贝大小为 osd_stride * osd_height。
 * @remarks 首次设置时会把用户提供的图像数据拷贝到SDK管理的rmem中，因此接口返回后，
 * 调用者可复用或释放原始图像缓冲区。
 * @remarks 若区域尺寸发生变化，接口不支持动态修改尺寸，需先销毁区域再重新创建。
 *
 * @attention 该接口逐渐弃用。设置属性后区域默认仍为隐藏状态，还需调用
 * @ref IMP_OSD_ShowRgn_ISP 才会显示。
 * @attention handle 必须是成功创建且尚未销毁的有效区域句柄。
 * @attention chn 必须满足 0 <= chn < MAXSUPCHNMUN；4或更大值不属于支持范围。
 */
int IMP_OSD_SetRgnAttr_PicISP(int chn,int handle, IMPIspOsdAttrAsm *pIspOsdAttr);

/**
 * @fn int IMP_OSD_GetRgnAttr_ISPPic(int chn,int handle, IMPIspOsdAttrAsm *pIspOsdAttr)
 *
 * 获取ISP OSD图片区域属性。
 *
 * @param[in] chn 需要获取ISP OSD属性的sensor标号。调用方必须限制为
 * 0 <= chn < MAXSUPCHNMUN。
 * @param[in] handle ISP OSD区域句柄
 * @param[out] pIspOsdAttr 用于返回属性的结构体指针，不能为空
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 接口返回的是SDK内部缓存属性的拷贝。
 *
 * @attention 该接口逐渐弃用。handle 必须是成功创建且尚未销毁的有效区域句柄；
 * 调用失败时 pIspOsdAttr 中的数据不应视为有效结果。
 * @attention 返回结构中的 osd_image 指向SDK内部rmem虚拟地址，不要释放或写入；
 * 如需修改图片内容，应使用Set接口重新拷贝。
 * @attention chn 必须满足 0 <= chn < MAXSUPCHNMUN；4或更大值不属于支持范围。
 */

int IMP_OSD_GetRgnAttr_ISPPic(int chn,int handle, IMPIspOsdAttrAsm *pIspOsdAttr);

/**
 * @fn int IMP_OSD_ShowRgn_ISP( int chn,int handle, int showFlag)
 *
 * 设置ISP OSD区域的显示状态。
 *
 * @param[in] chn 需要使能/关闭ISP OSD显示的sensor标号。调用方必须限制为
 * 0 <= chn < MAXSUPCHNMUN。
 * @param[in] handle ISP OSD区域句柄
 * @param[in] showFlag 0表示隐藏，非0表示显示
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 接口会执行软件重叠规避；若同类图块发生重叠，链表靠后的区域
 * 可能被自动关闭，以避免乱码或断流。
 *
 * @attention 该接口逐渐弃用。区域需先成功创建并设置属性；接口会通过 ISP Tuning 接口下发到ISP，因此调用前应确保对应Sensor/ISP Tuning路径可用。
 * 处于FREE状态的区域会返回失败。
 * @attention handle 必须是成功创建且尚未销毁的有效区域句柄。
 * @attention chn 必须满足 0 <= chn < MAXSUPCHNMUN；4或更大值不属于支持范围。
 */
int IMP_OSD_ShowRgn_ISP( int chn,int handle, int showFlag);

/**
 * @fn int IMP_OSD_DestroyRgn_ISP(int chn,int handle)
 *
 * 销毁ISP OSD区域并释放关联rmem。
 *
 * @param[in] chn 需要销毁ISP OSD区域的sensor标号。调用方必须限制为
 * 0 <= chn < MAXSUPCHNMUN。
 * @param[in] handle ISP OSD区域句柄
 *
 * @retval 0 成功
 * @retval 非0 失败
 *
 * @remarks 如果区域仍处于显示状态，接口会先自动执行
 * IMP_OSD_ShowRgn_ISP(chn, handle, 0)，再销毁区域并把节点放回空闲链表。
 *
 * @attention 该接口逐渐弃用。handle 必须是成功创建且尚未销毁的有效区域句柄。
 * @attention chn 必须满足 0 <= chn < MAXSUPCHNMUN；4或更大值不属于支持范围。
 */
int IMP_OSD_DestroyRgn_ISP(int chn,int handle);

/**
 * @fn void IMP_OSD_Exit_ISP(void)
 *
 * 销毁ISP OSD相关资源。
 *
 * @retval 无
 *
 * @remarks 该退出流程已集成在 @ref IMP_System_Exit 中，通常无需用户手动调用。
 *
 * @attention 该接口逐渐弃用。若资源已被销毁，再次调用只会记录错误日志后返回。
 */
void IMP_OSD_Exit_ISP(void);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif
