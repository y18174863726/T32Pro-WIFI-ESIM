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

#include <linux/mutex.h>
#include <linux/dma-mapping.h>
#include "include/fast_start_common.h"

#define RAW_FS_CHN_BASE		12
#define RAW_FS_CHN_STEP		2
#define RAW_FS_CHN_LIMIT	20
#define RAW_FS_MAX_FRAME_INDEX	10
#define RAW_FS_NR_BUFS		2

struct tx_isp_raw_fs_state {
	int opened;
	int streaming;
	unsigned int width;
	unsigned int height;
	unsigned int stride;
	unsigned int size;
	int buf_count;
	void *scratch_vaddr;
	unsigned int scratch_paddr;
	unsigned int scratch_size;
};

static DEFINE_MUTEX(raw_fs_lock);
static struct tx_isp_raw_fs_state raw_fs_state[VI_MAX];

static int tx_isp_raw_fs_chn(int vinum)
{
	int chn = RAW_FS_CHN_BASE + vinum * RAW_FS_CHN_STEP;

	return chn < RAW_FS_CHN_LIMIT ? chn : -EINVAL;
}

static unsigned int tx_isp_raw16_frame_size(unsigned int width, unsigned int height)
{
	return width * height * 2;
}

static void tx_isp_raw_fs_get_sensor_size(int vinum,
					  struct frame_image_format *format,
					  unsigned int *width,
					  unsigned int *height)
{
	*width = fast_sensors[vinum].width;
	*height = fast_sensors[vinum].height;

	if (!*width || !*height) {
		*width = frame_channel_width[vinum * 3];
		*height = frame_channel_height[vinum * 3];
	}

	if (!*width || !*height) {
		*width = format->pix.width;
		*height = format->pix.height;
	}
}

static int tx_isp_raw_fs_prepare(int vinum, int raw_chn,
				 struct tx_isp_raw_fs_state *state)
{
	struct frame_image_format format;
	struct tisp_requestbuffers req;
	unsigned int width;
	unsigned int height;
	int count = RAW_FS_NR_BUFS;
	int ret;

	if (state->opened)
		return 0;

	ret = frame_channel_open_fast(raw_chn);
	if (ret) {
		printk(KERN_ERR "raw fs open chn%d failed: %d\n", raw_chn, ret);
		return ret;
	}

	memset(&format, 0, sizeof(format));
	format.type = TISP_BUF_TYPE_VIDEO_CAPTURE;
	format.pix.field = TISP_FIELD_ANY;
	format.pix.pixelformat = TISP_VO_FMT_RAW16_1X16;
	ret = frame_channel_unlocked_ioctl_first(raw_chn,
			TISP_VIDIOC_GET_FRAME_FORMAT, (unsigned long)&format);
	if (ret) {
		printk(KERN_ERR "raw fs chn%d get fmt failed: %d\n", raw_chn, ret);
		return ret;
	}

	tx_isp_raw_fs_get_sensor_size(vinum, &format, &width, &height);
	if (!width || !height)
		return -EINVAL;

	state->width = width;
	state->height = height;
	state->stride = (width + 15) & ~15;
	state->size = tx_isp_raw16_frame_size(width, height);
	state->buf_count = count;

	format.pix.width = width;
	format.pix.height = height;
	format.pix.sizeimage = state->size;
	format.pix.colorspace = TISP_COLORSPACE_SRGB;
	format.crop_width = width;
	format.crop_height = height;
	format.fcrop_width = width;
	format.fcrop_height = height;
	format.scaler_enable = 1;
	format.scaler_out_width = width;
	format.scaler_out_height = height;
	format.rate_bits = 0;
	format.rate_mask = 1;
	ret = frame_channel_unlocked_ioctl_first(raw_chn,
			TISP_VIDIOC_SET_FRAME_FORMAT, (unsigned long)&format);
	if (ret) {
		printk(KERN_ERR "raw fs chn%d set fmt failed: %d\n", raw_chn, ret);
		return ret;
	}

	memset(&req, 0, sizeof(req));
	req.count = count;
	req.type = TISP_BUF_TYPE_VIDEO_CAPTURE;
	req.memory = TISP_MEMORY_USERPTR;
	ret = frame_channel_unlocked_ioctl_first(raw_chn,
			TISP_VIDIOC_REQBUFS, (unsigned long)&req);
	if (ret) {
		printk(KERN_ERR "raw fs chn%d reqbufs failed: %d\n", raw_chn, ret);
		return ret;
	}
	if (req.count < count) {
		printk(KERN_ERR "raw fs chn%d insufficient buffers: %u/%d\n",
		       raw_chn, req.count, count);
		return -ENOMEM;
	}

