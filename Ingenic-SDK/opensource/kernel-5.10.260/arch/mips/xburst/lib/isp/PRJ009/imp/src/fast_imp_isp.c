#include "fast_imp_isp.h"
#include "fast_imp_ioctl.h"

#define SENSOR_NUM_MAX 4

#define TISP_FAST_PRJ009_CPU "PRJ009"
#define TISP_FAST_PRJ009_VERSION "20260317a"
struct tx_isp_version {
	char cpu[32];
	char version[64];
};

typedef struct {
	IMPVI_NUM vinum;
	IMPISPLDCFunc func;
	IMPISPLDCLutBlockSize size;
	IMPISPOpsMode state;
	IMPISPLDCI2dAngle angle;
	uint16_t width;
	uint16_t height;
	uint16_t lut_mode; // bit0 lut, bit1 strength
	uint16_t lut_single_flag; // bit0 lut, bit1 strength
	uint32_t lut_addr;
	uint32_t lut_offset;
	uint32_t lut_size;
	uint32_t lut_buf0;
	uint32_t lut_buf1;
} IMPISP_LDC_OnlineBaseAttr;
IMPISP_LDC_OnlineBaseAttr ldc_online_attr[SENSOR_NUM_MAX];
uint32_t fast_online_ldc_lut_addr[SENSOR_NUM_MAX];

static int ispbuf_len[SENSOR_NUM_MAX];
static int cpm_reset_enable = 1;

int32_t IMP_ISP_SetRiscvIsRun(int state)
{
	cpm_reset_enable = state;

	return 0;
}

int32_t IMP_ISP_Open(void)
{
	int32_t ret = 0;
	struct tx_isp_version v_info;

	printk("%s\n", __func__);
	ret = IMP_Alloc_Init();
	if(ret < 0) {
		printk("IMP_Alloc_Init failed\n");
		return ret;
	}

	ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_KERNEL_FAST_OPEN, (unsigned long)&cpm_reset_enable);
	if(ret < 0) {
		printk("TISP_VIDIOC_KERNEL_FAST_OPEN failed\n");
		return ret;
	}

	memset(&v_info, 0, sizeof(struct tx_isp_version));
	ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_DRIVER_VERSION,(unsigned long)&v_info);
	if(ret < 0) {
		printk("get isp driver version failed\n");
		return ret;
	}

	if(strcmp(TISP_FAST_PRJ009_CPU, v_info.cpu) != 0){
		pr_err("ISP FAST SOC(%s) is not match isp driver SOC(%s) !\n", TISP_FAST_PRJ009_CPU, v_info.cpu);
		return -1;
	}

	if(strcmp(TISP_FAST_PRJ009_VERSION, v_info.version) != 0){
		pr_err("ISP FAST version(%s) is not match isp driver version(%s) !\n", TISP_FAST_PRJ009_VERSION, v_info.version);
		return -1;
	}

	memset(ispbuf_len, 0x00, sizeof(ispbuf_len));
	memset(ldc_online_attr, 0x00, sizeof(ldc_online_attr));
	memset(fast_online_ldc_lut_addr, 0x00, sizeof(fast_online_ldc_lut_addr));

	printk("~~~~~~ [ %s:%d ] ~~~~~~~\n", __func__, __LINE__);

	return ret;
}

int32_t IMP_ISP_SetCameraInputMode(IMPISPCameraInputMode *mode)
{
	int ret = 0;

	ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_SET_MULTISENSOR_MODE,(unsigned long)mode);
	if(ret < 0) {
		printk("set dualsensor_mode failed\n");
		return ret;
	}

	return ret;
}

int32_t IMP_ISP_LDC_SetMode(IMPISPLDCMode mode)
{
	int ret;

	ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_LDC_SET_MODE, (unsigned long)&mode);
	if(ret < 0){
		printk("ioctl TISP_VIDIOC_LDC_SET_MODE err\n");
		return -1;
	}

	return 0;
}

