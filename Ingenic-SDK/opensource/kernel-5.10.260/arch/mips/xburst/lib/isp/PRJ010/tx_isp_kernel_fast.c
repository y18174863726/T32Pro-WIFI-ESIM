#include <linux/init.h>
#include <linux/delay.h>
#include <linux/errno.h>
#include <linux/mm.h>
#include <linux/types.h>
#include <asm/io.h>
#include <linux/math64.h>
#include <linux/proc_fs.h>

#include "lib_base.h"
#include "lib_tx_isp.h"
#include "tx-isp-common.h"
#include "tx-isp-device.h"
#include "tx_isp_kernel_fast.h"
#include "tx_isp_fast.h"

static int riscv_is_run;
static int riscv_is_pass = 1;

#define TX_ISP_RISCV_CCU_BASE             0xb2220000U
#define TX_ISP_RISCV_CCU_TO_HOST          ((volatile unsigned int *)(uintptr_t)(TX_ISP_RISCV_CCU_BASE + 0x3U * 4U))
#define TX_ISP_RISCV_PARA_HEAD_MAGIC      0x55aaaa55U
#define TX_ISP_RISCV_PARA_STRIDE          0x4000U
#define TX_ISP_RISCV_PARA_SLOTS           4U
#define TX_ISP_RISCV_TO_HOST_FLAG_MASK    0x0000000fU
#define TX_ISP_RISCV_TO_HOST_DONE_FLAG    0x00000001U
#define TX_ISP_RISCV_TO_HOST_ADDR_MASK    (~TX_ISP_RISCV_TO_HOST_FLAG_MASK)
#define TX_ISP_RISCV_HEAD_OFFSET          0U
#define TX_ISP_RISCV_IS_NIGHT_OFFSET      sizeof(uint32_t)

#define TX_ISP_ZERATUL_DEBUG_FRAME_COUNT 10U
#define TX_ISP_ZERATUL_DEBUG 0

static void *g_tisp_riscv_para;

static uint32_t tx_isp_riscv_hf_read_u32(const void *base, unsigned int offset)
{
	return *(const uint32_t *)((uintptr_t)base + offset);
}

static void *tx_isp_riscv_hf_get_slot(uint32_t vinum)
{
	if (vinum >= TX_ISP_RISCV_PARA_SLOTS || g_tisp_riscv_para == NULL) {
		return NULL;
	}

	return (void *)((uintptr_t)g_tisp_riscv_para + vinum * TX_ISP_RISCV_PARA_STRIDE);
}

static void *tx_isp_riscv_hf_get_para_vaddr(unsigned int msg)
{
	unsigned int paddr = msg & TX_ISP_RISCV_TO_HOST_ADDR_MASK;

	if (paddr < TX_ISP_RISCV_PARA_STRIDE) {
		return NULL;
	}

	return phys_to_virt((phys_addr_t)paddr);
}

static int tx_isp_riscv_hf_is_run(void)
{
	if (g_tisp_riscv_para == NULL) {
		return -ENODEV;
	}

	return (tx_isp_riscv_hf_read_u32(g_tisp_riscv_para, TX_ISP_RISCV_HEAD_OFFSET) == TX_ISP_RISCV_PARA_HEAD_MAGIC) ? 0 : -ENODEV;
}

static int tx_isp_riscv_hf_set_para_vaddr(void *riscv_para_vaddr)
{
	if (riscv_para_vaddr == NULL) {
		return -ENODEV;
	}

	g_tisp_riscv_para = riscv_para_vaddr;
	return tx_isp_riscv_hf_is_run();
}

static void tx_isp_riscv_hf_clear_para_vaddr(void)
{
	g_tisp_riscv_para = NULL;
}

static int tx_isp_riscv_hf_init_para_vaddr(void)
{
	void *riscv_para_vaddr = tx_isp_riscv_hf_get_para_vaddr(*TX_ISP_RISCV_CCU_TO_HOST);

	return tx_isp_riscv_hf_set_para_vaddr(riscv_para_vaddr);
}

static int tx_isp_riscv_hf_wait_done(void)
{
	int timeout = 2000;

	while (timeout--) {
		unsigned int msg = *TX_ISP_RISCV_CCU_TO_HOST;
		void *riscv_para_vaddr;
		int ret;

		if (msg & TX_ISP_RISCV_TO_HOST_DONE_FLAG) {
			riscv_para_vaddr = tx_isp_riscv_hf_get_para_vaddr(msg);
			ret = tx_isp_riscv_hf_set_para_vaddr(riscv_para_vaddr);
			if (ret < 0) {
				return ret;
			}
			*TX_ISP_RISCV_CCU_TO_HOST = 0;
			return 0;
		}
		mdelay(1);
	}

	return -ETIMEDOUT;
}

