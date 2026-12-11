/*
 * 其他工具头文件。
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
 * 系统工具其他功能头文件
 */

/**
 * @defgroup Sysutils_Misc
 * @ingroup sysutils
 * @brief 其他功能.
 * @{
 */

/**
 * 按键事件.
 */
typedef enum {
	KEY_RELEASED,	/**< 按键抬起 */
	KEY_PRESSED,	/**< 按键按下 */
} SUKeyEvent;

/**
 * LED行为命令.
 */
typedef enum {
	LED_OFF = 0,		/**< LED关闭 */
	LED_ON,			/**< LED点亮 */
	LED_GPIO_UNEXPORT,      /**< 关闭LED占用的GPIO；当前默认实现会按非0命令写 "1"，是否真正unexport依赖板级实现 */
} SULedCmd;

/**
 * @fn int SU_Key_OpenEvent(void)
 *
 * 打开按键事件句柄。
 *
 * @retval >0 成功，返回按键事件句柄。
 * @retval <=0 失败。
 *
 * @remarks 接口会在 /dev/input 中查找设备名为 gpio_keys 或 gpio-keys
 * 的输入设备，并打开对应节点。
 * @remarks 成功打开后，该句柄即可开始接收后续按键事件，直到调用
 * @ref SU_Key_CloseEvent 关闭。
 * @remarks 若打开多个独立句柄，则每个按键事件会分别投递到这些句柄。
 * @remarks 例如，两个线程分别打开了一个按键事件，每个线程持有一个句柄，则这两个线程会读取到相同的事件序列。
 * 但是如果两个线程共享同一个句柄，则每个按键事件只能被读取到一次。
 *
 * @attention 如果应用希望每个线程都收到完整事件流，应为每个线程分别打开独立句柄，而不要共享同一个句柄。
 * @attention 当前实现要求系统中存在设备名为 gpio_keys 或 gpio-keys 的输入节点；如果没有匹配设备，内部路径变量可能未初始化，不要在无gpio-keys驱动的板级上调用。
 */
int SU_Key_OpenEvent(void);

/**
 * @fn int SU_Key_CloseEvent(int evfd)
 *
 * 关闭按键事件句柄。
 *
 * @param[in] evfd 按键事件句柄
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @attention evfd 应为此前通过 @ref SU_Key_OpenEvent 成功返回的句柄。
 * @attention 关闭前应停止其它线程对同一 evfd 调用 @ref SU_Key_ReadEvent；关闭成功后不得再次读取或重复关闭该句柄。
 * 当前实现直接调用 close(evfd)，负数或无效fd会按系统 close 语义失败。
 */
int SU_Key_CloseEvent(int evfd);

/**
 * @fn int SU_Key_ReadEvent(int evfd, int *keyCode, SUKeyEvent *event)
 *
 * 读取一条按键事件。
 *
 * @param[in] evfd 按键事件句柄
 * @param[out] keyCode 按键码
 * @param[out] event 按键事件指针.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 该函数阻塞，直到有按键事件发生后返回。
 * @remarks 接口只返回 EV_KEY 类型事件，其他输入事件会被忽略。
 * @remarks 当底层 input_event.value != 0 时返回 @ref KEY_PRESSED ，否则返回
 * @ref KEY_RELEASED ；返回的 keyCode 为 Linux input 键码的低8bit。
 * @remarks 按键码定义在 linux/input.h 中，与 GPIO 的映射关系定义在内核板级文件中。
 * @remarks 例如几个常用的按键：
 * @code
	#define KEY_HOME                102 //HOME键
	#define KEY_POWER               116 //开关机键，一般也可用来作为唤醒键
	#define KEY_WAKEUP              143 //唤醒键，除POWER键之外用来唤醒系统的按键
	#define KEY_F13                 183 //当PIR作为按键使用时被定义为F13键
 * @endcode
 *
 * @remarks 按键键码与GPIO号的定义，是否作为唤醒源，有效电平等信息均定义在内核板级文件中，如下所示：
 *
 * @code
	struct gpio_keys_button __attribute__((weak)) board_buttons[] = {
	#ifdef GPIO_HOME
		{
			.gpio           = GPIO_HOME,		//定义GPIO号
			.code           = KEY_HOME,			//定义按键码
			.desc           = "home key",
			.active_low     = ACTIVE_LOW_HOME,	//定义有效电平
	#ifdef WAKEUP_HOME
			.wakeup         = WAKEUP_HOME,		//定义是否可做为唤醒源，1为可唤醒suspend
	#endif
	#ifdef CAN_DISABLE_HOME
			.can_disable    = CAN_DISABLE_HOME,	//定义是否可以被Disable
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
 * @remarks 对于数字PIR，一种使用方式是把PIR作为一个按键定义，PIR触发相当于按键按下事件(@ref KEY_PRESSED)，
 * PIR恢复相当于按键抬起事件(@ref KEY_RELEASED)。若需要PIR唤醒功能，则把PIR对应的按键定义为唤醒源即可。
 * @remarks API 详细用法可参考 sample-keyevent.c。
 *
 * @attention keyCode 和 event 必须为有效指针；evfd 应为
 * @ref SU_Key_OpenEvent 返回的有效句柄。多个线程共享同一 evfd 时，同一条事件只会被其中一个读取者取走。
 * @attention 该接口没有超时参数，会阻塞在 read() 上直到收到输入事件或fd出错；如需取消阻塞，应由其他线程关闭fd或使用独立事件线程。
 */