#define LDC_LUT_OFFSET_SIZE 128
#define JZ_ISP_ONLINE_LDC_LUT_MODE 0x01
#define JZ_ISP_ONLINE_LDC_PARAM_MODE 0x02
int32_t IMP_ISP_LDC_OnlineInit(IMPVI_NUM num, IMPISPLDCInitOnlineAttr *attr)
{
	IMPISP_LDC_OnlineBaseAttr *online_attr = &ldc_online_attr[num];

	online_attr->vinum = num;
	if (attr->func == IMPISP_I2D_MODE || attr->func == IMPISP_HLDC_MODE || attr->func == IMPISP_LDC_MODE) {
		online_attr->func = attr->func;
	} else {
		printk(KERN_ERR "ldc mode error!\n");
		return -1;
	}
	online_attr->func = attr->func;
	online_attr->state = IMPISP_OPS_MODE_ENABLE;
	if (attr->func == IMPISP_HLDC_MODE || attr->func == IMPISP_LDC_MODE) {
		online_attr->size = attr->size;
		online_attr->lut_offset = LDC_LUT_OFFSET_SIZE;
		if ((attr->size != IMPISP_LUT_BLOCKSIZE_8x8) &&
		    (attr->size != IMPISP_LUT_BLOCKSIZE_16x16) &&
		    (attr->size != IMPISP_LUT_BLOCKSIZE_32x32) &&
		    (attr->size != IMPISP_LUT_BLOCKSIZE_64x64)) {
			printk(KERN_ERR "LDC blocksize error!\n");
			return -1;
		}
	} else if (attr->func == IMPISP_I2D_MODE) {
		online_attr->angle = attr->angle;
		if ((attr->angle < IMPISP_LDC_I2D_0) || (attr->angle >= IMPISP_LDC_I2D_BUTT)) {
			printk(KERN_ERR "I2D angle error!\n");
			return -1;
		}
	}

	return 0;
}

int32_t IMP_ISP_LDC_OnlineSetLut(IMPVI_NUM num, int addr)
{
	IMPISP_LDC_OnlineBaseAttr *online_attr = &ldc_online_attr[num];

	if (online_attr->lut_mode != JZ_ISP_ONLINE_LDC_PARAM_MODE) {
		fast_online_ldc_lut_addr[num] = addr;
		online_attr->lut_mode = JZ_ISP_ONLINE_LDC_LUT_MODE;
	} else {
		printk(KERN_ERR "MSG: Parameter error!\n");
		return -1;
	}

	return 0;
}

int32_t IMP_ISP_SetFastTizianoParam(IMPVI_NUM num, IMPISPFastTizianoPar *attr)
{
	int32_t ret = 0;

	ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_SET_TIZIANO_PAR, (unsigned long)attr);
	if(ret != 0) {
		printk(KERN_ERR "set TISP_VIDIOC_SET_TIZIANO_PAR failed\n");
	}

	return ret;
}

int32_t IMP_ISP_SetFastDefaultBin(IMPISPFastBinInfo *attr)
{
	int32_t ret = 0;

	ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_DEFAULT_BIN, (unsigned long)attr);
	if(ret < 0) {
		printk(KERN_ERR "TISP_VIDIOC_DEFAULT_BIN failed\n");
		return ret;
	}

	return ret;
}

static int32_t JZ_ISP_LDC_OnlineInit(IMPVI_NUM num)
{
	IMPISP_LDC_OnlineBaseAttr *online_attr = &ldc_online_attr[num];
	int ldc_func_check = 0;
	int ret;
	int i = 0;

	for(i = 0; i < SENSOR_NUM_MAX; i++) {
		ldc_func_check |= ldc_online_attr[i].func;
	}

	if (((ldc_func_check & 0x07) == 0x03) || ((ldc_func_check & 0x07) == 0x06) || ((ldc_func_check & 0x07) == 0x07)) {
		printk(KERN_ERR "DEMSG: It is prohibited to use HLDC and LDC simultaneously, or to use HLDC and I2D simultaneously!\n");
	}

	if ((online_attr->state == IMPISP_OPS_MODE_DISABLE) &&
	    (ldc_func_check != IMPISP_HLDC_MODE) && (((ldc_func_check & 0x07) != 0))) {
		online_attr->state = IMPISP_OPS_MODE_ENABLE;
		online_attr->func = IMPISP_I2D_MODE;
		online_attr->angle = IMPISP_LDC_I2D_0;
	}

	if(online_attr->state == IMPISP_OPS_MODE_ENABLE)
	{
		ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_LDC_ONLINE_PROBE, (unsigned int)online_attr);
		if(ret < 0){
			printk(KERN_ERR "ioctl TISP_VIDIOC_LDC_ONLINE_PROBE err\n");
			return -1;
		}

		if(online_attr->func == IMPISP_HLDC_MODE || online_attr->func == IMPISP_LDC_MODE)
		{
			uint8_t *isp_lut_vaddr = NULL;

			if (fast_online_ldc_lut_addr[num] == 0) {
				printk(KERN_ERR "fast_online_ldc_lut_addr is null\n");
				return -1;
			}
			online_attr->lut_addr = online_attr->lut_buf0;
			isp_lut_vaddr = ioremap(online_attr->lut_addr, online_attr->lut_size);
			if (!isp_lut_vaddr) {
				printk(KERN_ERR "Failed to ioremap\n");
				return -1;
			}
			/* printk("isp_lut_vaddr = 0x%x, mem_lut_vaddr = 0x%x\n", isp_lut_vaddr, fast_online_ldc_lut_addr[num]); */
			memcpy(isp_lut_vaddr, (void *)(fast_online_ldc_lut_addr[num]), online_attr->lut_size);
			iounmap(isp_lut_vaddr);
		}

		ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_LDC_ONLINE_INIT, (unsigned int)online_attr);
		if(ret < 0){
			printk(KERN_ERR "ioctl TISP_VIDIOC_LDC_ONLINE_INIT err\n");
			return -1;
		}
	}

	return 0;
}

