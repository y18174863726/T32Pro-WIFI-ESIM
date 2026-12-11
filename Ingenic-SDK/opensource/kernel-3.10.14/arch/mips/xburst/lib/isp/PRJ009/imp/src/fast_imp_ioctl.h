#ifndef __FAST_IMP_IOCTL_H__
#define __FAST_IMP_IOCTL_H__

#include <linux/fs.h>
#include <linux/ioctl.h>
#include "fast_imp_isp.h"
#include "fast_imp_framesource.h"

struct tx_isp_dbg_register {
	char name[32];
	int sensor_id;
	int type;
	unsigned int size;
	unsigned long long reg;
	unsigned long long val;
};

struct isp_buf_info {
	uint32_t vinum;
	uint32_t paddr;
	uint32_t size;
};

/* define common struct */
enum tx_isp_priv_ioctl_direction {
	TX_ISP_PRIVATE_IOCTL_SET,
	TX_ISP_PRIVATE_IOCTL_GET,
};

/* isp image tuning */
struct isp_image_tuning_default_ctrl {
	IMPVI_NUM num;
	enum tx_isp_priv_ioctl_direction dir;
	struct v4l2_control control;
};

enum tisp_buf_type {
	TISP_BUF_TYPE_VIDEO_CAPTURE = 1,
	TISP_BUF_TYPE_VIDEO_OUTPUT = 2,
	TISP_BUF_TYPE_VIDEO_OVERLAY = 3,
	TISP_BUF_TYPE_VBI_CAPTURE = 4,
	TISP_BUF_TYPE_VBI_OUTPUT = 5,
	TISP_BUF_TYPE_SLICED_VBI_CAPTURE = 6,
	TISP_BUF_TYPE_SLICED_VBI_OUTPUT = 7,
	TISP_BUF_TYPE_VIDEO_OUTPUT_OVERLAY = 8,
	TISP_BUF_TYPE_VIDEO_CAPTURE_MPLANE = 9,
	TISP_BUF_TYPE_VIDEO_OUTPUT_MPLANE = 10,
	TISP_BUF_TYPE_SDR_CAPTURE = 11,
	TISP_BUF_TYPE_SDR_OUTPUT = 12,
	/* Deprecated, do not use */
	TISP_BUF_TYPE_PRIVATE = 0x80,
};

enum tisp_memory {
	TISP_MEMORY_MMAP = 1,
	TISP_MEMORY_USERPTR = 2,
	TISP_MEMORY_OVERLAY = 3,
	TISP_MEMORY_DMABUF = 4,
};

enum tisp_colorspace {
	TISP_COLORSPACE_DEFAULT = 0,
	TISP_COLORSPACE_SMPTE170M = 1,
	TISP_COLORSPACE_SMPTE240M = 2,
	TISP_COLORSPACE_REC709 = 3,
	TISP_COLORSPACE_BT878 = 4,
	TISP_COLORSPACE_470_SYSTEM_M = 5,
	TISP_COLORSPACE_470_SYSTEM_BG = 6,
	TISP_COLORSPACE_JPEG = 7,
	TISP_COLORSPACE_SRGB = 8,
	TISP_COLORSPACE_ADOBERGB = 9,
	TISP_COLORSPACE_BT2020 = 10,
	TISP_COLORSPACE_RAW = 11,
	TISP_COLORSPACE_DCI_P3 = 12,
};

enum tisp_field {
	TISP_FIELD_ANY = 0,
	TISP_FIELD_NONE = 1,
	TISP_FIELD_TOP = 2,
	TISP_FIELD_BOTTOM = 3,
	TISP_FIELD_INTERLACED = 4,
	TISP_FIELD_SEQ_TB = 5,
	TISP_FIELD_SEQ_BT = 6,
	TISP_FIELD_ALTERNATE = 7,
	TISP_FIELD_INTERLACED_TB = 8,
	TISP_FIELD_INTERLACED_BT = 9,
};

