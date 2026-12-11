/*
 * Misc utils header file.
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __SU_MISC_H__
#define __SU_MISC_H__

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

/**
 * @file
 * Sysutils Other function header files
 */

/**
 * @defgroup Sysutils_Misc
 * @ingroup sysutils
 * @brief other functions.
 * @{
 */

/**
 * key event.
 */
typedef enum {
	KEY_RELEASED,	/**< Button lifting */
	KEY_PRESSED,	/**< key down */
} SUKeyEvent;

/**
 * LED behavioral command.
 */
typedef enum {
	LED_OFF = 0,		/**< Turn the LED off */
	LED_ON,			/**< Turn the LED on */
	LED_GPIO_UNEXPORT,      /**< Release the LED GPIO; the current default implementation writes "1" for this non-zero command, and actual unexport behavior depends on board support */
} SULedCmd;

/**
 * @fn int SU_Key_OpenEvent(void)
 *
 * Open a key-event handle.
 *
 * @retval >0 success, returns a key-event handle.
 * @retval <=0 failure.
 *
 * @remarks The API searches /dev/input for an input device
 * named gpio_keys or gpio-keys and opens the matched node.
 * @remarks Once opened successfully, the handle starts receiving later key
 * events until it is closed by @ref SU_Key_CloseEvent .
 * @remarks If multiple independent handles are opened, each event is delivered
 * to each handle. If multiple threads share one handle, each event can be read
 * only once from that shared handle.
 *
 * @attention The current implementation requires an input node named
 * gpio_keys or gpio-keys. If no matching device exists, the internal path
 * variable may be uninitialized; do not call this API on boards without a
 * gpio-keys driver.
 */
int SU_Key_OpenEvent(void);

/**
 * @fn int SU_Key_CloseEvent(int evfd)
 *
 * Close a key-event handle.
 *
 * @param[in] evfd Key event handle
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @attention evfd should be a handle previously returned by
 * @ref SU_Key_OpenEvent .
 * @attention Stop other threads from calling @ref SU_Key_ReadEvent on the same
 * evfd before closing it. After a successful close, do not read from or close the
 * handle again. The current implementation directly calls close(evfd), so negative
 * or invalid fds fail with normal system close semantics.
 */
int SU_Key_CloseEvent(int evfd);

/**
 * @fn int SU_Key_ReadEvent(int evfd, int *keyCode, SUKeyEvent *event)
 *
 * Read one key event.
 *
 * @param[in] evfd Key event handle
 * @param[out] keyCode key code
 * @param[out] event Key event pointer.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks This function blocks until a key event occurs and returns.
 * @remarks The API returns only EV_KEY events and skips
 * other input event types.
 * @remarks When the underlying input_event.value != 0, the API returns
 * @ref KEY_PRESSED ; otherwise it returns @ref KEY_RELEASED . The returned
 * keyCode is the low 8 bits of the Linux input key code.
 * @remarks Key-code definitions come from linux/input.h, and the GPIO mapping
 * is defined in the kernel board-level files.
 * @remarks Example:
 * @code
	#define KEY_HOME                102 //HOME key
	#define KEY_POWER               116 //ON/OFF,Generally, it can also be used as a wake-up button
	#define KEY_WAKEUP              143 //Wake up button, a button used to wake up the system in addition to the POWER button
	#define KEY_F13                 183 //When PIR is used as a key, it is defined as F13 key
 * @endcode
 *
 * @remarks Key codes, GPIO numbers, wake-up capability, and active-level
 * settings are all defined in the kernel board-level files, as shown below:
 *
 * @code
	struct gpio_keys_button __attribute__((weak)) board_buttons[] = {
	#ifdef GPIO_HOME
		{
			.gpio           = GPIO_HOME,		//Define GPIO number
			.code           = KEY_HOME,			//Define key code
			.desc           = "home key",
			.active_low     = ACTIVE_LOW_HOME,	//Define effective level
	#ifdef WAKEUP_HOME
			.wakeup         = WAKEUP_HOME,		//Define whether it can be used as a wake-up source, where 1 is a wake-up suspend
	#endif
	#ifdef CAN_DISABLE_HOME
			.can_disable    = CAN_DISABLE_HOME,	//Define whether it can be disabled
	#endif
		},
	#endif
	#ifdef GPIO_POWER
		{
			.gpio           = GPIO_POWER,
			.code           = KEY_POWER,
			.desc           = "power key",
			.active_low     = ACTIVE_LOW_POWER,
	#ifdef WAKEUP_POWER
			.wakeup         = WAKEUP_POWER,
	#endif
	#ifdef CAN_DISABLE_POWER
			.can_disable    = CAN_DISABLE_POWER,
	#endif
		},
	#endif
	}
 * @endcode
 * @remarks For a digital PIR, one common integration method is to expose it as a
 * key: PIR trigger maps to @ref KEY_PRESSED and PIR recovery maps to
 * @ref KEY_RELEASED . If PIR wake-up is required, configure that key as a
 * wake-up source in the board files.
 * @remarks See sample-keyevent.c for a complete usage example.
 *
 * @attention keyCode and event must be valid pointers because the current
 * implementation dereferences them directly, and evfd should be
 * a valid handle returned by @ref SU_Key_OpenEvent . If multiple threads share
 * one evfd, each event is consumed by only one reader.
 * @attention This API has no timeout parameter and blocks in read() until an
 * input event arrives or the fd errors. To cancel the wait, close the fd from
 * another thread or use a dedicated event thread.
 */
