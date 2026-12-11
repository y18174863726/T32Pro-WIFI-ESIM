/*
 * SU ADC header file.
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
 * ADC module include header
 */
#include <stdint.h>

/**
 * @defgroup Sysutils_ADC
 * @ingroup sysutils
 * @brief Analog to digital conversion module
 *
 * See the sample programs for usage.
 * @{
 */

/**
 * @fn int SU_ADC_Init(void);
 *
 * Initialize the ADC module.
 *
 * @retval 0 Success
 * @retval Non-0 Failure, error code returned
 *
 * @remark Call this function before using any ADC interface.
 * @remark The API only opens /dev/ingenic_adc_aux_0, so
 * only channel 0 is supported at present.
 *
 * @attention The API has no re-init protection. Do not call
 * it repeatedly without a matching exit.
 */
int SU_ADC_Init(void);

/**
 * @fn int SU_ADC_Exit(void);
 *
 * Deinitialize the ADC module.
 *
 * @retval 0 Success
 * @retval Non-0 Failure, error code returned
 *
 * @remark Call this function after ADC is no longer needed to close opened
 * channel devices.
 * @remark If the module was never initialized, the API
 * returns 0 directly.
 *
 * @attention The current implementation only closes file descriptors. It does
 * not free the internal global object or reset the global pointer; later ADC
 * calls after exit may still use closed fds. Treat @ref SU_ADC_Init and
 * @ref SU_ADC_Exit as a process-level one-time pair in real code.
 */
int SU_ADC_Exit(void);

/**
 * @fn int SU_ADC_EnableChn(uint32_t chn_num);
 *
 * Enable an ADC channel.
 *
 * @param[in] chn_num ADC channel number to enable.
 *
 * @retval 0 Success
 * @retval Non-0 Failure, error code returned
 *
 * @remark @ref SU_ADC_Init must be called first.
 *
 * @attention The API supports only chn_num == 0. Any
 * other channel number returns failure.
 */
int SU_ADC_EnableChn(uint32_t chn_num);

/**
 * @fn int SU_ADC_DisableChn(uint32_t chn_num);
 *
 * Disable an ADC channel.
 *
 * @param[in] chn_num ADC channel number to disable.
 *
 * @retval 0 Success
 * @retval Non-0 Failure, error code returned
 *
 * @remark @ref SU_ADC_Init must be called first.
 *
 * @attention The API supports only chn_num == 0. Any
 * other channel number returns failure.
 */
int SU_ADC_DisableChn(uint32_t chn_num);

/**
 * @fn int SU_ADC_GetChnValue(uint32_t chn_num, int *value);
 *
 * Get the ADC value of channel chn_num.
 *
 * @param[in] chn_num The channel number
 *
 * @param[out] value ADC value obtained
 *
 * @retval 0 Success
 * @retval Non-0 Failure, error code returned
 *
 * @remark @ref SU_ADC_Init must be called first.
 *
 * @attention The API supports only chn_num == 0, and
 * value must be a valid pointer. Otherwise the call fails.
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