/*
 * 丢帧 ioctl 的固件侧结构，与 firmware/include/lib_tisp_api.h 的
 * tisp_frame_drop_t / tisp_frame_drop_attr_t 逐字对应。
 *
 * 对外的 IMPISPFrameDropAttr 没有 vinum（sensor 号走接口的 num 参数），这里
 * 单独镜像一份带 vinum 的版本用于下发，imp 层因此不必包含 firmware 头。
 * 改动这两个结构必须同步 lib_tisp_api.h。
 */
enum tisp_frame_drop_ops_mode {
	TISP_FRAME_DROP_OPS_MODE_DISABLE = 0,
	TISP_FRAME_DROP_OPS_MODE_ENABLE = 1,
};

struct tisp_frame_drop {
	enum tisp_frame_drop_ops_mode enable;
	uint8_t lsize;
	uint32_t fmark;
};

struct tisp_frame_drop_attr {
	uint8_t vinum;
	struct tisp_frame_drop fdrop[3];
};

enum output_mbus_fmt {
	TISP_VO_FMT_YUV_SEMIPLANAR_420 = 0, //NV12
	TISP_VO_FMT_YVU_SEMIPLANAR_420, //NV21
	TISP_VO_FMT_YUV_SEMIPLANAR_422,
	TISP_VO_FMT_YVU_SEMIPLANAR_422,
	TISP_VO_FMT_UVY_SEMIPLANAR_422,
	TISP_VO_FMT_VUY_SEMIPLANAR_422,

	TISP_VO_FMT_RAW8_1X8,
	TISP_VO_FMT_RAW16_1X16,
	TISP_VO_FMT_END,
};

#define BASE_DEVICE_PRIVATE 	        	0
#define BASE_TUNING_PRIVATE			100
#define BASE_IVDC_PRIVATE			110
#define BASE_FS_PRIVATE 			130
#define BASE_LDC_PRIVATE        		180
#define BASE_DEVICE_PRIVATE1 			200