struct tisp_input {
	int index; /*  Which input */
	uint8_t name[32]; /*  Label */
	uint32_t type; /*  Type of input */
	uint32_t audioset; /*  Associated audios (bitfield) */
	uint32_t tuner; /*  enum tisp_tuner_type */
	uint64_t std;
	uint32_t status;
	uint32_t capabilities;
	uint32_t reserved[3];
};
int32_t IMP_ISP_AddSensor(IMPVI_NUM num, IMPSensorInfo *info)
{
	int32_t ret = 0;
	struct isp_buf_info bufinfo;
	char ispbufname[64] = {0};
	struct tisp_input inputt;
	struct tx_isp_initarg init;

	ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_REGISTER_SENSOR,(unsigned long)info);
	if(ret < 0) {
		printk("register_sensor failed\n");
		return ret;
	}

	inputt.index = num;
	ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_ENUMINPUT,(unsigned long)&inputt);
	if(ret < 0) {
		printk("sensor_enum_input failed\n");
		return ret;
	}
	// Set Input
	init.vinum = num;
	init.enable = 1;
	ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_S_INPUT,(unsigned long)&init);
	if(ret < 0) {
		printk("sensor_set_input failed\n");
		return ret;
	}

	if (ldc_online_attr[num].state == IMPISP_OPS_MODE_ENABLE) {
		ret = JZ_ISP_LDC_OnlineInit(num);
		if(ret < 0) {
			printk("JZ_ISP_LDC_OnlineInit failed\n");
			return ret;
		}
	}

	bufinfo.vinum = num;
	ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_GET_ISP_MEM_INFO, (unsigned long)&bufinfo);
	if(ret < 0) {
		printk("GET_ISP_IPC_MEM_INFO failed\n");
		return ret;
	}

	snprintf(ispbufname, sizeof(ispbufname), "ispbuf-%d", bufinfo.vinum);
	bufinfo.paddr = IMP_Alloc_direct(ispbufname, &bufinfo.size, ALLOC_DIRECTION_DOWN);
	if(bufinfo.paddr == 0){
		printk(KERN_ERR "[%s][%d] IMP_ALLOC failed size = %d \n",__func__, __LINE__, bufinfo.size);
		return -1;
	}
	ispbuf_len[num] = bufinfo.size;

	ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_SET_ISP_MEM_INFO, (unsigned long)&bufinfo);
	if(ret < 0) {
		printk("SET_ISP_IPC_MEM_INFO failed\n");
		return ret;
	}

	return 0;
}

int32_t IMP_ISP_EnableSensor(IMPVI_NUM num, IMPSensorInfo *info)
{
	int ret = 0;
	struct tx_isp_initarg init;
	init.vinum = num;
	init.enable = 1;

	ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_G_INPUT,(unsigned long)&init);
	if(ret < 0) {
		printk("tx_isp_sensor_get_input failed\n");
		return ret;
	}
	ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_STREAMON,(unsigned long)&init);
	if(ret < 0) {
		printk("tx_isp_video_s_stream failed\n");
		return ret;
	}

	ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_CREATE_SUBDEV_LINKS,(unsigned long)&init);
	if(ret < 0) {
		printk("tx_isp_video_link_setup failed\n");
		return ret;
	}

	ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_LINKS_STREAMON,(unsigned long)&init);
	if(ret < 0) {
		printk("TISP_VIDIOC_LINKS_STREAMON failed\n");
		return ret;
	}
	return 0;
}