static int tx_isp_riscv_hf_copy_tiziano_para(void)
{
	int ret;
	int i;

	for (i = 0; i < sensor_number; i++) {
		void *riscv_info = tx_isp_riscv_hf_get_slot(i);
		tx_isp_riscv_info_t riscv_ioctl;

		if (riscv_info == NULL) {
			printk("invalid riscv slot, vinum=%d\n", i);
			return -EINVAL;
		}

		riscv_ioctl.vinum = i;
		riscv_ioctl.riscv_info_addr = (unsigned long)riscv_info;
		ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_SET_RISCV_INFO, (unsigned long)&riscv_ioctl);
		if (ret < 0) {
			printk("TISP_VIDIOC_SET_RISCV_INFO failed\n");
			return ret;
		}
	}

	return 0;
}

static int tx_isp_riscv_hf_prepare_tiziano_para(void)
{
	int ret;

	ret = tx_isp_riscv_hf_init_para_vaddr();
	if (ret < 0) {
		riscv_is_run = 0;
		return 0;
	}

	riscv_is_run = 1;
	DEBUG_TTFF(__func__, __LINE__, "wait riscv frame done");
	ret = tx_isp_riscv_hf_wait_done();
	DEBUG_TTFF(__func__, __LINE__, "tx_isp_stop_riscv done");
	if (ret == -ETIMEDOUT) {
		printk("stop riscv timeout\n");
		riscv_is_pass = 0;
	} else if (ret < 0) {
		return ret;
	}

	return tx_isp_riscv_hf_copy_tiziano_para();
}

static int tx_isp_riscv_hf_get_night_mode(void)
{
	void *riscv_info = tx_isp_riscv_hf_get_slot(0);

	if (riscv_info == NULL) {
		return 0;
	}

	return (int)tx_isp_riscv_hf_read_u32(riscv_info, TX_ISP_RISCV_IS_NIGHT_OFFSET);
}

#define TX_ISP_RISCV_IR_STATUS_IGNORE ((1 << 0) + (2 << 4))

static int tx_isp_riscv_hf_apply_tiziano_result(void)
{
	int ret;

	DEBUG_TTFF(__func__, __LINE__, "tx_isp_stop_riscv start");
	ret = tx_isp_riscv_hf_prepare_tiziano_para();
	if (ret < 0) {
		return ret;
	}
	/*
	 * Hard photosensitive transmission state:
	 * bit0: 0 is day time, 1 is night.
	 * bit4: 0 turns off white light during the day, 1 turns on white light at night.
	 */
	g_is_night = tx_isp_riscv_hf_get_night_mode();
	if (g_is_night > TX_ISP_RISCV_IR_STATUS_IGNORE) {
		g_is_night = TX_ISP_RISCV_IR_STATUS_IGNORE;
	}
	printk("Tuning mode is:%#x\n", g_is_night);

	if (riscv_is_run == 1) {
		(void)riscv_printf();
	}
	tx_isp_riscv_hf_clear_para_vaddr();

	return 0;
}

static int tx_isp_kernel_set_zeratul_debug_attr(void)
{
	int ret;
	int i;

	for (i = 0; i < sensor_number; i++) {
		tx_isp_zeratul_debug_info_t debug_info;

		debug_info.vinum = i;
		debug_info.zeratul_debug = TX_ISP_ZERATUL_DEBUG;
		debug_info.debug_frame_count = TX_ISP_ZERATUL_DEBUG_FRAME_COUNT;

		ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_SET_ZERATUL_DEBUG_ATTR, (unsigned long)&debug_info);
		if (ret < 0) {
			ISP_WARNING("TISP_VIDIOC_SET_ZERATUL_DEBUG_ATTR failed, vinum=%d\n", i);
			return ret;
		}
	}

	return 0;
}