//device ioctl
#define TISP_VIDIOC_DRIVER_VERSION		 		_IOW('T', BASE_DEVICE_PRIVATE + 1, int)
#define TISP_VIDIOC_ENUMINPUT		  			_IOWR('T', BASE_DEVICE_PRIVATE + 2, int)
#define TISP_VIDIOC_G_INPUT	    		 	        _IOW('T', BASE_DEVICE_PRIVATE + 3, struct tx_isp_initarg)
#define TISP_VIDIOC_S_INPUT					_IOWR('T', BASE_DEVICE_PRIVATE + 4, struct tx_isp_initarg)
#define TISP_VIDIOC_REGISTER_SENSOR				_IOW('T', BASE_DEVICE_PRIVATE + 5, IMPSensorInfo)
#define TISP_VIDIOC_RELEASE_SENSOR				_IOW('T', BASE_DEVICE_PRIVATE + 6, IMPSensorInfo)
#define TISP_VIDIOC_STREAMON					_IOW('T', BASE_DEVICE_PRIVATE + 7, struct tx_isp_initarg)
#define TISP_VIDIOC_STREAMOFF		 			_IOW('T', BASE_DEVICE_PRIVATE + 8, struct tx_isp_initarg)
#define TISP_VIDIOC_CREATE_SUBDEV_LINKS		 	        _IOW('T', BASE_DEVICE_PRIVATE + 9, struct tx_isp_initarg)
#define TISP_VIDIOC_DESTROY_SUBDEV_LINKS		        _IOW('T', BASE_DEVICE_PRIVATE + 10, struct tx_isp_initarg)
#define TISP_VIDIOC_LINKS_STREAMON				_IOWR('T',BASE_DEVICE_PRIVATE + 11, struct tx_isp_initarg)
#define TISP_VIDIOC_LINKS_STREAMOFF				_IOWR('T',BASE_DEVICE_PRIVATE + 12, struct tx_isp_initarg)
#define TISP_VIDIOC_SET_SENSOR_REGISTER			        _IOWR('T',BASE_DEVICE_PRIVATE + 13, struct tx_isp_dbg_register)
#define TISP_VIDIOC_GET_SENSOR_REGISTER		 	        _IOW('T', BASE_DEVICE_PRIVATE + 14, struct tx_isp_dbg_register)
#define TISP_VIDIOC_SET_ISP_MEM_INFO                           _IOW('T', BASE_DEVICE_PRIVATE + 15, struct isp_buf_info)
#define TISP_VIDIOC_GET_ISP_MEM_INFO                           _IOW('T', BASE_DEVICE_PRIVATE + 16, struct isp_buf_info)
#define TISP_VIDIOC_SET_WDR_BUF_INFO			        _IOW('T', BASE_DEVICE_PRIVATE + 17, struct isp_buf_info)
#define TISP_VIDIOC_GET_WDR_BUF_INFO		 	        _IOW('T', BASE_DEVICE_PRIVATE + 18, struct isp_buf_info)
#define TISP_VIDIOC_ISP_WDR_ENABLE				_IOW('T', BASE_DEVICE_PRIVATE + 19, int)
#define TISP_VIDIOC_ISP_WDR_DISABLE		 		_IOW('T', BASE_DEVICE_PRIVATE + 20, int)
#define TISP_VIDIOC_SET_MULTISENSOR_MODE			        _IOWR('T',BASE_DEVICE_PRIVATE + 21, int)
#define TISP_VIDIOC_SET_DUALSENSOR_BUF_INFO		        _IOWR('T',BASE_DEVICE_PRIVATE + 22, struct isp_buf_info)
#define TISP_VIDIOC_GET_DUALSENSOR_BUF_INFO		        _IOW('T', BASE_DEVICE_PRIVATE + 23, struct isp_buf_info)
#define TISP_VIDIOC_BYPASS_SENSOR                               _IOW('T', BASE_DEVICE_PRIVATE + 24, struct tx_isp_initarg)
#define TISP_VIDIOC_SET_DUALSENSOR_SELECT                       _IOWR('T',BASE_DEVICE_PRIVATE + 25, int)
#define TISP_VIDIOC_SET_AE_ALGO_FUNC                            _IOWR('T',BASE_DEVICE_PRIVATE + 26, int)
#define TISP_VIDIOC_GET_AE_ALGO_HANDLE                            _IOWR('T',BASE_DEVICE_PRIVATE + 27, int)
#define TISP_VIDIOC_SET_AE_ALGO_HANDLE                            _IOWR('T',BASE_DEVICE_PRIVATE + 28, int)
#define TISP_VIDIOC_SET_AE_ALGO_OPEN                            _IOWR('T',BASE_DEVICE_PRIVATE + 29, int)
#define TISP_VIDIOC_SET_AE_ALGO_CLOSE                            _IOWR('T',BASE_DEVICE_PRIVATE + 30, int)
#define TISP_VIDIOC_SET_AE_ALGO_CTRL                            _IOWR('T',BASE_DEVICE_PRIVATE + 31, int)
#define TISP_VIDIOC_GET_AE_ALGO_HANDLE_SEC                            _IOWR('T',BASE_DEVICE_PRIVATE + 32, int)
#define TISP_VIDIOC_SET_AE_ALGO_HANDLE_SEC                            _IOWR('T',BASE_DEVICE_PRIVATE + 33, int)
#define TISP_VIDIOC_SET_AWB_ALGO_FUNC				 _IOWR('T',BASE_DEVICE_PRIVATE + 34, int)
#define TISP_VIDIOC_GET_AWB_ALGO_HANDLE				   _IOWR('T',BASE_DEVICE_PRIVATE + 35, int)
#define TISP_VIDIOC_SET_AWB_ALGO_HANDLE				   _IOWR('T',BASE_DEVICE_PRIVATE + 36, int)
#define TISP_VIDIOC_SET_AWB_ALGO_OPEN				 _IOWR('T',BASE_DEVICE_PRIVATE + 37, int)
#define TISP_VIDIOC_SET_AWB_ALGO_CLOSE				  _IOWR('T',BASE_DEVICE_PRIVATE + 38, int)
#define TISP_VIDIOC_SET_AWB_ALGO_CTRL				 _IOWR('T',BASE_DEVICE_PRIVATE + 39, int)
#define TISP_VIDIOC_GET_AWB_ALGO_HANDLE_SEC			       _IOWR('T',BASE_DEVICE_PRIVATE + 40, int)
#define TISP_VIDIOC_SET_AWB_ALGO_HANDLE_SEC			       _IOWR('T',BASE_DEVICE_PRIVATE + 41, int)
#define TISP_VIDIOC_SET_DEFAULT_BIN_PATH			       _IOWR('T',BASE_DEVICE_PRIVATE + 42, int)
#define TISP_VIDIOC_GET_DEFAULT_BIN_PATH			       _IOWR('T',BASE_DEVICE_PRIVATE + 43, int)
#define TISP_VIDIOC_SET_FRAME_DROP                                     _IOWR('T',BASE_DEVICE_PRIVATE + 44, int)
#define TISP_VIDIOC_GET_FRAME_DROP                                     _IOWR('T',BASE_DEVICE_PRIVATE + 45, int)
#define TISP_VIDIOC_START_NIGHT_MODE				       _IOWR('T',BASE_DEVICE_PRIVATE + 46, int)
#define TISP_VIDIOC_SET_CHANNEL_ATTR 			               _IOWR('T',BASE_DEVICE_PRIVATE + 47, int)
#define TISP_VIDIOC_GET_CHANNEL_ATTR 			               _IOWR('T',BASE_DEVICE_PRIVATE + 48, int)
#define TISP_VIDIOC_SET_PM_CONTROL                             _IOWR('T',BASE_DEVICE_PRIVATE + 49, int)
#define TISP_VIDIOC_GET_PM_CONTROL                             _IOWR('T',BASE_DEVICE_PRIVATE + 50, int)
#define TISP_VIDIOC_SET_PM_ALL_DONE                            _IOWR('T',BASE_DEVICE_PRIVATE + 51, int)
#define TISP_VIDIOC_SET_AE_START_EV				_IOWR('T',BASE_DEVICE_PRIVATE + 54, int)
#define TISP_VIDIOC_GET_AE_START_EV				_IOWR('T',BASE_DEVICE_PRIVATE + 55, int)
#define TISP_VIDIOC_SET_ISP_IPC_MEM_INFO                           _IOW('T', BASE_DEVICE_PRIVATE + 56, struct isp_buf_info)
#define TISP_VIDIOC_GET_ISP_IPC_MEM_INFO                           _IOW('T', BASE_DEVICE_PRIVATE + 57, struct isp_buf_info)
#define TISP_VIDIOC_MEMORY_MALLOC                           		_IOW('T', BASE_DEVICE_PRIVATE + 58, struct isp_buf_info)
#define TISP_VIDIOC_MEMORY_FREE                           		_IOW('T', BASE_DEVICE_PRIVATE + 59, struct isp_buf_info)
#define TISP_VIDIOC_ONESHOT_CONTROL				_IOWR('T',BASE_DEVICE_PRIVATE + 60, int)
#define TISP_VIDIOC_GET_RUNNING_MODE                                 _IOWR('T',BASE_DEVICE_PRIVATE + 61, int)
#define TISP_VIDIOC_ONESHOT_DISABLE_DROPCNT                          _IOWR('T',BASE_DEVICE_PRIVATE + 62, int)
//tuning ioctl
#define TISP_VIDIOC_S_CTRL				        _IOWR('T', BASE_TUNING_PRIVATE + 1, struct v4l2_control)
#define TISP_VIDIOC_G_CTRL				        _IOWR('T', BASE_TUNING_PRIVATE + 2, struct v4l2_control)
#define TISP_VIDIOC_DEFAULT_CMD_ISP_TUNING		        _IOWR('T', BASE_TUNING_PRIVATE + 3, struct isp_image_tuning_default_ctrl)

