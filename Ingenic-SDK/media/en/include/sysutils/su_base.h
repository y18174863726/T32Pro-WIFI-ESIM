/*
 * System utils header file.
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __SU_BASE_H__
#define __SU_BASE_H__

#include <stdint.h>

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

/**
 * @file
 * Sysutils Basic Function Header File
 */

/**
 * @defgroup sysutils System Utils
 */

/**
 * @defgroup Sysutils_Base
 * @ingroup sysutils
 * @brief Basic system functionality.
 * @{
 */

/**
 * Device ID logical encoding
 */
#define DEVICE_ID_MAGIC     "53ef"

/**
 * Length of device ID logical encoding
 */
#define DEVICE_ID_MAGIC_LEN 4

/**
 * Length of device ID
 */
#define DEVICE_ID_LEN       32

/**
 * Maximum length of device model, device ID, and firmware version information
 */
#define MAX_INFO_LEN        64

/**
 * Device model number.
 */
typedef struct {
	char chr[MAX_INFO_LEN];     /**< Device model number string buffer, with a maximum size of MAX_INFO_LEN including the terminator */
} SUModelNum;

/**
 * Device software version.
 */
typedef struct {
	char chr[MAX_INFO_LEN];     /**< Device software version string buffer, with a maximum size of MAX_INFO_LEN including the terminator */
} SUVersion;

/**
 * Device ID. The device ID is a unique value, and it may vary between different CPU chips.
 */
typedef union {
	char chr[MAX_INFO_LEN];     /**< Device ID in string form, stored in a MAX_INFO_LEN buffer */
	uint8_t hex[MAX_INFO_LEN];  /**< Raw binary device ID, stored in a MAX_INFO_LEN buffer */
} SUDevID;

/**
 * System time structure.
 */
typedef struct {
	int sec;	/**< Seconds, range 0~59 */
	int min;	/**< Minutes, range 0~59 */
	int hour;	/**< Hours, range 0~23 */
	int mday;	/**< Day of month, range 1~31 */
	int mon;	/**< Absolute month value, range 1~12 */
	int year;	/**< Absolute year value, for example 2026 */
} SUTime;

/**
 * Wake-up source type.
 */
typedef enum {
	WKUP_ALARM = 1,         /**< Timed wake-up */
	WKUP_KEY,               /**< Key wake-up */
	WKUP_MAX,               /**< Wake-up source boundary value; input parameters must be less than this value */
}SUWkup;

/**
 * PM thread-sleep interface enable mode.
 */
typedef enum {
	PM_DISABLE_PAUSE = 0,   /**< Thread sleep interface disabled */
	PM_ENABLE_PAUSE,        /**< Thread sleep interface enabled */
	PM_IS_INVAL,            /**< Invalid thread-sleep interface mode; input parameters must be less than this value */
}eSUPM_EVENT_MODE;

/**
 * PM event notification mode.
 */
typedef enum {
	PM_EVENT_SYNC = 0,      /**< Synchronous mode */
	PM_EVENT_ASYNC,         /**< Asynchronous mode */
	PM_EVENT_INVAL,         /**< Invalid PM event notification mode; input parameters must be less than this value */
}eSUPM_EVENT_TYPE;

/**
 * PM-related API enable state.
 */
typedef enum {
	PM_API_ENABLE = 0,      /**< Enable PM-related interfaces */
	PM_API_DISABLE,     	/**< Disable PM-related interfaces */
	PM_API_INVAL,           /**< Invalid PM API enable state; input parameters must be less than this value */
}eSUPM_API_SET;

/**
 * PM initialization configuration.
 */
typedef struct SUPM_Init_Cfg{
	union{
		unsigned int cfg;         /**< Raw PM initialization configuration word */
		struct {
			char pm_api_init        :2;/**< Initial PM API enable state; must be less than PM_API_INVAL */
			char event_mode_init    :2;/**< Initial thread pause mode; must be less than PM_IS_INVAL */
			char event_type_init    :2;/**< Initial PM event synchronization mode; must be less than PM_EVENT_INVAL */
		};
	}init;
}SUPM_Init_Cfg_t;

