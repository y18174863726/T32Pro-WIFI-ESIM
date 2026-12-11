#include "fast_imp_core.h"
#include "fast_imp_framesource.h"
#include "fast_imp_kernel_encoder.h"

static int vpuBs_len;

#ifdef CONFIG_JZ_VPU_KERN_ENCODE
/*
 * 已 CreateChn 成功的通道位图，以及 VPU_Kern_Init() 是否做过。
 * 释放时按位图逐个 DestroyChn，避免对没建过的通道下命令。
 */
static uint32_t enc_chn_mask;
static int enc_kern_inited;

int IMP_KernelEncoder_Start(IMPEncoderFastStartPar *fast_par)
{
	int ret = 0;
	int chnNum = 0;
	VPUEncoderAttr chnAttr;
	unsigned int bs_addr;
	int vpuBs_size = 0;
	int chn_enc_size = 0;
	int is_joint_slave = 0;
	char mem_name[64];
	IMPFSJointResultPar joint_par;
	int joint_enc_chn[12] = {0,3};
	IMPFSJointResultPar joint_par1;
	int joint_enc_chn1[12] = {1,4};

	VPU_Kern_Init();
	enc_kern_inited = 1;

	ret = IMP_FrameSource_GetJointResultPar(joint_enc_chn[0], &joint_par);
	if(ret < 0){
		printk(KERN_ERR "IMP_FrameSource_GetJointResultPar faield\n");
		return -1;
	}
	if (joint_par.enable != 0) {
		ret = VPU_Encoder_SetJointAttr(joint_enc_chn, 2);
		if(ret < 0){
			printk(KERN_ERR "fast set encoder joint faield\n");
			return -1;
		}
	}
	ret = IMP_FrameSource_GetJointResultPar(joint_enc_chn1[0], &joint_par1);
	if(ret < 0){
		printk(KERN_ERR "IMP_FrameSource_GetJointResultPar faield\n");
		return -1;
	}
	if (joint_par1.enable != 0) {
		ret = VPU_Encoder_SetJointAttr(joint_enc_chn1, 2);
		if(ret < 0){
			printk(KERN_ERR "fast set encoder joint chn1/chn4 faield\n");
			return -1;
		}
	}

	vpuBs_size = 500 * 1024;
	bs_addr = (unsigned int)IMP_Alloc_direct("vpuBs", &vpuBs_size, ALLOC_DIRECTION_DOWN);
	if (bs_addr == 0) {
		printk(KERN_ERR "IMP_Alloc_direct faield\n");
		return -1;
	}
	vpuBs_len = vpuBs_size;
	VPU_Encoder_SetVpuBsSize(bs_addr, vpuBs_size);

	for(chnNum = 0; chnNum < FS_CHN_MAX; chnNum++){
		if(fast_par->channel[chnNum].enable == 0){
			continue;
		}

		memset(&chnAttr, 0, sizeof(VPUEncoderAttr));

		ret = IMP_FrameSource_GetJointResultPar(chnNum, &joint_par);
		if(ret < 0){
			printk(KERN_ERR "IMP_FrameSource_GetJointResultPar faield\n");
			return -1;
		}

		is_joint_slave = 0;
		if(joint_par.enable){
			if(joint_par.is_base == 0){
				is_joint_slave = 1;
			}
			chnAttr.picWidth = joint_par.width_max;
			chnAttr.picHeight = joint_par.height_max;
		}else{
			chnAttr.picWidth = fast_par->channel[chnNum].width;
			chnAttr.picHeight = fast_par->channel[chnNum].height;
		}

		chnAttr.enType = fast_par->channel[chnNum].encType;
		chnAttr.fps = fast_par->channel[chnNum].fps;
		chnAttr.Iqp = fast_par->channel[chnNum].Iqp;
		chnAttr.Pqp = fast_par->channel[chnNum].Pqp;
		if (chnAttr.Iqp == 0 || chnAttr.Pqp == 0 || chnAttr.fps == 0) {
			printk(KERN_ERR "IMP_KernelEncoder_Start chn%d invalid Iqp %u Pqp %u fps %u\n",
				chnNum, chnAttr.Iqp, chnAttr.Pqp, chnAttr.fps);
			return -1;
		}
		/* save kernel stream buf size: w*h/Iqp*120/fps + w*h/Pqp*120/fps */
		chnAttr.strLen = (chnAttr.picWidth * chnAttr.picHeight / chnAttr.Iqp * 120 / chnAttr.fps)
			+ (chnAttr.picWidth * chnAttr.picHeight / chnAttr.Pqp * 120 / chnAttr.fps);
		if( (fast_par->direct_mode == 1 && (chnNum == 0)) || \
		    (fast_par->direct_mode == 2 && (chnNum == 0 || chnNum == 3)) || \
		    (fast_par->direct_mode == 3 && (chnNum == 0 || chnNum == 3 || chnNum == 6)) || \
		    (fast_par->direct_mode == 4 && (chnNum == 0 || chnNum == 3 || chnNum == 6 || chnNum == 9)))
		{
			chnAttr.bEnableIvdc = true;
		}

		chn_enc_size = is_joint_slave ? 0 : VPU_Encoder_GetChannelBufferSize(&chnAttr);
		memset(mem_name, 0x00, sizeof(mem_name));
		snprintf(mem_name, (size_t)sizeof(mem_name), "video%d", chnNum);
		chnAttr.encPhyaddr = (unsigned int)IMP_Alloc_direct(mem_name, &chn_enc_size, ALLOC_DIRECTION_DOWN);

		ret = VPU_Encoder_CreateChn(chnNum, &chnAttr);
		if(ret < 0){
			printk(KERN_ERR "fast encoder create chn%d faield\n",chnNum);
			return -1;
		}
		enc_chn_mask |= 1 << chnNum;
	}

	return ret;
}
#endif

int IMP_KernelEncoder_GetVpuBsLen(int *len)
{
	*len = vpuBs_len;

	return *len ? 0 : -1;
}
