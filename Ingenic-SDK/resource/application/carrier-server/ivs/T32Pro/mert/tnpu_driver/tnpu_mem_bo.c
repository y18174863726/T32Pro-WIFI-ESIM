/*
 * Copyright 2005 (C) Jes Sorensen <jes@trained-monkey.org>
 *
 * This source code is licensed under the GNU General Public License,
 * Version 2.  See the file COPYING for more details.
 */

#include "tnpu_drv.h"

#include <linux/idr.h>
#include <linux/bitmap.h>
#include <linux/rculist.h>
#include <linux/dma-mapping.h>
#include <linux/mm.h>
#include <asm/io.h>
#include <asm/addrspace.h>

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 0, 0)
#include <linux/dma-map-ops.h>
#else
#include <asm/dma-coherence.h>
#endif

#ifdef CONFIG_TNPU_MEM_DEBUG
#define PRINT_TNPU_DEBUG(fmt, ...) \
	printk(KERN_DEBUG "<TNPU> " fmt, ##__VA_ARGS__)
#else
#define PRINT_TNPU_DEBUG(fmt, ...)
#endif

/* The high DMA bit is reserved by the existing CMA alias convention. */
#define TNPU_DMA_CMA_FLAG  0x80000000U
#define TNPU_DMA_ADDR_MASK (TNPU_DMA_CMA_FLAG - 1U)

#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 0, 0)
	#ifndef idr_is_empty
	#define idr_is_empty(__idr) ((__idr)->top == NULL)
	#endif // idr_is_empty
#endif // LINUX_VERSION

static inline void *tnpu_cached_alias(void *addr)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 0, 0)
	return (void *)KSEG0ADDR((unsigned long)addr);
#else
	return (void *)CAC_ADDR((unsigned long)addr);
#endif
}

static inline void *tnpu_uncached_alias(void *addr)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 0, 0)
	return (void *)KSEG1ADDR((unsigned long)addr);
#else
	return (void *)UNCAC_ADDR((unsigned long)addr);
#endif
}

static inline void __iomem *tnpu_ioremap_cached(phys_addr_t paddr, size_t size)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 0, 0)
	return ioremap_cache(paddr, size);
#else
	return ioremap_cachable(paddr, size);
#endif
}

static inline bool tnpu_dma_need_cached_alias(struct device *dev)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 0, 0)
	/*
	 * On 5.x MIPS, dma_direct_alloc() already returns an uncached alias
	 * for non-coherent devices, so only the device coherency bit matters
	 * when we switch the CPU view back to cached/uncached aliases.
	 */
	return !dev_is_dma_coherent(dev);
#else
	return !plat_device_is_coherent(dev) && !hw_coherentio;
#endif
}

struct tnpu_pool {
	spinlock_t lock;
	struct list_head chunks;
	int min_alloc_order;
	void *data;
};

struct tnpu_pool_chunk {
	struct list_head next_chunk;
	atomic_t avail;
	phys_addr_t phys_addr;
	unsigned long start_addr;
	unsigned long end_addr;
	unsigned long bits[0];
};

static inline size_t chunk_size(const struct tnpu_pool_chunk *chunk)
{
	return chunk->end_addr - chunk->start_addr + 1;
}

static int set_bits_ll(unsigned long *addr, unsigned long mask_to_set)
{
	unsigned long val, nval;

	nval = *addr;
	do {
		val = nval;
		if (val & mask_to_set)
			return -EBUSY;
		cpu_relax();
	} while ((nval = cmpxchg(addr, val, val | mask_to_set)) != val);

	return 0;
}

static int clear_bits_ll(unsigned long *addr, unsigned long mask_to_clear)
{
	unsigned long val, nval;

	nval = *addr;
	do {
		val = nval;
		if ((val & mask_to_clear) != mask_to_clear)
			return -EBUSY;
		cpu_relax();
	} while ((nval = cmpxchg(addr, val, val & ~mask_to_clear)) != val);

	return 0;
}

/*
 * bitmap_set_ll - set the specified number of bits at the specified position
 * @map: pointer to a bitmap
 * @start: a bit position in @map
 * @nr: number of bits to set
 *
 * Set @nr bits start from @start in @map lock-lessly. Several users
 * can set/clear the same bitmap simultaneously without lock. If two
 * users set the same bit, one user will return remain bits, otherwise
 * return 0.
 */
static int bitmap_set_ll(unsigned long *map, int start, int nr)
{
	unsigned long *p = map + BIT_WORD(start);
	const int size = start + nr;
	int bits_to_set = BITS_PER_LONG - (start % BITS_PER_LONG);
	unsigned long mask_to_set = BITMAP_FIRST_WORD_MASK(start);

	while (nr - bits_to_set >= 0) {
		if (set_bits_ll(p, mask_to_set))
			return nr;
		nr -= bits_to_set;
		bits_to_set = BITS_PER_LONG;
		mask_to_set = ~0UL;
		p++;
	}
	if (nr) {
		mask_to_set &= BITMAP_LAST_WORD_MASK(size);
		if (set_bits_ll(p, mask_to_set))
			return nr;
	}

	return 0;
}

/*
 * bitmap_clear_ll - clear the specified number of bits at the specified position
 * @map: pointer to a bitmap
 * @start: a bit position in @map
 * @nr: number of bits to set
 *
 * Clear @nr bits start from @start in @map lock-lessly. Several users
 * can set/clear the same bitmap simultaneously without lock. If two
 * users clear the same bit, one user will return remain bits,
 * otherwise return 0.
 */
static int bitmap_clear_ll(unsigned long *map, int start, int nr)
{
	unsigned long *p = map + BIT_WORD(start);
	const int size = start + nr;
	int bits_to_clear = BITS_PER_LONG - (start % BITS_PER_LONG);
	unsigned long mask_to_clear = BITMAP_FIRST_WORD_MASK(start);

	while (nr - bits_to_clear >= 0) {
		if (clear_bits_ll(p, mask_to_clear))
			return nr;
		nr -= bits_to_clear;
		bits_to_clear = BITS_PER_LONG;
		mask_to_clear = ~0UL;
		p++;
	}
	if (nr) {
		mask_to_clear &= BITMAP_LAST_WORD_MASK(size);
		if (clear_bits_ll(p, mask_to_clear))
			return nr;
	}

	return 0;
}

