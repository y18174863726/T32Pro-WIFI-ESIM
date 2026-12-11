/*
 * IMP ISP header file.
 *
 * Copyright (C) 2022 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __IMP_LDC_H__
#define __IMP_LDC_H__

#include <stdbool.h>
#include "imp_common.h"
#include "imp_isp.h"

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

/**
 * Offline LDC module enable/disable mode.
 */
typedef enum {
	IMPISP_Offline_DISABLE,		/**< Disable the offline LDC module and close the offline LDC device */
	IMPISP_Offline_ENABLE,		/**< Enable the offline LDC module and open the offline LDC device */
	IMPISP_Offline_BUTT,        /**< Boundary value; valid parameters must be less than this value */
} IMPISPLDCOfflineOpsMode;

/**
 * @fn int32_t IMP_ISP_LDC_OfflineInit(IMPISPLDCOfflineOpsMode mode);
 *
 * Initialize offline LDC mode.
 *
 * @param[in] mode      Offline LDC initialization mode.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention Call this after IMP_ISP_LDC_SetMode selects IMPISP_OFFLINE_MODE;
 * the offline LDC path supports PRJ007, PRJ008, and PRJ009/PRJ010.
 * PRJ009/PRJ010 have the same capabilities as PRJ008.
 * @attention When mode is IMPISP_Offline_DISABLE, call this only after a successful IMPISP_Offline_ENABLE initialization and after all created jobs have been destroyed; otherwise the call may fail or access invalid state.
 * @attention mode must be less than IMPISP_Offline_BUTT; invalid enum
 * values are outside the valid input range.
 */
int32_t IMP_ISP_LDC_OfflineInit(IMPISPLDCOfflineOpsMode mode);

/**
 * LDC calibration parameters used to generate a LUT.
 */
typedef struct {
	int blocksize;		/**< LUT block size; must be greater than 0 */
	double strength;	/**< Distortion correction strength; provide a valid value for the calibration model */
	double d0;			/**< Distortion coefficient d0; provide a valid value for the calibration model */
	double d1;			/**< Distortion coefficient d1; provide a valid value for the calibration model */
	double d2;			/**< Distortion coefficient d2; provide a valid value for the calibration model */
	double d3;			/**< Distortion coefficient d3; provide a valid value for the calibration model */
	double fx;			/**< Horizontal focal-length parameter; should be greater than 0 */
	double fy;			/**< Vertical focal-length parameter; should be greater than 0 */
	double cx;			/**< Horizontal principal-point coordinate, in pixels */
	double cy;			/**< Vertical principal-point coordinate, in pixels */
} IMPISPLDCCalibrationParam;  /**< Parameters used to generate the LUT */

/**
 * LDC LUT source mode.
 */
typedef enum {
	IMPISP_LDC_PARAM = 0,  /**< Generate the LUT from parameters */
	IMPISP_LDC_LUT,        /**< Load the LUT directly from a file */
	IMPISP_LDC_LUT_ADDR,   /**< Use a LUT directly from a memory address; the table consists of a 128-byte header followed by LUT data */
} IMPISPLDCLutMode;

typedef struct {
	void *addr;			/**< Starting address of the LUT table memory */
	uint32_t length;	/**< Size of the LUT table memory, in bytes */
} IMPISPLDCLutAddr;

/**
 * Offline LDC Job creation attributes.
 */
typedef struct {
	IMPISPLDCFunc                  func;           /**< Offline mode only supports I2D and LDC. Use | to combine functions for the job, but SubmitTask can select only one function per call */
	uint16_t                       width;          /**< Input image width for this job; must be greater than 0 */
	uint16_t                       height;         /**< Input image height for this job; must be greater than 0 */
	IMPISPLDCLutBlockSize          size;           /**< LDC LUT block size, used only when func includes IMPISP_LDC_MODE */
	IMPISPLDCLutMode               ldc_lut_mode;   /**< How the LDC LUT is obtained: PRJ008/PRJ009/PRJ010 support file loading, parameter generation, or a memory address; PRJ007 LDC Job creation depends on lut_name, and IMPISP_LDC_PARAM is unavailable */
	union {
		char                       lut_name[128];  /**< NUL-terminated LUT file path; PRJ008/PRJ009/PRJ010 use it in IMPISP_LDC_LUT mode, and PRJ007 always uses this file path for LDC jobs */
		IMPISPLDCCalibrationParam  param;          /**< Calibration parameters used to generate the LUT, used only in IMPISP_LDC_PARAM mode */
		IMPISPLDCLutAddr           lut_addr;       /**< LUT memory address parameters, used only in IMPISP_LDC_LUT_ADDR mode */
	};
	uint32_t                       job_hander;     /**< Output parameter: the opaque job handle returned on successful CreateJob. Destroy/Update must use this handle unchanged; PRJ008/PRJ009/PRJ010 support offline task submission */
} IMPISPLDCJobAttr;

