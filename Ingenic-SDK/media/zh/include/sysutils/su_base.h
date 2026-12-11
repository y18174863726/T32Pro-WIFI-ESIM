/*
 * 系统工具头文件。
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
 * 系统工具基础功能头文件
 */

/**
 * @defgroup sysutils 系统工具
 */

/**
 * @defgroup Sysutils_Base
 * @ingroup sysutils
 * @brief 系统基础功能.
 * @{
 */

/**
 * 设备ID逻辑编码
 */
#define DEVICE_ID_MAGIC     "53ef"

/**
 * 设备ID逻辑编码长度
 */
#define DEVICE_ID_MAGIC_LEN 4

/**
 * 设备ID长度
 */
#define DEVICE_ID_LEN       32

/**
 * 设备型号\设备ID\固件版本信息的最大长度
 */
#define MAX_INFO_LEN        64

/**
 * 设备型号.
 */
typedef struct {
	char chr[MAX_INFO_LEN];		/**< 设备型号字符串缓冲区，最大长度为 MAX_INFO_LEN（含结束符） */
} SUModelNum;

/**
 * 设备软件版本.
 */
typedef struct {
	char chr[MAX_INFO_LEN];		/**< 设备软件版本字符串缓冲区，最大长度为 MAX_INFO_LEN（含结束符） */
} SUVersion;

/**
 * 设备ID.设备ID为唯一值，不同的CPU芯片间的值有差异
 */
typedef union {
	char chr[MAX_INFO_LEN];		/**< 设备ID字符串形式，缓冲区长度为 MAX_INFO_LEN */
	uint8_t hex[MAX_INFO_LEN];	/**< 设备ID原始二进制形式，缓冲区长度为 MAX_INFO_LEN */
} SUDevID;

/**
 * 系统时间结构体.
 */
typedef struct {
	int sec;	/**< 秒数，范围：0~59 */
	int min;	/**< 分钟数，范围：0~59 */
	int hour;	/**< 小时数，范围：0~23 */
	int mday;	/**< 一个月中的第几天，范围：1~31 */
	int mon;	/**< 月份绝对值，范围：1~12 */
	int year;	/**< 年份绝对值，例如 2026 */
} SUTime;

/**
 * 唤醒源类型。
 */
typedef enum {
	WKUP_ALARM = 1,         /**< 定时唤醒 */
	WKUP_KEY,               /**< 按键唤醒 */
	WKUP_MAX,               /**< 唤醒源边界值；调用参数必须小于该值 */
}SUWkup;

/**
 * PM线程睡眠接口使能模式。
 */
typedef enum {
	PM_DISABLE_PAUSE = 0,   /**< 线程睡眠接口失能 */
	PM_ENABLE_PAUSE,        /**< 线程睡眠接口使能 */
	PM_IS_INVAL,            /**< 线程睡眠接口模式无效值；调用参数必须小于该值 */
}eSUPM_EVENT_MODE;

/**
 * PM事件通知方式。
 */
typedef enum {
	PM_EVENT_SYNC = 0,      /**< 同步方式 */
	PM_EVENT_ASYNC,         /**< 异步方式 */
	PM_EVENT_INVAL,         /**< PM事件通知方式无效值；调用参数必须小于该值 */
}eSUPM_EVENT_TYPE;

/**
 * PM相关接口使能状态。
 */
typedef enum {
	PM_API_ENABLE = 0,      /**< 使能PM相关接口 */
	PM_API_DISABLE,         /**< 失能PM相关接口 */
	PM_API_INVAL,           /**< PM接口使能状态无效值；调用参数必须小于该值 */
}eSUPM_API_SET;

/**
 * PM初始化配置。
 */
typedef struct SUPM_Init_Cfg{
	union{
		unsigned int cfg;			/**< PM初始化原始配置字 */
		struct {
			char pm_api_init        :2;/**< PM API初始使能状态，必须小于 PM_API_INVAL */
			char event_mode_init    :2;/**< 线程暂停初始模式，必须小于 PM_IS_INVAL */
			char event_type_init    :2;/**< PM事件同步方式，必须小于 PM_EVENT_INVAL */
		};
	}init;
}SUPM_Init_Cfg_t;