int32_t IMP_ISP_GetISPBufLen(IMPVI_NUM num, int *len)
{
	*len = ispbuf_len[num];

	return *len ? 0 : -1;
}

int32_t IMP_ISP_Tuning_SetHVFLIP(IMPVI_NUM num, IMPISPHVFLIPAttr *attr)
{
	int32_t ret = 0;

	if (attr->sensor_mode != IMPISP_FLIP_NORMAL_MODE) {
		printk(KERN_ERR "[%s %d] Sensor mirror/flip cannot be set in fast-boot stage, vinum:%d\n",
		       __func__, __LINE__, num);
		return -1;
	}

	ret = isp_core_tunning_unlocked_ioctl_fast(num, 0, IMAGE_TUNING_CID_HV_FLIP, (unsigned long)attr);
	if (ret) {
		printk(KERN_ERR "isp_core_tunning_unlocked_ioctl_fast HV_FLIP failed for sensor: %d\n", num);
	}

	return ret;
}

typedef struct {
	IMPVI_NUM num;
	IMPISPFrameDropAttr attr;
} IMPISPFrameDropIoctl;
int32_t IMP_ISP_SetFrameDropOnce(IMPVI_NUM num, IMPISPFrameDropAttr *attr)
{
	IMPISPFrameDropIoctl fda;
	int32_t ret = 0;
	int i = 0;

	fda.num = num;
	for (i = 0; i < 3; i++) {
		if (attr->fdrop[i].lsize > 15) {
			printk(KERN_ERR "MSG: The value of lsize shall not exceed 15!\n");
		}
	}
	memcpy(&(fda.attr), attr, sizeof(IMPISPFrameDropAttr));
	ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_SET_FRAME_DROP_ONCE, (unsigned long)&fda);
	if(ret != 0) {
		printk(KERN_ERR "set frame_drop_once failed\n");
	}

	return ret;
}

int32_t IMP_ISP_GetFrameDropOnce(IMPVI_NUM num, IMPISPFrameDropAttr *attr)
{
	IMPISPFrameDropIoctl fda;
	int32_t ret = 0;
	int i = 0;

	fda.num = num;
	ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_GET_FRAME_DROP_ONCE, (unsigned long)&fda);
	if(ret != 0) {
		printk(KERN_ERR "get frame_drop_once failed\n");
	}
	memcpy(attr, &(fda.attr), sizeof(IMPISPFrameDropAttr));
	for (i = 0; i < 3; i++) {
		if (attr->fdrop[i].lsize > 15) {
			attr->fdrop[i].lsize = 15;
		}
	}

	return ret;
}

int32_t IMP_ISP_Tuning_SetAntiFlickerAttr(IMPVI_NUM num, IMPISPAntiflickerAttr *pattr)
{
	int32_t ret = 0;
	struct {
		IMPISPAntiflickerMode mode;
		uint8_t freq;
	} iattr;

	iattr.mode = pattr->mode;
	iattr.freq = pattr->freq;

	ret = isp_core_tunning_unlocked_ioctl_fast(num, 0, IMAGE_TUNING_CID_AE_ANTIFLICKER_ATTR, (unsigned long)&iattr);
	if(ret != 0) {
		printk(KERN_ERR "set ae_antiflicker_attr failed\n");
	}

	return ret;
}

int32_t IMP_ISP_Tuning_GetAntiFlickerAttr(IMPVI_NUM num, IMPISPAntiflickerAttr *pattr)
{
	int32_t ret = 0;
	struct {
		IMPISPAntiflickerMode mode;
		uint8_t freq;
	} iattr;

	ret = isp_core_tunning_unlocked_ioctl_fast(num, 1, IMAGE_TUNING_CID_AE_ANTIFLICKER_ATTR, (unsigned long)&iattr);
	if(ret != 0) {
		printk(KERN_ERR "get ae_antiflicker_attr failed\n");
	}

	pattr->mode = iattr.mode;
	pattr->freq = iattr.freq;

	return ret;
}

