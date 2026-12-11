/*
 * Ingenic TNPU driver
 *
 * Copyright (c) 2023 LiuTianyang
 *
 * This file is released under the GPLv2
 */
#ifndef __TNPU_DRV_H__
#define __TNPU_DRV_H__

#include "tnpu_ioctl.h"
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/version.h>
#include <linux/compiler.h>

#define TNPU_DRIVER_VERSION     0x020115
#define TNPU_VOLATILE_SYNC_LIMIT 0x20000

// Test options.
// #define CONFIG_USED_EXT_MEM  // Avoid CMA and force RMEM.
// #define CONFIG_TNPU_DEV_DEBUG
// #define CONFIG_TNPU_MEM_DEBUG
// #define CONFIG_TNPU_CORE_DEBUG
// #define CONFIG_TNPU_SCHEDUL_DEBUG
// #define CONFIG_TNPU_PERF_FILE "/data/tnpu_perf.bin"

/*
 * READ_ONCE/WRITE_ONCE replaced ACCESS_ONCE in newer kernels.  Keep the
 * driver source independent of that transition, including vendor kernels
 * which backport neither set of helpers.
 */
#if defined(READ_ONCE)
#define TNPU_READ_ONCE(_value) READ_ONCE(_value)
#elif defined(ACCESS_ONCE)
#define TNPU_READ_ONCE(_value) ACCESS_ONCE(_value)
#else
#define TNPU_READ_ONCE(_value) (*(volatile typeof(_value) *)&(_value))
#endif

#if defined(WRITE_ONCE)
#define TNPU_WRITE_ONCE(_value, _new_value) \
	WRITE_ONCE((_value), (_new_value))
#elif defined(ACCESS_ONCE)
#define TNPU_WRITE_ONCE(_value, _new_value) do { \
	ACCESS_ONCE(_value) = (_new_value); \
} while (0)
#else
#define TNPU_WRITE_ONCE(_value, _new_value) do { \
	(*(volatile typeof(_value) *)&(_value)) = (_new_value); \
} while (0)
#endif

/* File I/O changed from an offset value to a loff_t pointer in 4.14. */
#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 14, 0)
#define TNPU_KERNEL_WRITE(_file, _buf, _size, _pos) ({ \
	ssize_t __ret = kernel_write((_file), (_buf), (_size), *(_pos)); \
	if (__ret > 0) \
		*(_pos) += __ret; \
	__ret; \
})
#else
#define TNPU_KERNEL_WRITE(_file, _buf, _size, _pos) \
	kernel_write((_file), (_buf), (_size), (_pos))
#endif

#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 14, 0)
#define TNPU_KERNEL_READ(_file, _buf, _size, _pos) ({ \
	ssize_t __ret = kernel_read((_file), *(_pos), (_buf), (_size)); \
	if (__ret > 0) \
		*(_pos) += __ret; \
	__ret; \
})
#else
#define TNPU_KERNEL_READ(_file, _buf, _size, _pos) \
	kernel_read((_file), (_buf), (_size), (_pos))
#endif


#define PRINT_TNPU_INFO(fmt, ...) \
	printk(KERN_INFO "<TNPU> " fmt, ##__VA_ARGS__)
#define PRINT_TNPU_ERROR(fmt, ...) \
	printk(KERN_ERR "<TNPU:%s> *ERROR* " fmt, __func__, ##__VA_ARGS__)

/* tnpu_mem_bo.c */
void *tnpu_cma_alloc(size_t size, dma_addr_t *dma_handle);
void tnpu_cma_free(size_t size, void *kvaddr, dma_addr_t dma_handle);
int tnpu_bo_pool_add(unsigned int paddr, unsigned int size);
int tnpu_bo_pool_remove(void);
void tnpu_bo_pool_cleanup(void);
unsigned int tnpu_pool_avail(void);
unsigned int tnpu_pool_size(void);
int tnpu_bo_init(struct device *dev, unsigned int cma_pool_size);
void tnpu_bo_release(pid_t pid);
int tnpu_bo_mmap(struct vm_area_struct *vma);
int ioctl_tnpu_bo_append(unsigned long arg);
int ioctl_tnpu_bo_destroy(unsigned long arg);
int tnpu_bo_sync_pid(pid_t pid);
unsigned int tnpu_pool_quota(void);
int ioctl_tnpu_pool_quota(unsigned long arg);
int ioctl_tnpu_pool_create(unsigned long arg);
void tnpu_show_allocations(void);

/* tnpu_core.c */
int tnpu_hardware_suspend(void);
int tnpu_hardware_resume(void);
void tnpu_timer_open(void);
void tnpu_timer_close(void);
unsigned long long tnpu_timer_get(void);
int tnpu_clk_open(void);
void tnpu_clk_close(void);
int tnpu_core_init(struct platform_device *pdev,
			const char *parent_clk_name,
			unsigned long tnpu_clk_rate);
void tnpu_core_remove(void);
int ioctl_tnpu_job_wait(unsigned long arg);
int ioctl_tnpu_sharelib_load(unsigned long arg);
int ioctl_tnpu_sharelib_unload(unsigned long arg);
int tnpu_sharelib_lock(void);
void tnpu_sharelib_unlock(void);
void tnpu_show_sharelib_locked(void);
void tnpu_show_sharelib(void);
int ioctl_tnpu_job_submit(unsigned long arg);
int ioctl_tnpu_job_submit_chain(unsigned long arg);
void tnpu_kill_job(pid_t pid);

/* other */

#endif /* __TNPU_DRV_H__ */