/**
 * @fn int SU_Base_GetModelNumber(SUModelNum *modelNum)
 *
 * @brief: Get the device model string.
 *
 * @param[out] modelNum Destination structure for the device model string.
 *
 * @retval: 0 Success. Non-zero Failure.
 *
 * @remarks: The API reads the first line of
 * /proc/cpuinfo and copies the substring after : into modelNum->chr.
 *
 * @attention: modelNum must be a valid pointer; the API
 * does not add an extra NULL check before writing into it.
 */
int SU_Base_GetModelNumber(SUModelNum *modelNum);

/**
 * @fn int SU_Base_GetVersion(SUVersion *version)
 *
 * @brief: Get the device version string.
 *
 * @param[out] version Destination structure for the version string.
 *
 * @retval: 0 Success. Non-zero Failure.
 *
 * @remarks: The returned string format is SYSUTILS-<SDK version>.
 *
 * @attention: version must be a valid pointer.
 */
int SU_Base_GetVersion(SUVersion *version);

/**
 * @fn int SU_Base_GetDevID(SUDevID *devID)
 *
 * @brief: Get the unique device ID string.
 *
 * @param[out] devID Destination structure for the device ID.
 *
 * @retval: 0 Success. Non-zero Failure.
 *
 * @remarks: The API reads three fixed chip registers,
 * rearranges the byte order of each 32-bit word, and appends the result into
 * devID->chr.
 *
 * @attention: The device ID is typically unique per CPU chip.
 * @attention: Clear the whole @ref SUDevID structure first, or at least set
 * devID->chr[0] = '\0', because the API appends to the
 * existing string buffer instead of clearing it first.
 */
int SU_Base_GetDevID(SUDevID *devID);

/**
 * @fn: int SU_Base_GetTime(SUTime *suTime)
 *
 * @brief: Get the current RTC time.
 *
 * @param[out] suTime Destination structure for the returned time.
 *
 * @retval: 0 Success. Non-zero Failure.
 *
 * @remarks: On success, year is an absolute year and mon is in the 1~12
 * range.
 *
 * @attention: suTime must be a valid pointer.
 */
int SU_Base_GetTime(SUTime *suTime);
/**
 * @fn: int SU_Base_GetTimeMs(int *ms)
 *
 * @brief: Get the current millisecond position inside the RTC second.
 *
 * @param[out] ms Destination pointer for the millisecond value.
 *
 * @retval: 0 Success. Non-zero Failure.
 *
 * @remarks: The return value is the current millisecond position inside the
 * ongoing RTC second, usually in the 0~999 range. It is not an epoch-based
 * millisecond timestamp.
 *
 * @attention: ms must be a valid pointer.
 */
int SU_Base_GetTimeMs(int *ms);
/**
 * @fn: int SU_Base_SetTime(SUTime *suTime)
 *
 * @brief: Set the RTC time.
 *
 * @param[in] suTime Source structure that contains the time to write.
 *
 * @retval: 0 Success. Non-zero Failure.
 *
 * @remarks: Pass year as an absolute year and mon as a 1~12 month value.
 *
 * @attention: Pass a valid calendar time. The API only
 * checks the pointer itself and forwards the remaining fields directly to the
 * RTC driver.
 */
int SU_Base_SetTime(SUTime *suTime);

/**
 * @fn: int SU_Base_SUTime2Raw(SUTime *suTime, uint32_t *rawTime)
 *
 * @brief: Convert @ref SUTime to a Unix timestamp in seconds.
 *
 * @param[in] suTime Pointer to the time structure. year uses an absolute
 * year value and mon uses the 1~12 month range.
 * @param[out] rawTime Seconds counted from 1970-01-01 00:00:00.
 *
 * @retval: 0 Success. Non-zero Failure.
 *
 * @remarks: Useful when the application needs a standard Unix-seconds value
 * for comparisons or its own relative-time calculations.
 *
 * @attention: Both suTime and rawTime must be valid pointers.
 */
int SU_Base_SUTime2Raw(SUTime *suTime, uint32_t *rawTime);

