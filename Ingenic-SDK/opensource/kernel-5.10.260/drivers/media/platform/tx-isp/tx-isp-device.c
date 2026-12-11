/*
 * Video Class definitions of Tomahawk series SoC.
 *
 * Copyright 2017, <xianghui.shen@ingenic.com>
 *
 * This program is licensed "as is" without any
 * warranty of any kind, whether express or implied.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/version.h>
#include <linux/types.h>
#include <linux/bug.h>
#include <linux/io.h>
#include <linux/slab.h>
#include <linux/i2c.h>
#include <linux/fs.h>
#include <linux/proc_fs.h>
#include <linux/delay.h>
#include <linux/gpio.h>
#include <linux/module.h>
#include <linux/vmalloc.h>
#include <linux/crc32.h>
#include <linux/ctype.h>
#include <linux/memblock.h>
#include <linux/moduleparam.h>
#include <linux/mm.h>
#include <linux/ioport.h>
#include <linux/page-isolation.h>
#include <linux/dma-mapping.h>
#include <linux/ioctl.h>
#include <asm/setup.h>
#if LINUX_VERSION_CODE < KERNEL_VERSION(5, 10, 0)
#include <asm/dma-contiguous.h>
#endif
#include <asm/page.h>
#include <linux/sizes.h>
#include "tx-isp-device.h"
#ifdef CONFIG_SOC_PRJ009
#include "fast_sample_common_riscv.h"
#endif
#include <jz_proc.h>
extern int tx_isp_init(void);
#ifdef CONFIG_SOC_PRJ009
extern int tx_isp_init_fast(void);
#endif
extern void tx_isp_exit(void);

extern int use_num_sensor;

int fast_dma_declare_free(phys_addr_t base, phys_addr_t size, const char *name);
int fast_dma_declare_contiguous(phys_addr_t base, phys_addr_t size, const char *name);
int riscv_mem_free(void);
int model_mem_free(void);
int sensor_iq_bin_deinit(int s, int it, int st);
#ifdef CONFIG_BUILT_IN_SENSOR_SETTING
static void iq_mem_free(void);
#endif
#ifdef CONFIG_BLK_DEV_INITRD
extern void zrootfs_start(void);
#endif/*CONFIG_BLK_DEV_INITRD*/
unsigned int ldc_mode = 0;

static unsigned int iq_addr_src = 0;
static unsigned int iq_addr_dec = 0;
static unsigned int iq_addr_size = 0;
/*
 * ldc_addr_start=<src>@<dec>@<uncomp_len>@<sensor_mask> bootarg.
 */
static unsigned int ldc_addr_src = 0;
static unsigned int ldc_addr_dec = 0;
static unsigned int ldc_addr_size = 0;
/*per-sensor bitmap of the tables actually present in the tag*/
static unsigned int ldc_sensor_mask = 0;
static int ldc_head_reserved = 0;
static int ldc_data_reserved = 0;
EXPORT_SYMBOL(ldc_mode);

int use_num_sensor;
EXPORT_SYMBOL(use_num_sensor);
#ifdef CONFIG_SOC_PRJ009
int camera_mode;
EXPORT_SYMBOL(camera_mode);
#endif

int check_sensor_num;
EXPORT_SYMBOL(check_sensor_num);

unsigned long ir_switch_mode = 2;
EXPORT_SYMBOL(ir_switch_mode);

unsigned long photosensitive_value = 50;
EXPORT_SYMBOL(photosensitive_value);

unsigned long isp_debug_flag = 0;
EXPORT_SYMBOL(isp_debug_flag);

unsigned long isp_skip_count = 3;
EXPORT_SYMBOL(isp_skip_count);

unsigned long isp_discard_count = 6;
EXPORT_SYMBOL(isp_discard_count);

unsigned long ir_threshold_min = 2000;
EXPORT_SYMBOL(ir_threshold_min);

unsigned long ir_threshold_max = 2500;
EXPORT_SYMBOL(ir_threshold_max);

unsigned long frame_channel_width[12] = {0};
EXPORT_SYMBOL(frame_channel_width);

unsigned long frame_channel_height[12] = {0};
EXPORT_SYMBOL(frame_channel_height);

unsigned long frame_channel_max_width[12] = {0};
EXPORT_SYMBOL(frame_channel_max_width);

unsigned long frame_channel_max_height[12] = {0};
EXPORT_SYMBOL(frame_channel_max_height);

unsigned long frame_channel_nrvbs[12] = {0};
EXPORT_SYMBOL(frame_channel_nrvbs);

unsigned long direct_mode_save_kernel_ch1 = 0;
EXPORT_SYMBOL(direct_mode_save_kernel_ch1);

unsigned long sensor_number = 1;
EXPORT_SYMBOL(sensor_number);

unsigned long i2c_num = 0;
EXPORT_SYMBOL(i2c_num);

unsigned long high_framerate_mode_num = 5;
EXPORT_SYMBOL(high_framerate_mode_num);

unsigned long high_framerate_kernel_mode_en = 0;
EXPORT_SYMBOL(high_framerate_kernel_mode_en);

unsigned long high_framerate_risc_v_mode_en = 1;
EXPORT_SYMBOL(high_framerate_risc_v_mode_en);

unsigned long sensor_calibration_mode = 0;
EXPORT_SYMBOL(sensor_calibration_mode);
unsigned long sensor0_calibration_mode = 0;
EXPORT_SYMBOL(sensor0_calibration_mode);
unsigned long sensor1_calibration_mode = 0;
EXPORT_SYMBOL(sensor1_calibration_mode);
unsigned long Joint_mode = 0;
#define JOINT_GROUP_MAX 4
int joint_sizeimage[JOINT_GROUP_MAX] = {0};
int joint_vb_chn[JOINT_GROUP_MAX] = {0};
int joint_group_num = 0;
unsigned long frame_channel_i2d_pool[12] = {0};
int mdns_en = 0;
EXPORT_SYMBOL(Joint_mode);

unsigned int user_wdr_mode = 0;
EXPORT_SYMBOL(user_wdr_mode);

unsigned long hvflip_mode[MAX_SENSOR_NUMS] = {0};
EXPORT_SYMBOL(hvflip_mode);

long g_day_ae_val = 0;
EXPORT_SYMBOL(g_day_ae_val);

long g_night_ae_val = 0;
EXPORT_SYMBOL(g_night_ae_val);

long g_ae_coeff = 0;
EXPORT_SYMBOL(g_ae_coeff);

long g_wb_r = 0;
EXPORT_SYMBOL(g_wb_r);

long g_wb_b = 0;
EXPORT_SYMBOL(g_wb_b);

int riscv_fw = 0;
int sensor_setting_fw = 0;
static struct proc_dir_entry *proc_jz_zeratul = NULL;

