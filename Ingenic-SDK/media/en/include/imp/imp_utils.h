/*
 * IMP utils header file.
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
 * IMP utils header file
 */

#undef offsetof
#ifdef __compiler_offsetof
#define offsetof(TYPE,MEMBER) __compiler_offsetof(TYPE,MEMBER)
#else
#define offsetof(TYPE, MEMBER) ((size_t) &((TYPE *)0)->MEMBER)
#endif

/**
 * container_of - cast a member of a structure out to the containing structure
 *                Copy from kernel.h
 * @ptr:	the pointer to the member.
 * @type:	the type of the container struct this is embedded in.
 * @member:	the name of the member within the struct.
 *
 */
#define container_of(ptr, type, member) ({			\
	const typeof( ((type *)0)->member ) *__mptr = (ptr);	\
	(type *)( (char *)__mptr - offsetof(type,member) );})

#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))

/**
 * @fn char *IMPPixfmtToString(IMPPixelFormat pixfmt)
 *
 * Convert a pixel format enum value to a readable string.
 *
 * @param[in] pixfmt Pixel format enum value.
 *
 * @retval Non-NULL Static string pointer for the pixel format.
 * @retval NULL The pixel format is not recognized.
 *
 * @remarks The return value points to an SDK-owned static string table.
 *
 * @attention Do not free or modify the returned pointer, and do not rely on
 * its address for cross-version compatibility checks.
 */
char *IMPPixfmtToString(IMPPixelFormat pixfmt);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __IMP_UTILS_H__ */
