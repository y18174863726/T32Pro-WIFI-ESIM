#ifndef __LOG_H__
#define __LOG_H__
#include <stddef.h>
#include "config.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;


#define REG8(addr)	*((volatile u8 *)(addr))
#define REG16(addr)	*((volatile u16 *)(addr))
#define REG32(addr)	*((volatile u32 *)(addr))

#if defined(UART0_DEBUG_PC08) || defined(UART0_DEBUG_PB22)
#define UART_BASE 0x10030000
#endif

#if defined(UART1_DEBUG_PA06) || defined(UART1_DEBUG_PB23)
#define UART_BASE 0x10031000
#endif

#if defined(UART2_DEBUG_PA10) || defined(UART2_DEBUG_PA13)
#define UART_BASE 0x10032000
#endif

#define OFF_RDR		(0x00)	   /* R  8b H'xx */
#define OFF_LSR		(0x14)	   /* R  8b H'00 */
#define OFF_TDR		(0x00)	   /* W  8b H'xx */
#define UART_LSR_TDRQ	(1 << 5)   /* 1: transmit FIFO half "empty" */
#define UART_LSR_TEMT	(1 << 6)   /* 1: transmit FIFO and shift registers empty */
#define UART_LSR_DR	(1 << 0)   /* 0: receive FIFO is empty  1: receive data is ready */

/* 日志级别：级别 <= riscv_log_level 才输出。 */
#define RISCV_LOG_OFF	0
#define RISCV_LOG_WARN	1
#define RISCV_LOG_INFO	2
#define RISCV_LOG_DEBUG	3
#define RISCV_LOG_TRACE	4

#ifndef RISCV_LOG_DEFAULT
#define RISCV_LOG_DEFAULT	RISCV_LOG_INFO
#endif

/* 编译期上限；超过上限的调用点和格式串不会进入镜像。 */
#ifndef RISCV_LOG_MAX_LEVEL
#define RISCV_LOG_MAX_LEVEL RISCV_LOG_TRACE
#endif

extern unsigned int riscv_log_level;

/* 日常日志入口。 */
int printf_level(unsigned int level, const char *fmt, ...);

#define printf_warn(fmt, ...)	printf_level(RISCV_LOG_WARN, fmt, ##__VA_ARGS__)
#define printf_info(fmt, ...)	printf_level(RISCV_LOG_INFO, fmt, ##__VA_ARGS__)

#if RISCV_LOG_MAX_LEVEL >= RISCV_LOG_DEBUG
#define printf_debug(fmt, ...)	printf_level(RISCV_LOG_DEBUG, fmt, ##__VA_ARGS__)
#else
#define printf_debug(fmt, ...)	do { } while (0)
#endif

#if RISCV_LOG_MAX_LEVEL >= RISCV_LOG_TRACE
#define printf_trace(fmt, ...)	printf_level(RISCV_LOG_TRACE, fmt, ##__VA_ARGS__)
#else
#define printf_trace(fmt, ...)	do { } while (0)
#endif

/* 修改运行时日志级别。 */
void riscv_log_level_ctrl(unsigned int level);

/* 裸 printf 仅用于交班参数、日志级别回显和错误路径。 */
int printf(const char *fmt, ...);

/* 输出启动耗时。 */
int print_boottime(const char *fmt, ...);

/* 时间戳取 TCU3 计数，实现在 riscv_common.c */
int get_timer(void);

/* 保留旧调用名；时间戳由 log_write() 统一添加。 */
#define tprintf(fmt, ...)	printf(fmt, ##__VA_ARGS__)

#define tprintf_ms(fmt, ...)	printf(fmt, ##__VA_ARGS__)

int printf_test(const char *fmt, ...);
int sprintf(char *buf, const char *fmt, ...);

int log_write_reset(unsigned int log_addr);
#endif
