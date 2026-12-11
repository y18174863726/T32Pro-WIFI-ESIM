#include "fast_imp_core.h"

/* #define FAST_IMP_CORE_MEM_DEBUG */

#define CONTINUOUS_BLOCK_SIZE (1 << 8)
#define ALIGN_ADDR(base) (((base)+((CONTINUOUS_BLOCK_SIZE)-1))&~((CONTINUOUS_BLOCK_SIZE)-1))
#define ALIGN_SIZE(size) (((size)+((CONTINUOUS_BLOCK_SIZE)-1))&~((CONTINUOUS_BLOCK_SIZE)-1))

static ContinuousBlockInfo *head = NULL;

int32_t IMP_Alloc_Init(void)
{
	int32_t ret = 0;

	/* TODO Malloc */
	if (head == NULL) {
		head = (ContinuousBlockInfo *)vmalloc(sizeof(ContinuousBlockInfo));
		if (head == NULL) {
			printk("%s malloc info error\n", __func__);
			return -1;
		}
	}
	head->prev = head;
	head->next = head;
	head->addr = rmem_base;
	head->size = rmem_size;
	head->used = 0;
	head->reuse = MEM_LEVEL_IDLE;
	snprintf(head->blockName, sizeof(char) * 64, "free");

	return ret;
}

void IMP_Alloc_Debug(ContinuousBlockInfo *info)
{
	ContinuousBlockInfo *info_tmp = info;
	unsigned long long used_size = 0;
	unsigned long long free_size = 0;

	printk("\n================ continuous dump info ============\n");

	while(1) {
		printk("\nname = [%s] ", info_tmp->blockName);
		printk("begin addr = 0x%08x ", info_tmp->addr);
		printk("size = %d ", info_tmp->size);
		printk("used = %d", info_tmp->used);

		if(info_tmp->used == 1) {
			used_size += info_tmp->size;
		} else {
			free_size += info_tmp->size;
		}

		info_tmp = info_tmp->next;
		if(info_tmp == info)
			break;
	}

	printk("\nMem Total Size: %lld\n", (used_size + free_size));
	printk("Mem Used  Size: %lld\n", used_size);
	printk("Mem Free  Size: %lld\n", free_size);
	if ((free_size + used_size) != 0) {
		printk("Mem Usage Rate: %lld%%\n", (used_size*100)/(free_size + used_size));
	} else {
		printk("Mem Usage Rate: %d%%\n", 100);
	}
	printk("\n=============== continuous dump info End ============\n");

}

/*
 * IMP_Alloc_Debug() 的 buf 版本：内容与它一致，但写进调用方给的缓冲区而不是
 * printk，供 /proc/fast 的 read 使用。imp 层不认识 proc_fs，与
 * IMP_FrameThread_DumpStat() 同一个约定：返回已写入字节数，缓冲区不够就截断。
 *
 * 链表只在 IMP_Alloc_direct() 里增删，而分配都发生在快起初始化阶段；proc 读
 * 时链表已稳定，因此不加锁。
 */
/*
 * name 列的显示宽度。blockName 有 64 字节，按全宽排会把行撑到 100 列以上，
 * 而实际用到的名字（ispbuf-N / chn-N-enc / free 之类）都在 20 字符以内。
 * 超长的名字由 %-*s 原样撑开该行，只是后面几列跟着右移，不会截断也不会越界。
 */
#define ALLOC_NAME_W	20

int IMP_Alloc_DumpStat(char *buf, int size)
{
	ContinuousBlockInfo *info_tmp = head;
	unsigned long long used_size = 0;
	unsigned long long free_size = 0;
	unsigned long long total_size = 0;
	int len = 0;

	if (buf == NULL || size <= 0)
		return 0;

	if (head == NULL) {
		return snprintf(buf, size, "continuous mem: not initialized\n");
	}

	len += snprintf(buf + len, size - len, "continuous mem:\n");
	if (len >= size)
		return size - 1;

	len += snprintf(buf + len, size - len, "  %-4s %-*s %10s %12s %8s\n",
			"used", ALLOC_NAME_W, "name", "addr", "size", "size_kb");
	if (len >= size)
		return size - 1;

	while (1) {
		/*
		 * used 放到首列并打成 y/n：这一列是看这张表时最先要判断的东西，
		 * 排在行尾还得横跨整行去找；1/0 也不如 y/n 一眼能认。
		 */
		len += snprintf(buf + len, size - len,
				"  %-4s %-*s 0x%08x %12d %8d\n",
				info_tmp->used == 1 ? "y" : "n",
				ALLOC_NAME_W, info_tmp->blockName,
				info_tmp->addr, info_tmp->size,
				info_tmp->size / 1024);
		if (len >= size)
			return size - 1;

		if (info_tmp->used == 1) {
			used_size += info_tmp->size;
		} else {
			free_size += info_tmp->size;
		}

		info_tmp = info_tmp->next;
		if (info_tmp == head)
			break;
	}

	total_size = used_size + free_size;

	/* 汇总与上面的表格分开，逐项一行，长度对不齐也不会看串 */
	len += snprintf(buf + len, size - len,
			"  %-*s %10llu KB\n", ALLOC_NAME_W + 5, "total",
			total_size / 1024);
	if (len >= size)
		return size - 1;

	len += snprintf(buf + len, size - len,
			"  %-*s %10llu KB (%llu%%)\n", ALLOC_NAME_W + 5, "used",
			used_size / 1024,
			total_size ? (used_size * 100) / total_size : 0);
	if (len >= size)
		return size - 1;

	len += snprintf(buf + len, size - len,
			"  %-*s %10llu KB\n", ALLOC_NAME_W + 5, "free",
			free_size / 1024);
	if (len >= size)
		return size - 1;

	return len;
}

