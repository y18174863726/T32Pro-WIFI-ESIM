#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/ioctl.h>

#include "fast_imp_isp.h"
#include "fast_imp_framesource.h"
#include "fast_imp_kernel_encoder.h"
#include "fast_imp_frame_thread.h"
#include "fast_sample_common.h"

#define FAST_IOC_MAGIC  'T'

#define FAST_IOC_GET_ISP_BUF_LEN	_IOW(FAST_IOC_MAGIC, 0, int)
#define FAST_IOC_GET_IVDC_BUF_LEN	_IOW(FAST_IOC_MAGIC, 1, int)
#define FAST_IOC_GET_VPUBS		_IOW(FAST_IOC_MAGIC, 2, int)
#define FAST_IOC_GET_CAMERA_MODE	_IOW(FAST_IOC_MAGIC, 3, int)
#define FAST_IOC_GET_IR_STATUS		_IOW(FAST_IOC_MAGIC, 4, int)
#define FAST_IOC_GET_DMA_FRAME		_IOW(FAST_IOC_MAGIC, 5, int)
#define FAST_IOC_RELEASE		_IO(FAST_IOC_MAGIC, 6)

typedef struct {
	int vinum;
	int value;
} fast_vinum_param;

static int fast_proc_fops_open(struct inode *inode, struct file *file)
{
	return 0;
}

static int fast_proc_fops_release(struct inode *inode, struct file *file)
{
	return 0;
}

static long fast_proc_fops_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	int ret = 0;

	if (_IOC_TYPE(cmd) != FAST_IOC_MAGIC)
		return -ENOTTY;

	switch (cmd) {
	case FAST_IOC_GET_ISP_BUF_LEN:
		{
			fast_vinum_param par;

			ret = copy_from_user((void *)&par, (void __user *)arg, sizeof(par));
			if (ret) {
				printk(KERN_ERR "[%s %d] copy_from_user failed ret=%d\n", __func__, __LINE__, ret);
				return ret;
			}

			IMP_ISP_GetISPBufLen(par.vinum, &par.value);

			ret = copy_to_user((void __user *)arg, (void*)(&par), sizeof(par));
			if (ret) {
				printk(KERN_ERR "[%s %d] copy_to_user failed ret=%d\n", __func__, __LINE__, ret);
				return ret;
			}
		}
		break;
	case FAST_IOC_GET_IVDC_BUF_LEN:
		{
			int len;

			IMP_FrameSource_GetIVDCBufLen(&len);

			ret = copy_to_user((void __user *)arg, (void*)(&len), sizeof(int));
			if (ret) {
				printk(KERN_ERR "[%s %d] copy_to_user failed ret=%d\n", __func__, __LINE__, ret);
				return ret;
			}
		}
		break;
	case FAST_IOC_GET_VPUBS:
		{
			int len;

			IMP_KernelEncoder_GetVpuBsLen(&len);

			ret = copy_to_user((void __user *)arg, (void*)(&len), sizeof(int));
			if (ret) {
				printk(KERN_ERR "[%s %d] copy_to_user failed ret=%d\n", __func__, __LINE__, ret);
				return ret;
			}
		}
		break;
	case FAST_IOC_GET_CAMERA_MODE:
		{
			int mode = fast_param.sensor_number - 1;

			ret = copy_to_user((void __user *)arg, (void*)(&mode), sizeof(int));
			if (ret) {
				printk(KERN_ERR "[%s %d] copy_to_user failed ret=%d\n", __func__, __LINE__, ret);
				return ret;
			}
		}
		break;
	case FAST_IOC_RELEASE:
		ret = fast_sample_release();
		break;
	case FAST_IOC_GET_IR_STATUS:
		break;
	case FAST_IOC_GET_DMA_FRAME:
		break;
	default:
		return -ENOTTY;
	}

	return ret;
}

/*
 * 缓冲区分节复用：每节各自生成、各自拷给用户，生成下一节时缓冲区被覆盖，
 * 所以只需装得下最大的一节，而不是所有节的总和。
 *
 * 取 8K 是按帧线程那一节的上限算的：每通道一行摘要 + wait/dispatch 两行 +
 * 每 handler 一行，一行约 80 字节。FS_CHN_MAX(12) 个通道、每通道 2 个 handler
 * 就是 12*4*80 ≈ 3.8K，handler 再多几个仍留有余量。
 * 某一节写不下由它自己的 DumpStat 截断，不会越界。
 */
#define FAST_PROC_BUF_SIZE	8192