#define STR_T_SIZE 4096
static char str_t_buf[STR_T_SIZE] __initdata;

static int __init ir_switch_parse(char *str)
{
	char *p = NULL;
	char *str_t = str_t_buf;

	memset(str_t, 0, STR_T_SIZE);

	p = strstr(str, "eenv");
	if(p == NULL) {
		p = strstr((str + strlen(str) + 1), "eenv");
		if(p != NULL) {
			memcpy(str_t, str, (p-str) < (STR_T_SIZE - 1) ? (p-str) : (STR_T_SIZE-1));
			if(str_t[strlen(str)] == '\0') {
				str_t[strlen(str)] = ' ';
			}
		} else {
			memcpy(str_t, str, strlen(str) < (STR_T_SIZE - 1) ? strlen(str) : (STR_T_SIZE-1));
		}
	} else {
		memcpy(str_t, str, strlen(str) < (STR_T_SIZE - 1) ? strlen(str) : (STR_T_SIZE-1));
	}

	p = strstr(str_t, "ir_mode=");
	if(p != NULL) {
		if(strncmp((p+strlen("ir_mode=")), "off", 3) == 0) {
			ir_switch_mode = 0;
		} else if(strncmp((p+strlen("ir_mode=")), "on", 2) == 0) {
			ir_switch_mode = 1;
		} else if(strncmp((p+strlen("ir_mode=")), "auto", 4) == 0) {
			ir_switch_mode = 2;
		} else {
			printk("Invalid ir_mode info\n");
		}
	}

	p = strstr(str_t, "photosensitive_value=");
	if(p != NULL) {
		photosensitive_value = simple_strtoul(p+strlen("photosensitive_value="), NULL, 10);
	}

	p = strstr(str_t, "isp_debug_flag=");
	if(p != NULL) {
		isp_debug_flag = simple_strtoul(p+strlen("isp_debug_flag="), NULL, 10);
	}

	p = strstr(str_t, "isp_skip_count=");
	if(p != NULL) {
		isp_skip_count = simple_strtoul(p+strlen("isp_skip_count="), NULL, 10);
	}

	p = strstr(str_t, "isp_discard_count=");
	if(p != NULL) {
		isp_discard_count = simple_strtoul(p+strlen("isp_discard_count="), NULL, 10);
	}

	p = strstr(str_t, "use_num_sensor=");
	if(p != NULL) {
		use_num_sensor = simple_strtol(p + strlen("use_num_sensor="), NULL, 10);
		//		printk("[%s][%d]------> use_num_sensor = %d \n", __func__, __LINE__, use_num_sensor);
	}
	p = strstr(str_t, "mdns_en=");
	if(p != NULL) {
		mdns_en = simple_strtol(p + strlen("mdns_en="), NULL, 10);
	}
	p = strstr(str_t, "min=");
	if(p != NULL) {
		ir_threshold_min = simple_strtoul(p, NULL, 10);
	}

	p = strstr(str_t, "max=");
	if(p != NULL) {
		ir_threshold_max = simple_strtoul(p, NULL, 10);
	}

	printk("%s mode: %lu threshold min:%lu max:%lu\n", __func__, ir_switch_mode, ir_threshold_min, ir_threshold_max);
	/* Parse frame channel parameters for all channels (0 to FS_CHN_MAX-1) */
	{
		int i;
		char param_name[32];
		char max_param_name[32];
		for (i = 0; i < 12; i++) {
			/* Channel 0 uses special names without _ch suffix, others use _chN */
			if (i == 0) {
				snprintf(param_name, sizeof(param_name), "init_vw=");
				snprintf(max_param_name, sizeof(max_param_name), "init_max_vw=");
			} else {
				snprintf(param_name, sizeof(param_name), "init_vw_ch%d=", i);
				snprintf(max_param_name, sizeof(max_param_name), "init_max_vw_ch%d=", i);
			}
			p = strstr(str_t, param_name);
			if (p != NULL) {
				frame_channel_width[i] = simple_strtoul(p + strlen(param_name), NULL, 10);
			}
			/* Parse init_max_vw into separate array */
			p = strstr(str_t, max_param_name);
			if (p != NULL) {
				frame_channel_max_width[i] = simple_strtoul(p + strlen(max_param_name), NULL, 10);
			}
			/* Parse init_vh */
			if (i == 0) {
				snprintf(param_name, sizeof(param_name), "init_vh=");
				snprintf(max_param_name, sizeof(max_param_name), "init_max_vh=");
			} else {
				snprintf(param_name, sizeof(param_name), "init_vh_ch%d=", i);
				snprintf(max_param_name, sizeof(max_param_name), "init_max_vh_ch%d=", i);
			}
			p = strstr(str_t, param_name);
			if (p != NULL) {
				frame_channel_height[i] = simple_strtoul(p + strlen(param_name), NULL, 10);
			}
			/* Parse init_max_vh into separate array */
			p = strstr(str_t, max_param_name);
			if (p != NULL) {
				frame_channel_max_height[i] = simple_strtoul(p + strlen(max_param_name), NULL, 10);
			}
			/* Parse nrvbs */
			if (i == 0) {
				snprintf(param_name, sizeof(param_name), "nrvbs=");
			} else {
				snprintf(param_name, sizeof(param_name), "nrvbs_ch%d=", i);
			}
			p = strstr(str_t, param_name);
			if (p != NULL) {
				frame_channel_nrvbs[i] = simple_strtoul(p + strlen(param_name), NULL, 10);
			}
			//printk("Chn%d WxH=(%dx%d)\n",i,frame_channel_width[i],frame_channel_height[i]);
		}
	}

	p = strstr(str_t, "direct_mode_save_kernel_ch1=");
	if(p != NULL) {
		direct_mode_save_kernel_ch1 = simple_strtoul(p+strlen("direct_mode_save_kernel_ch1="), NULL, 10);
	}

	p = strstr(str_t, "sensor_num=");
	if(p != NULL) {
		sensor_number = simple_strtoul(p+strlen("sensor_num="), NULL, 10);
	}

	p = strstr(str_t, "i2c_num=");
	if(p != NULL) {
		i2c_num = simple_strtoul(p+strlen("i2c_num="), NULL, 10);
	}

	p = str_t;
	while((p = strstr(p, "hvflip_mode_s")) != NULL) {
		int vinum;

		p += strlen("hvflip_mode_s");
		if(p[0] >= '0' && p[0] <= '9' && p[1] == '=') {
			vinum = p[0] - '0';
			if(vinum < MAX_SENSOR_NUMS) {
				hvflip_mode[vinum] = simple_strtoul(p + 2, NULL, 10);
			}
		}
	}

	p = strstr(str_t, "hfnum=");
	if(p != NULL) {
		high_framerate_mode_num = simple_strtoul(p+strlen("hfnum="), NULL, 10);
	}

	printk("%s hight framerate mode change num:%d\n", __func__, (int)high_framerate_mode_num);

	p = strstr(str_t, "dayEV=");
	if(p != NULL) {
		g_day_ae_val = simple_strtol(p+strlen("dayEV="), NULL, 10);
	}

	p = strstr(str_t, "nightEV=");
	if(p != NULL) {
		g_night_ae_val = simple_strtol(p+strlen("nightEV="), NULL, 10);
	}

	p = strstr(str_t, "coeff=");
	if(p != NULL) {
		g_ae_coeff = simple_strtol(p+strlen("coeff="), NULL, 10);
	}

	p = strstr(str_t, "wbr=");
	if(p != NULL) {
		g_wb_r = simple_strtol(p+strlen("wbr="), NULL, 10);
	}

	p = strstr(str_t, "wbb=");
	if(p != NULL) {
		g_wb_b = simple_strtol(p+strlen("wbb="), NULL, 10);
	}

	printk("%s dayEv:%ld nightEv:%ld coeff:%ld wbr:%ld wbb:%ld\n", __func__, g_day_ae_val, g_night_ae_val, g_ae_coeff, g_wb_r, g_wb_b);

	p = strstr(str_t, "mode=");
	if(p != NULL) {
		sensor_calibration_mode = simple_strtol(p+strlen("mode="), NULL, 10);
		sensor0_calibration_mode = simple_strtol(p+strlen("mode="), NULL, 10);
		sensor1_calibration_mode = simple_strtol(p+strlen("mode="), NULL, 10);
	}
	printk("Sensor Calibration Mode:%ld\n", sensor_calibration_mode);

	p = strstr(str_t, "ldc_mode=");
	if(p != NULL) {
		ldc_mode = simple_strtoul(p+strlen("ldc_mode="), NULL, 10);
	}

	p = strstr(str_t, "user_wdr_mode=");
	if(p != NULL) {
		user_wdr_mode = simple_strtoul(p+strlen("user_wdr_mode="), NULL, 10);
	}

	return 1;
}