	ret = frame_channel_unlocked_ioctl_first(raw_chn,
			TISP_VIDIOC_DEFAULT_CMD_SET_BANKS, (unsigned long)&count);
	if (ret) {
		printk(KERN_ERR "raw fs chn%d set banks failed: %d\n", raw_chn, ret);
		return ret;
	}

	state->opened = 1;
	printk("raw fs chn%d prepared: vinum=%d %ux%u stride=%u size=%u\n",
	       raw_chn, vinum, state->width, state->height,
	       state->stride, state->size);

	return 0;
}

static int tx_isp_raw_fs_alloc_scratch(struct tx_isp_raw_fs_state *state)
{
	if (state->scratch_vaddr && state->scratch_size == state->size)
		return 0;

	if (state->scratch_vaddr) {
		private_dma_free_noncoherent(state->scratch_size,
				state->scratch_vaddr, state->scratch_paddr);
		state->scratch_vaddr = NULL;
		state->scratch_paddr = 0;
		state->scratch_size = 0;
	}

	state->scratch_vaddr = private_dma_alloc_noncoherent(state->size,
			&state->scratch_paddr);
	if (!state->scratch_vaddr)
		return -ENOMEM;

	state->scratch_size = state->size;
	return 0;
}

static int tx_isp_raw_fs_addr_for_frame(struct tx_isp_raw_fs_state *state,
					const struct tx_isp_specified_raw *raw,
					int frame_no, int frame_index,
					int frame_num, unsigned int *paddr,
					int *save)
{
	if (frame_no >= frame_index &&
	    frame_no < frame_index + frame_num) {
		*paddr = raw->paddr + (frame_no - frame_index) * state->size;
		*save = 1;
		return 0;
	}

	*paddr = state->scratch_paddr;
	*save = 0;
	return 0;
}

static int tx_isp_raw_fs_qbuf(int raw_chn, struct tx_isp_raw_fs_state *state,
			      unsigned int index, unsigned int paddr)
{
	struct tisp_buffer buf;

	memset(&buf, 0, sizeof(buf));
	buf.type = TISP_BUF_TYPE_VIDEO_CAPTURE;
	buf.memory = TISP_MEMORY_USERPTR;
	buf.index = index;
	buf.length = state->size;
	buf.m.userptr = paddr;
	buf.joint.stride = state->stride;
	buf.joint.state = 0;
	buf.joint.width = state->width;
	buf.joint.height = state->height;

	dma_sync_single_for_device(NULL, (dma_addr_t)paddr, state->size,
				   DMA_FROM_DEVICE);

	return frame_channel_unlocked_ioctl_first(raw_chn,
			TISP_VIDIOC_QBUF, (unsigned long)&buf);
}

static int tx_isp_raw_fs_streamon(int raw_chn,
				  struct tx_isp_raw_fs_state *state)
{
	enum tisp_buf_type type = TISP_BUF_TYPE_VIDEO_CAPTURE;
	int ret;

	if (state->streaming)
		return 0;

	ret = frame_channel_unlocked_ioctl_first(raw_chn,
			TISP_VIDIOC_FRAME_STREAMON, (unsigned long)&type);
	if (ret) {
		printk(KERN_ERR "raw fs chn%d streamon failed: %d\n",
		       raw_chn, ret);
		return ret;
	}

	state->streaming = 1;
	return 0;
}

static int tx_isp_raw_fs_dqbuf(int raw_chn, struct tisp_buffer *buf)
{
	int buffers = 0;
	int ret;

	ret = frame_channel_unlocked_ioctl_first(raw_chn,
			TISP_VIDIOC_DEFAULT_CMD_LISTEN_BUF, (unsigned long)&buffers);
	if (ret)
		return ret;

	memset(buf, 0, sizeof(*buf));
	buf->type = TISP_BUF_TYPE_VIDEO_CAPTURE;
	buf->memory = TISP_MEMORY_USERPTR;

	return frame_channel_unlocked_ioctl_first(raw_chn,
			TISP_VIDIOC_DQBUF, (unsigned long)buf);
}

static void tx_isp_raw_fs_streamoff(int raw_chn,
				    struct tx_isp_raw_fs_state *state)
{
	enum tisp_buf_type type = TISP_BUF_TYPE_VIDEO_CAPTURE;

	if (!state->streaming)
		return;