/**
 * @fn int32_t IMP_ISP_LDC_OfflineCreateJob(IMPISPLDCJobAttr *attr)
 *
 * Create an offline LDC job.
 *
 * @param[in] attr  Offline LDC job attributes.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention attr must not be NULL. This function is valid only in offline mode and must be called after IMP_ISP_LDC_OfflineInit.
 * @attention After each OfflineInit, at most 12 jobs may exist simultaneously. On success, CreateJob fills attr->job_hander with the handle used by subsequent job operations.
 * @attention On PRJ008/PRJ009/PRJ010, block sizes smaller than 8 are used as 8 when the SDK
 * computes the generated LUT size, but the original attr->size is still
 * stored in the Job. On PRJ007, LDC Job creation depends on lut_name, and
 * IMPISP_LDC_PARAM is unavailable.
 * @attention Ensure the job limit has not been reached, paths are valid, and
 * parameters are valid before calling. Do not repeatedly call with known-invalid
 * parameters or when resources are exhausted.
 */
int32_t IMP_ISP_LDC_OfflineCreateJob(IMPISPLDCJobAttr *attr);


typedef struct {
	IMPISPLDCFunc                  func;           /**< Offline mode supports only I2D and LDC. Use | to select all functions needed for the job */
	uint16_t                       src_width;      /**< Input image width */
	uint16_t                       src_height;     /**< Input image height */
	uint16_t                       dst_width;      /**< Output image width; valid in LDC mode */
	uint16_t                       dst_height;     /**< Output image height; valid in LDC mode */
	IMPISPLDCLutBlockSize          size;           /**< LUT table block size */
	IMPISPLDCLutMode               ldc_lut_mode;   /**< Select direct LUT file loading or LUT generation from parameters */
	union {
		char                       lut_name[128];  /**< Absolute path to the LUT file; used in direct LUT file loading mode */
		IMPISPLDCCalibrationParam  param;          /**< Parameters used to generate the LUT */
		IMPISPLDCLutAddr           lut_addr;       /**< LUT memory address parameters */
	};
	uint32_t                       job_hander;     /**< Output parameter: the Job handle */
} IMPISPLDCJobAttrExt;

/**
 * @fn int32_t IMP_ISP_LDC_OfflineCreateJobExt(IMPISPLDCJobAttrExt *attr)
 *
 * Create a full-featured offline LDC job.
 *
 * @param[in] attr  Offline LDC attributes.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention Call this after IMP_ISP_LDC_OfflineInit.
 * @attention This function is not supported on T32V.
 */
int32_t IMP_ISP_LDC_OfflineCreateJobExt(IMPISPLDCJobAttrExt *attr);

/**
 * @fn int32_t IMP_ISP_LDC_OfflineDestroyJob(uint32_t job_handler)
 *
 * Destroy an offline LDC job.
 *
 * @param[in] job_handler  The handle returned when creating the job.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention Call this after IMP_ISP_LDC_OfflineCreateJob; job_handler must be the original handle returned by CreateJob. Ensure that all tasks have completed before destroying the job.
 * @attention Do not pass fabricated handles, handles for destroyed jobs, or
 * handles saved by another process; invalid handles are outside the valid input range.
 */
int32_t IMP_ISP_LDC_OfflineDestroyJob(uint32_t job_handler);

/**
 * Offline LDC/I2D task submission attributes.
 */