static int __init sensor_setting_fw_parse(char *str)
{
	if (!str)
		return 0;

	if(!strcmp("-1",str)){
		sensor_setting_fw = -1;
	}else {
		sensor_setting_fw = 0;
	}

	return 0;

}

static int __init riscv_fw_parse(char *str)
{
	if (!str)
		return 0;

	if(!strcmp("-1",str)){
		riscv_fw = -1;
	}else {
		riscv_fw = 0;
	}
	return 0;
}
static int __init cmdline_private_data(char *str)
{
	if (!str)
		return 0;

	check_sensor_num = simple_strtol(str , NULL, 10);
	printk("[%s][%d]check_sensor_num=%d\n", __func__, __LINE__, check_sensor_num);
	return 0;
}

__setup("senv", ir_switch_parse);
__setup("sensor_setting_fw=", sensor_setting_fw_parse);
__setup("riscv_fw=", riscv_fw_parse);
__setup("check_sensor_num=", cmdline_private_data);

#ifdef CONFIG_ZERATUL
static struct proc_dir_entry *zrt_proc_entry;
static struct proc_dir_entry *zrt_variable_proc_entry;
extern int zeratul_open;
#define PROC_NAME "zeratul"
enum{
	PRO_ZRT_IOCTL_TYPE = 1,
	PRO_ZRT_IOCTL_GET_JOINTSIZE_BY_IDX = 2,
	PRO_ZRT_IOCTL_GET_JOINT_VB_CHN_BY_IDX = 3,
	PRO_ZRT_IOCTL_GET_I2D_POOL_SIZE = 4,
	PRO_ZRT_IOCTL_GET_JOINT_GROUP_NUM = 5,
	PRO_ZRT_IOCTL_RELEASE_BIN_MEMORY = 6,
	PRO_ZRT_IOCTL_RELEASE_FAST_MODEL_MEMORY = 7,
	PRO_ZRT_IOCTL_RELEASE_RISCV_MEMORY = 8,
	PRO_ZRT_IOCTL_INVALUE = 9,
};
#define ZRT_IOCTL_TYPE 'Z'
#define ZRT_IOCTL_READ				_IOR(ZRT_IOCTL_TYPE, PRO_ZRT_IOCTL_TYPE, int)
#define ZRT_IOCTL_GET_JOINTSIZE_BY_IDX	_IOR(ZRT_IOCTL_TYPE, PRO_ZRT_IOCTL_GET_JOINTSIZE_BY_IDX, int)
#define ZRT_IOCTL_GET_JOINT_VB_CHN_BY_IDX	_IOR(ZRT_IOCTL_TYPE, PRO_ZRT_IOCTL_GET_JOINT_VB_CHN_BY_IDX, int)
#define ZRT_IOCTL_GET_I2D_POOL_SIZE _IOR(ZRT_IOCTL_TYPE, PRO_ZRT_IOCTL_GET_I2D_POOL_SIZE, int)
#define ZRT_IOCTL_GET_JOINT_GROUP_NUM _IOR(ZRT_IOCTL_TYPE, PRO_ZRT_IOCTL_GET_JOINT_GROUP_NUM, int)
#define ZRT_IOCTL_RELEASE_BIN_MEMORY _IOR(ZRT_IOCTL_TYPE, PRO_ZRT_IOCTL_RELEASE_BIN_MEMORY, int)
#define ZRT_IOCTL_RELEASE_FAST_MODEL_MEMORY _IOR(ZRT_IOCTL_TYPE, PRO_ZRT_IOCTL_RELEASE_FAST_MODEL_MEMORY, int)
#define ZRT_IOCTL_RELEASE_RISCV_MEMORY _IOR(ZRT_IOCTL_TYPE, PRO_ZRT_IOCTL_RELEASE_RISCV_MEMORY, int)
static long zeratul_proc_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	switch (cmd) {
	case ZRT_IOCTL_READ:
		{
			if (copy_to_user((int __user *)arg, &zeratul_open, sizeof(zeratul_open)))
				return -EFAULT;
		}
		break;
	default:
		printk("Proc zeratul dir cmd invalue\n");
		return -ENOTTY;
	}

	return 0;
}

static void ldc_mem_free(int *held, unsigned int base, unsigned int size,
				 const char *name)
{
	if (!*held)
		return;
	*held = 0;
	fast_dma_declare_free(base, size, name);
}

