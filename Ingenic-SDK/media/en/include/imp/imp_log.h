/*
 * IMP log func header file.
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __IMP_LOG_H__
#define __IMP_LOG_H__

/**
 * @file
 * Log interface header file
 */

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */

/**
 * define log level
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
 * define log out
 */
#define IMP_LOG_OUT_STDOUT      0
#define IMP_LOG_OUT_LOCAL_FILE  1
#define IMP_LOG_OUT_SERVER      2
//#define IMP_LOG_OUT_DEFAULT IMP_LOG_OUT_SERVER
#define IMP_LOG_OUT_DEFAULT IMP_LOG_OUT_STDOUT

/**
 * define log option bitmask
 *
 * @remarks the default formatting path mainly honors
 * FILE/LINE/FUNC option bits.
 * @remarks PID/USTIME/MODULE bits are stored, but they are not formatted into
 * the default output path.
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
 * Low-level log output function.
 *
 * @fn void imp_log_fun(int le, int op, int out, const char* tag, const char* file, int line, const char* func, const char* fmt, ...)
 *
 * @param[in] le Log level, using IMP_LOG_LEVEL_*.
 * @param[in] op Log option bitmask, using IMP_LOG_OP_*.
 * @param[in] out Output target, using IMP_LOG_OUT_*.
 * @param[in] tag Module tag string, used by the logcat output path.
 * @param[in] file File-name string, normally passed by log macros as __FILE__.
 * @param[in] line Line number, normally passed by log macros as __LINE__.
 * @param[in] func Function-name string, normally passed by log macros as __func__.
 * @param[in] fmt printf-style format string.
 *
 * @attention This function is mainly used by the log macros themselves, and
 * applications normally do not need to call it directly. fmt must be valid;
 * when FILE/LINE/FUNC bits are enabled in op, the corresponding string
 * pointers must also be valid. The implementation serializes output internally,
 * but the log priority is read from /dev/log_main; messages below the current
 * priority are dropped.
 */
void imp_log_fun(int le, int op, int out, const char* tag, const char* file, int line, const char* func, const char* fmt, ...);

/**
 * Set the log option bitmask.
 *
 * @fn void IMP_Log_Set_Option(int op);
 *
 * @param[in] op Bitmask composed from @ref IMP_LOG_OP_* values.
 *
 * @remarks This interface only updates the process-local static option value.
 * It does not change the log priority or output target.
 *
 * @attention The API mainly honors @ref IMP_LOG_OP_FILE ,
 * @ref IMP_LOG_OP_LINE and @ref IMP_LOG_OP_FUNC . The
 * @ref IMP_LOG_OP_PID , @ref IMP_LOG_OP_USTIME and @ref IMP_LOG_OP_MODULE
 * bits are kept but are not formatted in the default output path.
 */
void IMP_Log_Set_Option(int op);

/**
 * Get the current log option bitmask.
 *
 * @fn int IMP_Log_Get_Option(void );
 *
 * @retval Returns the process-local log option bitmask.
 *
 * @remarks The return value only reflects the most recent local setting written
 * by @ref IMP_Log_Set_Option . It does not reflect the log priority configured
 * in /dev/log_main.
 *
 * @attention This API only reads the process-local static option value. It has
 * no input parameter and does not synchronize with or query the kernel log
 * device state.
 */
int  IMP_Log_Get_Option(void);

/**
 * reserved interface
 */
#define IMP_LOG_PRINT(tag, le, op, fmt, ...) \
	imp_log_fun(le, op, IMP_LOG_OUT_STDOUT, tag, __FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__)

#define IMP_LOG_TO_FILE(tag, le, op, fmt, ...) \
	imp_log_fun(le, op, IMP_LOG_OUT_LOCAL_FILE, tag, __FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__)

#define IMP_LOG_TO_SERVER(tag, le, op, fmt, ...) \
	imp_log_fun(le, op, IMP_LOG_OUT_SERVER, tag, __FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__)

#define IMP_LOG_GET_OPTION IMP_Log_Get_Option()

/* The default log macro routes to IMP_LOG_TO_SERVER; if the runtime priority is
 * set to IMP_LOG_LEVEL_STDOUT, the API forces output to stdout. */
#define IMP_LOG IMP_LOG_TO_SERVER

/**
 * @def IMP_LOG_UNK
 * UNKNOWN level of the print interface
 */
#define IMP_LOG_UNK(tag, fmt, ...)		IMP_LOG(tag, IMP_LOG_LEVEL_UNKNOWN, IMP_LOG_GET_OPTION, fmt, ##__VA_ARGS__)
/**
 * @def IMP_LOG_VERBOSE
 * VERBOSE level of the print interface
 */
#define IMP_LOG_VERBOSE(tag, fmt, ...)		IMP_LOG(tag, IMP_LOG_LEVEL_VERBOSE, IMP_LOG_GET_OPTION, fmt, ##__VA_ARGS__)
/**
 * @def IMP_LOG_DBG
 * DEBUG level of the print interface
 */
#define IMP_LOG_DBG(tag, fmt, ...)		IMP_LOG(tag, IMP_LOG_LEVEL_DEBUG, IMP_LOG_GET_OPTION, fmt, ##__VA_ARGS__)
/**
 * @def IMP_LOG_INFO
 * INFO level of the print interface
 */
#define IMP_LOG_INFO(tag, fmt, ...)		IMP_LOG(tag, IMP_LOG_LEVEL_INFO, IMP_LOG_GET_OPTION, fmt, ##__VA_ARGS__)
/**
 * @def IMP_LOG_WAR
 * WARN level of the print interface
 */
#define IMP_LOG_WARN(tag, fmt, ...)		IMP_LOG(tag, IMP_LOG_LEVEL_WARN, IMP_LOG_GET_OPTION, fmt, ##__VA_ARGS__)
/**
 * @def IMP_LOG_ERR
 * ERROR level of the print interface
 */
#define IMP_LOG_ERR(tag, fmt, ...)		IMP_LOG(tag, IMP_LOG_LEVEL_ERROR, IMP_LOG_GET_OPTION, fmt, ##__VA_ARGS__)
/**
 * @def IMP_LOG_FATAL
 * FATAL level of the print interface
 */
#define IMP_LOG_FATAL(tag, fmt, ...)		IMP_LOG(tag, IMP_LOG_LEVEL_FATAL, IMP_LOG_GET_OPTION, fmt, ##__VA_ARGS__)
/**
 * @def IMP_LOG_SILENT
 * SILENT level of the print interface
 */
#define IMP_LOG_SILENT(tag, fmt, ...)		IMP_LOG(tag, IMP_LOG_LEVEL_SILENT, IMP_LOG_GET_OPTION, fmt, ##__VA_ARGS__)

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */


#endif /* __IMP_LOG_H__ */