int SU_Key_ReadEvent(int evfd, int *keyCode, SUKeyEvent *event);

/**
 * @fn int SU_Key_DisableEvent(int keyCode)
 *
 * 禁用指定按键事件。
 *
 * @param[in] keyCode 按键码
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 接口首次调用时会从
 * /sys/devices/platform/gpio_keys/keys 或
 * /sys/devices/platform/gpio-keys/keys 读取板级已注册按键表，
 * 再通过 disabled_keys 节点更新状态。
 * @remarks 如果按键被配置为唤醒源，那么在系统 suspend 时，即使该按键当前没有被应用打开，按下它也会唤醒系统。
 * @remarks 禁用后，接口会关闭该按键事件对应的中断，因此该按键也无法再用于唤醒系统。
 * @remarks 该 API 可用于禁用 PIR“按键”的唤醒能力。
 *
 * @attention 该接口仅对板级已注册且允许Disable的键码有实际意义；如果 keyCode
 * 未出现在板级键表中，调用结果可能表现为无变化。
 * @attention 首次调用会在进程内缓存最多32个按键码，后续不会重新读取板级键表；当前实现没有为这份全局缓存加锁，多线程Enable/Disable同一组按键时应由调用方串行化。
 */
int SU_Key_DisableEvent(int keyCode);

/**
 * @fn int SU_Key_EnableEvent(int keyCode)
 *
 * 重新启用指定按键事件。
 *
 * @param[in] keyCode 按键码
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks 这是禁用按键事件的反向操作，详见 @ref SU_Key_DisableEvent(int keyCode) 。
 * @remarks 接口会复用与Disable相同的板级键表和 disabled_keys 节点来恢复状态。
 *
 * @attention 该接口仅对板级已注册且允许Disable的键码有实际意义；如果 keyCode
 * 未出现在板级键表中，调用结果可能表现为无变化。
 * @attention 首次调用会在进程内缓存最多32个按键码，后续不会重新读取板级键表；当前实现没有为这份全局缓存加锁，多线程Enable/Disable同一组按键时应由调用方串行化。
 */
int SU_Key_EnableEvent(int keyCode);

/**
 * @fn int SU_LED_Command(int ledNum, SULedCmd cmd)
 *
 * 发送 LED 控制命令。
 *
 * @param[in] ledNum LED号.
 * @param[in] cmd LED行为命令.
 *
 * @retval 0 成功.
 * @retval 非0 失败.
 *
 * @remarks ledNum 的具体编号取决于开发板。LED 通常在内核板级文件中注册为 Linux
 * Fixed Regulator 设备，并在那里定义 GPIO 号、有效电平和供电关系等信息。下面给出两个
 * LED fixed regulator 的定义示例：
 * @code
    FIXED_REGULATOR_DEF(  //定义fixed regulator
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

    static int __init fix_regulator_init(void)  //在subsys_initcall_sync中注册regulator
    {
            int i;

            for (i = 0; i < ARRAY_SIZE(fixed_regulator_devices); i++)
                    fixed_regulator_devices[i]->id = i;

            return platform_add_devices(fixed_regulator_devices,
                                        ARRAY_SIZE(fixed_regulator_devices));
    }
    subsys_initcall_sync(fix_regulator_init);
 * @endcode
 * @remarks 此API的使用示例：
 * @code
   if (SU_LED_Command(0, LED_ON) < 0)  //使能LED0
       printf("LED0 turn on error\n");
   if (SU_LED_Command(1, LED_ON) < 0)  //使能LED1
       printf("LED0 turn on error\n");
   if (SU_LED_Command(0, LED_OFF) < 0)  //关闭LED0
       printf("LED1 turn off error\n");
   if (SU_LED_Command(1, LED_OFF) < 0)  //关闭LED1
       printf("LED1 turn off error\n");
 * @endcode
 * @attention 默认处理逻辑向 /proc/board/power/led%d 写入 "0" 或 "1"；
 * 其中 cmd == 0 写 "0"，任意非0命令写 "1"。因此 LED_GPIO_UNEXPORT
 * 在默认路径下不保证与 LED_ON/LED_OFF 具有独立效果，是否真正释放GPIO依赖具体板级实现。
 * @attention ledNum 应只传板级实际存在的非负LED编号；cmd 应使用公开枚举值。
 */
int SU_LED_Command(int ledNum, SULedCmd cmd);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __SU_MISC_H__ */
