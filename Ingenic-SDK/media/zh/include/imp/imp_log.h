/*
 * IMP日志功能头文件。
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __IMP_LOG_H__
#define __IMP_LOG_H__

/**
 * @file
 * 日志接口头文件
 */

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

/**
 * 定义日志等级
 */
enum {
	IMP_LOG_LEVEL_UNKNOWN,
	IMP_LOG_LEVEL_STDOUT,
	IMP_LOG_LEVEL_VERBOSE,
	IMP_LOG_LEVEL_DEBUG,
	IMP_LOG_LEVEL_INFO,
	IMP_LOG_LEVEL_WARN,
	IMP_LOG_LEVEL_ERROR,
	IMP_LOG_LEVEL_FATAL,
	IMP_LOG_LEVEL_SILENT
};

#define IMP_LOG_LEVEL_DEFAULT IMP_LOG_LEVEL_DEBUG

/**
 * 定义日志输出目标
 */
#define IMP_LOG_OUT_STDOUT      0
#define IMP_LOG_OUT_LOCAL_FILE  1
#define IMP_LOG_OUT_SERVER      2
//#define IMP_LOG_OUT_DEFAULT IMP_LOG_OUT_SERVER
#define IMP_LOG_OUT_DEFAULT IMP_LOG_OUT_STDOUT

/**
 * 定义日志选项位掩码
 *
 * @remarks 接口的默认格式化流程主要对 FILE/LINE/FUNC 选项生效。
 * @remarks PID/USTIME/MODULE 选项位会被保存，但默认输出路径中未实际参与格式化。
 */
#define IMP_LOG_OP_PID_SHIFT     0
#define IMP_LOG_OP_USTIME_SHIFT  1
#define IMP_LOG_OP_MODULE_SHIFT  2
#define IMP_LOG_OP_FILE_SHIFT    3
#define IMP_LOG_OP_FUNC_SHIFT    4
#define IMP_LOG_OP_LINE_SHIFT    5


#define IMP_LOG_OP_PID      (1<<IMP_LOG_OP_PID_SHIFT)
#define IMP_LOG_OP_USTIME   (1<<IMP_LOG_OP_USTIME_SHIFT)
#define IMP_LOG_OP_MODULE   (1<<IMP_LOG_OP_MODULE_SHIFT)
#define IMP_LOG_OP_FILE     (1<<IMP_LOG_OP_FILE_SHIFT)
#define IMP_LOG_OP_FUNC     (1<<IMP_LOG_OP_FUNC_SHIFT)
#define IMP_LOG_OP_LINE     (1<<IMP_LOG_OP_LINE_SHIFT)
#define IMP_LOG_OP_NONE     0
#define IMP_LOG_OP_ALL      (IMP_LOG_OP_PID|IMP_LOG_OP_USTIME|IMP_LOG_OP_MODULE|IMP_LOG_OP_FILE|IMP_LOG_OP_FUNC|IMP_LOG_OP_LINE)

#define IMP_LOG_OP_DEFAULT  IMP_LOG_OP_ALL


/**
 * 日志底层输出函数。
 *
 * @fn void imp_log_fun(int le, int op, int out, const char* tag, const char* file, int line, const char* func, const char* fmt, ...)
 *
 * @param[in] le 日志等级，使用 IMP_LOG_LEVEL_*
 * @param[in] op 日志选项位掩码，使用 IMP_LOG_OP_*
 * @param[in] out 输出目标，使用 IMP_LOG_OUT_*
 * @param[in] tag 模块标签字符串，输出到logcat路径时会使用
 * @param[in] file 文件名字符串，通常由日志宏传入 __FILE__
 * @param[in] line 行号，通常由日志宏传入 __LINE__
 * @param[in] func 函数名字符串，通常由日志宏传入 __func__
 * @param[in] fmt printf风格格式字符串
 *
 * @attention 该函数主要供日志宏内部调用，应用通常无需直接使用。fmt 必须有效；
 * 当 op 中开启 FILE/LINE/FUNC 时，对应字符串指针也必须有效。实现内部串行化输出，
 * 但日志优先级来自 /dev/log_main，低于当前优先级的日志会被直接丢弃。
 */
void imp_log_fun(int le, int op, int out, const char* tag, const char* file, int line, const char* func, const char* fmt, ...);