/**
 * gen_pool_first_fit - find the first available region
 * of memory matching the size requirement (no alignment constraint)
 * @map: The address to base the search on
 * @size: The bitmap size in bits
 * @start: The bitnumber to start searching at
 * @nr: The number of zeroed bits we're looking for
 * @data: additional data - unused
 */
static unsigned long tnpu_pool_first_fit(unsigned long *map, unsigned long size,
		unsigned long start, unsigned int nr, void *data)
{
	return bitmap_find_next_zero_area(map, size, start, nr, 0);
}

/**
 * tnpu_pool_create - create a new special memory pool
 * @min_alloc_order: log base 2 of number of bytes each bitmap bit represents
 * @nid: node id of the node the pool structure should be allocated on, or -1
 *
 * Create a new special memory pool that can be used to manage special purpose
 * memory not managed by the regular kmalloc/kfree interface.
 */
static struct tnpu_pool *tnpu_pool_create(int min_alloc_order, int nid)
{
	struct tnpu_pool *pool;

	pool = kmalloc_node(sizeof(struct tnpu_pool), GFP_KERNEL, nid);
	if (pool != NULL) {
		spin_lock_init(&pool->lock);
		INIT_LIST_HEAD(&pool->chunks);
		pool->min_alloc_order = min_alloc_order;
		pool->data = NULL;
	}
	return pool;
}

/**
 * tnpu_pool_add_virt - add a new chunk of special memory to the pool
 * @pool: pool to add new memory chunk to
 * @virt: virtual starting address of memory chunk to add to pool
 * @phys: physical starting address of memory chunk to add to pool
 * @size: size in bytes of the memory chunk to add to pool
 * @nid: node id of the node the chunk structure and bitmap should be
 *       allocated on, or -1
 *
 * Add a new chunk of special memory to the specified pool.
 *
 * Returns 0 on success or a -ve errno on failure.
 */
static int tnpu_pool_add_virt(struct tnpu_pool *pool, unsigned long virt,
		phys_addr_t phys, size_t size, int nid)
{
	struct tnpu_pool_chunk *chunk;
	int nbits = size >> pool->min_alloc_order;
	int nbytes = sizeof(struct tnpu_pool_chunk) +
				BITS_TO_LONGS(nbits) * sizeof(long);

	chunk = kzalloc_node(nbytes, GFP_KERNEL, nid);
	if (unlikely(chunk == NULL))
		return -ENOMEM;

	chunk->phys_addr = phys;
	chunk->start_addr = virt;
	chunk->end_addr = virt + size - 1;
	atomic_set(&chunk->avail, size);

	spin_lock(&pool->lock);
	list_add_rcu(&chunk->next_chunk, &pool->chunks);
	spin_unlock(&pool->lock);

	return 0;
}

/**
 * tnpu_pool_virt_to_phys - return the physical address of memory
 * @pool: pool to allocate from
 * @addr: starting address of memory
 *
 * Returns the physical address on success, or -1 on error.
 */
static phys_addr_t tnpu_pool_virt_to_phys(struct tnpu_pool *pool, unsigned long addr)
{
	struct tnpu_pool_chunk *chunk;
	phys_addr_t paddr = -1;

	rcu_read_lock();
	list_for_each_entry_rcu(chunk, &pool->chunks, next_chunk) {
		if (addr >= chunk->start_addr && addr <= chunk->end_addr) {
			paddr = chunk->phys_addr + (addr - chunk->start_addr);
			break;
		}
	}
	rcu_read_unlock();

	return paddr;
}

/**
 * tnpu_pool_destroy - destroy a special memory pool
 * @pool: pool to destroy
 *
 * Destroy the specified special memory pool. Warns if there are still
 * outstanding allocations.
 */
static void tnpu_pool_destroy(struct tnpu_pool *pool)
{
	struct list_head *_chunk, *_next_chunk;
	struct tnpu_pool_chunk *chunk;
	int order = pool->min_alloc_order;
	int bit, end_bit;

	list_for_each_safe(_chunk, _next_chunk, &pool->chunks) {
		chunk = list_entry(_chunk, struct tnpu_pool_chunk, next_chunk);
		list_del(&chunk->next_chunk);

		end_bit = chunk_size(chunk) >> order;
		bit = find_next_bit(chunk->bits, end_bit, 0);
		if (bit < end_bit)
			PRINT_TNPU_ERROR("Destroy busy pool chunk: start=%px, "
					"phys=0x%x, size=0x%x, avail=0x%x\n",
					(void *)chunk->start_addr, (unsigned int)chunk->phys_addr,
					(unsigned int)chunk_size(chunk),
					atomic_read(&chunk->avail));

		kfree(chunk);
	}
	kfree(pool);
}

/**
 * tnpu_pool_alloc - allocate special memory from the pool
 * @pool: pool to allocate from
 * @size: number of bytes to allocate from the pool
 *
 * Allocate the requested number of bytes from the specified pool.
 * Uses the pool allocation function (with first-fit algorithm by default).
 * Can not be used in NMI handler on architectures without
 * NMI-safe cmpxchg implementation.
 */
static unsigned long tnpu_pool_alloc(struct tnpu_pool *pool, size_t size)
{
	struct tnpu_pool_chunk *chunk;
	unsigned long addr = 0;
	int order = pool->min_alloc_order;
	int nbits, start_bit, end_bit, remain;

	if (size == 0)
		return 0;

	nbits = (size + (1UL << order) - 1) >> order;
	rcu_read_lock();
	list_for_each_entry_rcu(chunk, &pool->chunks, next_chunk) {
		if (size > atomic_read(&chunk->avail))
			continue;

		start_bit = 0;
		end_bit = chunk_size(chunk) >> order;
retry:
		start_bit = tnpu_pool_first_fit(chunk->bits, end_bit, start_bit, nbits, pool->data);
		if (start_bit >= end_bit)
			continue;
		remain = bitmap_set_ll(chunk->bits, start_bit, nbits);
		if (remain) {
			remain = bitmap_clear_ll(chunk->bits, start_bit,
						 nbits - remain);
			BUG_ON(remain);
			goto retry;
		}

		addr = chunk->start_addr + ((unsigned long)start_bit << order);
		size = nbits << order;
		atomic_sub(size, &chunk->avail);
		break;
	}
	rcu_read_unlock();
	return addr;
}