//ivdc ioctl
#define TISP_VIDIOC_SET_JPEG                    _IO('T', BASE_IVDC_PRIVATE + 1)
#define TISP_VIDIOC_SET_H264_H265               _IO('T', BASE_IVDC_PRIVATE + 2)
#define TISP_VIDIOC_GET_DIRECT                  _IOWR('T', BASE_IVDC_PRIVATE + 3, int)
#define TISP_VIDIOC_SET_DIRECT                  _IOWR('T', BASE_IVDC_PRIVATE + 4, int)
#define TISP_VIDIOC_SET_PADDR                   _IOWR('T', BASE_IVDC_PRIVATE + 5, unsigned int)
#define TISP_VIDIOC_MEM_LINE                    _IOWR('T', BASE_IVDC_PRIVATE + 6, int)
#define TISP_VIDIOC_MAX_STRIDE                  _IOWR('T', BASE_IVDC_PRIVATE + 7, int)
#define TISP_VIDIOC_SET_MEM_LINE                _IOWR('T', BASE_IVDC_PRIVATE + 8, int)

//frame channel ioctl
#define TISP_VIDIOC_SET_FRAME_FORMAT		 	        _IOWR('T', BASE_FS_PRIVATE + 1, int)
#define TISP_VIDIOC_GET_FRAME_FORMAT			        _IOWR('T', BASE_FS_PRIVATE + 2, int)
#define TISP_VIDIOC_REQBUFS		 		        		_IOWR('T', BASE_FS_PRIVATE + 3, struct v4l2_requestbuffers)
#define TISP_VIDIOC_QUERYBUF				        	_IOWR('T', BASE_FS_PRIVATE + 4, struct tisp_buffer)
#define TISP_VIDIOC_QBUF				       			_IOWR('T', BASE_FS_PRIVATE + 5, struct tisp_buffer)
#define TISP_VIDIOC_DQBUF		 		        		_IOWR('T', BASE_FS_PRIVATE + 6, struct tisp_buffer)
#define TISP_VIDIOC_FRAME_STREAMON			        	_IOWR('T', BASE_FS_PRIVATE + 7, int)
#define TISP_VIDIOC_FRAME_STREAMOFF			        	_IOWR('T', BASE_FS_PRIVATE + 8, int)
#define TISP_VIDIOC_DEFAULT_CMD_SET_BANKS		        _IOWR('T', BASE_FS_PRIVATE + 9, int)
#define TISP_VIDIOC_DEFAULT_CMD_LISTEN_BUF		        _IOWR('T', BASE_FS_PRIVATE + 10, int)
#define TISP_VIDIOC_IMAGE_ALIGN                         _IOWR('T', BASE_FS_PRIVATE + 11, int)
#define TISP_VIDIOC_SNAP_RAW                          _IOWR('T', BASE_FS_PRIVATE + 12, int)
#define TISP_VIDIOC_CLOSE_MSCA                          _IOWR('T', BASE_FS_PRIVATE + 13, int)
#define TISP_VIDIOC_SET_RAW_SHARE_LINE                  _IOWR('T', BASE_FS_PRIVATE + 14, struct tisp_raw_share)

