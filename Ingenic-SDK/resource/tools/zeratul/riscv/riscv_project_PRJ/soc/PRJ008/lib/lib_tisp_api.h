#ifndef __LIB_TISP_API_H__
#define __LIB_TISP_API_H__

#include <stdint.h>
#include "lib_tisp.h"

/* ---------- BLC ---------- */
typedef struct {
        uint16_t api_work;
        uint16_t black_level_r;
        uint16_t black_level_gr;
        uint16_t black_level_gb;
        uint16_t black_level_b;
        uint16_t black_level_ir;
} tisp_blc_attr_t;

// GAMMA
typedef enum {
        ISP_GAMMA_TYPE_RGB = 0,
        ISP_GAMMA_TYPE_IR  = 1,
} tisp_gamma_rgbir_type_t;

typedef enum {
        IMP_ISP_GAMMA_CURVE_DEFAULT,
        IMP_ISP_GAMMA_CURVE_SRGB,
        IMP_ISP_GAMMA_CURVE_REC709,
        IMP_ISP_GAMMA_CURVE_HDR,
        IMP_ISP_GAMMA_CURVE_USER,
        IMP_ISP_GAMMA_CURVE_BUTT,
} tisp_gamma_type_t;

typedef struct tisp_gamma_lut{
        tisp_gamma_type_t type;
        unsigned short gamma[129];
} tisp_gamma_attr_t;

/* ---------- CSC ---------- */
typedef enum {
        ISP_CSC_CG_BT601_FULL,
        ISP_CSC_CG_BT601_LIMITED,
        ISP_CSC_CG_BT709_FULL,
        ISP_CSC_CG_BT709_LIMITED,
        ISP_CSC_CG_BT2020_FULL,
        ISP_CSC_CG_BT2020_LIMITED,
        ISP_CSC_CG_USER,
        ISP_CSC_CG_BUTT,
} tisp_csc_cg_t;

typedef struct {
        int32_t  csc_matrix[9];
        uint8_t  csc_offset_y;
        uint8_t  csc_offset_uv;
        uint8_t  csc_clip_y_min;
        uint8_t  csc_clip_y_max;
        uint8_t  csc_clip_uv_min;
        uint8_t  csc_clip_uv_max;
} tisp_csc_matrix_t;

typedef enum tisp_mode_day_and_night {
	TISP_RUNING_MODE_DAY_MODE,
	TISP_RUNING_MODE_NIGHT_MODE,
	TISP_RUNING_MODE_CUSTOM_MODE,
	TISP_RUNING_MODE_BUTT,
} TISP_MODE_DN_E;

typedef struct {
        tisp_csc_cg_t csc_version;
        tisp_csc_matrix_t rgb2yuv;
        tisp_csc_matrix_t yuv2rgb;
} tisp_csc_attr_t;