/**
 * tnpu_pool_dma_free - free allocated special memory back to the pool
 * @pool: pool to free to
 * @addr: starting address of memory to free back to pool
 * @size: size in bytes of memory to free
 *
 * Free previously allocated special memory back to the specified
 * pool.  Can not be used in NMI handler on architectures without
 * NMI-safe cmpxchg implementation.
 */
static void tnpu_pool_dma_free(struct tnpu_pool *pool, unsigned long addr, size_t size)
{
	struct tnpu_pool_chunk *chunk;
	int order = pool->min_alloc_order;
	int start_bit, nbits, remain;

	nbits = (size + (1UL << order) - 1) >> order;
	rcu_read_lock();
	list_for_each_entry_rcu(chunk, &pool->chunks, next_chunk) {
		if (addr >= chunk->start_addr && addr <= chunk->end_addr) {
			BUG_ON(addr + size - 1 > chunk->end_addr);
			start_bit = (addr - chunk->start_addr) >> order;
			remain = bitmap_clear_ll(chunk->bits, start_bit, nbits);
			BUG_ON(remain);
			size = nbits << order;
			atomic_add(size, &chunk->avail);
			rcu_read_unlock();
			return;
		}
	}
	rcu_read_unlock();
	BUG();
}

/**
 * tnpu_pool_dma_alloc - allocate special memory from the pool for DMA usage
 * @pool: pool to allocate from
 * @size: number of bytes to allocate from the pool
 * @dma: dma-view physical address return value.  Use NULL if unneeded.
 *
 * Allocate the requested number of bytes from the specified pool.
 * Uses the pool allocation function (with first-fit algorithm by default).
 * Can not be used in NMI handler on architectures without
 * NMI-safe cmpxchg implementation.
 */
static void *tnpu_pool_dma_alloc(struct tnpu_pool *pool, size_t size, dma_addr_t *dma)
{
	unsigned long vaddr;
	phys_addr_t paddr;

	if (!pool)
		return NULL;

	vaddr = tnpu_pool_alloc(pool, size);
	if (!vaddr)
		return NULL;

	if (dma) {
		paddr = tnpu_pool_virt_to_phys(pool, vaddr);
		if (paddr == (phys_addr_t)-1) {
			tnpu_pool_dma_free(pool, vaddr, size);
			return NULL;
		}
		*dma = paddr;
	}

	return (void *)vaddr;
}

struct tnpu_bo_node {
	int                     handle;
	unsigned int            size;
	void                   *kva;
	dma_addr_t              dma;
	struct list_head        node;
};

struct tnpu_bo_proc {
	pid_t                   pid;
	unsigned int            volatile_size;
	unsigned int            bo_count;
	struct idr              handle_idr;
	struct list_head        list_volatile;
	struct list_head        list_normal;
};

struct tnpu_bo_manage {
	struct mutex            mutex_bo;
	struct mutex            mutex_cma;
	struct idr              proc_idr;
	struct device          *dev;
	struct tnpu_pool       *pool;
	void                   *pool_vaddr;
	unsigned int            pool_paddr;
	unsigned int            pool_size;
	unsigned int            ext_mem_size;
};

struct tnpu_bo_manage bo_manage;

static unsigned int tnpu_bo_phys_addr(dma_addr_t dma_handle)
{
	return (unsigned int)(dma_handle & TNPU_DMA_ADDR_MASK);
}

static struct tnpu_bo_proc *tnpu_bo_proc_find_locked(pid_t pid)
{
	return idr_find(&bo_manage.proc_idr, pid);
}

static int tnpu_bo_proc_get_locked(pid_t pid,
		struct tnpu_bo_proc **proc_out, bool *created)
{
	struct tnpu_bo_proc *proc;
	int ret;

	if (created)
		*created = false;

	proc = tnpu_bo_proc_find_locked(pid);
	if (proc) {
		*proc_out = proc;
		return 0;
	}

	proc = kzalloc(sizeof(*proc), GFP_KERNEL);
	if (!proc)
		return -ENOMEM;

	proc->pid = pid;
	idr_init(&proc->handle_idr);
	INIT_LIST_HEAD(&proc->list_volatile);
	INIT_LIST_HEAD(&proc->list_normal);

	ret = idr_alloc(&bo_manage.proc_idr, proc, pid, pid + 1,
			GFP_KERNEL);
	if (ret < 0) {
		idr_destroy(&proc->handle_idr);
		kfree(proc);
		return ret;
	}

	if (created)
		*created = true;
	*proc_out = proc;
	return 0;
}

static void tnpu_bo_proc_drop_locked(struct tnpu_bo_proc *proc)
{
	idr_remove(&bo_manage.proc_idr, proc->pid);
	idr_destroy(&proc->handle_idr);
	kfree(proc);
}

static void tnpu_bo_free_node(struct tnpu_bo_node *bo)
{
	PRINT_TNPU_DEBUG("CMA free: handle[%d],vaddr[%px],dma[0x%x],size[%d]\n",
			bo->handle, bo->kva, bo->dma, bo->size);

	if (bo->kva)
		tnpu_cma_free(bo->size, bo->kva, bo->dma);
	kfree(bo);
}

static bool tnpu_bo_is_volatile_locked(struct tnpu_bo_proc *proc,
		struct tnpu_bo_node *bo)
{
	struct tnpu_bo_node *pos;

	list_for_each_entry(pos, &proc->list_volatile, node) {
		if (pos == bo)
			return true;
	}

	return false;
}

static struct tnpu_bo_node *tnpu_bo_find_locked(
		struct tnpu_bo_proc *proc, int handle, bool *volatile_bo)
{
	struct tnpu_bo_node *bo;

	bo = idr_find(&proc->handle_idr, handle);
	if (!bo)
		return NULL;

	if (volatile_bo)
		*volatile_bo = tnpu_bo_is_volatile_locked(proc, bo);

	return bo;
}

static int tnpu_bo_link_locked(struct tnpu_bo_proc *proc,
		struct tnpu_bo_node *bo, bool volatile_bo)
{
	int handle;

	handle = idr_alloc(&proc->handle_idr, bo, 1, 0, GFP_KERNEL);
	if (handle < 0)
		return handle;