/**
 * @fn: int SU_Base_Raw2SUTime(uint32_t *rawTime, SUTime *suTime)
 *
 * @brief: Convert a Unix timestamp in seconds to @ref SUTime .
 *
 * @param[in] rawTime Seconds counted from 1970-01-01 00:00:00.
 * @param[out] suTime Destination structure for the converted time.
 *
 * @retval 0 Success. Non-zero Failure.
 *
 * @remarks: Useful when an application needs calendar fields from a Unix
 * timestamp.
 *
 * @attention: Both rawTime and suTime must be valid pointers.
 * @attention: The API does not follow the same field format
 * as @ref SU_Base_GetTime / @ref SU_Base_SetTime : it writes suTime->year as
 * year - 1900 and suTime->mon as a 0~11 month index. Convert those fields
 * before passing the result to other time APIs.
 */
int SU_Base_Raw2SUTime(uint32_t *rawTime, SUTime *suTime);

/**
 * @fn: int SU_Base_SetAlarm(SUTime *suTime)
 *
 * @brief: Set the RTC alarm time.
 *
 * @param[in] suTime Source structure that contains the alarm time.
 *
 * @retval: 0 Success. Non-zero Failure.
 *
 * @remarks: The API forwards the provided calendar fields
 * directly to the RTC alarm driver. The effective alarm horizon depends on the
 * platform driver.
 *
 * @attention: Pass year as an absolute year and mon as a 1~12 month
 * value.
 * @attention: Pass a valid calendar time. This API checks only for NULL and
 * does not add range validation.
 */
int SU_Base_SetAlarm(SUTime *suTime);

/**
 * @fn: int SU_Base_GetAlarm(SUTime *suTime)
 *
 * @brief: Get the currently configured RTC alarm time.
 *
 * @param[out] suTime Destination structure for the alarm time.
 *
 * @retval: 0 Success. Non-zero Failure.
 *
 * @remarks: On success, year is an absolute year and mon is in the 1~12
 * range.
 *
 * @attention: suTime must be a valid pointer; the API does
 * not add an extra NULL check before writing into it.
 */
int SU_Base_GetAlarm(SUTime *suTime);

/**
 * @fn: int SU_Base_EnableAlarm()
 *
 * @brief: Enable the RTC alarm.
 *
 * @retval: 0 Success. Non-zero Failure.
 *
 * @remarks: Configure the alarm time first with @ref SU_Base_SetAlarm .
 *
 * @attention: If the configured alarm time is earlier than the current RTC
 * time, the function returns failure.
 */
int SU_Base_EnableAlarm(void);

/**
 * @fn: int SU_Base_DisableAlarm()
 *
 * @brief: Disable the RTC alarm.
 *
 * @retval: 0 Success. Non-zero Failure.
 *
 * @remarks: The API only turns off the RTC alarm-enable
 * state. The previously configured alarm time is kept until it is changed.
 *
 * @attention: Call this when a configured alarm should no longer wake or
 * notify the system.
 */
int SU_Base_DisableAlarm(void);
/**
 * @fn: int SU_Base_SetAlarmTimeMs(int ms)
 *
 * @brief: Set the RTC millisecond-alarm position inside the current second.
 *
 * @param[in] ms Target millisecond position.
 *
 * @retval: 0 Success. Non-zero Failure.
 *
 * @remarks: The API requires ms > 0.
 * @remarks: If ms is greater than the current millisecond position, the
 * alarm is scheduled later in the current second. Otherwise, it triggers on
 * the next pass through that millisecond position.
 *
 * @attention: This parameter is a millisecond position inside one RTC second,
 * not a relative delay in milliseconds.
 */
int SU_Base_SetAlarmTimeMs(int ms);

/**
 * @fn: int SU_Base_GetAlarmTimeMs(int *ms)
 *
 * @brief: Get the configured RTC millisecond-alarm position.
 *
 * @param[out] ms Destination pointer for the millisecond position.
 *
 * @retval: 0 Success. Non-zero Failure.
 *
 * @remarks: The returned value is the configured millisecond position inside a
 * second.
 *
 * @attention: ms must be a valid pointer.
 */