static IMPISPSensorFps fast_fps[SENSOR_NUM_MAX] = {0};
int32_t IMP_ISP_Tuning_SetSensorFPS(IMPVI_NUM num, IMPISPSensorFps *fps)
{
	int32_t ret = 0;
	uint32_t tmp = 0;

	tmp = (fps->num << 16) | fps->den;
	ret = isp_core_tunning_unlocked_ioctl_fast(num, 0, IMAGE_TUNING_CID_CONTROL_FPS, (unsigned long)tmp);
	if(ret != 0) {
		printk(KERN_ERR "set fps failed\n");
	}
	fast_fps[num].num = fps->num;
	fast_fps[num].den = fps->den;

	return ret;
}

int32_t IMP_ISP_Tuning_GetSensorFPS(IMPVI_NUM num, IMPISPSensorFps *fps)
{
	int32_t ret = 0;
	struct isp_image_tuning_default_ctrl ctrl = {
		.num = num,
		.dir = 1,
		.control = {
			.id = IMAGE_TUNING_CID_CONTROL_FPS,
			.value = 0,
		}};

	ret = isp_core_tunning_unlocked_default_ioctl_fast((unsigned long)&ctrl);
	if(ret != 0) {
		printk(KERN_ERR "get fps failed\n");
	}

	if (fast_fps[num].den == 0) {
		fps->num = ctrl.control.value >> 16;
		fps->den = ctrl.control.value & 0xffff;
	} else {
		fps->num = fast_fps[num].num;
		fps->den = fast_fps[num].den;
	}

	return ret;
}

typedef struct tx_isp_riscv_info {
	int32_t vinum;
	unsigned long riscv_info_addr;
} tx_isp_riscv_info_t;
int32_t IMP_ISP_SetRiscvInfo(IMPVI_NUM num, void *addr)
{
	tx_isp_riscv_info_t riscv_ioctl;
	int32_t ret = 0;

	riscv_ioctl.vinum = num;
	riscv_ioctl.riscv_info_addr = (unsigned long)addr;
	ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_SET_RISCV_INFO, (unsigned long)&riscv_ioctl);
	if (ret < 0) {
		printk("TISP_VIDIOC_SET_RISCV_INFO failed\n");
		return ret;
	}

	return ret;
}

int32_t IMP_ISP_Tuning_SetAeExprInfo(IMPVI_NUM num, IMPISPAEExprInfo *exprinfo)
{
	int32_t ret = 0;

	ret = isp_core_tunning_unlocked_ioctl_fast(num, 0, IMAGE_TUNING_CID_AE_EXPR_INFO, (unsigned long)exprinfo);
	if(ret != 0) {
		printk(KERN_ERR "set IMAGE_TUNING_CID_AE_EXPR_INFO failed\n");
	}

	return ret;
}

int32_t IMP_ISP_Tuning_GetAeExprInfo(IMPVI_NUM num, IMPISPAEExprInfo *exprinfo)
{
	int32_t ret = 0;

	ret = isp_core_tunning_unlocked_ioctl_fast(num, 1, IMAGE_TUNING_CID_AE_EXPR_INFO, (unsigned long)exprinfo);
	if(ret != 0) {
		printk(KERN_ERR "get IMAGE_TUNING_CID_AE_EXPR_INFO failed\n");
	}

	return ret;
}

int32_t IMP_ISP_Tuning_GetAeOnlyReadAttr(IMPVI_NUM num, IMPISPAeOnlyReadAttr *attr)
{
	int32_t ret = 0;

	ret = isp_core_tunning_unlocked_ioctl_fast(num, 1, IMAGE_TUNING_CID_AE_ONLYREAD_ATTR, (unsigned long)attr);
	if(ret != 0) {
		printk(KERN_ERR "get IMAGE_TUNING_CID_AE_ONLYREAD_ATTR failed\n");
	}

	return ret;
}

int32_t IMP_ISP_Tuning_GetAwbGlobalStatistics(IMPVI_NUM num, IMPISPAWBGlobalStatisInfo *awb_statis)
{
	int32_t ret = 0;

	ret = isp_core_tunning_unlocked_ioctl_fast(num, 1, IMAGE_TUNING_CID_AWB_GLOBAL_STATIS, (unsigned long)awb_statis);
	if(ret != 0) {
		printk(KERN_ERR "get IMAGE_TUNING_CID_AWB_GLOBAL_STATIS failed\n");
	}

	return ret;
}