	bo->handle = handle;
	if (volatile_bo) {
		list_add_tail(&bo->node, &proc->list_volatile);
		proc->volatile_size += bo->size;
	} else {
		list_add_tail(&bo->node, &proc->list_normal);
	}
	proc->bo_count++;

	return 0;
}

static void tnpu_bo_unlink_locked(struct tnpu_bo_proc *proc,
		struct tnpu_bo_node *bo, bool volatile_bo)
{
	idr_remove(&proc->handle_idr, bo->handle);
	list_del_init(&bo->node);

	if (volatile_bo) {
		if (proc->volatile_size >= bo->size)
			proc->volatile_size -= bo->size;
		else
			proc->volatile_size = 0;
	}

	if (proc->bo_count)
		proc->bo_count--;
}

static void tnpu_bo_remove_locked(struct tnpu_bo_proc *proc,
		struct tnpu_bo_node *bo, bool volatile_bo)
{
	tnpu_bo_unlink_locked(proc, bo, volatile_bo);
	tnpu_bo_free_node(bo);
}

static void tnpu_bo_release_list_locked(struct tnpu_bo_proc *proc,
		struct list_head *head, bool volatile_bo)
{
	struct tnpu_bo_node *bo;
	struct tnpu_bo_node *tmp;

	list_for_each_entry_safe(bo, tmp, head, node)
		tnpu_bo_remove_locked(proc, bo, volatile_bo);
}

static void tnpu_bo_proc_release_all_locked(struct tnpu_bo_proc *proc)
{
	tnpu_bo_release_list_locked(proc, &proc->list_volatile, true);
	tnpu_bo_release_list_locked(proc, &proc->list_normal, false);
	tnpu_bo_proc_drop_locked(proc);
}

static void *tnpu_cma_alloc_locked(size_t size, dma_addr_t *dma_handle)
{
	void *kvaddr = NULL;

	/* A removed busy pool keeps its address range for old handles. */
	if (!bo_manage.pool && bo_manage.pool_vaddr)
		return NULL;

	if (bo_manage.pool != NULL) {
		kvaddr = tnpu_pool_dma_alloc(bo_manage.pool, size, dma_handle);
	} else {
#if LINUX_VERSION_CODE > KERNEL_VERSION(5, 0, 0)
		kvaddr = dma_alloc_wc(bo_manage.dev, size, dma_handle,
				GFP_KERNEL | __GFP_NOWARN);
#elif LINUX_VERSION_CODE > KERNEL_VERSION(4, 0, 0)
		kvaddr = dma_alloc_writecombine(bo_manage.dev, size,
				dma_handle, GFP_KERNEL | __GFP_NOWARN);
#else
		kvaddr = dma_alloc_coherent(bo_manage.dev, size, dma_handle,
				GFP_KERNEL | __GFP_NOWARN);
#endif

		if (kvaddr && tnpu_dma_need_cached_alias(bo_manage.dev)) {
			kvaddr = tnpu_cached_alias(kvaddr);
		}
	}

	if (dma_handle && kvaddr) {
		*dma_handle |= TNPU_DMA_CMA_FLAG;
	}

	return kvaddr;
}

void *tnpu_cma_alloc(size_t size, dma_addr_t *dma_handle)
{
	void *kvaddr;

	mutex_lock(&bo_manage.mutex_cma);
	kvaddr = tnpu_cma_alloc_locked(size, dma_handle);

	mutex_unlock(&bo_manage.mutex_cma);
	return kvaddr;
}

static void tnpu_dma_free_direct(size_t size, void *kvaddr,
		dma_addr_t dma_handle)
{
	dma_handle &= TNPU_DMA_ADDR_MASK;

	if (kvaddr && tnpu_dma_need_cached_alias(bo_manage.dev)) {
		/* Sync cached direct-CMA data before free. */
		dma_cache_sync(bo_manage.dev, kvaddr, size,
				DMA_BIDIRECTIONAL);
		kvaddr = tnpu_uncached_alias(kvaddr);
	}

#if LINUX_VERSION_CODE > KERNEL_VERSION(5, 0, 0)
	dma_free_wc(bo_manage.dev, size, kvaddr, dma_handle);
#elif LINUX_VERSION_CODE > KERNEL_VERSION(4, 0, 0)
	dma_free_writecombine(bo_manage.dev, size, kvaddr, dma_handle);
#else
	dma_free_coherent(bo_manage.dev, size, kvaddr, dma_handle);
#endif
}

static inline int tnpu_mem_range_contains(void *base, size_t range_size,
		unsigned long addr, size_t size)
{
	unsigned long offset;

	if (!base || !addr || !size || addr < (unsigned long)base)
		return 0;
	offset = addr - (unsigned long)base;
	return offset < range_size && size <= range_size - offset;
}

void tnpu_cma_free(size_t size, void *kvaddr, dma_addr_t dma_handle)
{
	struct tnpu_pool *pool;

	mutex_lock(&bo_manage.mutex_cma);

	pool = bo_manage.pool;
	if (tnpu_mem_range_contains(bo_manage.pool_vaddr, bo_manage.pool_size,
			(unsigned long)kvaddr, size)) {
		if (!pool) {
			/* The backing memory was already released by a forced pool remove. */
			goto out;
		}
		if (kvaddr && bo_manage.dev) {
			/* Complete the cached CPU view before bitmap reuse. */
			dma_cache_sync(bo_manage.dev, kvaddr, size,
					DMA_BIDIRECTIONAL);
		}
		tnpu_pool_dma_free(pool, (unsigned long)kvaddr, size);
		goto out;
	}

	tnpu_dma_free_direct(size, kvaddr, dma_handle);
out:
	mutex_unlock(&bo_manage.mutex_cma);
}