/**
 * @fn int SU_Base_GetModelNumber(SUModelNum *modelNum)
 *
 * @brief: 获取设备型号字符串.
 *
 * @param[out] modelNum 用于返回设备型号的结构体指针.
 *
 * @retval: 0 成功. 非0 失败.
 *
 * @remarks: 接口读取 /proc/cpuinfo 的首行，并把冒号后的型号字符串写入
 * modelNum->chr。
 *
 * @attention modelNum 必须为有效指针；接口不会额外检查空指针。
 */
int SU_Base_GetModelNumber(SUModelNum *modelNum);

/**
 * @fn int SU_Base_GetVersion(SUVersion *version)
 *
 * @brief: 获取设备版本字符串.
 *
 * @param[out] version 用于返回设备版本的结构体指针.
 *
 * @retval: 0 成功.非0 失败.
 *
 * @remarks: 返回值格式为 SYSUTILS-<SDK版本号>。
 *
 * @attention version 必须为有效指针。
 */
int SU_Base_GetVersion(SUVersion *version);

/**
 * @fn int SU_Base_GetDevID(SUDevID *devID)
 *
 * @brief: 获取设备唯一ID字符串.
 *
 * @param[out] devID 用于返回设备ID的结构体指针.
 *
 * @retval: 0 成功. 非0 失败.
 *
 * @remarks: 接口从固定芯片寄存器读取三段信息，按字节序整理后拼接到
 * devID->chr 中。
 *
 * @attention: 每颗CPU芯片的设备ID通常唯一。
 * @attention: 调用前建议将整个 @ref SUDevID 清零，或至少先将 devID->chr[0]
 * 置为 \0，否则接口会在原有字符串后继续追加内容。
 */
int SU_Base_GetDevID(SUDevID *devID);

/**
 * @fn: int SU_Base_GetTime(SUTime *suTime)
 *
 * @brief: 获取RTC当前时间.
 *
 * @param[out] suTime 用于返回时间的结构体指针.
 *
 * @retval: 0 成功. 非0 失败.
 *
 * @remarks: 成功时返回的 year 为绝对年份，mon 为 1~12。
 *
 * @attention suTime 必须为有效指针。
 */
int SU_Base_GetTime(SUTime *suTime);

/**
 * @fn: int SU_Base_GetTimeMs(int *ms)
 *
 * @brief: 获取RTC当前秒内的毫秒位置.
 *
 * @param[out] ms 用于返回毫秒值的指针.
 *
 * @retval: 0 成功. 非0 失败.
 *
 * @remarks: 返回的是当前RTC秒内的毫秒位置，通常落在 0~999 范围内，
 * 并非从某个纪元开始累计的毫秒时间戳。
 *
 * @attention ms 必须为有效指针。
 */
int SU_Base_GetTimeMs(int *ms);

/**
 * @fn: int SU_Base_SetTime(SUTime *suTime)
 *
 * @brief: 设置RTC时间.
 *
 * @param[in] suTime 需要写入的时间结构体指针.
 *
 * @retval: 0 成功. 非0 失败.
 *
 * @remarks: 传入的 year 需使用绝对年份，mon 需使用 1~12。
 *
 * @attention: 传入合法的年月日时分秒；接口只检查指针有效性，其余字段
 * 会直接交给底层RTC驱动处理。
 */
int SU_Base_SetTime(SUTime *suTime);

/**
 * @fn: int SU_Base_SUTime2Raw(SUTime *suTime, uint32_t *rawTime)
 *
 * @brief: 将 @ref SUTime 转换为Unix秒时间戳.
 *
 * @param[in] suTime 时间结构体指针；year 使用绝对年份，mon 使用 1~12.
 * @param[out] rawTime 以 1970-01-01 00:00:00 为起点的秒数.
 *
 * @retval: 0 成功. 非0 失败.
 *
 * @remarks: 适合用于把绝对时间换算成标准Unix秒值，便于应用侧自行做时间比较
 * 或相对时间计算。
 *
 * @attention: suTime 和 rawTime 都必须为有效指针。
 */