static long zeratul_variable_proc_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	switch (cmd) {
	case ZRT_IOCTL_GET_I2D_POOL_SIZE:
		{
			if (copy_to_user((int __user *)arg, &frame_channel_i2d_pool, sizeof(frame_channel_i2d_pool)))
				return -EFAULT;
		}
		break;
	case ZRT_IOCTL_GET_JOINT_GROUP_NUM:
		{
			if (copy_to_user((int __user *)arg, &joint_group_num, sizeof(joint_group_num)))
				return -EFAULT;
		}
		break;
	case ZRT_IOCTL_GET_JOINTSIZE_BY_IDX:
		{
			int idx = 0;
			int value = 0;
			if (copy_from_user(&idx, (int __user *)arg, sizeof(idx)))
				return -EFAULT;
			if(idx >= 0 && idx < JOINT_GROUP_MAX)
				value = joint_sizeimage[idx];
			if (copy_to_user((int __user *)arg, &value, sizeof(value)))
				return -EFAULT;
		}
		break;
	case ZRT_IOCTL_GET_JOINT_VB_CHN_BY_IDX:
		{
			int idx = 0;
			int value = -1;
			if (copy_from_user(&idx, (int __user *)arg, sizeof(idx)))
				return -EFAULT;
			if(idx >= 0 && idx < JOINT_GROUP_MAX)
				value = joint_vb_chn[idx];
			if (copy_to_user((int __user *)arg, &value, sizeof(value)))
				return -EFAULT;
		}
		break;
	case ZRT_IOCTL_RELEASE_BIN_MEMORY:
		{
#ifdef CONFIG_BUILT_IN_SENSOR_SETTING
			int i = 0, j = 0;

			for (i = 0; i < sensor_number; i++) {
				int iq_index = get_sensor_start_iq_index(i);
				int bin_num = get_sensor_section_num(i, iq_index);

				for (j = 0; j < bin_num; j++)
					sensor_iq_bin_deinit(i, iq_index, j);
			}
			ldc_mem_free(&ldc_head_reserved, ldc_addr_src,
				     LDC_CONFIG_HEAD_SIZE, "LDC(head)");
			ldc_mem_free(&ldc_data_reserved, ldc_addr_dec,
				     ldc_addr_size, "LDC");
			iq_mem_free();
#endif
			riscv_mem_free();
		}
		break;
	case ZRT_IOCTL_RELEASE_FAST_MODEL_MEMORY:
		{
			model_mem_free();
		}
		break;
	case ZRT_IOCTL_RELEASE_RISCV_MEMORY:
		{
			riscv_mem_free();
		}
		break;

	default:
		printk("Proc zeratul dir cmd invalue\n");
		return -ENOTTY;
	}

	return 0;
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops zrt_proc_fops = {
	.proc_ioctl = zeratul_proc_ioctl,
};
static const struct proc_ops zrt_variable_proc_fops = {
	.proc_ioctl = zeratul_variable_proc_ioctl,
};
#else
static const struct file_operations zrt_proc_fops = {
	.owner = NULL,
	.unlocked_ioctl = zeratul_proc_ioctl,
};
static const struct file_operations zrt_variable_proc_fops = {
	.owner = NULL,
	.unlocked_ioctl = zeratul_variable_proc_ioctl,
};
#endif

struct proc_dir_entry *create_proc_jz_zeratul(char *name)
{
	if(proc_jz_zeratul){
		return proc_jz_zeratul;
	}else{
		proc_jz_zeratul = jz_proc_mkdir(name);
		if (!proc_jz_zeratul) {
			pr_err("[%s %d]create_proc_entry for common reset failed.\n",__func__,__LINE__);
			return NULL;
		}
		return proc_jz_zeratul;
	}
}

static int zeratul_proc_create(void)
{
	struct proc_dir_entry *p = NULL;
	p = create_proc_jz_zeratul(PROC_NAME);
	if (!p) {
		pr_warn("[%s %d]create_proc_entry for common reset failed.\n",__func__,__LINE__);
		return -ENODEV;
	}
	zrt_proc_entry = proc_create_data("type", 0444, p, &zrt_proc_fops, NULL);
	if (!zrt_proc_entry)
		return -ENOMEM;
	zrt_variable_proc_entry = proc_create_data("variable", 0444, p, &zrt_variable_proc_fops, NULL);
	if (!zrt_variable_proc_entry)
		return -ENOMEM;

	return 0;
}
static void zeratul_proc_destory(void)
{
	proc_remove(zrt_proc_entry);
}
#endif/*CONFIG_ZERATUL*/

#ifdef CONFIG_BUILT_IN_SENSOR_SETTING
static struct tx_isp_iq_attr tx_isp_bin[MAX_SENSOR_NUMS];
static int io_map_flag = 0;
static struct sensor_calibration_head *head = NULL;

int __init fast_dma_declare_contiguous(phys_addr_t base, phys_addr_t size, const char *name)
{
	phys_addr_t alignment;
	phys_addr_t base_bk = base;

	alignment = PAGE_SIZE;
	base = ALIGN(base, alignment);
	if (base != base_bk) {
		printk("Failed alloc %s reserve,base not %x align\n", name, alignment);
		return -EINVAL;
	}

	size = ALIGN(size, alignment);
	if (!size)
		return -EINVAL;

	if (base) {
		if (memblock_is_region_reserved(base, size) ||
		    memblock_reserve(base, size) < 0) {
			printk("Failed to %s reserve memlock\n", name);
			return -EBUSY;
		}
		printk(" %s mem reserve %#x @ %#x\n", name, size, base);
		return 0;
	}

	printk("Failed to %s reserve memlock\n", name);
	return -EINVAL;
}

struct fast_dma_free_arg {
	int pages_freed;
	const char *name;
};

static int fast_dma_free_ram_range(unsigned long pfn, unsigned long nr_pages, void *arg)
{
	struct fast_dma_free_arg *fa = arg;

	/*不同版本内核行为不同：3.10 传 0、4.4+ 传负数才跳过填充，释放预留区时不动页内容*/
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 4, 0)
	fa->pages_freed += free_reserved_area(
			(void *)phys_to_virt(PFN_PHYS(pfn)),
			(void *)phys_to_virt(PFN_PHYS(pfn + nr_pages)),
			-1, (char *)fa->name);
#else
	fa->pages_freed += free_reserved_area(
			(unsigned long)phys_to_virt(PFN_PHYS(pfn)),
			(unsigned long)phys_to_virt(PFN_PHYS(pfn + nr_pages)),
			0, (char *)fa->name);
#endif
	return 0;
}

/*释放也会在运行期(ioctl/deinit)执行，此时memblock已被回收，
 *所以查iomem里常驻的System RAM资源*/
int fast_dma_declare_free(phys_addr_t base, phys_addr_t size, const char *name)
{
	phys_addr_t start, end;
	struct fast_dma_free_arg fa = { 0, name };

	start = ALIGN(base, PAGE_SIZE);
	end = start + ALIGN(size, PAGE_SIZE);

	/*判断是否处于mem=范围内*/
	walk_system_ram_range(PFN_DOWN(start), PFN_UP(end) - PFN_DOWN(start),
			      &fa, fast_dma_free_ram_range);

	if (!fa.pages_freed) {
		pr_warn("%s %#llx@%#llx is outside mem=, nothing to free\n",
					name, (unsigned long long)size, (unsigned long long)base);
		/*memblock_dump_all();*/
	}

	return fa.pages_freed > 0 ? 0 : -EINVAL;
}

