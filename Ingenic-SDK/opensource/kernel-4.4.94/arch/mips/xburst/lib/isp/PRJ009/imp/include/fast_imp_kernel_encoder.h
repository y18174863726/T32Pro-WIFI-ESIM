#ifndef __FAST_IMP_KERNEL_ENCODER_H__
#define __FAST_IMP_KERNEL_ENCODER_H__

#include <ingenic_vpu.h>
#include "fast_imp_framesource.h"

#ifdef CONFIG_JZ_VPU_KERN_ENCODE
typedef struct {
	int direct_mode;
	struct {
		int enable;
		int width;
		int height;
		int joint_mode;

		VPUPayloadType encType;
		unsigned int fps;
		unsigned int Iqp;
		unsigned int Pqp;
	} channel[FS_CHN_MAX];
} IMPEncoderFastStartPar;

int IMP_KernelEncoder_Start(IMPEncoderFastStartPar *fast_par);
#endif

int IMP_KernelEncoder_GetVpuBsLen(int *len);

#endif