int SU_Base_SUTime2Raw(SUTime *suTime, uint32_t *rawTime);

/**
 * @fn: int SU_Base_Raw2SUTime(uint32_t *rawTime, SUTime *suTime)
 *
 * @brief: 将Unix秒时间戳转换为 @ref SUTime .
 *
 * @param[in] rawTime 以 1970-01-01 00:00:00 为起点的秒数.
 * @param[out] suTime 用于返回时间的结构体指针.
 *
 * @retval: 0 成功. 非0 失败.
 *
 * @remarks: 可用于把Unix秒值转换回日历时间。
 *
 * @attention: rawTime 和 suTime 都必须为有效指针。
 * @attention: 该接口的返回格式与 @ref SU_Base_GetTime / @ref SU_Base_SetTime
 * 不一致：suTime->year 返回的是“年份减1900”的值，suTime->mon 返回的是
 * 0~11 的月份编号。应用若继续传给其他时间接口，需先自行换算。
 */
int SU_Base_Raw2SUTime(uint32_t *rawTime, SUTime *suTime);

/**
 * @fn: int SU_Base_SetAlarm(SUTime *suTime)
 *
 * @brief: 设置RTC闹钟时间.
 *
 * @param[in] suTime 需要写入的闹钟时间结构体指针.
 *
 * @retval: 0 成功. 非0 失败.
 *
 * @remarks: 接口把传入时间直接写入RTC闹钟寄存器，支持范围取决于平台
 * RTC驱动能力。
 *
 * @attention: 传入的 year 需使用绝对年份，mon 需使用 1~12。
 * @attention: 传入合法的年月日时分秒；接口除空指针外不做额外范围检查。
 */
int SU_Base_SetAlarm(SUTime *suTime);

/**
 * @fn: int SU_Base_GetAlarm(SUTime *suTime)
 *
 * @brief: 获取当前已配置的RTC闹钟时间.
 *
 * @param[out] suTime 用于返回闹钟时间的结构体指针.
 *
 * @retval: 0 成功. 非0 失败.
 *
 * @remarks: 成功时返回的 year 为绝对年份，mon 为 1~12。
 *
 * @attention: suTime 必须为有效指针；接口不会额外检查空指针。
 */
int SU_Base_GetAlarm(SUTime *suTime);

/**
 * @fn: int SU_Base_EnableAlarm()
 *
 * @brief: 使能RTC闹钟.
 *
 * @retval: 0 成功. 非0 失败.
 *
 * @remarks: 调用前应先通过 @ref SU_Base_SetAlarm 配置闹钟时间。
 *
 * @attention: 如果当前已配置的闹钟时间早于当前RTC时间，接口会返回失败。
 */
int SU_Base_EnableAlarm(void);

/**
 * @fn: int SU_Base_DisableAlarm()
 *
 * @brief: 关闭RTC闹钟.
 *
 * @retval: 0 成功. 非0 失败.
 *
 * @remarks: 接口仅关闭RTC闹钟使能状态，之前配置的闹钟时间会保留，直到被重新设置。
 *
 * @attention: 当已配置的闹钟不应再用于唤醒或通知系统时，请调用此接口。
 */
int SU_Base_DisableAlarm(void);


/**
 * @fn: int SU_Base_SetAlarmTimeMs(int ms)
 *
 * @brief: 设置RTC毫秒闹钟在当前秒内的触发位置.
 *
 * @param[in] ms 目标毫秒位置.
 *
 * @retval: 0 成功. 非0 失败.
 *
 * @remarks: 接口要求 ms > 0。
 * @remarks: 如果 ms 大于当前秒内的毫秒值，则闹钟在本秒稍后触发；否则会等待
 * 下一次经过该毫秒位置时触发。
 *
 * @attention: 该参数表示“秒内毫秒位置”，不是相对延迟毫秒数。
 */
int SU_Base_SetAlarmTimeMs(int ms);

/**
 * @fn: int SU_Base_GetAlarmTimeMs(int *ms)
 *
 * @brief: 获取已配置的RTC毫秒闹钟位置.
 *
 * @param[out] ms 用于返回毫秒位置的指针.
 *
 * @retval: 0 成功. 非0 失败.
 *
 * @remarks: 返回的是当前配置的秒内毫秒位置。
 *
 * @attention: ms 必须为有效指针。
 */