int iq_reserved_free(phys_addr_t base, phys_addr_t size)
{
	void *start = phys_to_virt(base);
	void *end = phys_to_virt(base + size);
	unsigned long freed;
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 4, 0)
	freed = free_reserved_area(start, end, -1, "IQ reserved");
#else
	freed = free_reserved_area((unsigned long)start, (unsigned long)end,
				   0, "IQ reserved");
#endif
	/*memblock_dump_all();*/
	return 0;
}

static void iq_mem_free(void)
{
	if (!iq_addr_dec || !iq_addr_size)
		return;

	fast_dma_declare_free(iq_addr_dec, iq_addr_size, "iq");
	iq_addr_src = 0;
	iq_addr_dec = 0;
	iq_addr_size = 0;
}

#ifdef CONFIG_SOC_PRJ009
static int __init iq_mem_parse(char *str)
{
	char *retptr = NULL;
	if (!str)
		return 0;
	iq_addr_src = memparse(str, &retptr);
	if(*retptr == '@'){
		iq_addr_dec = memparse(retptr+1, NULL);
	}
	iq_addr_src &= 0x0FFFFFFF;
	iq_addr_dec &= 0x0FFFFFFF;
	return 0;
}
__setup("iq_addr_start=", iq_mem_parse);
#else
static int __init early_iq_reserve(char *str)
{
	char *retptr1 = NULL;
	char *retptr2 = NULL;
	if (!str)
		return 0;
	iq_addr_src = memparse(str, &retptr1);
	if(*retptr1 == '@'){
		iq_addr_dec = memparse(retptr1+1, &retptr2);
		if(*retptr2 == '@'){
			iq_addr_size = memparse(retptr2+1, NULL);
		}
	}
	iq_addr_src &= 0x0FFFFFFF;
	iq_addr_dec &= 0x0FFFFFFF;
	return fast_dma_declare_contiguous(iq_addr_dec, iq_addr_size, "IQ");
}
early_param("iq_addr_start", early_iq_reserve);
#endif

static void __init ldc_mem_reserve(int *held, unsigned int base, unsigned int size,
				    const char *name)
{
	if (!base || !size)
		return;
	if (fast_dma_declare_contiguous(base, size, name) == 0)
		*held = 1;
}

/*
 * ldc_addr_start=<flash src>@<decompressed base>@<uncompressed len>[@<sensor mask>]
 */
static int __init ldc_mem_parse(char *str)
{
	char *retptr = NULL;

	if (!str)
		return 0;

	ldc_addr_src = memparse(str, &retptr);
	if (*retptr == '@')
		ldc_addr_dec = memparse(retptr + 1, &retptr);
	if (*retptr == '@')
		ldc_addr_size = memparse(retptr + 1, &retptr);
	if (*retptr == '@')
		ldc_sensor_mask = memparse(retptr + 1, NULL);

	ldc_addr_src &= 0x0FFFFFFF;
	ldc_addr_dec &= 0x0FFFFFFF;
	ldc_addr_size &= 0x0FFFFFFF;

	ldc_mem_reserve(&ldc_head_reserved, ldc_addr_src, LDC_CONFIG_HEAD_SIZE,
			"LDC(head)");
	ldc_mem_reserve(&ldc_data_reserved, ldc_addr_dec, ldc_addr_size,
			"LDC");

	return 0;
}
early_param("ldc_addr_start", ldc_mem_parse);

static phys_addr_t model_mem_base;
static phys_addr_t model_mem_size;

static phys_addr_t kernel_mem_base, kernel_mem_end;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 4, 0)
static int __init cmdline_mem_cb(char *param, char *val, const char *doing,
				 void *arg)
#else
static int __init cmdline_mem_cb(char *param, char *val, const char *doing)
#endif
{
	char *endp;
	phys_addr_t base, size;

	if (strcmp(param, "mem") != 0 || !val)
		return 0;

	size = memparse(val, &endp);
	base = (*endp == '$' || *endp == '@') ?
		memparse(endp + 1, NULL) : 0;
	if (size && (kernel_mem_end == 0)) {
		kernel_mem_base = base;
		kernel_mem_end  = base + size;
	}

	return 0;
}

static void __init cmdline_mem_ranges(void)
{
	static char cmdline_tmp[COMMAND_LINE_SIZE] __initdata;
	static int parsed;

	if (parsed)
		return;
	parsed = 1;

	strlcpy(cmdline_tmp, boot_command_line, sizeof(cmdline_tmp));
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 4, 0)
	parse_args("resv_mem", cmdline_tmp, NULL, 0, 0, 0, NULL, cmdline_mem_cb);
#else
	parse_args("resv_mem", cmdline_tmp, NULL, 0, 0, 0, cmdline_mem_cb);
#endif
}

static int __init clamp_to_kernel_mem(phys_addr_t start, phys_addr_t *size)
{
	cmdline_mem_ranges();

	if (!kernel_mem_end)
		return 1;

	if (start < kernel_mem_base || start >= kernel_mem_end)
		return 0;

	if (start + *size > kernel_mem_end)
		*size = kernel_mem_end - start;

	return 1;
}

static int __init reserve_mem_range(char *str, const char *name,
				    phys_addr_t *out_base, phys_addr_t *out_size)
{
	char *retptr = NULL;
	phys_addr_t start_at = 0;
	phys_addr_t size = 0;
	phys_addr_t req_size;
	int ret;

	if (!str)
		return 0;

	size = memparse(str, &retptr);
	if ((*retptr != '$') && (*retptr != '@')) {
		return -EINVAL;
	}

	start_at = memparse(retptr + 1, NULL);
	if (start_at == 0 || size == 0) {
		return -EINVAL;
	}

	start_at &= 0x0FFFFFFF;
	size &= 0x0FFFFFFF;
	req_size = size;

	if (!clamp_to_kernel_mem(start_at, &size)) {
		printk(" %s mem: %#x @ %#x (all skipped)\n",
		       name, req_size, start_at);
		return 0;
	}

	ret = fast_dma_declare_contiguous(start_at, size, name);

	if (ret == 0 && out_base) {
		*out_base = start_at;
		*out_size = size;
	}

	return ret;
}

static int __init resv_mem_parse(char *str)
{
	return reserve_mem_range(str, "resv", NULL, NULL);
}
early_param("resv_mem", resv_mem_parse);