typedef struct {
	uint32_t job_hander;   /**< Input parameter: the job handle returned by IMP_ISP_LDC_OfflineCreateJob */
	uint32_t addr_in;      /**< Input Y physical address; passed through to the offline LDC/I2D driver, so it must be valid and accessible to that driver */
	uint32_t addr_uv_in;   /**< Input UV physical address; passed through to the offline LDC/I2D driver, so it must be valid and accessible to that driver */
	uint32_t addr_out;     /**< Output Y physical address; passed through to the offline LDC/I2D driver, so it must be valid and accessible to that driver */
	uint32_t addr_uv_out;  /**< Output UV physical address; passed through to the offline LDC/I2D driver, so it must be valid and accessible to that driver */
	uint16_t stride_in;    /**< Input stride; must match the input image address layout and job size */
	uint16_t stride_out;   /**< Output stride; must match the output image address layout and job size */
	IMPISPLDCI2dAngle  angle;  /**< Used only when func selects IMPISP_I2D_MODE; PRJ007 processes NV12 and supports 0/90/180/270/mirror/flip, while other values fall back to the default orientation */
	IMPISPLDCFunc      func;   /**< Function executed by this task. It must be compatible with the job's function set, and each SubmitTask call must select exactly one of IMPISP_I2D_MODE or IMPISP_LDC_MODE */
} IMPISPLDCTaskAttr;

/**
 * @fn int32_t IMP_ISP_LDC_OfflineSubmitTask(IMPISPLDCTaskAttr *attr)
 *
 * Submit an offline LDC correction task.
 *
 * @param[in] attr  Offline LDC task attributes.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention attr must not be NULL. Call this after IMP_ISP_LDC_OfflineCreateJob; attr->func must be a single function bit configured for the job.
 * @attention The API executes either I2D or LDC for one task submission; it does not chain both operations in a single submit call. Do not pass IMPISP_I2D_MODE | IMPISP_LDC_MODE.
 * @attention The SDK keeps the attr pointer only for the duration of the call
 * and passes the address fields to the driver. Keep input/output buffers valid
 * at least until this function returns; whether the underlying driver completes
 * the task asynchronously depends on the platform driver.
 * @attention PRJ008/PRJ009/PRJ010 support offline task submission through this
 * API; use PRJ007 according to the target platform's offline-driver capability.
 */
int32_t IMP_ISP_LDC_OfflineSubmitTask(IMPISPLDCTaskAttr *attr);

/**
 * LUT update attributes for an offline LDC Job.
 */
typedef struct {
	uint32_t          job_hander;  /**< Input parameter: the job handle returned by IMP_ISP_LDC_OfflineCreateJob */
	IMPISPLDCLutMode  lut_mode;    /**< How the replacement LUT is obtained: PRJ008/PRJ009/PRJ010 support file loading, parameter generation, or a memory address; PRJ007 reloads from lut_name */
	union {
		char                       lut_name[128];  /**< NUL-terminated LUT file path; PRJ008/PRJ009/PRJ010 use it in IMPISP_LDC_LUT mode, and PRJ007 update always uses this file path */
		IMPISPLDCCalibrationParam  param;          /**< Calibration parameters used to generate the LUT, used only in IMPISP_LDC_PARAM mode */
		IMPISPLDCLutAddr           lut_addr;       /**< LUT memory address parameters, used only in IMPISP_LDC_LUT_ADDR mode; the buffer contains a 128-byte header followed by LUT data */
	};
} IMPISPLDCUpdateLutAttr;

/**
 * @fn int32_t IMP_ISP_LDC_OfflineUpdateLutToJob(IMPISPLDCUpdateLutAttr *attr)
 *
 * Replace the LUT for an offline LDC job.
 *
 * @param[in] attr  LUT replacement attributes for an offline LDC job.
 *
 * @retval 0 Success.
 * @retval Non-zero Failure, error code returned.
 *
 * @attention attr must not be NULL. Call this after IMP_ISP_LDC_OfflineCreateJob, with a valid job_hander, and only for jobs whose creation-time func includes IMPISP_LDC_MODE.
 * @attention PRJ008/PRJ009/PRJ010 support both IMPISP_LDC_PARAM and IMPISP_LDC_LUT; the PRJ007 update path ignores lut_mode and reloads the LUT from attr->lut_name.
 */
int32_t IMP_ISP_LDC_OfflineUpdateLutToJob(IMPISPLDCUpdateLutAttr *attr);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

/**
 * @}
 */

#endif /* __IMP_LDC_H__ */
