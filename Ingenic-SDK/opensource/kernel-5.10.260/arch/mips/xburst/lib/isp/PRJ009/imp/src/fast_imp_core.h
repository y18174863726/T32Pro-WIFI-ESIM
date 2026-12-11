#ifndef __FAST_IMP_CORE_H__
#define __FAST_IMP_CORE_H__

#include <linux/types.h>
#include <linux/kernel.h>
#include <linux/printk.h>
#include <linux/vmalloc.h>

typedef int int32_t;
typedef unsigned int uint32_t;

extern unsigned long rmem_base; /* rmem memory base address */
extern unsigned long rmem_size; /* rmem memory size */

/**
 * IMP申请内存方向定义.
 */
typedef enum {
	ALLOC_DIRECTION_DOWN,//从前往后申请
	ALLOC_DIRECTION_UP,//从后向前申请
} IMPAllocDirection;

/**
 * 内存使用等级枚举
 * 用于标识内存区域的使用限制程度
 */
typedef enum {
	MEM_LEVEL_UNUSABLE = 0,// 0: 不可使用（如已损坏、预留区域）
	MEM_LEVEL_USE_WITH_CAUTION, // 1: 慎用（如内存碎片化严重、访问速度慢）
	MEM_LEVEL_FREE_USE,        // 2: 随意使用（正常可用内存）
	MEM_LEVEL_IDLE             // 3: 空闲（未分配的空闲内存，优先使用）
} IMPMemoryReuseLevel;

typedef struct ContinuousBlockInfo ContinuousBlockInfo;
struct ContinuousBlockInfo {
	ContinuousBlockInfo *prev; /* prev */
	ContinuousBlockInfo *next; /* next */
	char blockName[64];
	uint32_t addr;
	int size;
	int used;
	IMPMemoryReuseLevel reuse;
};

int32_t IMP_Alloc_Init(void);
int32_t IMP_Alloc_direct(char *name, uint32_t *size, IMPAllocDirection direct);
void IMP_Alloc_Debug(ContinuousBlockInfo *info);

/**
 * 把内存块链表与汇总写入 buf，内容与 IMP_Alloc_Debug() 相同。
 *
 * @param[out] buf  调用方提供的缓冲区
 * @param[in]  size buf 的字节数
 *
 * @retval >=0 已写入字节数（不含结尾 '\0'）；缓冲区不够时截断并返回 size - 1
 */
int IMP_Alloc_DumpStat(char *buf, int size);

/**
 * 释放内存块链表（vmalloc 出来的记账节点），回到 IMP_Alloc_Init() 之前的状态。
 * rmem 是启动保留的物理内存，不在释放范围内。可重复调用。
 */
void IMP_Alloc_Exit(void);

#endif /* __FAST_IMP_CORE_H__ */
