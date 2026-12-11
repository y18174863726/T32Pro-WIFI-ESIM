#ifndef MXU2_SIMD_COPY_H
#define MXU2_SIMD_COPY_H

/*
 * This header gates code blocks directly copied/adapted from legacy MXU2 SIMD paths.
 * To enable them on target, provide MXU2 vector types/macros and set:
 *   -DT32_MXU2_SIMD_COPY=1
 */

#if defined(T32_MXU2_SIMD_COPY) && (T32_MXU2_SIMD_COPY == 1)
#define T32_MXU2_SIMD_ENABLED 1
#else
#define T32_MXU2_SIMD_ENABLED 0
#endif

#endif /* MXU2_SIMD_COPY_H */