//ldc ioctl
#define TISP_VIDIOC_SET_LDC_INIT 			               _IOWR('T', BASE_LDC_PRIVATE + 1, int)
#define TISP_VIDIOC_SET_LDC_CONTROL 			               _IOWR('T', BASE_LDC_PRIVATE + 2, int)
#define TISP_VIDIOC_GET_LDC_CONTROL 			               _IOWR('T', BASE_LDC_PRIVATE + 3, int)
#define TISP_VIDIOC_LDC_SET_MODE			                   _IOWR('T', BASE_LDC_PRIVATE + 4, int)
#define TISP_VIDIOC_LDC_ONLINE_PROBE			               _IOWR('T', BASE_LDC_PRIVATE + 5, int)
#define TISP_VIDIOC_LDC_ONLINE_INIT			                   _IOWR('T', BASE_LDC_PRIVATE + 6, int)
#define TISP_VIDIOC_GET_LDC_PAR  			                   _IOWR('T', BASE_LDC_PRIVATE + 7, int)
#define TISP_VIDIOC_SET_HLDC_BYPASS_STATE							_IOWR('T', BASE_LDC_PRIVATE + 8, int)
#define TISP_VIDIOC_LDC_REFLESH_LUT							_IOWR('T', BASE_LDC_PRIVATE + 9, int)