int SU_Base_GetAlarmTimeMs(int *ms);

/**
 * @fn: int SU_Base_EnableAlarmTimeMs()
 *
 * @brief: Enable the RTC millisecond alarm.
 *
 * @retval: 0 Success. Non-zero Failure.
 *
 * @remarks: Configure the millisecond-alarm position first with
 * @ref SU_Base_SetAlarmTimeMs .
 *
 * @attention: Unlike @ref SU_Base_EnableAlarm , the API only
 * toggles the millisecond-alarm switch and does not compare the configured
 * value against the current RTC time.
 */
int SU_Base_EnableAlarmTimeMs(void);

/**
 * @fn: int SU_Base_DisableAlarmTimeMs(void)
 *
 * @brief: Disable the RTC millisecond alarm.
 *
 * @retval: 0 Success. Non-zero Failure.
 *
 * @remarks: The API only turns off the millisecond-alarm
 * switch. The configured millisecond position is preserved.
 *
 * @attention: Use this when the sub-second alarm should stop triggering
 * without changing its configured position.
 */
int SU_Base_DisableAlarmTimeMs(void);
/**
 * @fn: int SU_Base_PollingAlarm(uint32_t timeoutMsec)
 *
 * @brief: Wait for an RTC alarm event.
 *
 * @param[in] timeoutMsec Timeout period in milliseconds.
 *
 * @retval: >0 An alarm event becomes readable.
 * @retval: -1 Timeout or failure.
 *
 * @remarks: The call blocks until the RTC alarm node becomes readable due to
 * an alarm event, or until the timeout expires.
 * @remarks: The API opens the RTC device internally for the
 * wait and closes it again before returning.
 *
 * @attention: A return value of -1 does not distinguish timeout from other
 * wait failures.
 */
int SU_Base_PollingAlarm(uint32_t timeoutMsec);

/**
 * @fn: int SU_Base_Shutdown(void)
 *
 * @brief: Request device shutdown.
 *
 * @retval: 0 Success. Non-zero Failure.
 *
 * @remarks: The API calls sync() first and then sends the
 * shutdown signal to process 1.
 *
 * @attention: Save all files before calling this function.
 **/
int SU_Base_Shutdown(void);

/**
 * @fn: int SU_Base_Reboot(void)
 *
 * @brief: Request device reboot.
 *
 * @retval: 0 Success. Non-zero Failure.
 *
 * @remarks: The API calls sync() first and then sends the
 * reboot signal to process 1.
 *
 * @attention: After calling this function, the device reboots immediately.
 * Save all files first.
 **/
int SU_Base_Reboot(void);

/**
 * @fn: int SU_Base_Suspend(void)
 *
 * @brief: Suspend the device and return after wake-up.
 *
 * @retval: 0 Success. Non-zero Failure.
 *
 * @remarks: Concurrent callers are serialized by the module. A normal return
 * means the system has completed one suspend/resume cycle.
 *
 * @attention: Configure the intended wake source before calling this function.
 **/
int SU_Base_Suspend(void);

/**
 * @fn: int SU_Base_SetWkupMode(SUWkup mode)
 *
 * @brief: Set the wake source for the next suspend.
 *
 * @param[in] mode Wake source, either key wake-up or RTC alarm wake-up.
 *
 * @retval: 0 Success. Non-zero Failure.
 *
 * @remarks: The selected wake source is used by the next suspend request.
 *
 * @attention: Configure this before calling @ref SU_Base_Suspend .
 **/
int SU_Base_SetWkupMode(SUWkup mode);

/**
 * @fn: void SU_Base_CtlPwrDown();
 *
 * @brief: Drive the SoC PWRON pin low.
 *
 * @retval: -1 Failure, 0 Success.
 *
 * @remarks: The API writes the power-down control bit in
 * the RTC control register.
 *
 * @attention: After a successful call, treat RTC access as unavailable. Use
 * this only in the final stage before power is removed.
 **/
int SU_Base_CtlPwrDown(void);

