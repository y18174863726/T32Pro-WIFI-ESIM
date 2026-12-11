/*
 * IMP工具头文件。
 *
 * Copyright (C) 2014 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __IMP_UTILS_H__
#define __IMP_UTILS_H__

#include "imp_common.h"

#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */

/**
 * @file
 * IMP工具头文件
 */

#undef offsetof
#ifdef __compiler_offsetof
#define offsetof(TYPE,MEMBER) __compiler_offsetof(TYPE,MEMBER)
#else
#define offsetof(TYPE, MEMBER) ((size_t) &((TYPE *)0)->MEMBER)
#endif

/**
 * container_of - 通过结构体成员指针反推出包含该成员的结构体指针
 *                拷贝自 kernel.h
 * @ptr:	成员指针。
 * @type:	包含该成员的结构体类型。
 * @member:	成员在结构体中的名称。
 *
 */
#define container_of(ptr, type, member) ({			\
	const typeof( ((type *)0)->member ) *__mptr = (ptr);	\
	(type *)( (char *)__mptr - offsetof(type,member) );})

#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))

/**
 * @fn char *IMPPixfmtToString(IMPPixelFormat pixfmt)
 *
 * 将像素格式枚举转换为可读字符串。
 *
 * @param[in] pixfmt 像素格式枚举值
 *
 * @retval 非NULL 像素格式对应的静态字符串指针
 * @retval NULL 未识别的像素格式
 *
 * @remarks 返回值指向 SDK 维护的静态字符串表。
 *
 * @attention 调用者不得释放、修改该返回值，也不应依赖其地址做跨版本兼容判断。
 */
char *IMPPixfmtToString(IMPPixelFormat pixfmt);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __IMP_UTILS_H__ */
