/* rpmsg 主机回环测试：两个角色跑在一个进程里，验 rpmsg_zrt.h 里那份契约
 * （内存布局、只读环、握手补 kick、vqid 编码、双向收发、门铃低 4 位）。
 *
 * 跑：make -C src/rpmsg/test && ./src/rpmsg/test/loopback
 */
#define _GNU_SOURCE

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

#include "rpmsg_lite.h"
#include "rpmsg_queue.h"
#include "host_bus.h"

/* 布局期望值。跟 include/rpmsg/rpmsg_zrt.h 一致 —— 那边的基址由 rmem 算出，
 * 这里共享内存是 mmap 出来的，所以只能比偏移。 */
#define OFF_VRING0      0x0000UL
#define OFF_VRING1      0x3000UL
#define OFF_POOL        0x6000UL
#define OFF_AVAIL       0x0020UL /* desc[2] * 16 */
#define OFF_USED        0x1000UL
#define SHMEM_SIZE      0x8000UL
#define BUF_SIZE        512UL
#define BUF_PAYLOAD_MAX 496UL
#define EPT_ADDR        0x400U

static int g_pass;
static int g_fail;

#define CHECK(cond, ...)                                        \
    do                                                          \
    {                                                           \
        if (cond)                                               \
        {                                                       \
            g_pass++;                                           \
            printf("  \033[32mok\033[0m   ");                   \
        }                                                       \
        else                                                    \
        {                                                       \
            g_fail++;                                           \
            printf("  \033[31mFAIL\033[0m (%s:%d) ", __FILE__, __LINE__); \
        }                                                       \
        printf(__VA_ARGS__);                                    \
        printf("\n");                                           \
    } while (0)

static void *g_shm;
static uint8_t g_shm_snapshot[SHMEM_SIZE];

static struct rpmsg_lite_instance g_master;
static struct rpmsg_lite_instance g_remote;
static struct rpmsg_lite_ept_static_context g_master_ept_ctxt;
static struct rpmsg_lite_ept_static_context g_remote_ept_ctxt;
static uint8_t g_master_q_store[RL_ENV_QUEUE_STATIC_STORAGE_SIZE];
static uint8_t g_remote_q_store[RL_ENV_QUEUE_STATIC_STORAGE_SIZE];
static rpmsg_static_queue_ctxt g_master_q_ctxt;
static rpmsg_static_queue_ctxt g_remote_q_ctxt;

#define ENTER(side) host_bus_enter(side)
#define LEAVE()     host_bus_leave()

/* 共享内存里的地址换算成偏移（描述符里存的是 32 位物理地址）。 */
static uintptr_t off(const void *p)
{
    return (uintptr_t)((uint32_t)(uintptr_t)p - (uint32_t)(uintptr_t)g_shm);
}

static uintptr_t doff(uint64_t addr)
{
    return (uintptr_t)((uint32_t)addr - (uint32_t)(uintptr_t)g_shm);
}