static int __init early_model_reserve(char *str)
{
	return reserve_mem_range(str, "Model", &model_mem_base, &model_mem_size);
}
early_param("model_resv", early_model_reserve);

int model_mem_free(void)
{
	if (!model_mem_base)
		return 0;

	fast_dma_declare_free(model_mem_base, model_mem_size, "Model");
	model_mem_base = 0;
	model_mem_size = 0;

	return 0;
}

static phys_addr_t riscv_mem_base;
static phys_addr_t riscv_mem_size;

#ifdef CONFIG_SOC_PRJ009
static int riscv_is_standby(void)
{
	struct tx_isp_riscv_fast_control_para __iomem *fcp =
		(struct tx_isp_riscv_fast_control_para __iomem *)
		KSEG1ADDR(TX_ISP_RISCV_FAST_CONTROL_PARA_BASE);

	if (__raw_readl(&fcp->head) != TX_ISP_RISCV_FAST_CONTROL_PARA_HEAD ||
	    __raw_readl(&fcp->version) != TX_ISP_RISCV_FAST_CONTROL_PARA_VERSION)
		return 0;

	return __raw_readb(&fcp->is_standby);
}
#endif

static int __init early_riscv_mem_reserve(char *str)
{
	return reserve_mem_range(str, "riscv", &riscv_mem_base, &riscv_mem_size);
}
early_param("riscv_mem", early_riscv_mem_reserve);

int riscv_mem_free(void)
{
#ifdef CONFIG_SOC_PRJ009
	if (!riscv_mem_base || riscv_is_standby())
#else
	if (!riscv_mem_base)
#endif
		return 0;

	fast_dma_declare_free(riscv_mem_base, riscv_mem_size, "riscv");
	riscv_mem_base = 0;
	riscv_mem_size = 0;

	return 0;
}

int sensor_iq_bin_init(int s, int it, int st)
{

	struct sensor_calibration_info *sc_info = NULL;

	uint32_t iq_paddr = 0;
	uint32_t iq_size = 0;
	void *iq_remap = NULL;
	struct tx_isp_iq_groups *iq_tx_isp = NULL;
	IQ *iq_ft = NULL;
	iq_tx_isp = &(tx_isp_bin[s].iq_groups[it]);
	if(iq_tx_isp->iq.section[st].ready_init){
		return 0;
	}
	//head ioremap
	sc_info = &head->info;
	if(sc_info->sensor_cnt > MAX_SENSOR_NUMS){
		pr_err("IQ files exceed the maximum number\n");
		goto failed_head;
	}else if(sc_info->sensor[s].iq_cnt == 0){
		pr_err("IQ file is invalid\n");
		goto failed_head;
	}else if(st >= sc_info->sensor[s].iq_groups[it].sections_cnt){
		pr_err("IQ file nums is invalid\n");
		goto failed_head;
	}

	iq_ft = &(sc_info->sensor[s].iq_groups[it]);
	if(iq_ft->sections_cnt > 0){
		iq_paddr = iq_ft->vmap.section[st].offset + iq_addr_dec;
		iq_size = iq_ft->vmap.section[st].size;
#ifdef CONFIG_SOC_PRJ009
		iq_remap = ioremap(iq_paddr, iq_size);
		iq_tx_isp->iq.section[st].vaddr = kmalloc(iq_size,GFP_KERNEL);
		memcpy(iq_tx_isp->iq.section[st].vaddr, iq_remap, iq_size);
		iounmap(iq_remap);
#else
		if(iq_addr_src && iq_addr_dec && iq_addr_size){
			iq_tx_isp->iq.section[st].vaddr = phys_to_virt(iq_paddr);
		}else{
			iq_remap = ioremap(iq_paddr, iq_size);
			iq_tx_isp->iq.section[st].vaddr = kmalloc(iq_size,GFP_KERNEL);
			memcpy(iq_tx_isp->iq.section[st].vaddr, iq_remap, iq_size);
			iounmap(iq_remap);
		}
#endif
		iq_tx_isp->iq.section[st].size = iq_size;
		iq_tx_isp->iq.section[st].ready_init = 1;
		iq_tx_isp->iq.section[st].crc = iq_ft->vmap.section[st].crc;
	}else{
		goto failed_section;
	}

	return 0;
failed_section:
failed_head:
	pr_info("sensor%d get iq failed\n",s);
	return -1;
}

int sensor_iq_bin_deinit(int s, int it, int st)
{
	static int sensor_iq_deinit_status = 0;
	struct sensor_calibration_info *sc_info = NULL;
	int sensor_cnt,iq_cnt,sections_cnt;
	struct tx_isp_iq_groups *iq_tx_isp = NULL;
	int vinum,iq_index,i,binNum;

	sc_info = &head->info;
	if(sc_info->sensor_cnt > MAX_SENSOR_NUMS){
		pr_err("IQ files exceed the maximum number\n");
		goto failed_head;
	}else if(sc_info->sensor[s].iq_cnt == 0){
		pr_err("IQ file is invalid\n");
		goto failed_head;
	}else if(st >= sc_info->sensor[s].iq_groups[it].sections_cnt){
		pr_err("IQ file nums is invalid\n");
		goto failed_head;
	}
	if(sensor_iq_deinit_status){
		return 0;
	}
	if(s < (sc_info->sensor_cnt - 1)){
		return 0;
	}
	sensor_iq_deinit_status = 1;
	//head ioremap
	sensor_cnt = sc_info->sensor_cnt;
	if(iq_addr_src && iq_addr_dec && iq_addr_size){
		if(!iq_addr_dec || !iq_addr_size){
			pr_err("The reserved address has been released.\n");
			goto failed_section;
		}
		iq_reserved_free(iq_addr_dec, iq_addr_size);
		iq_addr_src = 0;
		iq_addr_dec = 0;
		iq_addr_size = 0;
	}else{
		for(vinum = 0; vinum < sensor_cnt; vinum++) {
			iq_index = get_sensor_start_iq_index(vinum);
			iq_tx_isp = &(tx_isp_bin[vinum].iq_groups[iq_index]);
			binNum = get_sensor_section_num(vinum,iq_index);
			for(i = 0; i < binNum; i++) {
				pr_info("release kfree vaddr %p\n", iq_tx_isp->iq.section[i].vaddr);
				if(iq_tx_isp->iq.section[i].vaddr)
					kfree(iq_tx_isp->iq.section[i].vaddr);
				iq_tx_isp->iq.section[i].vaddr = NULL;
			}
		}
	}
	return 0;
failed_section:
failed_head:
	pr_info("sensor%d release iq failed\n",s);
	return -1;
}