int tnpu_bo_pool_add(unsigned int paddr, unsigned int size)
{
	struct tnpu_pool *pool;
	struct tnpu_bo_node *bo;
	struct tnpu_bo_proc *proc;
	void *pool_vaddr;
	dma_addr_t pool_dma = 0;
	int id;
	int ret = 0;

	mutex_lock(&bo_manage.mutex_bo);
	if (bo_manage.pool || size == 0)
		goto out_bo;
	if (size < PAGE_SIZE || (size & (PAGE_SIZE - 1)) ||
		(paddr && (paddr & (PAGE_SIZE - 1)))) {
		PRINT_TNPU_ERROR("Pool must be page aligned: paddr=0x%x,size=0x%x\n",
				paddr, size);
		ret = -EINVAL;
		goto out_bo;
	}
	if (paddr && ((paddr & TNPU_DMA_CMA_FLAG) ||
		size - 1 > TNPU_DMA_ADDR_MASK - paddr)) {
		PRINT_TNPU_ERROR("Invalid external pool range: paddr=0x%x,size=0x%x\n",
				paddr, size);
		ret = -EINVAL;
		goto out_bo;
	}

	idr_for_each_entry(&bo_manage.proc_idr, proc, id) {
		if (!proc->bo_count)
			continue;
		PRINT_TNPU_ERROR("Create pool while pid %d BOs are still allocated\n",
				proc->pid);
		list_for_each_entry(bo, &proc->list_volatile, node) {
			PRINT_TNPU_ERROR("  busy BO: pid=%d handle=%d type=volatile size=0x%x kva=%px paddr=0x%x\n",
					proc->pid, bo->handle, bo->size,
					bo->kva, bo->dma);
		}
		list_for_each_entry(bo, &proc->list_normal, node) {
			PRINT_TNPU_ERROR("  busy BO: pid=%d handle=%d type=normal size=0x%x kva=%px paddr=0x%x\n",
					proc->pid, bo->handle, bo->size,
					bo->kva, bo->dma);
		}
		ret = -EBUSY;
	}
	if (ret)
		goto out_bo;

	ret = tnpu_sharelib_lock();
	if (ret) {
		PRINT_TNPU_ERROR("Create pool while shared libraries are still loaded\n");
		tnpu_show_sharelib_locked();
		ret = -EBUSY;
		goto out_sharelib;
	}

	/* Keep pool creation atomic with every CMA allocation. */
	mutex_lock(&bo_manage.mutex_cma);
	/* No busy object remains, so an old forced-remove range can be reused. */
	bo_manage.pool_vaddr = NULL;
	bo_manage.pool_paddr = 0;
	bo_manage.pool_size = 0;

	if (paddr == 0) {
		pool_vaddr = tnpu_cma_alloc_locked(size, &pool_dma);
		if (!pool_vaddr) {
			PRINT_TNPU_INFO("Failed to allocate memory from CMA, size=0x%x\n", size);
#if defined(CONFIG_USED_EXT_MEM) || !defined(CONFIG_CMA)
			PRINT_TNPU_INFO("Use external memory, size=0x%x\n", size);
			bo_manage.ext_mem_size = size;
#else
			PRINT_TNPU_INFO("Keep CMA mode; external memory is not enabled\n");
#endif
			mutex_unlock(&bo_manage.mutex_cma);
			goto out_sharelib;
		}
	} else {
		pool_vaddr = tnpu_ioremap_cached(paddr, size);
		if (!pool_vaddr) {
			PRINT_TNPU_ERROR("Failed to alloc memory, paddr=0x%x, size=0x%x\n", paddr, size);
			mutex_unlock(&bo_manage.mutex_cma);
			ret = -ENOMEM;
			goto out_sharelib;
		}
		pool_dma = paddr;
	}

	pool = tnpu_pool_create(12, -1);
	if (!pool) {
		if (!(pool_dma & TNPU_DMA_CMA_FLAG)) {
			iounmap(pool_vaddr);
		} else {
			tnpu_dma_free_direct(size, pool_vaddr, pool_dma);
		}
		PRINT_TNPU_ERROR("Failed to create CMA memory pool.\n");
		mutex_unlock(&bo_manage.mutex_cma);
		ret = -ENOMEM;
		goto out_sharelib;
	}

	ret = tnpu_pool_add_virt(pool, (unsigned long)pool_vaddr,
			pool_dma, size, -1);
	if (ret) {
		tnpu_pool_destroy(pool);
		if (!(pool_dma & TNPU_DMA_CMA_FLAG)) {
			iounmap(pool_vaddr);
		} else {
			tnpu_dma_free_direct(size, pool_vaddr, pool_dma);
		}
		PRINT_TNPU_ERROR("Failed to add CMA memory to the pool.\n");
		mutex_unlock(&bo_manage.mutex_cma);
		ret = -ENOMEM;
		goto out_sharelib;
	}

	bo_manage.pool = pool;
	bo_manage.pool_vaddr = pool_vaddr;
	bo_manage.pool_paddr = pool_dma;
	bo_manage.pool_size = size;
	if (paddr == 0)
		bo_manage.ext_mem_size = 0;
	mutex_unlock(&bo_manage.mutex_cma);
	tnpu_sharelib_unlock();
	mutex_unlock(&bo_manage.mutex_bo);

	PRINT_TNPU_INFO("TNPU pool: paddr=0x%x,vaddr=%px,size=0x%x,backing=%s\n",
			(unsigned int)pool_dma, pool_vaddr, size,
			(pool_dma & TNPU_DMA_CMA_FLAG) ? "cma" : "external");
	return 0;

out_sharelib:
	tnpu_sharelib_unlock();
out_bo:
	mutex_unlock(&bo_manage.mutex_bo);
	return ret;
}

