/*
 * SU ADC头文件。
 *
 * Copyright (C) 2015 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __SU_ADC_H__
#define __SU_ADC_H__

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

/**
 * @file
 * ADC模块头文件
 */
#include <stdint.h>

/**
 * @defgroup Sysutils_ADC
 * @ingroup sysutils
 * @brief 模数转化模块
 *
 * 使用方法见示例程序。
 * @{
 */

/**
 * @fn int SU_ADC_Init(void);
 *
 * 初始化ADC模块
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 使用ADC之前，一定要先调用该函数。
 * @remark 接口只打开 /dev/ingenic_adc_aux_0，因此目前仅支持通道0。
 *
 * @attention 接口没有重复初始化保护，不建议在未退出的情况下重复调用。
 */
int SU_ADC_Init(void);

/**
 * @fn int SU_ADC_Exit(void);
 *
 * 去初始化ADC模块
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 不再使用ADC之后，应调用该函数关闭已打开的通道设备。
 * @remark 如果此前未初始化，接口会直接返回0。
 *
 * @attention 当前实现只关闭文件描述符，不释放内部全局对象，也不会把全局指针置空；
 * 退出后再次调用其他ADC接口可能继续使用已关闭的fd。实际代码中应把
 * @ref SU_ADC_Init / @ref SU_ADC_Exit 作为进程级一次性配对使用。
 */
int SU_ADC_Exit(void);

/**
 * @fn int SU_ADC_EnableChn(uint32_t chn_num);
 *
 * 启动通道
 *
 * @param[in] chn_num 启动第几路通道
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 调用前必须先完成 @ref SU_ADC_Init 。
 *
 * @attention 接口仅支持 chn_num == 0，其他通道号会返回失败。
 */
int SU_ADC_EnableChn(uint32_t chn_num);

/**
 * @fn int SU_ADC_DisableChn(uint32_t chn_num);
 *
 * 关闭通道
 *
 * @param[in] chn_num 停止第几路通道
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 调用前必须先完成 @ref SU_ADC_Init 。
 *
 * @attention 接口仅支持 chn_num == 0，其他通道号会返回失败。
 */
int SU_ADC_DisableChn(uint32_t chn_num);

/**
 * @fn int SU_ADC_GetChnValue(uint32_t chn_num, int *value);
 *
 * 获取第 chn_num 路通道的ADC值
 *
 * @param[in] chn_num 第几路通道
 *
 * @param[out] value 得到的ADC值
 *
 * @retval 0 成功
 * @retval 非0 失败，返回错误码
 *
 * @remark 调用前必须先完成 @ref SU_ADC_Init 。
 *
 * @attention 接口仅支持 chn_num == 0，并且 value 必须为有效指针，
 * 否则接口会返回失败。
 */
int SU_ADC_GetChnValue(uint32_t chn_num, int *value);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

/**
 * @}
 */

#endif /* __SU_ADC_H__ */
