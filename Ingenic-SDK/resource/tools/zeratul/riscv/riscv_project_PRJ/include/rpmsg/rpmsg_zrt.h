/* 大核/小核 rpmsg 板级契约：共享内存、vring 布局和 CCU 门铃位。 */
#ifndef RPMSG_ZRT_H_
#define RPMSG_ZRT_H_

#include <stdint.h>

/* ---- 共享内存 ---------------------------------------------------------- */

/* rmem 末尾往下：最后 32K 是日志环，其下 32K 是 rpmsg 窗口。 */
#define RPMSG_SHMEM_SIZE 0x00008000UL

/* 由 tag 的 rmem 起止算出，64M/128M DDR 各自不同；rmem 未知时返回 0。 */
uint32_t rpmsg_shmem_base(void);

/*
 *   +0x0000  vring0  0x3000   小核**发**、大核收
 *   +0x3000  vring1  0x3000   小核**收**、大核发
 *   +0x6000  buffer 池 0x800  4 条 × 512 字节（每个方向 2 条）
 * 小核为 remote：idx 0 发送，idx 1 接收。
 */
#define RPMSG_VRING0_OFFSET 0x0000UL /* 小核 tvq（发） */
#define RPMSG_VRING1_OFFSET 0x3000UL /* 小核 rvq（收） */
#define RPMSG_BUFFER_OFFSET 0x6000UL
#define RPMSG_BUFFER_SIZE   512UL /* = RL_BUFFER_PAYLOAD_SIZE(496) + rpmsg 头(16) */
#define RPMSG_BUFFER_COUNT  2UL   /* 每个方向 */

/* ---- 门铃 -------------------------------------------------------------- */

/*
 * CCU_FROM_HOST/CCU_TO_HOST：
 *   [3:0]  旧协议不动。FROM_HOST 的 bit0 是「大核要小核停机/握手」，
 *          TO_HOST 的 bit0 是小核心跳 DONE。
 *   [7:4]  rpmsg vqid + 1，0 表示无 kick。
 */
#define RPMSG_DOORBELL_FROM_HOST 0x00000008UL /* 偏移，乘 4 是字节地址 */
#define RPMSG_DOORBELL_TO_HOST   0x0000000CUL
#define RPMSG_DOORBELL_VQID_SHIFT 4
#define RPMSG_DOORBELL_VQID_MASK  0x000000F0UL
#define RPMSG_DOORBELL_LEGACY_MASK 0x0000000FUL

/* 大核写 FROM_HOST[7:4] 后，经 ccu_mailbox_isr() 进入 rpmsg 派发。 */

/* ---- 小核这边的接口 ---------------------------------------------------- */

/* 启动 remote 端点和接收线程；需在 RT-Thread 调度器启动后调用。 */
int zrt_rpmsg_start(void);

/* 门铃中断入口；内部负责 RT-Thread 中断上下文标记。 */
void zrt_rpmsg_doorbell_isr(uint32_t from_host);

#endif /* RPMSG_ZRT_H_ */