int SU_Key_ReadEvent(int evfd, int *keyCode, SUKeyEvent *event);

/**
 * @fn int SU_Key_DisableEvent(int keyCode)
 *
 * Disable a specific key event.
 *
 * @param[in] keyCode key code
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks On the first call, the API loads the registered
 * board-level key table from /sys/devices/platform/gpio_keys/keys or
 * /sys/devices/platform/gpio-keys/keys, then updates the state through the
 * disabled_keys node.
 * @remarks If the key is configured as a wake-up source, pressing it while the
 * system is suspended can wake the system even when no application currently
 * holds the event handle.
 * @remarks After disabling the key event, the API turns off
 * the related interrupt, so that key can no longer wake the system.
 * @remarks This API can be used to disable PIR-as-key wake-up behavior.
 *
 * @attention This interface is only meaningful for board-registered key codes
 * that are allowed to be disabled. If keyCode is not present in the board key
 * table, the call may have no visible effect.
 * @attention The first call caches up to 32 key codes in the process and later
 * calls do not reload the board key table. The current implementation does not
 * lock that global cache; serialize Enable/Disable calls yourself when multiple
 * threads may touch the same key set.
 */
int SU_Key_DisableEvent(int keyCode);

/**
 * @fn int SU_Key_EnableEvent(int keyCode)
 *
 * Re-enable a specific key event.
 *
 * @param[in] keyCode key code
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks Reverse operation of disabling a key event. See
 * @ref SU_Key_DisableEvent(int keyCode) for details.
 * @remarks The API uses the same board-level key table and
 * disabled_keys node as the disable path when restoring state.
 *
 * @attention This interface is only meaningful for board-registered key codes
 * that are allowed to be disabled. If keyCode is not present in the board key
 * table, the call may have no visible effect.
 * @attention The first call caches up to 32 key codes in the process and later
 * calls do not reload the board key table. The current implementation does not
 * lock that global cache; serialize Enable/Disable calls yourself when multiple
 * threads may touch the same key set.
 */
int SU_Key_EnableEvent(int keyCode);

/**
 * @fn int SU_LED_Command(int ledNum, SULedCmd cmd)
 *
 * Send an LED control command.
 *
 * @param[in] ledNum LED index.
 * @param[in] cmd LED command.
 *
 * @retval 0 success.
 * @retval non-0 failure.
 *
 * @remarks The meaning of ledNum depends on the board design. LEDs are
 * usually registered in the kernel board files as Linux Fixed Regulator
 * devices, where GPIO number, active level, and power dependencies are also
 * defined. The following snippet shows an example with two LED fixed
 * regulators:
 * @code
    FIXED_REGULATOR_DEF(  //Define fixed regulator
            led0,
            "LED0",         3300000,        GPIO_PA(14),
            HIGH_ENABLE,    UN_AT_BOOT,     0,
            "ldo7",         "vled0",        NULL);

    FIXED_REGULATOR_DEF(
            led1,
            "LED1",         3300000,        GPIO_PA(15),
            HIGH_ENABLE,    UN_AT_BOOT,     0,
            "ldo7",         "vled1",        NULL);

    static struct platform_device *fixed_regulator_devices[] __initdata = {
            &gsensor_regulator_device,
            &led0_regulator_device,
            &led1_regulator_device,
    };

    static int __init fix_regulator_init(void)  //subsys_initcall_sync register regulator
    {
            int i;

            for (i = 0; i < ARRAY_SIZE(fixed_regulator_devices); i++)
                    fixed_regulator_devices[i]->id = i;

            return platform_add_devices(fixed_regulator_devices,
                                        ARRAY_SIZE(fixed_regulator_devices));
    }
    subsys_initcall_sync(fix_regulator_init);
 * @endcode
 * @remarks Example:
 * @code
   if (SU_LED_Command(0, LED_ON) < 0)  // Enable LED0
       printf("LED0 turn on error\n");
   if (SU_LED_Command(1, LED_ON) < 0)  //Enable LED1
       printf("LED0 turn on error\n");
   if (SU_LED_Command(0, LED_OFF) < 0)  //Close LED0
       printf("LED1 turn off error\n");
   if (SU_LED_Command(1, LED_OFF) < 0)  //close LED1
       printf("LED1 turn off error\n");
 * @endcode
 * @attention The default handler writes "0" or "1" to
 * /proc/board/power/led%d; cmd == 0 writes "0" and any non-zero command
 * writes "1". As a result, LED_GPIO_UNEXPORT does not have a guaranteed
 * behavior distinct from LED_ON/LED_OFF on the default path, and whether it
 * truly releases the GPIO depends on the specific board support.
 * @attention Pass only non-negative LED indexes that exist on the board for
 * ledNum; cmd should use a public enum value.
 */
int SU_LED_Command(int ledNum, SULedCmd cmd);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __SU_MISC_H__ */
