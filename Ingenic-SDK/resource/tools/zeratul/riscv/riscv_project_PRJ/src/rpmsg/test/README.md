# rpmsg 主机回环测试

大核（Linux master）和小核（RISC-V remote）塞进**同一个进程**跑一遍
rpmsg-lite，验的是 `include/rpmsg/rpmsg_zrt.h` 那份跨核契约。不用上板、不用串口。

```
make -C src/rpmsg/test && ./src/rpmsg/test/loopback
```

79 条断言，末尾打 `== 79 项通过，0 项失败 ==`，退出码 0。

## 什么是真的、什么是假的

| | 板上 | 这里 |
| --- | --- | --- |
| rpmsg-lite 库 | 小核编进去 | **同一份库源码**（`rpmsg-lite/lib/`） |
| 配置 | `include/rpmsg/rpmsg_config.h` | **同一份**（buffer 条数/净荷/对齐都是上板那套） |
| vring 几何 | `include/rpmsg/rpmsg_platform.h` | **同一份** |
| 共享内存 | rmem 末尾向下 64K（日志环下方的 32K），开机为 0 | `mmap(MAP_32BIT)` 出来的 `0x8000`，清零 |
| 门铃 | CCU 寄存器 + 中断 | 一个变量 + 直接调对面 ISR（`hostenv/host_platform.c`） |
| 环境层 | RT-Thread 信号量 | 计数器 + 空锁（`hostenv/`，单线程） |

所以协议、布局、方向、门铃编码全是真的；只有"电线"和调度是假的。
唯一被替换掉的固件头是 `rpmsg_env_specific.h`（主机上没有 `rt_semaphore`），
它只定义队列/锁的数据结构，不含任何协议常量。

## 断言盖住的几条

* 布局：vring0/1 偏移、desc/avail/used 在每条 vring 里的偏移、buffer 池、
  vqid 分配；小核 `remote_init` **一个字节都不写**共享内存（跑前后整窗口 memcmp）。
* 握手：`master_init` 那一脚必丢；不补的话小核 `wait_for_link_up` 超时；
  补 **vq0**（门铃 0x10）链路才起来 —— 补 vq1 不行。
* 方向：`vqid n` = 看 vring n。大核发 → 0x20；小核发 → 0x10。
  vring1 的 used 环是大核自己的空闲队列（不是 avail），这点最容易反。
* 还 buffer 的时机：小核 rx 回调返回 `RL_HOLD`，buffer 押到
  `rpmsg_queue_recv()` 才还（used.idx 才涨），回踢那一脚也从这儿发。
* 上限：净荷 496 收下、497 返回 `RL_ERR_BUFF_SIZE`；每方向 2 条 buffer，
  没取走的消息攒到 2 条，第 3 条 `RL_ERR_NO_MEM`。
* 门铃寄存器：只清高 4 位，预置的低 4 位老协议心跳全程不动；
  环里没新东西时多踢一脚不产生消息（幂等）。

## 边界

这不是仿真器：没有并发、没有 cache、没有中断嵌套，**跑通不代表板上一定通**
（串口日志仍是最终判据）。它管的是"两边对同一段内存的理解一致不一致"——
这类错在板上只会表现成"收不到消息"，最难查。