	frame_channel_unlocked_ioctl_first(raw_chn,
			TISP_VIDIOC_FRAME_STREAMOFF, (unsigned long)&type);
	state->streaming = 0;
}

int tx_isp_raw_fs_prepare_vinum(int vinum)
{
	struct tx_isp_raw_fs_state *state;
	tx_isp_ops_type_t old_ops;
	int raw_chn;
	int ret;

	if (vinum < 0 || vinum >= VI_MAX)
		return -EINVAL;

	raw_chn = tx_isp_raw_fs_chn(vinum);
	if (raw_chn < 0)
		return raw_chn;

	state = &raw_fs_state[vinum];

	mutex_lock(&raw_fs_lock);
	lib_tx_isp_fw_device_get_opstype(&old_ops);
	if (old_ops != TISP_OPS_KERNEL)
		lib_tx_isp_fw_device_sync_opstype(TISP_OPS_KERNEL);
	ret = tx_isp_raw_fs_prepare(vinum, raw_chn, state);
	if (old_ops != TISP_OPS_KERNEL)
		lib_tx_isp_fw_device_sync_opstype(old_ops);
	mutex_unlock(&raw_fs_lock);

	return ret;
}

int tx_isp_save_specified_raw(struct tx_isp_specified_raw *raw)
{
	struct tx_isp_raw_fs_state *state;
	struct tisp_buffer buf;
	unsigned int slot_addr[RAW_FS_NR_BUFS] = {0};
	int slot_save[RAW_FS_NR_BUFS] = {0};
	tx_isp_ops_type_t old_ops;
	int frame_index;
	int frame_num;
	int raw_chn;
	int target;
	int next;
	int saved;
	int ret;
	int i;

	if (!raw) {
		printk(KERN_ERR "raw fs save_specified_raw: null pointer\n");
		return -EINVAL;
	}

	if (raw->vinum < 0 || raw->vinum >= VI_MAX) {
		printk(KERN_ERR "raw fs save_specified_raw: vinum %d out of range\n", raw->vinum);
		return -EINVAL;
	}

	if (sensor_number > 0 && raw->vinum >= sensor_number) {
		printk(KERN_ERR "raw fs save_specified_raw: vinum %d exceeds sensor_number %d\n",
		       raw->vinum, sensor_number);
		return -EINVAL;
	}

	if (!raw->paddr) {
		printk(KERN_ERR "raw fs save_specified_raw: paddr is null\n");
		return -EINVAL;
	}

	if (raw->raw_type && raw->raw_type != TISP_RAW_16) {
		printk(KERN_ERR "raw fs save_specified_raw: unsupported raw_type %d\n",
		       raw->raw_type);
		return -EINVAL;
	}

	if (raw->wdr_mode < 0 || raw->wdr_mode > 2) {
		printk(KERN_ERR "raw fs save_specified_raw: invalid wdr_mode %d\n",
		       raw->wdr_mode);
		return -EINVAL;
	}

	frame_index = raw->frame_index ? raw->frame_index : 1;
	frame_num = raw->frame_num ? raw->frame_num : 1;
	if (frame_index < 1 || frame_index > RAW_FS_MAX_FRAME_INDEX ||
	    frame_num < 1 || frame_num > 255) {
		printk(KERN_ERR "raw fs save_specified_raw: invalid frame_index %d (max %d) or frame_num %d\n",
		       frame_index, RAW_FS_MAX_FRAME_INDEX, frame_num);
		return -EINVAL;
	}

	raw_chn = tx_isp_raw_fs_chn(raw->vinum);
	if (raw_chn < 0)
		return raw_chn;

	state = &raw_fs_state[raw->vinum];

	mutex_lock(&raw_fs_lock);
	lib_tx_isp_fw_device_get_opstype(&old_ops);
	if (old_ops != TISP_OPS_KERNEL)
		lib_tx_isp_fw_device_sync_opstype(TISP_OPS_KERNEL);

	ret = tx_isp_raw_fs_prepare(raw->vinum, raw_chn, state);
	if (ret)
		goto out_unlock;

	target = frame_index + frame_num - 1;
	if (target > 1 || frame_num < state->buf_count) {
		ret = tx_isp_raw_fs_alloc_scratch(state);
		if (ret) {
			printk(KERN_ERR "raw fs chn%d scratch alloc failed: %d\n",
			       raw_chn, ret);
			goto out_unlock;
		}
	}

	next = 1;
	saved = 0;
	for (i = 0; i < state->buf_count; i++) {
		ret = tx_isp_raw_fs_addr_for_frame(state, raw, next,
				frame_index, frame_num, &slot_addr[i],
				&slot_save[i]);
		if (ret)
			goto out_streamoff;

		ret = tx_isp_raw_fs_qbuf(raw_chn, state, i, slot_addr[i]);
		if (ret) {
			printk(KERN_ERR "raw fs chn%d qbuf failed: %d\n",
			       raw_chn, ret);
			goto out_streamoff;
		}
		next++;
	}

	ret = tx_isp_raw_fs_streamon(raw_chn, state);
	if (ret)
		goto out_streamoff;

	while (saved < frame_num) {
		ret = tx_isp_raw_fs_dqbuf(raw_chn, &buf);
		if (ret) {
			printk(KERN_ERR "raw fs chn%d dqbuf failed: %d\n",
			       raw_chn, ret);
			goto out_streamoff;
		}

		if (buf.index >= (unsigned int)state->buf_count) {
			printk(KERN_ERR "raw fs chn%d invalid index %u\n",
			       raw_chn, buf.index);
			ret = -EINVAL;
			goto out_streamoff;
		}

		if (slot_save[buf.index]) {
			dma_sync_single_for_cpu(NULL,
					(dma_addr_t)slot_addr[buf.index],
					state->size, DMA_FROM_DEVICE);
			saved++;
		}

		if (next <= target) {
			ret = tx_isp_raw_fs_addr_for_frame(state, raw, next,
					frame_index, frame_num,
					&slot_addr[buf.index],
					&slot_save[buf.index]);
			if (ret)
				goto out_streamoff;

			ret = tx_isp_raw_fs_qbuf(raw_chn, state, buf.index,
						 slot_addr[buf.index]);
			if (ret) {
				printk(KERN_ERR "raw fs chn%d qbuf failed: %d\n",
				       raw_chn, ret);
				goto out_streamoff;
			}
			next++;
		} else {
			slot_save[buf.index] = 0;
		}
	}

	raw->size = state->size;
	printk("raw fs saved success: vinum=%d chn=%d frameIndex=%d frameNum=%d paddr=0x%x size=%d sequence=%u\n",
	       raw->vinum, raw_chn, frame_index, frame_num, raw->paddr,
	       raw->size, buf.sequence);

out_streamoff:
	tx_isp_raw_fs_streamoff(raw_chn, state);
out_unlock:
	if (old_ops != TISP_OPS_KERNEL)
		lib_tx_isp_fw_device_sync_opstype(old_ops);
	mutex_unlock(&raw_fs_lock);
	return ret;
}
EXPORT_SYMBOL(tx_isp_save_specified_raw);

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

