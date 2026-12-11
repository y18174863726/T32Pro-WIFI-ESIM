#ifndef __BGRA_MAP_INFO_DECL_H__
#define __BGRA_MAP_INFO_DECL_H__

#include <stdint.h>

#ifndef BGRA_MAP_INFO_TYPES_DEFINED
#define BGRA_MAP_INFO_TYPES_DEFINED
typedef struct bitmapinfo_2
{
	uint32_t width;
	uint32_t *pdata;
} bitmapinfo_t_2;
#endif

#ifdef __cplusplus
extern "C" {
#endif

extern const int gBgramapHight;
extern const int gBgramapWidthMax;
extern bitmapinfo_t_2 gBgramap[66];

extern const int gBgramapHight_sec;
extern const int gBgramapWidthMax_sec;
extern bitmapinfo_t_2 gBgramap_sec[66];

#ifdef __cplusplus
}
#endif

#endif