int tx_isp_kernel_resize(void)
{
	int ret = ISP_SUCCESS;
	int i = 0;
	tx_isp_ops_type_t ops;

	if(!g_tx_isp_callback_ops.tx_isp_riscv_hf_resize) {
		//isvp
		return ret;
	}
	ops = TISP_OPS_KERNEL;
	ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_KERNEL_FAST_OPEN, (unsigned long)&ops);
	if(ret < 0) {
		printk("TISP_VIDIOC_SET_OPS_TYPE failed\n");
		return ret;
	}

	/* ispdev->sync_opstype(TISP_OPS_KERNEL); */
	for(i = 0; i < sensor_number; i++){
		ISP_WARNING("LIB[%s.%d]sensor id:%d sensor name:%s\n",__func__,__LINE__,i,fast_sensors[i].name);
		ret = fast_sensors[i].init_sensor();
		if(ret < 0) {
			ISP_WARNING("init_sensor %d failed\n",i);
			return ret;
		}
	}

	ret = tx_isp_riscv_hf_apply_tiziano_result();
	if(ret < 0) {
		ISP_WARNING("tx_isp_riscv_hf_apply_tiziano_result failed\n");
		return ret;
	}

	ret = tx_isp_kernel_set_zeratul_debug_attr();
	if(ret < 0) {
		return ret;
	}

	ret = g_tx_isp_callback_ops.tx_isp_riscv_hf_resize();
	if(ret < 0) {
		ISP_WARNING("start_tx_isp_device failed\n");
		return ret;
	}

	return ret;
}

static ssize_t ispbuf_fops_read(struct file *file, char __user *buf, size_t size, loff_t *ppos)
{
	// unsigned int count = (unsigned int)size;
	unsigned int len = (strlen(isp_buf_len + *ppos) < size) ? (strlen(isp_buf_len + *ppos)) : size;
	int ret;

	ret = copy_to_user(buf, (void*)(isp_buf_len), len);
	if(ret != 0) {
		return ret;
	}

	*ppos += len;

	return len;
}

static ssize_t ivdcbuf_fops_read(struct file *file, char __user *buf, size_t size, loff_t *ppos)
{
	// unsigned int count = (unsigned int)size;
	unsigned int len = (strlen(ivdc_buf_len + *ppos) < size) ? (strlen(ivdc_buf_len + *ppos)) : size;
	int ret;

	ret = copy_to_user(buf, (void*)(ivdc_buf_len), len);
	if(ret != 0) {
		return ret;
	}

	*ppos += len;

	return len;
}

static ssize_t vpuBs_fops_read(struct file *file, char __user *buf, size_t size, loff_t *ppos)
{
	int ret;

	ret = copy_to_user(buf, &vpuBs_size, sizeof(int));
	if(ret != 0) {
		return ret;
	}

	return ret;
}

static int proc_read(struct seq_file *m, void *v) {
	seq_printf(m, "Number of sensors:%d\n", camera_mode);
	return 0;
}

static ssize_t camera_mode_fops_read(struct file *file, char __user *buf, size_t size, loff_t *ppos)
{
	int ret = 0;

	if(sensor_number == 2)
		camera_mode = DUAL_CAMERA;
	else if (sensor_number == 3)
		camera_mode = TRIPLE_CAMERA;
	else if (sensor_number == 4)
		camera_mode = QUAD_CAMERA;
	else
		;

	ret = copy_to_user(buf, &camera_mode, sizeof(int));
	if(ret != 0) {
		return ret;
	}

	return ret;
}

static int camera_mode_fops_open(struct inode *inode, struct file *file) {
	return single_open(file, proc_read, NULL);
}

#if defined(CONFIG_KERNEL_3_10) || defined(CONFIG_KERNEL_4_4_94)
static const struct file_operations camera_mode_proc_fops ={
	.open = camera_mode_fops_open,
	.read = camera_mode_fops_read,
};

static const struct file_operations ispbuf_len_proc_fops ={
	.read = ispbuf_fops_read,
};

static const struct file_operations ivdcbuf_len_proc_fops ={
	.read = ivdcbuf_fops_read,
};

static const struct file_operations vpuBs_proc_fops ={
	.read = vpuBs_fops_read,
};
#endif
#ifdef CONFIG_KERNEL_5_10
static const struct proc_ops camera_mode_proc_fops ={
	.proc_open = camera_mode_fops_open,
	.proc_read = camera_mode_fops_read,
};

static const struct proc_ops ispbuf_len_proc_fops ={
	.proc_read = ispbuf_fops_read,
};

static const struct proc_ops ivdcbuf_len_proc_fops ={
	.proc_read = ivdcbuf_fops_read,
};

static const struct proc_ops vpuBs_proc_fops ={
	.proc_read = vpuBs_fops_read,
};
#endif