/* 分节输出的游标：按 *ppos 定位当前该发哪一节的哪一段 */
typedef struct {
	char __user *ubuf;
	size_t count;		/* 用户还能收的字节数 */
	loff_t skip;		/* 文件内还需跳过的字节数 */
	ssize_t copied;		/* 已拷出的字节数 */
} fast_proc_cursor;

/*
 * 把一节内容按游标拷给用户，返回 0 继续、负值出错。
 * 整节都落在 *ppos 之前就整节跳过，不占用户缓冲区。
 *
 * 各节长度需在一次 cat 的多次 read 之间保持一致，跨节偏移才对得上。
 * 统计各列是定宽的，节长只随 handler 数和内存块数变化，而这两者在快起初始化
 * 之后就不再变；且常规读者（cat 4K 缓冲）一次 read 就取完全部内容。
 */
static int fast_proc_emit(fast_proc_cursor *c, const char *buf, int len)
{
	size_t n;

	if (len <= 0)
		return 0;

	if (c->skip >= len) {
		c->skip -= len;
		return 0;
	}

	n = len - c->skip;
	if (n > c->count)
		n = c->count;

	if (copy_to_user(c->ubuf + c->copied, buf + c->skip, n))
		return -EFAULT;

	c->skip = 0;
	c->count -= n;
	c->copied += n;

	return 0;
}

static ssize_t fast_proc_fops_read(struct file *file, char __user *ubuf,
		size_t count, loff_t *ppos)
{
	fast_proc_cursor c;
	char *buf;
	int ret;

	/* 内核栈只有 8K，2K 的统计缓冲不能放栈上 */
	buf = vmalloc(FAST_PROC_BUF_SIZE);
	if (buf == NULL)
		return -ENOMEM;

	c.ubuf = ubuf;
	c.count = count;
	c.skip = *ppos;
	c.copied = 0;

	/* 第一节：帧线程统计 */
	ret = fast_proc_emit(&c, buf,
			IMP_FrameThread_DumpStat(buf, FAST_PROC_BUF_SIZE));

	/* 分隔空行 */
	if (ret == 0 && c.count > 0)
		ret = fast_proc_emit(&c, buf,
				snprintf(buf, FAST_PROC_BUF_SIZE, "\n"));

	/* 第二节：内存分配信息，复用同一块缓冲区 */
	if (ret == 0 && c.count > 0)
		ret = fast_proc_emit(&c, buf,
				IMP_Alloc_DumpStat(buf, FAST_PROC_BUF_SIZE));

	vfree(buf);

	if (ret < 0)
		return ret;

	*ppos += c.copied;

	return c.copied;
}

static ssize_t ir_fops_read(struct file *file, char __user *buf, size_t size, loff_t *ppos)
{
	char status[20]={"0"};
	unsigned int len = 0;
	ssize_t ret = 0;

	sprintf(status, "day:%d,wl_mode:%d\n", fast_param.is_night & 0x1, (fast_param.is_night & 0x30) >> 4);
	len = (strlen(status + *ppos) < size) ? (strlen(status + *ppos)): size;

	ret = copy_to_user(buf, (void *)(status + *ppos), len);
	if(ret != 0) {
		return ret;
	}

	*ppos += len;

	return len;
}

#if defined(CONFIG_KERNEL_3_10) || defined(CONFIG_KERNEL_4_4_94)
static const struct file_operations fast_proc_fops ={
	.open           = fast_proc_fops_open,
	.read           = fast_proc_fops_read,
	.release        = fast_proc_fops_release,
	.unlocked_ioctl = fast_proc_fops_ioctl,
};
static const struct file_operations ir_status_proc_fops = {
	.read = ir_fops_read,
};
#endif
#if defined(CONFIG_KERNEL_5_10) || defined(CONFIG_KERNEL_5_15)
static const struct proc_ops fast_proc_fops ={
	.proc_open    = fast_proc_fops_open,
	.proc_read    = fast_proc_fops_read,
	.proc_release = fast_proc_fops_release,
	.proc_ioctl   = fast_proc_fops_ioctl,
};
static const struct proc_ops ir_status_proc_fops = {
	.proc_read = ir_fops_read,
};
#endif

int32_t fast_sample_proc_create(void)
{
	static struct proc_dir_entry *entry;
	int ret = 0;

	entry = proc_create("fast", 0644, NULL, &fast_proc_fops);
	if (!entry) {
		printk(KERN_ERR "[%s %d] proc_create fast failed\n", __func__, __LINE__);
		return -ENOMEM;
	}

	entry = proc_create("ir_status", S_IRUGO, NULL, &ir_status_proc_fops);
	if (!entry) {
		printk(KERN_ERR "[%s %d] proc_create ir_status failed\n", __func__, __LINE__);
		return -ENOMEM;
	}

	return ret;
}