int main(void)
{
    struct rpmsg_lite_instance *m;
    struct rpmsg_lite_instance *r;
    rpmsg_queue_handle mq;
    rpmsg_queue_handle rq;
    struct rpmsg_lite_endpoint *me;
    struct rpmsg_lite_endpoint *re;
    char buf[600];
    uint32_t src = 0;
    uint32_t len = 0;
    int32_t st;
    uint8_t big[BUF_PAYLOAD_MAX + 1];

    printf("== rpmsg 主机回环测试（跑的是固件那份配置：%u 字节 buffer / %u 条 / 净荷 %u）==\n",
           (unsigned)BUF_SIZE, (unsigned)RL_BUFFER_COUNT, (unsigned)BUF_PAYLOAD_MAX);

    /* MAP_32BIT：描述符里是 uint32 物理地址，主机上必须让共享内存落在 4G 以内，
     * 否则 env_map_vatopa() 一截断就对不上了 —— 那正是板上"地址必须 32 位"这条。 */
    g_shm = mmap(NULL, SHMEM_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_32BIT, -1, 0);
    if ((g_shm == MAP_FAILED) || ((uintptr_t)g_shm > 0xFFFFFFFFUL))
    {
        printf("mmap 拿不到 4G 以内的共享内存，测不了\n");
        return 2;
    }
    memset(g_shm, 0, SHMEM_SIZE);
    printf("共享内存 %p（模拟 rmem 末尾向下 64K）\n\n", g_shm);

    /* 开机时低 4 位的老协议心跳（停机交接那套）。全程它都不该被碰掉。 */
    host_bus_poke_legacy(0x1U);

    /* ---------------- 0. 编出来的配置就是契约里那套 ---------------- */
    printf("[0] 固件那份 rpmsg_config.h 编出来的常量\n");
    CHECK(BUF_SIZE == RL_BUFFER_PAYLOAD_SIZE + 16U, "512 = 净荷 %u + 16 字节 rpmsg 头（Linux RPMSG_BUF_SIZE）", (unsigned)RL_BUFFER_PAYLOAD_SIZE);
    CHECK(BUF_PAYLOAD_MAX == RL_BUFFER_PAYLOAD_SIZE, "净荷上限 %u", (unsigned)RL_BUFFER_PAYLOAD_SIZE);
    CHECK(RL_BUFFER_COUNT == 2U, "每方向 %u 条 buffer", (unsigned)RL_BUFFER_COUNT);
    CHECK(VRING_ALIGN == 0x1000U, "vring 对齐 0x%lx（Linux 要求 4K）", (unsigned long)VRING_ALIGN);
    CHECK(VRING_SIZE == 0x3000U, "一条 vring 占 0x%lx", (unsigned long)VRING_SIZE);

    /* ---------------- 1. 大核 master_init ---------------- */
    printf("\n[1] 大核 master_init —— 建 vring、填 buffer、踢第一脚\n");

    ENTER(HOST_SIDE_MASTER);
    m = rpmsg_lite_master_init(g_shm, SHMEM_SIZE, 0, RL_NO_FLAGS, &g_master);
    LEAVE();
    CHECK(m != NULL, "master_init 返回非空");
    if (m == NULL)
    {
        return 1;
    }
    host_bus_attach(HOST_SIDE_MASTER);

    CHECK(off(m->rvq->vq_ring_mem) == OFF_VRING0, "大核 rvq 在 +0x%lx（vring0）", (unsigned long)off(m->rvq->vq_ring_mem));
    CHECK(off(m->tvq->vq_ring_mem) == OFF_VRING1, "大核 tvq 在 +0x%lx（vring1）", (unsigned long)off(m->tvq->vq_ring_mem));
    CHECK(off(m->rvq->vq_ring.desc) == OFF_VRING0 + 0, "rvq.desc @ +0x%lx", (unsigned long)off(m->rvq->vq_ring.desc));
    CHECK(off(m->rvq->vq_ring.avail) == OFF_VRING0 + OFF_AVAIL, "rvq.avail @ +0x%lx", (unsigned long)off(m->rvq->vq_ring.avail));
    CHECK(off(m->rvq->vq_ring.used) == OFF_VRING0 + OFF_USED, "rvq.used @ +0x%lx", (unsigned long)off(m->rvq->vq_ring.used));
    CHECK(off(m->tvq->vq_ring.used) == OFF_VRING1 + OFF_USED, "tvq.used @ +0x%lx", (unsigned long)off(m->tvq->vq_ring.used));
    CHECK(off(m->sh_mem_base) == OFF_POOL, "buffer 池 @ +0x%lx（= 2 * VRING_SIZE）", (unsigned long)off(m->sh_mem_base));
    CHECK(m->rvq->vq_nentries == RL_BUFFER_COUNT, "每条 vring %u 个描述符（契约）", (unsigned)m->rvq->vq_nentries);
    CHECK(m->rvq->vq_queue_index == 0, "rvq 的 vqid = %u", (unsigned)m->rvq->vq_queue_index);
    CHECK(m->tvq->vq_queue_index == 1, "tvq 的 vqid = %u", (unsigned)m->tvq->vq_queue_index);
    CHECK(m->link_state == 1U, "大核一侧 link_state 直接置 1");

    /* vring0 的 avail = 大核放进去的空 buffer（小核发消息时来取） */
    CHECK(m->rvq->vq_ring.avail->idx == 2U, "vring0.avail.idx = %u", (unsigned)m->rvq->vq_ring.avail->idx);
    CHECK(doff(m->rvq->vq_ring.desc[0].addr) == OFF_POOL + 0 * BUF_SIZE, "vring0 desc[0] -> +0x%lx", (unsigned long)doff(m->rvq->vq_ring.desc[0].addr));
    CHECK(doff(m->rvq->vq_ring.desc[1].addr) == OFF_POOL + 1 * BUF_SIZE, "vring0 desc[1] -> +0x%lx", (unsigned long)doff(m->rvq->vq_ring.desc[1].addr));
    CHECK(m->rvq->vq_ring.desc[0].len == BUF_SIZE, "vring0 desc[0].len = %u", (unsigned)m->rvq->vq_ring.desc[0].len);

    /* vring1：大核的空闲队列在 **used** 环上（这点最容易搞反），avail 是空的，
     * 等大核真发消息时才出现目项。 */
    CHECK(m->tvq->vq_ring.used->idx == 2U, "vring1.used.idx = %u（大核自己的空闲队列）", (unsigned)m->tvq->vq_ring.used->idx);
    CHECK(m->tvq->vq_ring.avail->idx == 0U, "vring1.avail.idx = %u（还没发过东西）", (unsigned)m->tvq->vq_ring.avail->idx);
    CHECK(doff(m->tvq->vq_ring.desc[0].addr) == OFF_POOL + 2 * BUF_SIZE, "vring1 desc[0] -> +0x%lx", (unsigned long)doff(m->tvq->vq_ring.desc[0].addr));
    CHECK(doff(m->tvq->vq_ring.desc[1].addr) == OFF_POOL + 3 * BUF_SIZE, "vring1 desc[1] -> +0x%lx", (unsigned long)doff(m->tvq->vq_ring.desc[1].addr));
    /* 链尾标记是库里那个 32768，**不是** Linux vring 习惯的 0xFFFF ——
     * 大核自己建环时按哪个写都行（小核不跟 next 走），但要一致。 */
    CHECK((m->rvq->vq_ring.desc[0].next == 1U) && (m->rvq->vq_ring.desc[1].next == (uint16_t)VQ_RING_DESC_CHAIN_END),
          "desc 链由大核建（next = 1 / 链尾 0x%x）", (unsigned)VQ_RING_DESC_CHAIN_END);

    /* 第一脚：master_init 末尾 virtqueue_kick(rvq) —— 小核还没 init，必丢。 */
    CHECK(host_bus_dropped_count() == 1, "master_init 那一脚丢了（对面还没起来）");
    CHECK(host_bus_event_count() == 1 && host_bus_event(0) == 0x10U,
          "那一脚的门铃字节是 0x%02x（vq0 → 0x10）", (unsigned)host_bus_event(0));
    CHECK((host_bus_reg_from_host() & 0xF0U) == 0x10U, "CCU_FROM_HOST = 0x%02x（没人清，还挂着）", (unsigned)host_bus_reg_from_host());

    memcpy(g_shm_snapshot, g_shm, SHMEM_SIZE);
    host_bus_clear_events();

    /* ---------------- 2. 小核 remote_init ---------------- */
    printf("\n[2] 小核 remote_init —— 只读共享内存\n");

    ENTER(HOST_SIDE_REMOTE);
    r = rpmsg_lite_remote_init(g_shm, 0, RL_NO_FLAGS, &g_remote);
    LEAVE();
    CHECK(r != NULL, "remote_init 返回非空");
    if (r == NULL)
    {
        return 1;
    }
    host_bus_attach(HOST_SIDE_REMOTE);

    CHECK(memcmp(g_shm_snapshot, g_shm, SHMEM_SIZE) == 0, "整个 0x8000 窗口一个字节没被小核改动");
    CHECK(r->link_state == 0U, "小核 link_state 初始 = %u（等大核踢）", (unsigned)r->link_state);
    CHECK(r->tvq->vq_queue_index == 0, "小核 tvq 的 vqid = %u（= vring0）", (unsigned)r->tvq->vq_queue_index);
    CHECK(r->rvq->vq_queue_index == 1, "小核 rvq 的 vqid = %u（= vring1）", (unsigned)r->rvq->vq_queue_index);
    CHECK(strcmp(r->tvq->vq_name, "tx_vq") == 0, "小核 tvq 名字 = %s（源码里那句 swapped）", r->tvq->vq_name);
    CHECK(off(r->tvq->vq_ring_mem) == off(m->rvq->vq_ring_mem), "小核的 tvq 就是大核的 rvq（同一块内存）");
    CHECK(off(r->rvq->vq_ring_mem) == off(m->tvq->vq_ring_mem), "小核的 rvq 就是大核的 tvq（同一块内存）");

    /* ---------------- 3. 链路握手 ---------------- */
    printf("\n[3] 链路握手 —— 第一脚丢了，补一脚必须是 vq0\n");

    CHECK(rpmsg_lite_wait_for_link_up(r, 30) == 0U, "踢 vq0 之前，小核 wait_for_link_up 超时（那一脚真丢了）");
    CHECK(host_bus_dropped_count() == 0, "小核起来之后没有新的丢脚");

    ENTER(HOST_SIDE_MASTER);
    virtqueue_kick(m->rvq); /* 这就是大核该补的那一脚：vq0 */
    LEAVE();
    CHECK(r->link_state == 1U, "补一脚 vq0 → 小核 link_state = 1（vq0 的回调是 tx_callback，链路就是它置的）");
    CHECK(host_bus_event_count() == 1 && host_bus_event(0) == 0x10U, "补的这一脚 = 0x%02x", (unsigned)host_bus_event(0));
    CHECK((host_bus_reg_from_host() & 0xF0U) == 0U, "小核中断里清掉了自己那一侧的高 4 位");
    CHECK(rpmsg_lite_wait_for_link_up(r, 30) == 1U, "现在 wait_for_link_up 立刻返回 1");
    CHECK(rpmsg_lite_is_link_up(m) == 1U && rpmsg_lite_is_link_up(r) == 1U, "两侧 is_link_up 都是 1");

    /* ---------------- 4. 端点 / 队列 ---------------- */
    printf("\n[4] 建队列和端点（两侧都是 0x%x）\n", EPT_ADDR);

    ENTER(HOST_SIDE_MASTER);
    mq = rpmsg_queue_create(m, g_master_q_store, &g_master_q_ctxt);
    me = rpmsg_lite_create_ept(m, EPT_ADDR, rpmsg_queue_rx_cb, (void *)mq, &g_master_ept_ctxt);
    LEAVE();
    ENTER(HOST_SIDE_REMOTE);
    rq = rpmsg_queue_create(r, g_remote_q_store, &g_remote_q_ctxt);
    re = rpmsg_lite_create_ept(r, EPT_ADDR, rpmsg_queue_rx_cb, (void *)rq, &g_remote_ept_ctxt);
    LEAVE();
    CHECK((mq != NULL) && (me != NULL), "大核队列 / 端点建好");
    CHECK((rq != NULL) && (re != NULL), "小核队列 / 端点建好");
    if ((me == NULL) || (re == NULL))
    {
        return 1;
    }
    host_bus_clear_events();

    /* ---------------- 5. 大核 → 小核 ---------------- */
    printf("\n[5] 大核 → 小核（走 vring1，门铃 0x20）\n");

    ENTER(HOST_SIDE_MASTER);
    st = rpmsg_lite_send(m, me, EPT_ADDR, "hello", 6, RL_BLOCK);
    LEAVE();
    CHECK(st == RL_SUCCESS, "send 返回 %d", (int)st);
    CHECK(host_bus_event_count() == 1 && host_bus_event(0) == 0x20U,
          "门铃字节 0x%02x（vq1 → 0x20）", (unsigned)host_bus_event(0));
    CHECK(m->tvq->vq_ring.avail->idx == 1U, "vring1.avail.idx = %u（消息挂上去了）", (unsigned)m->tvq->vq_ring.avail->idx);
    CHECK(m->tvq->vq_ring.used->idx == 2U,
          "vring1.used.idx = %u —— 小核 rx 回调只是把消息入队，buffer 还押着（RL_HOLD）", (unsigned)m->tvq->vq_ring.used->idx);

    memset(buf, 0, sizeof(buf));
    ENTER(HOST_SIDE_REMOTE);
    st = rpmsg_queue_recv(r, rq, &src, buf, sizeof(buf), &len, 50);
    LEAVE();
    CHECK(st == RL_SUCCESS, "小核 recv 返回 %d", (int)st);
    CHECK((len == 6U) && (memcmp(buf, "hello", 6) == 0), "收到 \"%s\"（%u 字节）", buf, (unsigned)len);
    CHECK(src == EPT_ADDR, "来源地址 = 0x%x", (unsigned)src);
    CHECK(m->tvq->vq_ring.used->idx == 3U,
          "vring1.used.idx = %u —— 取走消息那一刻才还 buffer（release_rx_buffer）", (unsigned)m->tvq->vq_ring.used->idx);
    CHECK(host_bus_event_count() == 2 && host_bus_event(1) == 0x20U,
          "还 buffer 时从 **recv 路径** 回踢一脚 0x%02x（不在 ISR 里）", (unsigned)host_bus_event(1));
    host_bus_clear_events();

    /* ---------------- 6. 小核 → 大核 ---------------- */
    printf("\n[6] 小核 → 大核（走 vring0，门铃 0x10）\n");

    ENTER(HOST_SIDE_REMOTE);
    st = rpmsg_lite_send(r, re, EPT_ADDR, "world", 6, RL_BLOCK);
    LEAVE();
    CHECK(st == RL_SUCCESS, "send 返回 %d", (int)st);
    CHECK(host_bus_event_count() == 1 && host_bus_event(0) == 0x10U,
          "门铃字节 0x%02x（vq0 → 0x10）", (unsigned)host_bus_event(0));
    CHECK((host_bus_reg_to_host() & 0xF0U) == 0U, "大核把 CCU_TO_HOST 高 4 位清掉了");
    CHECK(m->rvq->vq_ring.used->idx == 1U, "vring0.used.idx = %u（消息挂在小核那边，大核还没取）", (unsigned)m->rvq->vq_ring.used->idx);

    memset(buf, 0, sizeof(buf));
    ENTER(HOST_SIDE_MASTER);
    st = rpmsg_queue_recv(m, mq, &src, buf, sizeof(buf), &len, 50);
    LEAVE();
    CHECK(st == RL_SUCCESS, "大核 recv 返回 %d", (int)st);
    CHECK((len == 6U) && (memcmp(buf, "world", 6) == 0), "收到 \"%s\"（%u 字节）", buf, (unsigned)len);
    CHECK(src == EPT_ADDR, "来源地址 = 0x%x", (unsigned)src);
    CHECK(m->rvq->vq_ring.avail->idx == 3U, "vring0.avail.idx = %u（取走后空 buffer 回到 avail，下次还能收）", (unsigned)m->rvq->vq_ring.avail->idx);
    CHECK(host_bus_event_count() == 2 && host_bus_event(1) == 0x10U, "回踢一脚 0x%02x", (unsigned)host_bus_event(1));
    host_bus_clear_events();

    /* ---------------- 7. 每方向只有 2 条 buffer ---------------- */
    printf("\n[7] buffer 池只有 %u 条/方向 —— 攒着的消息数就是上限\n", (unsigned)RL_BUFFER_COUNT);

    ENTER(HOST_SIDE_MASTER);
    st = rpmsg_lite_send(m, me, EPT_ADDR, "m1", 3, RL_DONT_BLOCK);
    LEAVE();
    CHECK(st == RL_SUCCESS, "发第 1 条：%d", (int)st);

    ENTER(HOST_SIDE_MASTER);
    st = rpmsg_lite_send(m, me, EPT_ADDR, "m2", 3, RL_DONT_BLOCK);
    LEAVE();
    CHECK(st == RL_SUCCESS, "发第 2 条：%d", (int)st);

    ENTER(HOST_SIDE_MASTER);
    st = rpmsg_lite_send(m, me, EPT_ADDR, "m3", 3, RL_DONT_BLOCK);
    LEAVE();
    CHECK(st == RL_ERR_NO_MEM, "发第 3 条：%d（RL_ERR_NO_MEM，两条都在小核手里押着）", (int)st);

    for (int i = 0; i < 2; i++)
    {
        memset(buf, 0, sizeof(buf));
        ENTER(HOST_SIDE_REMOTE);
        st = rpmsg_queue_recv(r, rq, &src, buf, sizeof(buf), &len, 50);
        LEAVE();
        CHECK((st == RL_SUCCESS) && (memcmp(buf, (i == 0) ? "m1" : "m2", 3) == 0), "小核取走第 %d 条 \"%s\"", i + 1, buf);
    }

    ENTER(HOST_SIDE_MASTER);
    st = rpmsg_lite_send(m, me, EPT_ADDR, "m3", 3, RL_DONT_BLOCK);
    LEAVE();
    CHECK(st == RL_SUCCESS, "小核取走两条之后，第 3 条发得出去：%d", (int)st);

    memset(buf, 0, sizeof(buf));
    ENTER(HOST_SIDE_REMOTE);
    st = rpmsg_queue_recv(r, rq, &src, buf, sizeof(buf), &len, 50);
    LEAVE();
    CHECK((st == RL_SUCCESS) && (memcmp(buf, "m3", 3) == 0), "第 3 条也到了：\"%s\"", buf);
    host_bus_clear_events();

    /* ---------------- 8. payload 上限 ---------------- */
    printf("\n[8] payload 上限 %u（512 - 16 字节 rpmsg 头）\n", (unsigned)BUF_PAYLOAD_MAX);

    memset(big, 'A', sizeof(big));
    ENTER(HOST_SIDE_MASTER);
    st = rpmsg_lite_send(m, me, EPT_ADDR, (char *)big, BUF_PAYLOAD_MAX, RL_DONT_BLOCK);
    LEAVE();
    CHECK(st == RL_SUCCESS, "%u 字节：返回 %d", (unsigned)BUF_PAYLOAD_MAX, (int)st);

    ENTER(HOST_SIDE_MASTER);
    st = rpmsg_lite_send(m, me, EPT_ADDR, (char *)big, BUF_PAYLOAD_MAX + 1, RL_DONT_BLOCK);
    LEAVE();
    CHECK(st == RL_ERR_BUFF_SIZE, "%u 字节：返回 %d（RL_ERR_BUFF_SIZE）", (unsigned)(BUF_PAYLOAD_MAX + 1), (int)st);
    CHECK(host_bus_event_count() == 1, "超长那条没有产生门铃（根本没进环）");

    memset(buf, 0, sizeof(buf));
    ENTER(HOST_SIDE_REMOTE);
    st = rpmsg_queue_recv(r, rq, &src, buf, sizeof(buf), &len, 50);
    LEAVE();
    CHECK((st == RL_SUCCESS) && (len == BUF_PAYLOAD_MAX), "小核收到 %u 字节整", (unsigned)len);

    /* ---------------- 8. 门铃是提示，不是事件计数 ---------------- */
    printf("\n[9] 重复门铃 / 老协议位\n");

    ENTER(HOST_SIDE_MASTER);
    virtqueue_kick(m->tvq); /* 环里没变，纯多踢一脚 */
    LEAVE();
    ENTER(HOST_SIDE_REMOTE);
    st = rpmsg_queue_recv(r, rq, &src, buf, sizeof(buf), &len, 20);
    LEAVE();
    CHECK(st != RL_SUCCESS, "环里没东西，多踢一脚不会变出消息（幂等）");

    CHECK((host_bus_reg_from_host() & 0x0FU) == 0x01U, "CCU_FROM_HOST 低 4 位老协议心跳还在（0x%x）", (unsigned)(host_bus_reg_from_host() & 0x0FU));
    CHECK((host_bus_reg_to_host() & 0x0FU) == 0x01U, "CCU_TO_HOST 低 4 位老协议心跳还在（0x%x）", (unsigned)(host_bus_reg_to_host() & 0x0FU));
    CHECK(host_env_link_block_calls() == 0, "全程没有触发过会挂死的 RL_BLOCK 等待");

    printf("\n== %d 项通过，%d 项失败 ==\n", g_pass, g_fail);
    return (g_fail == 0) ? 0 : 1;
}