int sensor_setting_init(void)
{
	void *head_remap = NULL;
	struct sensor_calibration_info *sc_info = NULL;
	int s,it,iq;
	if(io_map_flag == 1)
		return 0;
	if(!iq_addr_src){
		return -1;
	}
	io_map_flag = 1;
	memset(tx_isp_bin, 0, sizeof(tx_isp_bin));

	head_remap = ioremap(iq_addr_src, SENSOR_CALIBRATION_HEAD_SIZE);
	//TD not free
	head = vmalloc(SENSOR_CALIBRATION_HEAD_SIZE * sizeof(char));
	memcpy(head, head_remap, SENSOR_CALIBRATION_HEAD_SIZE);

	// fast_dma_declare_free(iq_addr_src, SENSOR_CALIBRATION_HEAD_SIZE, "iq(head)");

	iounmap(head_remap);

	return 0;
}

void *get_sensor_iq_data(int sensor_t, int iq_t, int section_t)
{
	int ret = 0;
	if(section_t > MAX_SENSOR_NUMS - 1){
		pr_err("Get sensor%d iq%d section%d data failed\n",sensor_t, iq_t, section_t);
		return NULL;
	}else if(iq_t > MAX_SECTIONS_NUMS - 1){
		pr_err("Get sensor%d iq%d data failed\n",sensor_t, iq_t);
		return NULL;
	}else if(sensor_t > MAX_SENSOR_NUMS - 1){
		pr_err("Get sensor%d data failed\n",sensor_t);
		return NULL;
	}

	ret = sensor_setting_init();
	if(ret){
		pr_err("Sensor setting init failed\n");
		return NULL;
	}
	ret = sensor_iq_bin_init(sensor_t, iq_t, section_t);
	if(ret != 0){
		pr_err("Sensor iq bin init failed\n");
		return NULL;
	}else{
		return tx_isp_bin[sensor_t].iq_groups[iq_t].iq.section[section_t].vaddr;
	}

}

uint32_t get_sensor_iq_size(int sensor_t, int iq_t, int section_t)
{
	int ret = 0;
	if(section_t > MAX_SENSOR_NUMS - 1){
		pr_err("Get sensor%d iq%d section%d size failed\n",sensor_t, iq_t, section_t);
		return 0;
	}else if(iq_t > MAX_SECTIONS_NUMS - 1){
		pr_err("Get sensor%d iq%d size failed\n",sensor_t, iq_t);
		return 0;
	}else if(sensor_t > MAX_SENSOR_NUMS - 1){
		pr_err("Get sensor%d size failed\n",sensor_t);
		return 0;
	}

	ret = sensor_setting_init();
	if(ret){
		pr_err("Sensor setting init failed\n");
		return 0;
	}

	ret = sensor_iq_bin_init(sensor_t, iq_t, section_t);
	if(ret != 0){
		pr_err("Sensor iq bin init failed\n");
		return 0;
	}else{
		return tx_isp_bin[sensor_t].iq_groups[iq_t].iq.section[section_t].size;
	}
	return 0;
}

/*
int read_iq(void)
{
#if 0
	char file_name[64];
	struct file *fd = NULL;
	mm_segment_t old_fs;
	loff_t *pos;
#ifndef CONFIG_INGENIC_MULTI_SENSOR
	snprintf(file_name, sizeof(file_name), "/etc/sensor/%s-t41.bin",get_sensor_name());
#else
	if(use_num_sensor == 0)
		snprintf(file_name, sizeof(file_name), "/etc/sensor/%s-t41.bin",get_sensor_name_one());
	if(use_num_sensor == 1)
		snprintf(file_name, sizeof(file_name), "/etc/sensor/%s-t41.bin",get_sensor_name_two());
#endif
	fd = filp_open(file_name, O_CREAT | O_WRONLY | O_TRUNC, 00766);
	if (fd < 0) {
		printk("Failed to open %s\n",file_name);
		return -1;;
	}
	g_setting_info_for_etc = get_sensor_setting();
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	pos = &(fd->f_pos);
	vfs_write(fd,g_setting_info_for_etc , get_sensor_setting_len(), pos);
	filp_close(fd, NULL);
	set_fs(old_fs);
#endif
	return 0;
}

static ssize_t iq_addr_fops_read(struct file *file, char __user *buf, size_t size, loff_t *ppos)
{
	return read_iq();
}

static const struct file_operations iq_data_proc_fops ={
	.read = iq_addr_fops_read,
};
*/
#define LDC_BUFFER_MAX_SIZE	MAX_SENSOR_NUMS

static struct ldc_config_info ldc_common_info;
static uint8_t *ldc_bin_vaddr[LDC_BUFFER_MAX_SIZE];
static int ldc_map_flag = 0;

static int ldc_get_slot(int sensor_index)
{
	int i;
	int slot = 0;

	if (ldc_sensor_mask) {
		if (!(ldc_sensor_mask & (1 << sensor_index)))
			return -1;
		for (i = 0; i < sensor_index; i++) {
			if (ldc_sensor_mask & (1 << i))
				slot++;
		}
		return slot;
	}

	/*no bitmap (older tag): fall back to a 1:1 sensor -> slot mapping*/
	return sensor_index;
}

