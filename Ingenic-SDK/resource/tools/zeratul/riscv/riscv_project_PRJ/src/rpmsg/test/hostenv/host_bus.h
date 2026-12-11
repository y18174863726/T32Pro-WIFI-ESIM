/* 主机测试的胶水：两个 rpmsg_lite_instance 共一段 mmap 内存，
 * 门铃是一个变量 + 直接调对面 ISR。协议部分跑的是库里那份真代码。 */
#ifndef HOST_BUS_H_
#define HOST_BUS_H_

#include <stdint.h>

#define HOST_SIDE_MASTER 0 /* 大核 Linux */
#define HOST_SIDE_REMOTE 1 /* 小核 RISC-V */
#define HOST_BUS_MAX_ISR 4

/* 侧标记：库回调分辨不出是谁在说话，调库 API 前先 enter。 */
void host_bus_enter(int side);
void host_bus_leave(void);
int host_bus_side(void);

/* 一侧 init 成功之后登记。对面发 kick 时先看这张表，没登记 = 那脚丢了。 */
void host_bus_attach(int side);

/* 门铃模型：[0] FROM_HOST 大核写/小核清，[1] TO_HOST 反之。
 * 高 4 位 vqid+1，低 4 位老协议；poke_legacy 预置低 4 位验「只清高 4 位」。 */
uint32_t host_bus_reg_from_host(void);
uint32_t host_bus_reg_to_host(void);
void host_bus_poke_legacy(uint32_t bits);

/* 事件账本：每次 kick 写进去的门铃字节（0x10 / 0x20）。 */
void host_bus_clear_events(void);
int host_bus_event_count(void);
uint32_t host_bus_event(int i);

/* 对面还没 init 就被踢的脚数 —— 「kick 早了会丢」这条就是这么验的。 */
int host_bus_dropped_count(void);

/* 环境层的账：走到过几次「本该永久阻塞」的等待（固件那边 RL_BLOCK 是
 * RT_WAITING_FOREVER，主机上必须有限，正常路径不该出现）。 */
uint32_t host_env_link_block_calls(void);

#endif /* HOST_BUS_H_ */