/*
 * 释放整条内存块链表。链表节点是 vmalloc 出来的，rmem 本身是启动时保留的物理
 * 内存，不需要也不能还给内核，这里只释放这套记账结构，释放后回到
 * IMP_Alloc_Init() 之前的状态。
 *
 * 可重复调用。释放后 IMP_Alloc_direct() 会因 head 为空直接失败，
 * IMP_Alloc_DumpStat() 打 not initialized。
 */
void IMP_Alloc_Exit(void)
{
	ContinuousBlockInfo *info;
	ContinuousBlockInfo *next;

	if (head == NULL)
		return;

	/* 循环链表，先把 head 之外的节点走完，最后释放 head */
	info = head->next;
	while (info != head) {
		next = info->next;
		vfree(info);
		info = next;
	}

	vfree(head);
	head = NULL;
}

int32_t IMP_Alloc_direct(char *name, uint32_t *size, IMPAllocDirection direct)
{
	ContinuousBlockInfo *t_info = NULL;
	IMPMemoryReuseLevel reuse = MEM_LEVEL_FREE_USE;

	/* IMP_Alloc_Exit() 之后 head 为空，此时再申请属于调用顺序错误 */
	if (head == NULL) {
		printk(KERN_ERR "%s: not initialized\n", __func__);
		return 0;
	}

	if(direct == ALLOC_DIRECTION_UP) {
		t_info = head->prev;
	} else {
		t_info = head;
	}

	*size = ALIGN_SIZE(*size);

	while(1) {
		ContinuousBlockInfo *request_info;

		if((t_info->used == 0) && (*size <= t_info->size)) {
			if(*size == t_info->size) {
				t_info->used = 1;
				t_info->reuse = reuse;
				snprintf(t_info->blockName, sizeof(char) * 64, "%s", name);
#ifdef FAST_IMP_CORE_MEM_DEBUG
				IMP_Alloc_Debug(head);
#endif /* FAST_IMP_CORE_MEM_DEBUG */
				return t_info->addr;
			}

			/* TODO Malloc */
			request_info = (ContinuousBlockInfo *)vmalloc(sizeof(ContinuousBlockInfo));
			if(request_info == NULL) {
				printk(KERN_ERR "%s malloc info error\n", __func__);
				return 0;
			}

			memset(request_info, 0x00, sizeof(ContinuousBlockInfo));
			if(direct == ALLOC_DIRECTION_DOWN){
				request_info->prev = t_info;
				request_info->next = t_info->next;
				request_info->addr = t_info->addr + *size;
				request_info->size = t_info->size - *size;
				request_info->used = 0;
				request_info->reuse = MEM_LEVEL_IDLE;
				snprintf(request_info->blockName, sizeof(char) * 64, "%s", "free");

				t_info->next->prev = request_info;
				t_info->next = request_info;
				t_info->size = *size;
				t_info->used = 1;
				t_info->reuse = reuse;
				snprintf(t_info->blockName, sizeof(char) * 64, "%s", name);

#ifdef FAST_IMP_CORE_MEM_DEBUG
				IMP_Alloc_Debug(head);
#endif /* FAST_IMP_CORE_MEM_DEBUG */

				return t_info->addr;
			}else{//ALLOC_DIRECTION_UP
				request_info->prev = t_info;
				request_info->next = t_info->next;
				request_info->addr = t_info->addr + t_info->size - *size;

				request_info->size = *size;
				request_info->used = 1;
				request_info->reuse = reuse;
				snprintf(request_info->blockName, sizeof(char) * 64, "%s", name);

				t_info->next->prev = request_info;
				t_info->next = request_info;
				t_info->size = t_info->size - *size;;
				t_info->used = 0;
				t_info->reuse = MEM_LEVEL_IDLE;
				snprintf(t_info->blockName, sizeof(char) * 64, "%s", "free");

#ifdef FAST_IMP_CORE_MEM_DEBUG
				IMP_Alloc_Debug(head);
#endif /* FAST_IMP_CORE_MEM_DEBUG */

				return request_info->addr;

			}
		}

		if(direct == ALLOC_DIRECTION_UP) {
			t_info = t_info->prev;
			if(t_info == head->prev)
				break;
		} else {
			t_info = t_info->next;
			if(t_info == head)
				break;
		}
	}

	IMP_Alloc_Debug(head);
	printk(KERN_ERR"space isn't enough, t_info:used=%d,addr=0x%x,size=%d\n", t_info->used, t_info->addr, t_info->size);

	return 0;
}
