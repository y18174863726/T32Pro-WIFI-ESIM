#ifndef MXU2_COPY_BRIDGE_COMPAT_H
#define MXU2_COPY_BRIDGE_COMPAT_H

#include "mxu2_simd_copy.h"

#if T32_MXU2_SIMD_ENABLED
#include <mxu2.h>
#endif

/*
 * We only enable direct-copied MXU2 blocks when the expected macro set exists.
 * If your toolchain uses different names, provide them via compiler defines or
 * customize this bridge.
 */
#if T32_MXU2_SIMD_ENABLED && \
    defined(LU1Q) && defined(SU1Q) && defined(MFCPU) && \
    defined(MTCPUU) && defined(CNEZ) && defined(BCNT) && defined(ADDUU)
#define T32_MXU2_COPY_READY 1
#else
#define T32_MXU2_COPY_READY 0
#endif

#endif /* MXU2_COPY_BRIDGE_COMPAT_H */