int tnpu_bo_pool_remove(void)
{
	int id;
	int busy;
	struct tnpu_bo_node *bo;
	struct tnpu_bo_proc *proc;
	struct tnpu_pool *pool;
	void *pool_vaddr;
	dma_addr_t pool_paddr;
	unsigned int pool_size;

	mutex_lock(&bo_manage.mutex_bo);
	busy = tnpu_sharelib_lock();
	if (busy) {
		PRINT_TNPU_ERROR("Remove pool while shared libraries are still loaded\n");
		tnpu_show_sharelib_locked();
	}
	idr_for_each_entry(&bo_manage.proc_idr, proc, id) {
		if (!proc->bo_count)
			continue;
		busy = 1;

		PRINT_TNPU_ERROR("Remove pool while pid %d BOs are still allocated\n",
				proc->pid);
		list_for_each_entry(bo, &proc->list_volatile, node) {
			PRINT_TNPU_ERROR("  busy BO: pid=%d handle=%d type=volatile size=0x%x kva=%px paddr=0x%x\n",
					proc->pid, bo->handle, bo->size,
					bo->kva, bo->dma);
		}
		list_for_each_entry(bo, &proc->list_normal, node) {
			PRINT_TNPU_ERROR("  busy BO: pid=%d handle=%d type=normal size=0x%x kva=%px paddr=0x%x\n",
					proc->pid, bo->handle, bo->size,
					bo->kva, bo->dma);
		}
	}

	pool = bo_manage.pool;
	if (!pool) {
		if (!busy) {
			mutex_lock(&bo_manage.mutex_cma);
			bo_manage.pool_vaddr = NULL;
			bo_manage.pool_paddr = 0;
			bo_manage.pool_size = 0;
			mutex_unlock(&bo_manage.mutex_cma);
		}
		tnpu_sharelib_unlock();
		mutex_unlock(&bo_manage.mutex_bo);
		return 0;
	}

	/* Serialize the pool pointer transition with BO allocation/free. */
	mutex_lock(&bo_manage.mutex_cma);
	pool_vaddr = bo_manage.pool_vaddr;
	pool_paddr = bo_manage.pool_paddr;
	pool_size = bo_manage.pool_size;
	bo_manage.pool = NULL;
	tnpu_pool_destroy(pool);
	if (!(pool_paddr & TNPU_DMA_CMA_FLAG))
		iounmap(pool_vaddr);
	else
		tnpu_dma_free_direct(pool_size, pool_vaddr, pool_paddr);
	bo_manage.ext_mem_size = 0;
	if (!busy) {
		bo_manage.pool_vaddr = NULL;
		bo_manage.pool_paddr = 0;
		bo_manage.pool_size = 0;
	}
	mutex_unlock(&bo_manage.mutex_cma);
	tnpu_sharelib_unlock();
	mutex_unlock(&bo_manage.mutex_bo);
	return 0;
}

void tnpu_bo_pool_cleanup(void)
{
	struct tnpu_bo_proc *proc;
	int id;
	int busy = 0;

	mutex_lock(&bo_manage.mutex_bo);
	idr_for_each_entry(&bo_manage.proc_idr, proc, id) {
		if (proc->bo_count) {
			busy = 1;
			break;
		}
	}
	if (!busy) {
		busy = tnpu_sharelib_lock();
		if (!busy) {
			mutex_lock(&bo_manage.mutex_cma);
			if (!bo_manage.pool) {
				bo_manage.pool_vaddr = NULL;
				bo_manage.pool_paddr = 0;
				bo_manage.pool_size = 0;
			}
			mutex_unlock(&bo_manage.mutex_cma);
		}
		tnpu_sharelib_unlock();
	}
	mutex_unlock(&bo_manage.mutex_bo);
}

unsigned int tnpu_pool_avail(void)
{
	struct tnpu_pool *pool;
	struct tnpu_pool_chunk *chunk;
	unsigned int avail = 0;

	mutex_lock(&bo_manage.mutex_bo);
	pool = bo_manage.pool;
	if (pool) {
		list_for_each_entry(chunk, &pool->chunks, next_chunk)
			avail += atomic_read(&chunk->avail);
	}
	mutex_unlock(&bo_manage.mutex_bo);

	return avail;
}

unsigned int tnpu_pool_size(void)
{
	struct tnpu_pool *pool;
	struct tnpu_pool_chunk *chunk;
	unsigned int size = 0;

	mutex_lock(&bo_manage.mutex_bo);
	pool = bo_manage.pool;
	if (pool) {
		list_for_each_entry(chunk, &pool->chunks, next_chunk)
			size += chunk_size(chunk);
	}
	mutex_unlock(&bo_manage.mutex_bo);

	return size;
}

static int tnpu_get_nmem_info(unsigned int *base, unsigned int *size)
{
	struct file *filp;
	loff_t pos = 0;
	char buf[512] = " ";
	char *nmem_ptr = NULL;
	char *size_ptr = NULL;
	char *base_ptr = NULL;
	char *end_ptr;
	unsigned long parsed_base;
	unsigned long long parsed_size;
	ssize_t len;

	*base = 0;
	*size = 0;

	filp = filp_open("/proc/cmdline", O_RDONLY, 0644);
	if (IS_ERR(filp)) {
		PRINT_TNPU_INFO("Failed to open /proc/cmdline\n");
		return 0;
	}

	len = TNPU_KERNEL_READ(filp, buf, sizeof(buf) - 1, &pos);
	filp_close(filp, NULL);
	if (len <= 0) {
		PRINT_TNPU_INFO("Failed to read cmdline, len=%zd\n", len);
		return 0;
	}
	buf[len] = '\0';

	/* Parse whitespace-delimited parameters so names such as "tnmem" do not match. */
	nmem_ptr = buf;
	while (*nmem_ptr) {
		while (*nmem_ptr == ' ' || *nmem_ptr == '\t' ||
			*nmem_ptr == '\n' || *nmem_ptr == '\r')
			nmem_ptr++;
		if (!*nmem_ptr)
			break;
		if (!strncmp(nmem_ptr, "nmem=", 5)) {
			size_ptr = nmem_ptr + 5;
			break;
		}
		if (!strncmp(nmem_ptr, "nmem", 4) &&
			(nmem_ptr[4] == '\0' || nmem_ptr[4] == ' ' ||
				 nmem_ptr[4] == '\t' || nmem_ptr[4] == '\n' ||
				 nmem_ptr[4] == '\r'))
			goto invalid;
		while (*nmem_ptr && *nmem_ptr != ' ' &&
			*nmem_ptr != '\t' && *nmem_ptr != '\n' &&
			*nmem_ptr != '\r')
			nmem_ptr++;
	}
	if (!size_ptr) {
		PRINT_TNPU_DEBUG("Failed to get nmem info\n");
		return 0;
	}

	/* The supported form is nmem=<size>@<base>; incomplete values fall back. */
	if (*size_ptr < '0' || *size_ptr > '9')
		goto invalid;
	parsed_size = memparse(size_ptr, &base_ptr);
	if (!parsed_size || parsed_size > (unsigned int)-1 ||
		*base_ptr != '@')
		goto invalid;

	base_ptr++;
	parsed_base = simple_strtoul(base_ptr, &end_ptr, 16);
	if (!parsed_base || parsed_base > (unsigned int)-1 ||
		end_ptr == base_ptr ||
		(*end_ptr && *end_ptr != ' ' && *end_ptr != '\t' &&
			 *end_ptr != '\n' && *end_ptr != '\r'))
		goto invalid;

	*base = parsed_base;
	*size = parsed_size;
	return 0;

invalid:
	PRINT_TNPU_ERROR("Invalid nmem configuration\n");
	return -EINVAL;
}