/**
 * 设置打印选项位掩码
 *
 * @fn void IMP_Log_Set_Option(int op);
 *
 * @param[in] op 由 @ref IMP_LOG_OP_* 组合得到的位掩码
 *
 * @remarks 当前接口仅更新进程内保存的静态打印选项，不会修改日志级别或输出目标。
 *
 * @attention 接口主要对 @ref IMP_LOG_OP_FILE 、@ref IMP_LOG_OP_LINE 和
 * @ref IMP_LOG_OP_FUNC 生效；@ref IMP_LOG_OP_PID 、@ref IMP_LOG_OP_USTIME 和
 * @ref IMP_LOG_OP_MODULE 在默认格式化路径中保留但未实际输出。
 */
void IMP_Log_Set_Option(int op);

/**
 * 获取打印选项位掩码
 *
 * @fn int IMP_Log_Get_Option(void );
 *
 * @retval 返回当前进程中保存的打印选项位掩码
 *
 * @remarks 返回值仅反映最近一次通过 @ref IMP_Log_Set_Option 设置的本地选项，
 * 不代表 /dev/log_main 中配置的日志优先级。
 *
 * @attention 该接口只读进程内静态变量，无输入参数，也不会同步或查询内核日志设备状态。
 */
int  IMP_Log_Get_Option(void);

/**
 * 保留接口
 */
#define IMP_LOG_PRINT(tag, le, op, fmt, ...) \
	imp_log_fun(le, op, IMP_LOG_OUT_STDOUT, tag, __FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__)

#define IMP_LOG_TO_FILE(tag, le, op, fmt, ...) \
	imp_log_fun(le, op, IMP_LOG_OUT_LOCAL_FILE, tag, __FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__)

#define IMP_LOG_TO_SERVER(tag, le, op, fmt, ...) \
	imp_log_fun(le, op, IMP_LOG_OUT_SERVER, tag, __FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__)

#define IMP_LOG_GET_OPTION IMP_Log_Get_Option()

/* 默认日志宏走 IMP_LOG_TO_SERVER；若运行时优先级被设为 IMP_LOG_LEVEL_STDOUT，
 * 底层实现会强制切换到 stdout。 */
#define IMP_LOG IMP_LOG_TO_SERVER

/**
 * @def IMP_LOG_UNK
 * UNKNOWN等級打印接口
 */
#define IMP_LOG_UNK(tag, fmt, ...)		IMP_LOG(tag, IMP_LOG_LEVEL_UNKNOWN, IMP_LOG_GET_OPTION, fmt, ##__VA_ARGS__)
/**
 * @def IMP_LOG_VERBOSE
 * VERBOSE等級打印接口
 */
#define IMP_LOG_VERBOSE(tag, fmt, ...)		IMP_LOG(tag, IMP_LOG_LEVEL_VERBOSE, IMP_LOG_GET_OPTION, fmt, ##__VA_ARGS__)
/**
 * @def IMP_LOG_DBG
 * DEBUG等級打印接口
 */
#define IMP_LOG_DBG(tag, fmt, ...)		IMP_LOG(tag, IMP_LOG_LEVEL_DEBUG, IMP_LOG_GET_OPTION, fmt, ##__VA_ARGS__)
/**
 * @def IMP_LOG_INFO
 * INFO等級打印接口
 */
#define IMP_LOG_INFO(tag, fmt, ...)		IMP_LOG(tag, IMP_LOG_LEVEL_INFO, IMP_LOG_GET_OPTION, fmt, ##__VA_ARGS__)
/**
 * @def IMP_LOG_WAR
 * WARN等級打印接口
 */
#define IMP_LOG_WARN(tag, fmt, ...)		IMP_LOG(tag, IMP_LOG_LEVEL_WARN, IMP_LOG_GET_OPTION, fmt, ##__VA_ARGS__)
/**
 * @def IMP_LOG_ERR
 * ERROR等級打印接口
 */
#define IMP_LOG_ERR(tag, fmt, ...)		IMP_LOG(tag, IMP_LOG_LEVEL_ERROR, IMP_LOG_GET_OPTION, fmt, ##__VA_ARGS__)
/**
 * @def IMP_LOG_FATAL
 * FATAL等級打印接口
 */
#define IMP_LOG_FATAL(tag, fmt, ...)		IMP_LOG(tag, IMP_LOG_LEVEL_FATAL, IMP_LOG_GET_OPTION, fmt, ##__VA_ARGS__)
/**
 * @def IMP_LOG_SILENT
 * SILENT等級打印接口
 */
#define IMP_LOG_SILENT(tag, fmt, ...)		IMP_LOG(tag, IMP_LOG_LEVEL_SILENT, IMP_LOG_GET_OPTION, fmt, ##__VA_ARGS__)

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */


#endif /* __IMP_LOG_H__ */