int tx_isp_kernel_prepare(void)
{
	int ret = ISP_SUCCESS;

	if(!g_tx_isp_callback_ops.tx_isp_riscv_hf_prepare) {
		return 0;
	}
	ret = g_tx_isp_callback_ops.tx_isp_riscv_hf_prepare();
	if(ret < 0) {
		ISP_WARNING("tx_isp_riscv_hf_prepare failed\n");
		return ret;
	}
	//Create proc file
#if defined(CONFIG_KERNEL_3_10) || defined(CONFIG_KERNEL_4_4_94)
	proc_create("ispbuf_len", S_IRUGO, NULL, &ispbuf_len_proc_fops);
	if(tx_isp_get_direct_mode() >= 1)
		proc_create("ivdcbuf_len", S_IRUGO, NULL, &ivdcbuf_len_proc_fops);
	proc_create("vpuBs", S_IRUGO, NULL, &vpuBs_proc_fops);
#endif
#ifdef CONFIG_KERNEL_5_10
	proc_create("ispbuf_len", S_IRUGO, NULL, &ispbuf_len_proc_fops);
	if(tx_isp_get_direct_mode() >= 1)
		proc_create("ivdcbuf_len", S_IRUGO, NULL, &ivdcbuf_len_proc_fops);
	proc_create("vpuBs", S_IRUGO, NULL, &vpuBs_proc_fops);
#endif
	if (sensor_number > 1) {
#if defined(CONFIG_KERNEL_3_10) || defined(CONFIG_KERNEL_4_4_94)
		proc_create("camera_mode", S_IRUGO, NULL, &camera_mode_proc_fops);
#endif
#ifdef CONFIG_KERNEL_5_10
		proc_create("camera_mode", S_IRUGO, NULL, &camera_mode_proc_fops);
#endif
	}

	return ret;
}

int tx_isp_kernel_cd_int_handler(int chn, int buf_index, long long time)
{
	int ret = ISP_SUCCESS;
	static int flag_fs[FS_CHN_MAX] = {0};
	char buf[64] = "";

	if(!g_tx_isp_callback_ops.tx_isp_channel_done_int_handler) {
		return 0;
	}

	if(flag_fs[chn]++ <= 10) {
		sprintf(buf, "Chn:%d Buf:%d Write Done TS:%lld", chn, buf_index, time);
		DEBUG_TTFF(__func__, __LINE__, buf);
	}

	if(kernel_encode == 1)
		VPU_Encoder_SendFrame(chn);
	ret = g_tx_isp_callback_ops.tx_isp_channel_done_int_handler(chn, buf_index);
	if(ret < 0) {
		ISP_WARNING("tx_isp_channel_done_int_handler failed\n");
		return ret;
	}

	return ret;
}

int tx_isp_kernel_fast_bin_parse(int vinum, tisp_bin_info_t *info)
{
	int i = 0;
	int iq_index = get_sensor_start_iq_index(vinum);

	info->binAttr.binMode = TISP_BIN_MODE_ADDR;
	info->binAttr.binNum = get_sensor_section_num(vinum, iq_index);
	ISP_WARNING("to tiziano iq_index:%d binNum:%d\n", iq_index, info->binAttr.binNum);
	if (info->binAttr.binNum < 0) {
		ISP_ERROR("TIZIANO ISP binNum get  Failed!\n");
		return -1;
	}
	for (i = 0; i < info->binAttr.binNum; i++) {
		info->binAttr.vaddr[i] = (uint32_t)get_sensor_setting(vinum, iq_index, i);
		info->binAttr.paddr[i] = virt_to_phys((void *)info->binAttr.vaddr[i]);
		info->binAttr.binSize[i] = get_sensor_setting_len(vinum, iq_index, i);
		get_sensor_setting_md5(vinum, iq_index, i);
	}

	return 0;
}

extern int tx_isp_init(void);
int tx_isp_init_fast(void)
{
	int ret = ISP_SUCCESS;
	tisp_bin_info_t info[SENSOR_NUM];
	int i = 0;

	ret += tx_isp_kernel_prepare();
	ret += tx_isp_init();
	ret += tx_isp_kernel_resize();

	for (i = 0; i < sensor_number; i++) {
		tx_isp_kernel_fast_bin_parse(i, &info[i]);
	}
	ret += tx_isp_unlocked_ioctl_first(TISP_VIDIOC_DEFAULT_BIN, (unsigned long)info);

	return ret;
}