//device ioctl 1
#define TISP_VIDIOC_SET_TIZIANO_PAR _IOWR('T', BASE_DEVICE_PRIVATE1 + 0, int)
#define TISP_VIDIOC_DEFAULT_BIN _IOWR('T', BASE_DEVICE_PRIVATE1 + 1, int)
#define TISP_VIDIOC_SET_WDR_ENABLE _IOWR('T', BASE_DEVICE_PRIVATE1 + 2, int)
#define TISP_VIDIOC_GPIO_STATE_SWITCH _IOWR('T', BASE_DEVICE_PRIVATE1 + 3, int)
#define TISP_VIDIOC_GPIO_STATE_SWITCH_TRIGGER _IOWR('T', BASE_DEVICE_PRIVATE1 + 4, int)
#define TISP_VIDIOC_SET_FRAME_DROP_ONCE _IOWR('T', BASE_DEVICE_PRIVATE1 + 5, int)
#define TISP_VIDIOC_GET_FRAME_DROP_ONCE _IOWR('T', BASE_DEVICE_PRIVATE1 + 6, int)
#define TISP_VIDIOC_KERNEL_FAST_OPEN _IOWR('T', BASE_DEVICE_PRIVATE1 + 7, int)
#define TISP_VIDIOC_SET_RISCV_INFO _IOWR('T', BASE_DEVICE_PRIVATE1 + 8, int)
#define TISP_VIDIOC_SET_ZERATUL_DEBUG_ATTR  _IOWR('T', BASE_DEVICE_PRIVATE1 + 9, int)