int SU_Base_GetAlarmTimeMs(int *ms);

/**
 * @fn: int SU_Base_EnableAlarmTimeMs()
 *
 * @brief: 使能RTC毫秒闹钟.
 *
 * @retval: 0 成功. 非0 失败.
 *
 * @remarks: 调用前应先通过 @ref SU_Base_SetAlarmTimeMs 配置毫秒闹钟位置。
 *
 * @attention: 接口仅打开毫秒闹钟开关，不会像 @ref SU_Base_EnableAlarm
 * 那样校验配置时间是否晚于当前RTC时间。
 */
int SU_Base_EnableAlarmTimeMs(void);

/**
 * @fn: int SU_Base_DisableAlarmTimeMs(void)
 *
 * @brief: 关闭RTC毫秒闹钟.
 *
 * @retval: 0 成功. 非0 失败.
 *
 * @remarks: 接口仅关闭毫秒闹钟开关，不会清除之前设置的毫秒位置。
 *
 * @attention: 如果只想停止触发而保留当前毫秒配置，可使用此接口。
 */
int SU_Base_DisableAlarmTimeMs(void);

/**
 * @fn: int SU_Base_PollingAlarm(uint32_t timeoutMsec)
 *
 * @brief: 等待RTC闹钟事件.
 *
 * @param[in] timeoutMsec 超时时间，单位：ms.
 *
 * @retval: >0 有闹钟事件到达.
 * @retval: -1 超时或失败.
 *
 * @remarks: 调用后会阻塞，直到RTC闹钟节点变为可读或等待超时。
 * @remarks: 接口会在接口内部打开RTC设备节点进行等待，并在返回前关闭该节点。
 *
 * @attention: 返回 -1 时无法区分是单纯超时还是其他等待失败。
 */
int SU_Base_PollingAlarm(uint32_t timeoutMsec);

/**
 * @fn: int SU_Base_Shutdown(void)
 *
 * @brief: 请求设备关机.
 *
 * @retval: 0 成功. 非0 失败.
 *
 * @remarks: 接口会先执行 sync()，再向1号进程发送关机信号。
 *
 * @attention: 在调用此函数之前请确保已保存所有文件.
 **/
int SU_Base_Shutdown(void);

/**
 * @fn: int SU_Base_Reboot(void)
 *
 * @brief: 请求设备重启.
 *
 * @retval: 0 成功.非0 失败.
 *
 * @remarks: 接口会先执行 sync()，再向1号进程发送重启信号。
 *
 * @attention: 调用该函数后设备会立即重启，请先保存所有文件。
 **/
int SU_Base_Reboot(void);

/**
 * @fn: int SU_Base_Suspend(void)
 *
 * @brief: 让设备进入休眠，并在唤醒后返回.
 *
 * @retval:0 成功.非0 失败.
 *
 * @remarks: 接口使用互斥锁串行化并发调用；函数返回时表示系统已经完成
 * 一次挂起与唤醒过程。
 *
 * @attention: 调用前请先配置好本次休眠希望使用的唤醒来源。
 **/
int SU_Base_Suspend(void);

/**
 * @fn: int SU_Base_SetWkupMode(SUWkup mode)
 *
 * @brief: 设置下一次休眠的唤醒来源.
 *
 * @param[in] mode 唤醒来源，可选按键唤醒或RTC闹钟唤醒.
 *
 * @retval:0 成功.非0 失败.
 *
 * @remarks: 所选唤醒来源会用于下一次休眠请求。
 *
 * @attention: 请在调用 @ref SU_Base_Suspend 之前配置。
 **/
int SU_Base_SetWkupMode(SUWkup mode);

/**
 * @fn: void SU_Base_CtlPwrDown();
 *
 * @brief: 控制SoC的 PWRON 引脚拉低.
 *
 * @retval: -1 失败, 0 成功.
 *
 * @remarks: 接口向RTC控制寄存器写入掉电控制位。
 *
 * @attention: 一旦执行成功，后续RTC读写可能不再可用，应将其视为电源关闭前的
 * 最后阶段控制接口。
 **/