static int sensor_ldc_bin_init(void)
{
	int i;
	int slot;
	int cnt = 0;
	uint32_t per_size;
	uint32_t uncomp_len;
	void *head_remap = NULL;
	void *ldc_remap = NULL;

	if (ldc_map_flag)
		return 0;
	if (!ldc_addr_src || !ldc_addr_dec) {
		printk_once("[LDC] no ldc_addr_start in cmdline, skip ldc\n");
		return -1;
	}
	ldc_map_flag = 1;

	/*head ioremap*/
	head_remap = ioremap(ldc_addr_src, LDC_CONFIG_HEAD_SIZE);
	if (!head_remap) {
		printk("[LDC] ioremap head 0x%x failed\n", ldc_addr_src);
		goto failed;
	}
	memcpy(&ldc_common_info, head_remap, sizeof(ldc_common_info));

	printk("[LDC] head: 0x%x ver=%d uncomp_len=%u sensor_cnt=%u per_max_size=%u\n",
	       ldc_common_info.head, ldc_common_info.version,
	       ldc_common_info.uncomp_len, ldc_common_info.sensor_cnt,
	       ldc_common_info.per_max_size);

	if (ldc_common_info.head != LDC_CONFIG_HEAD_MAGIC) {
		printk("[LDC] head magic error, skip ldc\n");
		goto failed;
	}

	uncomp_len = ldc_common_info.uncomp_len;
	per_size = ldc_common_info.per_max_size;
	if (!uncomp_len || !per_size) {
		printk("[LDC] bad uncomp_len=%u per_max_size=%u\n", uncomp_len, per_size);
		goto failed;
	}
	if (uncomp_len != ldc_addr_size)
		printk("[LDC] WARN uncomp_len(%u) != size from cmdline(%u)\n",
		       uncomp_len, ldc_addr_size);

	ldc_remap = ioremap(ldc_addr_dec, uncomp_len);
	if (!ldc_remap) {
		printk("[LDC] ioremap data 0x%x size %u failed\n", ldc_addr_dec, uncomp_len);
		goto failed;
	}

	for (i = 0; i < LDC_BUFFER_MAX_SIZE; i++) {
		slot = ldc_get_slot(i);
		if (slot < 0)
			continue;
		if ((slot + 1) * per_size > uncomp_len) {
			printk("[LDC] sensor%d slot%d out of range(%u)\n", i, slot, uncomp_len);
			continue;
		}
		ldc_bin_vaddr[i] = kmalloc(per_size, GFP_KERNEL);
		if (!ldc_bin_vaddr[i]) {
			printk("[LDC] malloc sensor%d ldc buffer(%u) failed\n", i, per_size);
			continue;
		}
		memcpy(ldc_bin_vaddr[i], (uint8_t *)ldc_remap + slot * per_size, per_size);
		cnt++;
	}

	printk("[LDC] mask=0x%x, %d sensor(s) got a %u-byte table\n",
	       ldc_sensor_mask, cnt, per_size);

	iounmap(head_remap);
	iounmap(ldc_remap);

	ldc_mem_free(&ldc_head_reserved, ldc_addr_src, LDC_CONFIG_HEAD_SIZE,
		     "LDC(head)");
	ldc_mem_free(&ldc_data_reserved, ldc_addr_dec, ldc_addr_size,
		     "LDC");
	ldc_addr_dec = 0;
	ldc_addr_size = 0;
	return 0;

failed:
	if (head_remap)
		iounmap(head_remap);
	ldc_mem_free(&ldc_head_reserved, ldc_addr_src, LDC_CONFIG_HEAD_SIZE,
		     "LDC(head)");
	ldc_mem_free(&ldc_data_reserved, ldc_addr_dec, ldc_addr_size,
		     "LDC");
	ldc_addr_dec = 0;
	ldc_addr_size = 0;
	return -1;
}

uint8_t *get_sensor_ldc_data(int sensor_index)
{
	if (sensor_index < 0 || sensor_index >= LDC_BUFFER_MAX_SIZE)
		return NULL;
	if (sensor_ldc_bin_init() != 0)
		return NULL;
	if (!ldc_bin_vaddr[sensor_index])
		return NULL;

	return ldc_bin_vaddr[sensor_index];
}

uint32_t get_sensor_ldc_size(int sensor_index)
{
	return get_sensor_ldc_data(sensor_index) ? ldc_common_info.per_max_size : 0;
}

uint8_t *get_sensor_setting(int sensor_index, int iq_index, int iq_section)
{
	uint8_t *data = get_sensor_iq_data(sensor_index,iq_index,iq_section);
	if(data == NULL) {
		pr_err("Failed to get sensor IQ\n");
		return NULL;
	}
	return data;
}

void release_sensor_setting(int sensor_index, int iq_index, int iq_section)
{
	int ret = 0;
	ret = sensor_iq_bin_deinit(sensor_index, iq_index, iq_section);
	if(ret) {
		pr_err("Failed to release sensor IQ\n");
	}
}

int32_t get_sensor_section_num(int sensor_index, int iq_index)
{
	int ret = 0;
	int num = 0;
	struct sensor_calibration_info *sc_info = NULL;
	ret = sensor_setting_init();
	if(ret){
		printk("[%s %d] iq init failed\n",__func__,__LINE__);
		return 0;
	}

	sc_info = &head->info;
	if(sc_info->sensor_cnt > MAX_SENSOR_NUMS){
		goto failed_head;
	}else if(sc_info->sensor[sensor_index].iq_cnt == 0){
		goto failed_head;
	}
	num = sc_info->sensor[sensor_index].iq_groups[iq_index].sections_cnt;
failed_head:
	return num;
}
/*
 *
 * Select the default startup IQ file index based on sensor_index
 * Default is 0, reserved for extended interfaces
 *
 * */
int8_t get_sensor_start_iq_index(int sensor_index)
{
	return 0;
}

uint32_t get_sensor_setting_len(int sensor_index, int iq_index, int iq_section)
{
	return get_sensor_iq_size(sensor_index,iq_index,iq_section);
}

void get_sensor_setting_md5(int sensor_index, int iq_index, int iq_section)
{
	if(tx_isp_bin[sensor_index].iq_groups[iq_index].iq.section[iq_section].ready_init)
		printk("Sensor%d-IQ%d-%s calibration crc %u\n",sensor_index,iq_index,section_name[iq_section],
		       tx_isp_bin[sensor_index].iq_groups[iq_index].iq.section[iq_section].crc);
	else{
		printk("ERROR:The IQ file buffer has not been initialized.");
	}
}

uint8_t *get_sensor_setting_date(int sensor_index, int iq_index, int iq_section)
{
	return NULL;
}
#endif

static int __init tx_isp_PRJ_init(void)
{
	int retval = 0;
	if (sensor_setting_fw == -1 || riscv_fw == -1) {
		printk("tx-isp-PRJ008 not init(%d,%d)\n",sensor_setting_fw, riscv_fw);
	}else{
#ifdef CONFIG_SOC_PRJ009
		retval = tx_isp_init_fast();
#else
		retval = tx_isp_init();
#endif
	}
#ifdef CONFIG_BLK_DEV_INITRD
	zrootfs_start();
#endif
#ifdef CONFIG_ZERATUL
	zeratul_proc_create();
#endif
	/*proc_create("iq_data", S_IRUGO, NULL, &iq_data_proc_fops);*/
	return retval;
}

static void __exit tx_isp_PRJ_exit(void)
{
	tx_isp_exit();
#ifdef CONFIG_ZERATUL
	zeratul_proc_destory();
#endif
// #ifdef CONFIG_BUILT_IN_SENSOR_SETTING
// 	if (iq_addr_dec && iq_addr_size)
// 		fast_dma_declare_free(iq_addr_dec, iq_addr_size, "iq");
// #endif
#ifdef CONFIG_BUILT_IN_SENSOR_SETTING
	iq_mem_free();
	ldc_mem_free(&ldc_data_reserved, ldc_addr_dec, ldc_addr_size, "LDC");
#endif
}
#ifdef CONFIG_ZERATUL
#ifdef CONFIG_BUILT_IN_SENSOR_SETTING
subsys_initcall(tx_isp_PRJ_init);
#else
module_init(tx_isp_PRJ_init);
#endif/*CONFIG_BUILT_IN_SENSOR_SETTING*/

module_exit(tx_isp_PRJ_exit);
#endif/*CONFIG_ZERATUL*/
MODULE_AUTHOR("Ingenic xhshen");
MODULE_DESCRIPTION("tx isp driver");
MODULE_LICENSE("GPL");
