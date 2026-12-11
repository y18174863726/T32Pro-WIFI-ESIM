/* rpmsg-lite 平台层声明，实现见 src/rpmsg/rpmsg_platform_zrt.c；
 * 板级契约（共享内存、门铃寄存器位）在 rpmsg_zrt.h。 */
#ifndef RPMSG_PLATFORM_H_
#define RPMSG_PLATFORM_H_

#include <stdint.h>
#include "rpmsg_default_config.h"

/* Linux 侧要求 vring 4K 对齐，不能按上游默认的 0x80。 */
#ifndef VRING_ALIGN
#define VRING_ALIGN (0x1000U)
#endif

/* 一个 vring = desc + avail + used，各按 VRING_ALIGN 对齐；
 * RL_BUFFER_COUNT=2 时为 0x3000。 */
#ifndef VRING_SIZE
#define VRING_DESC_SIZE (((RL_BUFFER_COUNT * sizeof(struct vring_desc)) + VRING_ALIGN - 1UL) & ~(VRING_ALIGN - 1UL))
#define VRING_AVAIL_SIZE                                                                                            \
    (((sizeof(struct vring_avail) + (RL_BUFFER_COUNT * sizeof(uint16_t)) + sizeof(uint16_t)) + VRING_ALIGN - 1UL) & \
     ~(VRING_ALIGN - 1UL))
#define VRING_USED_SIZE                                                                                     \
    (((sizeof(struct vring_used) + (RL_BUFFER_COUNT * sizeof(struct vring_used_elem)) + sizeof(uint16_t)) + \
      VRING_ALIGN - 1UL) &                                                                                  \
     ~(VRING_ALIGN - 1UL))
#define VRING_SIZE (VRING_DESC_SIZE + VRING_AVAIL_SIZE + VRING_USED_SIZE)
#endif

/* 一个 link 的两个 vring（收发各一）合起来的开销，后面接 buffer 池。 */
#define RL_VRING_OVERHEAD (2UL * VRING_SIZE)

/* 中断向量个数。向量号就是 vq id = (queue_id & 1) | (link_id << 1)，
 * 我们只有 link 0，所以 0/1 两个就够。 */
#define RL_PLATFORM_MAX_ISR_COUNT (2U)

/* 这三条逐字抄上游 —— 库的 rpmsg_lite.c 用它们把 link_id/queue_id 拼成
 * 交给 platform_init_interrupt()/env_isr() 的那个向量号。 */
#define RL_GET_VQ_ID(link_id, queue_id) (((queue_id)&0x1U) | (((link_id) << 1U) & 0xFFFFFFFEU))
#define RL_GET_LINK_ID(id)              (((id)&0xFFFFFFFEU) >> 1U)
#define RL_GET_Q_ID(id)                 ((id)&0x1U)

/* 只有一个 link，编号 0。 */
#define RL_PLATFORM_HIGHEST_LINK_ID (0U)

/* 中断相关。vector_id 就是上面那个 vq id。 */
int32_t platform_init_interrupt(uint32_t vector_id, void *isr_data);
int32_t platform_deinit_interrupt(uint32_t vector_id);
int32_t platform_interrupt_enable(uint32_t vector_id);
int32_t platform_interrupt_disable(uint32_t vector_id);
int32_t platform_in_isr(void);
void platform_notify(uint32_t vector_id);

/* 忙等延时。 */
void platform_time_delay(uint32_t num_msec);

/* 内存 / cache。小核这边都是空实现或直通，理由见各自的 .c。 */
void platform_map_mem_region(uint32_t vrt_addr, uint32_t phy_addr, uint32_t size, uint32_t flags);
void platform_cache_all_flush_invalidate(void);
void platform_cache_disable(void);
void platform_cache_invalidate(void *data, uint32_t len);
void platform_cache_flush(void *data, uint32_t len);
uintptr_t platform_vatopa(void *addr);
void *platform_patova(uintptr_t addr);

/* 环境初始化 / 反初始化。 */
int32_t platform_init(void);
int32_t platform_deinit(void);

#endif /* RPMSG_PLATFORM_H_ */