int SU_Base_CtlPwrDown(void);

/**
 * @fn:int SU_Base_GetWkupMode(void)
 *
 * @brief: 获取最近一次唤醒来源.
 *
 * @remarks: 返回值来自RTC唤醒状态寄存器。
 *
 * @retval -1 打开RTC节点失败
 * @retval 0 ioctl失败或硬件返回未识别状态
 * @retval WKUP_ALARM = 1 定时唤醒
 * @retval WKUP_KEY = 2 按键唤醒
 *
 * @attention: 返回值 0 既可能表示ioctl失败，也可能表示硬件返回了未识别状态，
 * 应结合日志或上下文进一步判断；打开RTC节点失败时返回 -1。
 **/
int SU_Base_GetWkupMode(void);

/**
 * 系统 PM 相关接口
 *
 * */

/**
 * @fn: int SU_PM_Init(SUPM_Init_Cfg_t *cfg_p);
 *
 * @brief: 初始化PM协同接口.
 *
 * @param[in] cfg_p PM初始化配置；传 NULL 时使用默认配置：
 * PM_ENABLE_PAUSE、PM_EVENT_SYNC、PM_API_ENABLE。
 *
 * @retval: 0 成功
 * @retval: 非0 失败；当前实现打开节点失败返回 EXIT_FAILURE，读失败返回 -1
 *
 * @remarks: 根据 cfg_p 或默认配置初始化PM协同状态。
 *
 * @attention: 建议在需要接入PM协同的线程或媒体模块启动前调用。
 * @attention: PM协同状态是进程内全局单例；不要并发或重复调用本接口。
 * @attention: cfg_p 可在函数返回后释放；接口只读取其字段。cfg_p
 * 中枚举字段必须小于对应 *_INVAL。
 * */
int SU_PM_Init(SUPM_Init_Cfg_t *cfg_p);

/**
 * @fn: int SU_PM_DeInit(void)
 *
 * @brief: 反初始化PM协同接口.
 *
 * @retval: -1 失败, 0 成功
 *
 * @remarks: 释放由 @ref SU_PM_Init 创建的PM协同状态。
 *
 * @attention: 请在成功执行 @ref SU_PM_Init 后调用。
 * @attention: 若初始化时 pm_api_init = PM_API_DISABLE，当前实现会直接返回0，
 * 不会关闭 /dev/zboost 或销毁内部线程/同步对象；禁用PM API时通常不应再依赖
 * 本接口完成资源释放。
 * */
int SU_PM_DeInit(void);


/**
 * @fn: int SU_PM_WaitThreadSuspend(int timeout);
 *
 * @brief: 等待已注册线程全部进入挂起状态.
 *  条件为：实际挂起线程数达到 @ref SU_PM_InitListenLock 设置的目标数量。
 *
 * @param[in] timeout 超时值；-1 表示一直等待，>0 为预留参数，请勿设置
 *
 * @retval: -1 失败, 0 成功
 *
 * @remarks: 当所有监听线程达到目标挂起数量，或等待失败/超时时返回。
 * @remarks: 若PM API被配置为禁用，本接口直接返回0且不等待。
 *
 * @attention: 等待前应先配置目标线程数，并注册参与PM协同的线程。
 * @attention: 该接口阻塞当前调用线程；返回0只表示用户态写驱动成功或PM API禁用，
 * 不额外返回已挂起线程数量。
 * */
int SU_PM_WaitThreadSuspend(int timeout);


/**
 * @fn: int SU_PM_InitListenLock(int num)
 *
 * @brief: 设置需要等待的线程数量.
 *
 * @param[in] num 目标线程数量.
 *
 * @retval: -1 失败, 0 成功
 *
 * @remarks: 更新 @ref SU_PM_WaitThreadSuspend 使用的目标挂起线程数。
 * @remarks: 若PM API被配置为禁用，本接口直接返回0且不下发配置。
 *
 * @attention: 请在调用 @ref SU_PM_AddThreadListen 前配置。
 * @attention: num 应传入实际要进入
 * @ref SU_PM_TheadSuspend 的监听线程数量。
 * */