typedef struct {
	TISP_OPS_TYPE AeMode;				 /**< AE freezen enable */
	TISP_OPS_TYPE AeIntegrationTimeMode;		 /**< AE integration time manual */
	TISP_OPS_TYPE AeAGainManualMode;		 /**< AE sensor analog gain manual */
	TISP_OPS_TYPE AeDGainManualMode;		 /**< AE sensor digital gain manual */
	TISP_OPS_TYPE AeIspDGainManualMode;		 /**< AE ISP digital gain manual */
	uint32_t AeIntegrationTime;                            /**< AE integration time value */
	uint32_t AeAGain;                                      /**< AE sensor analog gain value */
	uint32_t AeDGain;                                      /**< AE sensor digital gain value */
	uint32_t AeIspDGain;                                   /**< AE ISP digital gain value */

	TISP_OPS_TYPE AeMinIntegrationTimeMode;		 /**< Reserve */
	TISP_OPS_TYPE AeMinAGainMode;			 /**< AE min analog gain enable */
	TISP_OPS_TYPE AeMinDgainMode;			 /**< Reserve */
	TISP_OPS_TYPE AeMinIspDGainMode;		 /**< Reserve */
	TISP_OPS_TYPE AeMaxIntegrationTimeMode;		 /**< AE max integration time enable */
	TISP_OPS_TYPE AeMaxAGainMode;			 /**< AE max sensor analog gain enable */
	TISP_OPS_TYPE AeMaxDgainMode;			 /**< AE max sensor digital gain enable */
	TISP_OPS_TYPE AeMaxIspDGainMode;		 /**< AE max isp digital gain enable */
	uint32_t AeMinIntegrationTime;                         /**< AE min integration time */
	uint32_t AeMinAGain;                                   /**< AE min sensor analog gain */
	uint32_t AeMinDgain;                                   /**< AE min sensor digital gain */
	uint32_t AeMinIspDGain;                                /**< AE min isp digital gain */
	uint32_t AeMaxIntegrationTime;                         /**< AE max integration time */
	uint32_t AeMaxAGain;                                   /**< AE max sensor analog gain */
	uint32_t AeMaxDgain;                                   /**< AE max sensor digital gain */
	uint32_t AeMaxIspDGain;                                /**< AE max isp digital gain */

	/* WDR模式下短帧的AE 手动模式属性*/
	TISP_OPS_TYPE AeShortMode;			  /**< AE freezen enable */
	TISP_OPS_TYPE AeShortIntegrationTimeMode;	  /**< AE integration time manual */
	TISP_OPS_TYPE AeShortAGainManualMode;		  /**< AE sensor analog gain manual */
	TISP_OPS_TYPE AeShortDGainManualMode;		  /**< AE sensor digital gain manual */
	TISP_OPS_TYPE AeShortIspDGainManualMode;	  /**< AE ISP digital gain manual */
	uint32_t AeShortIntegrationTime;                        /**< AE integration time value */
	uint32_t AeShortAGain;                                  /**< AE sensor analog gain value */
	uint32_t AeShortDGain;                                  /**< AE sensor digital gain value */
	uint32_t AeShortIspDGain;                               /**< AE ISP digital gain value */

	TISP_OPS_TYPE AeShortMinIntegrationTimeMode;	  /**< Reserve */
	TISP_OPS_TYPE AeShortMinAGainMode;		  /**< AE min analog gain enable */
	TISP_OPS_TYPE AeShortMinDgainMode;		  /**< Reserve */
	TISP_OPS_TYPE AeShortMinIspDGainMode;		  /**< Reserve */
	TISP_OPS_TYPE AeShortMaxIntegrationTimeMode;	  /**< AE max integration time enable */
	TISP_OPS_TYPE AeShortMaxAGainMode;		  /**< AE max sensor analog gain enable */
	TISP_OPS_TYPE AeShortMaxDgainMode;		  /**< AE max sensor digital gain enable */
	TISP_OPS_TYPE AeShortMaxIspDGainMode;		  /**< AE max isp digital gain enable */
	uint32_t AeShortMinIntegrationTime;                     /**< AE min integration time */
	uint32_t AeShortMinAGain;                               /**< AE min sensor analog gain */
	uint32_t AeShortMinDgain;                               /**< AE min sensor digital gain */
	uint32_t AeShortMinIspDGain;                            /**< AE min isp digital gain */
	uint32_t AeShortMaxIntegrationTime;                     /**< AE max integration time */
	uint32_t AeShortMaxAGain;                               /**< AE max sensor analog gain */
	uint32_t AeShortMaxDgain;                               /**< AE max sensor digital gain */
	uint32_t AeShortMaxIspDGain;                            /**< AE max isp digital gain */

	uint32_t TotalGainDb;                                   /**< AE total gain, unit is dB */
	uint32_t TotalGainDbShort;                                   /**< AE total gain, unit is dB */
	uint32_t ExposureValue;                                 /**< AE exposure value(integration time x again x dgain) */
	uint32_t EVLog2;                                        /**< AE exposure value cal by log */
        uint32_t luma;
} tisp_ae_exprinfo_t;

typedef struct {
        uint32_t out_ae_result[4];
} tisp_ev_alloc_t;

int lib_tisp_api_awb_process(uint8_t vinum);
int lib_tisp_api_get_awb_interrupt_stable(uint8_t vinum);
int lib_tisp_api_get_awb_weight_rg_bg(uint8_t vinum, uint16_t *rg_weight, uint16_t *bg_weight);

uint8_t lib_tapi_get_isp_frame_mode_state(void);
void lib_tapi_set_isp_frame_mode(uint8_t num);
uint32_t lib_tisp_set_mips_para_addr(uint8_t vinum, uint32_t paddr);
uint32_t lib_tisp_set_ev_start(uint32_t vinum, uint64_t ev);
void lib_tapi_set_debug_ctrl(uint8_t vinum, uint8_t debug_en, uint8_t debug_cunt);
int isp_frame_dbg_on(uint8_t vinum, uint32_t frame_num);
int32_t tisp_api_alloc_ev(uint8_t vinum, uint32_t in_ev, tisp_ev_alloc_t *ev_alloc);
int32_t lib_tapi_get_isp_fps(void);
void lib_tapi_set_isp_fps_cunt(uint8_t num);
int32_t lib_tapi_get_soft_riscv(uint8_t vinum, uint8_t *DNMode, uint32_t *Ev);
int32_t lib_tapi_set_soft_riscv(uint8_t vinum, uint32_t softEn, uint32_t Ev);
void lib_tapi_set_soft_checkday_sensor(uint8_t vinum);
void lib_tapi_set_soft_luma_max(uint32_t luma_max);
int32_t lib_tapi_set_mdnsEn(uint8_t vinum, uint8_t En);
int32_t tisp_g_ae_exprinfo_attr(int vinum, tisp_ae_exprinfo_t *attr);
int32_t tisp_s_ae_exprinfo_attr(int vinum, tisp_ae_exprinfo_t *attr);
int32_t tisp_g_luma_stable(uint8_t vinum, uint8_t *luma_stable);
int32_t tisp_s_luma_stable(uint8_t vinum);
uint32_t lib_tisp_debug_time(uint8_t vinum, debug_t *debug);
void lib_tisp_api_get_wider_luma(uint8_t vinum, uint32_t *wider_luma);
int lib_tisp_api_set_awb_interrupt_stable(uint8_t vinum, uint8_t resetAwbInteruptStable);

/* 库的版本串，静态常量，可直接 printf。 */
extern const char lib_tisp_version[];

#endif /* __LIB_TISP_API_H__ */