int tnpu_bo_init(struct device *dev, unsigned int cma_pool_size)
{
	unsigned int nmem_base = 0;
	unsigned int nmem_size = 0;
	int ret;

	mutex_init(&bo_manage.mutex_bo);
	mutex_init(&bo_manage.mutex_cma);
	idr_init(&bo_manage.proc_idr);
	bo_manage.dev = dev;
	bo_manage.pool = NULL;
	bo_manage.pool_vaddr = NULL;
	bo_manage.pool_paddr = 0;
	bo_manage.pool_size = 0;
	bo_manage.ext_mem_size = 0;

	ret = tnpu_get_nmem_info(&nmem_base, &nmem_size);
	if (ret) {
		PRINT_TNPU_INFO("Ignore invalid nmem configuration, try CMA/RMEM\n");
	} else if (nmem_base && nmem_size) {
		ret = tnpu_bo_pool_add(nmem_base, nmem_size);
		if (!ret)
			return 0;
		if (ret != -EINVAL)
			return ret;
		PRINT_TNPU_INFO("Ignore invalid nmem range, try CMA/RMEM\n");
	}

#if defined(CONFIG_CMA) && !defined(CONFIG_USED_EXT_MEM)
	return tnpu_bo_pool_add(0, cma_pool_size);
#else
	PRINT_TNPU_DEBUG("Used external memory\n");
	bo_manage.ext_mem_size = cma_pool_size;
#endif

	return 0;
}

void tnpu_bo_release(pid_t pid)
{
	struct tnpu_bo_proc *proc;

	mutex_lock(&bo_manage.mutex_bo);
	proc = tnpu_bo_proc_find_locked(pid);
	if (proc)
		tnpu_bo_proc_release_all_locked(proc);
	mutex_unlock(&bo_manage.mutex_bo);
	tnpu_bo_pool_cleanup();
}

int tnpu_bo_mmap(struct vm_area_struct *vma)
{
	struct tnpu_bo_proc *proc;
	struct tnpu_bo_node *bo;
	unsigned long map_size = vma->vm_end - vma->vm_start;
	unsigned long handle = vma->vm_pgoff;
	unsigned long pfn;
	unsigned long prot;
	int ret = 0;

	if (handle == 0 || handle > 0x7fffffffUL)
		return -EINVAL;

	mutex_lock(&bo_manage.mutex_bo);
	proc = tnpu_bo_proc_find_locked(task_tgid_nr(current));
	if (!proc) {
		ret = -ENOENT;
		goto out;
	}

	bo = tnpu_bo_find_locked(proc, (int)handle, NULL);
	if (!bo) {
		ret = -ENOENT;
		goto out;
	}

	if (map_size > bo->size) {
		ret = -EINVAL;
		goto out;
	}

	pfn = tnpu_bo_phys_addr(bo->dma) >> PAGE_SHIFT;
	prot = pgprot_val(vma->vm_page_prot);
	prot &= ~_CACHE_MASK;
	prot |= _page_cachable_default;
	vma->vm_page_prot = __pgprot(prot);
	vma->vm_flags |= VM_DONTEXPAND | VM_DONTDUMP | VM_IO | VM_PFNMAP;

	ret = remap_pfn_range(vma, vma->vm_start,
			pfn, map_size,
			vma->vm_page_prot);

out:
	mutex_unlock(&bo_manage.mutex_bo);
	return ret;
}

int ioctl_tnpu_bo_append(unsigned long arg)
{
	int ret;
	tnpu_ioctl_bo_t dat;
	size_t need_size;
	pid_t pid;
	bool volatile_bo;
	bool proc_created = false;
	struct tnpu_bo_proc *proc = NULL;
	struct tnpu_bo_node *bo;

	ret = copy_from_user(&dat, (tnpu_ioctl_bo_t __user *)arg, sizeof(dat));
	if (ret) {
		PRINT_TNPU_ERROR("Failed to copy data from user\n");
		return -EFAULT;
	}

	if (dat.size == 0) {
		PRINT_TNPU_ERROR("Alloc size = 0 !\n");
		PRINT_TNPU_ERROR("Please update libaie.so first.\n");
		return -EFAULT;
	}
	if (dat.size > 0xc000000) {
		PRINT_TNPU_ERROR("Alloc 0x%x, too large!\n", dat.size);
		PRINT_TNPU_ERROR("Please update libaie.so first.\n");
		return -EFAULT;
	}
	need_size = round_up(dat.size, PAGE_SIZE);

	pid = task_tgid_nr(current);
	volatile_bo = (dat.flags & TNPU_BO_FLAG_VOLATILE) != 0;

	mutex_lock(&bo_manage.mutex_bo);
	ret = tnpu_bo_proc_get_locked(pid, &proc, &proc_created);
	if (ret) {
		mutex_unlock(&bo_manage.mutex_bo);
		return ret;
	}

	bo = kzalloc(sizeof(*bo), GFP_KERNEL);
	if (!bo) {
		if (proc_created && proc->bo_count == 0)
			tnpu_bo_proc_drop_locked(proc);
		mutex_unlock(&bo_manage.mutex_bo);
		PRINT_TNPU_ERROR("bo alloc failed\n");
		return -ENOMEM;
	}
	INIT_LIST_HEAD(&bo->node);

	bo->kva = tnpu_cma_alloc(need_size, &bo->dma);
	bo->size = need_size;
	if (!bo->kva) {
		kfree(bo);
		if (proc_created && proc->bo_count == 0)
			tnpu_bo_proc_drop_locked(proc);
		if (bo_manage.pool != NULL) {
			PRINT_TNPU_ERROR("Failed to alloc mem from pool, need=0x%x\n",
						need_size);
		} else if (bo_manage.ext_mem_size != 0) {
			PRINT_TNPU_ERROR("Failed to alloc mem, to create a pool with 0x%x\n",
							bo_manage.ext_mem_size);
		} else {
			PRINT_TNPU_ERROR("Failed to alloc mem from CMA, need=0x%x\n", need_size);
		}
		mutex_unlock(&bo_manage.mutex_bo);
		return -ENOMEM;
	}

	ret = tnpu_bo_link_locked(proc, bo, volatile_bo);
	if (ret) {
		tnpu_bo_free_node(bo);
		if (proc_created && proc->bo_count == 0)
			tnpu_bo_proc_drop_locked(proc);
		mutex_unlock(&bo_manage.mutex_bo);
		PRINT_TNPU_ERROR("Failed to allocate IDR\n");
		return -EFAULT;
	}

	dat.handle = bo->handle;
	dat.size = bo->size;
	dat.paddr = bo->dma;
	ret = copy_to_user((tnpu_ioctl_bo_t __user *)arg, &dat,
			offsetof(tnpu_ioctl_bo_t, flags));
	if (ret) {
		PRINT_TNPU_ERROR("DMA copy to user failed\n");
		tnpu_bo_remove_locked(proc, bo, volatile_bo);
		if (proc_created && proc->bo_count == 0)
			tnpu_bo_proc_drop_locked(proc);
		mutex_unlock(&bo_manage.mutex_bo);
		return -EFAULT;
	}

	PRINT_TNPU_DEBUG("CMA alloc: pid[%d] vaddr[%px], dma[0x%x], size[%d]\n",
			pid, bo->kva, bo->dma, need_size);
	mutex_unlock(&bo_manage.mutex_bo);

	return 0;
}