#define TX_ISP_ZERATUL_DEBUG_FRAME_COUNT 40U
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
	return (void *)KSEG1ADDR(paddr);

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
	if(ret < 0) {
		ISP_WARNING("tx_isp_riscv_hf_prepare_tiziano_para failed\n");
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
	int cpm_reset_enable = 1;

	if(!g_tx_isp_callback_ops.tx_isp_riscv_hf_resize) {
		//isvp
		return ret;
	}

	ret = tx_isp_riscv_hf_apply_tiziano_result();
	if(ret < 0) {
		ISP_WARNING("tx_isp_riscv_hf_apply_tiziano_result failed\n");
		return ret;
	}
	cpm_reset_enable = !riscv_is_run;
	ret = tx_isp_unlocked_ioctl_first(TISP_VIDIOC_KERNEL_FAST_OPEN, (unsigned long)&cpm_reset_enable);
	if(ret < 0) {
		printk("TISP_VIDIOC_KERNEL_FAST_OPEN failed\n");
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
#if defined(CONFIG_KERNEL_5_10) || defined(CONFIG_KERNEL_5_15)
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
#if defined(CONFIG_KERNEL_5_10) || defined(CONFIG_KERNEL_5_15)
	proc_create("ispbuf_len", S_IRUGO, NULL, &ispbuf_len_proc_fops);
	if(tx_isp_get_direct_mode() >= 1)
		proc_create("ivdcbuf_len", S_IRUGO, NULL, &ivdcbuf_len_proc_fops);
	proc_create("vpuBs", S_IRUGO, NULL, &vpuBs_proc_fops);
#endif
	if (sensor_number > 1) {
#if defined(CONFIG_KERNEL_3_10) || defined(CONFIG_KERNEL_4_4_94)
		proc_create("camera_mode", S_IRUGO, NULL, &camera_mode_proc_fops);
#endif
#if defined(CONFIG_KERNEL_5_10) || defined(CONFIG_KERNEL_5_15)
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