int SU_PM_InitListenLock(int num);


/**
 * @fn: int SU_PM_GetListenLockNums(void)
 *
 * @brief: 获取当前配置的目标线程数量.
 *
 * @retval: -1 失败, >0 监听锁数
 *
 * @remarks: 返回 @ref SU_PM_InitListenLock 配置的目标线程数量。
 * @remarks: 若PM API被配置为禁用，本接口返回0。
 *
 * @attention: 应在PM协同层初始化之后调用。
 * */
int SU_PM_GetListenLockNums(void);

/**
 * @fn: int SU_PM_AddThreadListen(void)
 *
 * @brief: 将当前线程加入PM监听集合.
 *
 * @retval: -1 失败
 * @retval: >0 成功，返回线程标识，供 @ref SU_PM_DelThreadListen 使用
 *
 * @remarks: 注册当前调用线程，并返回后续删除时使用的线程标识。
 * @remarks: 若PM API被配置为禁用，本接口返回0，表示未真正注册监听线程。
 *
 * @attention: 成功返回值 >0 时才需要与 @ref SU_PM_DelThreadListen 成对使用。
 * */
int SU_PM_AddThreadListen(void);

/**
 * @fn: int SU_PM_DelThreadListen(int tpid)
 *
 * @brief: 将线程从PM监听集合中移除.
 *
 * @param[in] tpid @ref SU_PM_AddThreadListen 的返回值.
 *
 * @retval: -1 失败, 0 成功
 *
 * @remarks: 将 tpid 对应线程从PM监听集合中移除。
 * @remarks: 若PM API被配置为禁用，本接口直接返回0。
 *
 * @attention: 需要与 @ref SU_PM_AddThreadListen 成对使用。
 * @attention: tpid 必须为 @ref SU_PM_AddThreadListen 成功返回的正值；
 * 负值会直接失败。
 * */
int SU_PM_DelThreadListen(int tpid);


/**
 * @fn: int SU_PM_TheadSuspend(void)
 *
 * @brief: 让当前已注册线程进入PM挂起等待.
 *
 * @retval:
 *      睡眠成功: 0,
 *      睡眠失败: -2,
 *      睡眠功能关闭: -1,
 *
 * @remarks: 当当前事件模式允许挂起时，接口会把当前线程交给系统挂起路径；
 * 被唤醒后函数返回。
 * @remarks: 若PM API被配置为禁用，本接口直接返回0且不阻塞。
 *
 * @attention: 需要先调用 @ref SU_PM_AddThreadListen 注册当前线程。
 * @attention: 只有当前事件模式为 PM_ENABLE_PAUSE 时才会阻塞；为
 * PM_DISABLE_PAUSE 时返回 -1。
 * */
int SU_PM_TheadSuspend(void);


/**
 * @fn: int SU_PM_ThreadResume(void)
 *
 * @brief: 唤醒所有已挂起的监听线程.
 *
 * @retval: -1 失败, 0 成功
 *
 * @remarks: 通知处于挂起等待路径中的监听线程恢复执行。
 * @remarks: 若PM API被配置为禁用，本接口直接返回0且不下发唤醒。
 *
 * @attention: 当PM事件要求已挂起线程恢复时使用。
 * */
int SU_PM_ThreadResume(void);


/**
 * @fn: int SU_PM_EventSend(eSUPM_EVENT_MODE mode, eSUPM_EVENT_TYPE type)
 *
 * @brief: 发送PM控制事件.
 *
 * @param[in] mode 目标挂起模式，控制后续是否允许监听线程进入
 * @ref SU_PM_TheadSuspend 挂起路径。
 * @param[in] type 事件生效方式；同步模式会等待状态切换完成，异步模式仅触发请求。
 *
 * @retval: -1 失败, 0 成功
 *
 * @remarks: 更新PM事件模式，并根据 type 选择同步或异步生效方式。
 * @remarks: 若PM API被配置为禁用，本接口直接返回0且不改变模式。
 * @remarks: 当已有未处理事件时，当前实现返回 -1。
 *
 * @attention: 参数应使用 @ref eSUPM_EVENT_MODE 和
 * @ref eSUPM_EVENT_TYPE 中定义的枚举值，即 mode < PM_IS_INVAL 且
 * type < PM_EVENT_INVAL。
 * */