int tnpu_bo_sync_pid(pid_t pid)
{
	struct tnpu_bo_proc *proc;
	struct tnpu_bo_node *bo;
	int ret = 0;

	mutex_lock(&bo_manage.mutex_bo);
	proc = tnpu_bo_proc_find_locked(pid);
	if (!proc || list_empty(&proc->list_volatile))
		goto out;

	if (proc->volatile_size >= TNPU_VOLATILE_SYNC_LIMIT) {
		ret = -E2BIG;
		goto out;
	}

	list_for_each_entry(bo, &proc->list_volatile, node) {
		dma_cache_sync(bo_manage.dev, bo->kva, bo->size,
				DMA_BIDIRECTIONAL);
	}

out:
	mutex_unlock(&bo_manage.mutex_bo);
	return ret;
}


int ioctl_tnpu_bo_destroy(unsigned long arg)
{
	int ret, id;
	bool volatile_bo;
	struct tnpu_bo_proc *proc;
	struct tnpu_bo_node *bo;

	ret = copy_from_user(&id, (const int __user *)arg, sizeof(id));
	if (ret) {
		PRINT_TNPU_ERROR("Failed to copy data from user\n");
		return -EFAULT;
	}

	if (id <= 0)
		return -EINVAL;

	mutex_lock(&bo_manage.mutex_bo);
	proc = tnpu_bo_proc_find_locked(task_tgid_nr(current));
	if (!proc) {
		ret = -ENOENT;
		goto out;
	}

	bo = tnpu_bo_find_locked(proc, id, &volatile_bo);
	if (!bo) {
		ret = -ENOENT;
		goto out;
	}

	tnpu_bo_remove_locked(proc, bo, volatile_bo);
	ret = 0;

out:
	mutex_unlock(&bo_manage.mutex_bo);
	if (!ret)
		tnpu_bo_pool_cleanup();
	return ret;
}

unsigned int tnpu_pool_quota(void)
{
	unsigned int size;

	mutex_lock(&bo_manage.mutex_bo);
	size = bo_manage.ext_mem_size;
	mutex_unlock(&bo_manage.mutex_bo);

	return size;
}

int ioctl_tnpu_pool_quota(unsigned long arg)
{
	unsigned int size = tnpu_pool_quota();

	if (copy_to_user((void __user *)arg, &size, sizeof(size)))
		return -EFAULT;
	return 0;
}

int ioctl_tnpu_pool_create(unsigned long arg)
{
	int ret;
	tnpu_ioctl_bo_t dat;

	memset(&dat, 0, sizeof(dat));
	/* Pool creation predates BO flags; keep the old 12-byte request ABI. */
	ret = copy_from_user(&dat, (tnpu_ioctl_bo_t __user *)arg,
			offsetof(tnpu_ioctl_bo_t, flags));
	if (ret) {
		PRINT_TNPU_ERROR("Failed to copy data from user\n");
		return -EFAULT;
	}

	if (dat.paddr)
		dat.size = tnpu_pool_quota();

	return tnpu_bo_pool_add(dat.paddr, dat.size);
}


void tnpu_show_allocations(void)
{
	int id;
	struct tnpu_bo_proc *proc;
	struct tnpu_bo_node *bo;
	unsigned total_alloc = 0;
	unsigned total_volatile = 0;
	unsigned total_normal = 0;
	unsigned chunk_count = 0;

	PRINT_TNPU_INFO("TNPU Memory Allocation:\n");

	mutex_lock(&bo_manage.mutex_bo);
	idr_for_each_entry(&bo_manage.proc_idr, proc, id) {
		if (!proc->bo_count)
			continue;
		if (!chunk_count)
			PRINT_TNPU_INFO("%-8s %-8s %-10s %-10s %-12s\n",
					"PID", "HNDL", "TYPE", "SIZE", "KVA");
		list_for_each_entry(bo, &proc->list_volatile, node) {
			PRINT_TNPU_INFO("%-8d %-8d %-10s %-10u %px\n",
					proc->pid, bo->handle, "volatile",
					bo->size, bo->kva);
			total_alloc += bo->size;
			total_volatile += bo->size;
			chunk_count++;
		}
		list_for_each_entry(bo, &proc->list_normal, node) {
			PRINT_TNPU_INFO("%-8d %-8d %-10s %-10u %px\n",
					proc->pid, bo->handle, "normal",
					bo->size, bo->kva);
			total_alloc += bo->size;
			total_normal += bo->size;
			chunk_count++;
		}
	}
	if (!chunk_count)
		PRINT_TNPU_INFO("  (No allocations)\n");
	else
		PRINT_TNPU_INFO("Total: %u allocations, %u bytes (volatile=%u, normal=%u)\n",
				chunk_count, total_alloc, total_volatile, total_normal);
	mutex_unlock(&bo_manage.mutex_bo);
}