/**
 * @fn: int SU_Base_GetWkupMode(void)
 *
 * @brief: Get the most recent wake source.
 *
 * @remarks: The return value is derived from the RTC wake-status register.
 *
 * @retval -1 Failed to open the RTC node.
 * @retval 0 ioctl failure or unrecognized hardware state.
 * @retval WKUP_ALARM = 1 Timed wake-up.
 * @retval WKUP_KEY = 2 Key wake-up.
 *
 * @attention: A return value of 0 can mean either an ioctl failure or an
 * unrecognized hardware state. Opening the RTC node fails with -1.
 * Use logs or context to disambiguate.
 **/
int SU_Base_GetWkupMode(void);

/**
 * System PM related interfaces
 *
 * */

/**
 * @fn: int SU_PM_Init(SUPM_Init_Cfg_t *cfg_p);
 *
 * @brief: Initialize the PM coordination interfaces.
 *
 * @param[in] cfg_p PM initialization configuration. Pass NULL to use
 * PM_ENABLE_PAUSE, PM_EVENT_SYNC, and PM_API_ENABLE.
 *
 * @retval: 0 success
 * @retval: Non-zero failure. The current implementation returns EXIT_FAILURE
 * when opening the node fails, and -1 when reading fails.
 *
 * @remarks: Initializes the PM coordination state according to cfg_p or the
 * default configuration.
 *
 * @attention: Call this before starting threads or media modules that will
 * participate in PM coordination.
 * @attention: PM coordination state is a process-global singleton. Do not call
 * this API concurrently or more than once.
 * @attention: cfg_p may be released after this function returns; the API
 * only reads its fields. Enum fields in cfg_p must be below their
 * corresponding *_INVAL boundaries.
 * */
int SU_PM_Init(SUPM_Init_Cfg_t *cfg_p);

/**
 * @fn: int SU_PM_DeInit(void)
 *
 * @brief: Deinitialize the PM coordination interfaces.
 *
 * @retval: -1 failure, 0 success
 *
 * @remarks: Deinitializes PM coordination state created by @ref SU_PM_Init .
 *
 * @attention: Call this only after a successful @ref SU_PM_Init .
 * @attention: If pm_api_init = PM_API_DISABLE was used during
 * initialization, the current implementation returns 0 directly and does not
 * close /dev/zboost or destroy the internal thread/synchronization objects.
 * In that mode, do not rely on this API to release those resources.
 * */
int SU_PM_DeInit(void);


/**
 * @fn: int SU_PM_WaitThreadSuspend(int timeout);
 *
 * @brief: Wait until all registered threads have entered the suspended state.
 *  The wait completes when the suspended-thread count reaches the target set by
 *  @ref SU_PM_InitListenLock .
 *
 * @param[in] timeout  Timeout value. -1: wait indefinitely. >0: reserved, do not set.
 *
 * @retval: -1 failure, 0 success
 *
 * @remarks: Returns after all watched threads reach the expected suspended
 * count or the wait fails/times out.
 * @remarks: If the PM APIs are configured as disabled, this API returns 0
 * directly and does not wait.
 *
 * @attention: Configure the expected thread count and register participating
 * threads before waiting.
 * @attention: This API blocks the calling thread. A return value of 0 only
 * means the user-space write to the driver succeeded, or that the PM APIs are
 * disabled; it does not return the number of suspended threads.
 * */
int SU_PM_WaitThreadSuspend(int timeout);


/**
 * @fn: int SU_PM_InitListenLock(int num)
 *
 * @brief: Set the number of threads that the wait logic should expect.
 *
 * @param[in] num Target number of threads.
 *
 * @retval: -1 failure, 0 success
 *
 * @remarks: Updates the target suspended-thread count used by
 * @ref SU_PM_WaitThreadSuspend .
 * @remarks: If the PM APIs are configured as disabled, this API returns 0
 * directly and does not submit a configuration to the driver.
 *
 * @attention: Configure this before calling @ref SU_PM_AddThreadListen .
 * @attention: Pass the actual number of watched threads that will enter
 * @ref SU_PM_TheadSuspend .
 * */