/* isp core tuning */
#define TISP_TUNING_CID_PRIVATE_BASE  0x08000000
enum isp_image_tuning_private_cmd_id {
	IMAGE_TUNING_CID_STATIS_CONFIG = TISP_TUNING_CID_PRIVATE_BASE,
	IMAGE_TUNING_CID_AWB_ATTR = TISP_TUNING_CID_PRIVATE_BASE + 0x10,
	IMAGE_TUNING_CID_AWB_STATIS,
	IMAGE_TUNING_CID_AWB_WEIGHT,
	IMAGE_TUNING_CID_AWB_GLOBAL_STATIS,
	IMAGE_TUNING_CID_FACE_AWB_CONTROL,
	IMAGE_TUNING_CID_AWB_ONLYREAD_ATTR,
	IMAGE_TUNING_CID_AWB_START_ATTR,
	IMAGE_TUNING_CID_AWB_CT_TREND_OFFSET,
	IMAGE_TUNING_CID_AE_ATTR = TISP_TUNING_CID_PRIVATE_BASE + 0x10 * 2,
	IMAGE_TUNING_CID_AE_WEIGHT,
	IMAGE_TUNING_CID_AE_STATIS,
	IMAGE_TUNING_CID_AE_EXPR_INFO,
	IMAGE_TUNING_CID_AE_SCENCE_ATTR,
	IMAGE_TUNING_CID_GAMMA_ATTR,
	IMAGE_TUNING_CID_AE_ANTIFLICKER_ATTR,
	IMAGE_TUNING_CID_AE_EXP_LIST,
	/* IMAGE_TUNING_CID_AE_AT_LIST, */
	/* IMAGE_TUNING_CID_AE_EV_LIST, */
	IMAGE_TUNING_CID_AE_FLICKER_FLAG,
	IMAGE_TUNING_CID_FACE_AE_LUMA,
	IMAGE_TUNING_CID_FACE_AE_WEIGET,
	IMAGE_TUNING_CID_AE_ONLYREAD_ATTR,
	IMAGE_TUNING_CID_AE_START_ATTR,
	IMAGE_TUNING_CID_AE_TARGET_ATTR,
	IMAGE_TUNING_CID_AE_HBLC_ATTR,
	IMAGE_TUNING_CID_AE_HISTORY_INFO,
	IMAGE_TUNING_CID_AF_ATTR = TISP_TUNING_CID_PRIVATE_BASE + 0x10 * 3,
	IMAGE_TUNING_CID_AF_STATIS,
	IMAGE_TUNING_CID_AF_WEIGHT,
	IMAGE_TUNING_CID_SENSOR_ATTR_CONTROL,
	IMAGE_TUNING_CID_AF_METRIC_INFO,
	IMAGE_TUNING_CID_FACE_AE_CONTROL,
	IMAGE_TUNING_CID_DYNAMIC_DP_ATTR = TISP_TUNING_CID_PRIVATE_BASE + 0x10 * 4,
	IMAGE_TUNING_CID_STATIC_DP_ATTR,
	IMAGE_TUNING_CID_WDR_ATTR = TISP_TUNING_CID_PRIVATE_BASE + 0x10 * 5,
	IMAGE_TUNING_CID_ENABLE_DRC,
	IMAGE_TUNING_CID_ENABLE_DEFOG,
	IMAGE_TUNING_CID_CUSTOM_ANTI_FOG,
	IMAGE_TUNING_CID_WDR_OUTPUT_MODE,
	IMAGE_TUNING_CID_SHARP_ATTR = TISP_TUNING_CID_PRIVATE_BASE + 0x10 * 6,
	IMAGE_TUNING_CID_DEMO_ATTR,
	IMAGE_TUNING_CID_TMO_FACEAE,
	IMAGE_TUNING_CID_CONTROL_FPS= TISP_TUNING_CID_PRIVATE_BASE + 0x10 * 7,
	IMAGE_TUNING_CID_DAY_OR_NIGHT,
	IMAGE_TUNING_CID_MODULE_CONTROL,
	IMAGE_TUNING_CID_HV_FLIP,
	IMAGE_TUNING_CID_MASK_BLOCK_ATTR,
	IMAGE_TUNING_CID_EV_START,
	IMAGE_TUNING_CID_ISP_CUST_MODE,
	IMAGE_TUNING_CID_AUTOZOOM_CONTROL,
	IMAGE_TUNING_CID_CCM_ATTR = TISP_TUNING_CID_PRIVATE_BASE + 0x10 * 8,
	IMAGE_TUNING_CID_BCSH_HUE,
	IMAGE_TUNING_CID_DIS_STAINFO = TISP_TUNING_CID_PRIVATE_BASE + 0x10 * 9,
	IMAGE_TUNING_CID_ISP_WAIT_FRAME_ATTR,
	IMAGE_TUNING_CID_BRIGHTNESS,
	IMAGE_TUNING_CID_SHARPNESS,
	IMAGE_TUNING_CID_SATURATION,
	IMAGE_TUNING_CID_CONTRAST,
	IMAGE_TUNING_CID_CSC_ATTR,
	IMAGE_TUNING_CID_CSCCR_ATTR,
	IMAGE_TUNING_CID_SYNC_AE_EFFECT,
	IMAGE_TUNING_CID_SYNC_AWB_EFFECT,
	IMAGE_TUNING_CID_SYNC_ALL_EFFECT,
	IMAGE_TUNING_CID_COEFFTWB_ATTR,

	IMAGE_TUNING_CID_DRAW_BLOCK_ATTR = TISP_TUNING_CID_PRIVATE_BASE + 0x10 * 10,
	IMAGE_TUNING_CID_OSD_ATTR,
	IMAGE_TUNING_CID_OSD_BLOCK_ATTR,
	IMAGE_TUNING_CID_CUSTOM_WDR,
	IMAGE_TUNING_CID_MODULE_RATIO,
	IMAGE_TUNING_CID_SWITCH_BIN,
	IMAGE_TUNING_CID_SCALER_LEVEL,
	IMAGE_TUNING_CID_DOUBLE_HB,
};

int frame_channel_open_fast(uint32_t chn_num);
long frame_channel_unlocked_ioctl_first(int chn, unsigned int cmd, unsigned long arg);

long tx_isp_unlocked_ioctl_first(unsigned int cmd, unsigned long arg);
long isp_core_tunning_unlocked_ioctl_fast(int vinum, unsigned int get_or_set, unsigned int cmd, unsigned long arg);
long isp_core_tunning_unlocked_default_ioctl_fast(unsigned long ctrl);

long ivdc_misc_unlocked_ioctl(struct file *file, unsigned int cmd, unsigned long arg);

#endif /* __FAST_IMP_IOCTL_H__ */