int SU_PM_EventSend(eSUPM_EVENT_MODE mode, eSUPM_EVENT_TYPE type);

/**
 * @fn: eSUPM_EVENT_MODE SU_PM_GetEvent(void)
 *
 * @brief: 获取当前PM事件模式.
 *
 * @retval: 当前模式枚举值，见 @ref eSUPM_EVENT_MODE 。
 *
 * @remarks: 返回当前选择的PM事件模式。
 * @remarks: 若PM API被配置为禁用，本接口返回 PM_DISABLE_PAUSE。
 *
 * @attention: PM协同功能启用时，应在 @ref SU_PM_Init 之后调用。
 * */
eSUPM_EVENT_MODE SU_PM_GetEvent(void);


/**
 * @fn: int SU_PM_RequestWakeLock(const char *name)
 *
 * @brief: 申请唤醒锁.
 *
 * @param[in] name 唤醒锁名称.
 *
 * @retval: -1 失败, 0 成功
 *
 * @remarks: 向平台 PM 层申请一个具名唤醒锁。
 *
 * @attention: 和 @ref SU_PM_ReleaseWakeLock 成对使用。
 * @attention: name 必须为有效的NUL结尾字符串，函数只在调用期间读取。
 * */
int SU_PM_RequestWakeLock(const char *name);


/**
 * @fn: int SU_PM_ReleaseWakeLock(const char *name)
 *
 * @brief: 释放唤醒锁.
 *
 * @param[in] name 唤醒锁名称.
 *
 * @retval: -1 失败, 0 成功
 *
 * @remarks: 释放此前通过 @ref SU_PM_RequestWakeLock 申请的具名唤醒锁。
 *
 * @attention: 和 @ref SU_PM_RequestWakeLock 成对使用。
 * @attention: name 必须为有效的NUL结尾字符串，函数只在调用期间读取。
 * */
int SU_PM_ReleaseWakeLock(const char *name);


/**
 * @fn: int SU_Base_GetWakeupCount(void)
 *
 * @brief: 读取一次系统唤醒计数接口.
 *
 * @retval: -1 失败, 0 成功
 *
 * @remarks: 接口仅校验 /sys/power/wakeup_count 可读，不会把具体计数值
 * 返回给调用者。
 *
 * @attention: 如需配合系统休眠流程，建议在休眠前调用。
 * */
int SU_Base_GetWakeupCount(void);

/**
 * @fn: int SU_PM_Set_CPUOnline(int online)
 *
 * @brief: 设置CPU1是否在线.
 *
 * @param[in] online CPU1在线状态；1 表示启用CPU1，0 表示关闭CPU1。
 *
 * @retval: -1 失败, 0 成功
 *
 * @remarks: 请求将CPU1置为在线或离线状态。
 *
 * @attention: 该操作依赖平台CPU热插拔支持，并可能需要足够的系统权限。
 * @attention: online 必须限制为0或1。
 * */
int SU_PM_Set_CPUOnline(int online);


/**
 * @fn: int SU_PM_Get_CPUOnlineNums(void)
 *
 * @brief: 获取当前在线CPU数量.
 *
 * @retval: >0 CPU数量, -1 失败
 *
 * @remarks: 读取平台CPU在线状态，并返回当前在线CPU数量。
 *
 * @attention: 如果其他组件修改CPU热插拔状态，返回值可能随之变化。
 * */
int SU_PM_Get_CPUOnlineNums(void);

/**
 * @fn: void SU_PM_Sleep(unsigned int msec)
 *
 * @brief: 让当前线程休眠指定毫秒数.
 *
 * @param[in] msec 休眠时长，单位：ms.
 *
 * @remarks: 接口通过系统提供的PM睡眠系统调用完成等待。
 *
 * @attention: 该接口只阻塞当前调用线程。
 * @attention: 当前用户态实现把 msec 原样传给 sys_zboost_sleep，
 * 而当前内核公开原型参数名为 seconds；调用前需确认目标内核该系统调用的实际时间单位。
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