int SU_PM_InitListenLock(int num);


/**
 * @fn: int SU_PM_GetListenLockNums(void)
 *
 * @brief: Get the currently configured target thread count.
 *
 * @retval: -1 failure, >0 configured thread count
 *
 * @remarks: Returns the target thread count configured by
 * @ref SU_PM_InitListenLock .
 * @remarks: If the PM APIs are configured as disabled, this API returns 0.
 *
 * @attention: Call after the PM coordination layer has been initialized.
 * */
int SU_PM_GetListenLockNums(void);

/**
 * @fn: int SU_PM_AddThreadListen(void)
 *
 * @brief: Add the current thread to the PM watch list.
 *
 * @retval: -1 failure
 * @retval: >0 success, returns a thread token for @ref SU_PM_DelThreadListen
 *
 * @remarks: Registers the calling thread and returns a token used for removal.
 * @remarks: If the PM APIs are configured as disabled, this API returns 0 and
 * does not register the thread.
 *
 * @attention: Pair this with @ref SU_PM_DelThreadListen only when the return
 * value is greater than 0.
 * */
int SU_PM_AddThreadListen(void);

/**
 * @fn: int SU_PM_DelThreadListen(int tpid)
 *
 * @brief: Remove a thread from the PM watch list.
 *
 * @param[in] tpid Return value from @ref SU_PM_AddThreadListen .
 *
 * @retval: -1 failure, 0 success
 *
 * @remarks: Removes the thread identified by tpid from the PM watch list.
 * @remarks: If the PM APIs are configured as disabled, this API returns 0
 * directly.
 *
 * @attention: Pair this with @ref SU_PM_AddThreadListen .
 * @attention: tpid must be a positive token returned by a successful
 * @ref SU_PM_AddThreadListen call; negative values fail directly.
 * */
int SU_PM_DelThreadListen(int tpid);


/**
 * @fn: int SU_PM_TheadSuspend(void)
 *
 * @brief: Enter the PM suspend path for the current registered thread.
 *
 * @retval:
 *      Successful sleep: 0,
 *      Sleep failure: -2,
 *      Sleep function disabled: -1,
 *
 * @remarks: When the current event mode allows suspension, the call hands the
 * current thread to the system suspend path and returns after wake-up.
 * @remarks: If the PM APIs are configured as disabled, this API returns 0
 * directly and does not block.
 *
 * @attention: Register the current thread first with
 * @ref SU_PM_AddThreadListen .
 * @attention: The call blocks only when the current event mode is
 * PM_ENABLE_PAUSE; it returns -1 when the mode is PM_DISABLE_PAUSE.
 * */
int SU_PM_TheadSuspend(void);


/**
 * @fn: int SU_PM_ThreadResume(void)
 *
 * @brief: Wake all suspended watched threads.
 *
 * @retval: -1 failure, 0 success
 *
 * @remarks: Signals watched threads that are waiting in the suspend path.
 * @remarks: If the PM APIs are configured as disabled, this API returns 0
 * directly and does not submit a wake request.
 *
 * @attention: Use this after a PM event requires suspended threads to resume.
 * */
int SU_PM_ThreadResume(void);


/**
 * @fn: int SU_PM_EventSend(eSUPM_EVENT_MODE mode, eSUPM_EVENT_TYPE type)
 *
 * @brief: Send a PM control event.
 *
 * @param[in] mode Target pause mode. It controls whether watched threads may
 * enter the @ref SU_PM_TheadSuspend path.
 * @param[in] type How the event takes effect. Synchronous mode waits until the
 * state switch is applied; asynchronous mode only posts the request.
 *
 * @retval: -1 failure, 0 success
 *
 * @remarks: Updates the PM event mode and applies it synchronously or
 * asynchronously according to type.
 * @remarks: If the PM APIs are configured as disabled, this API returns 0
 * directly and does not change the mode.
 * @remarks: If a previous event is still pending, the current implementation
 * returns -1.
 *
 * @attention: Use the enum values documented by @ref eSUPM_EVENT_MODE and
 * @ref eSUPM_EVENT_TYPE , with mode < PM_IS_INVAL and
 * type < PM_EVENT_INVAL.
 * */
int SU_PM_EventSend(eSUPM_EVENT_MODE mode, eSUPM_EVENT_TYPE type);

/**
 * @fn: eSUPM_EVENT_MODE SU_PM_GetEvent(void)
 *
 * @brief: Get the current PM event mode.
 *
 * @retval: Current mode value from @ref eSUPM_EVENT_MODE .
 *
 * @remarks: Returns the currently selected PM event mode.
 * @remarks: If the PM APIs are configured as disabled, this API returns
 * PM_DISABLE_PAUSE.
 *
 * @attention: Call after @ref SU_PM_Init when PM coordination is enabled.
 * */
eSUPM_EVENT_MODE SU_PM_GetEvent(void);


/**
 * @fn: int SU_PM_RequestWakeLock(const char *name)
 *
 * @brief: Request a wake lock.
 *
 * @param[in] name Wake-lock name.
 *
 * @retval: -1 failure, 0 success
 *
 * @remarks: Requests a named wake lock from the platform power-management
 * layer.
 *
 * @attention: Used in pairs with @ref SU_PM_ReleaseWakeLock .
 * @attention: name must be a valid NUL-terminated string. The function only
 * reads it during the call.
 * */
int SU_PM_RequestWakeLock(const char *name);


/**
 * @fn: int SU_PM_ReleaseWakeLock(const char *name)
 *
 * @brief: Release a wake lock.
 *
 * @param[in] name Wake-lock name.
 *
 * @retval: -1 failure, 0 success
 *
 * @remarks: Releases a named wake lock previously requested with
 * @ref SU_PM_RequestWakeLock .
 *
 * @attention: Used in pairs with @ref SU_PM_RequestWakeLock .
 * @attention: name must be a valid NUL-terminated string. The function only
 * reads it during the call.
 * */
int SU_PM_ReleaseWakeLock(const char *name);


/**
 * @fn: int SU_Base_GetWakeupCount(void)
 *
 * @brief: Read the system wakeup_count interface once.
 *
 * @retval: -1 failure, 0 success
 *
 * @remarks: The API only checks that
 * /sys/power/wakeup_count can be read. It does not return the count value to
 * the caller.
 *
 * @attention: In a suspend flow, call this function before entering sleep.
 * */
int SU_Base_GetWakeupCount(void);

/**
 * @fn: int SU_PM_Set_CPUOnline(int online)
 *
 * @brief: Set whether CPU1 is online.
 *
 * @param[in] online CPU1 online state. Use 1 to enable CPU1 and 0 to
 * disable CPU1.
 *
 * @retval: -1 for failure, 0 for success
 *
 * @remarks: Requests that CPU1 be brought online or taken offline.
 *
 * @attention: This operation depends on platform CPU hotplug support and may
 * require sufficient system permission.
 * @attention: online must be 0 or 1.
 * */
int SU_PM_Set_CPUOnline(int online);


/**
 * @fn: int SU_PM_Get_CPUOnlineNums(void)
 *
 * @brief: Get the number of CPUs currently online.
 *
 * @retval: >0 for the number of CPUs, -1 for failure
 *
 * @remarks: Reads the platform CPU-online state and returns the number of
 * online CPUs.
 *
 * @attention: The value may change if another component changes CPU hotplug
 * state.
 * */
int SU_PM_Get_CPUOnlineNums(void);

/**
 * @fn: void SU_PM_Sleep(unsigned int msec)
 *
 * @brief: Sleep the current thread for the requested number of milliseconds.
 *
 * @param[in] msec Sleep duration in milliseconds.
 *
 * @remarks: The API uses the platform PM sleep syscall.
 *
 * @attention: This blocks only the calling thread.
 * @attention: The current user-space implementation passes msec unchanged to
 * sys_zboost_sleep, while the current kernel prototype names that parameter
 * seconds; confirm the effective unit on the target kernel before use.
 * */
void SU_PM_Sleep(unsigned int msec);

/**
 * @}
 */



/**
 * @}
 */

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __SU_BASE_H__ */
