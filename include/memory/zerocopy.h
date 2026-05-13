#ifndef COREFORWARD_ZEROCOPY_H
#define COREFORWARD_ZEROCOPY_H

#include "common/types.h"

/* DMA 环形缓冲区配置 */
#define RING_SIZE 4096
#define HUGEPAGE_SIZE (2 * 1024 * 1024)  /* 2MB 大页 */

/* 环形缓冲区结构 */
typedef struct {
    volatile u32 head;       /* 生产者索引 */
    volatile u32 tail;       /* 消费者索引 */
    u32 size;                /* 环大小 */
    u32 mask;                /* 掩码 (size - 1) */
    pkt_desc_t *descs;       /* 报文描述符数组 */
    void *dma_base;          /* DMA 内存基地址 */
    u64 dma_phys_addr;       /* DMA 物理地址 */
} ring_buffer_t;

/* 零拷贝内存池 */
typedef struct {
    void *virt_addr;         /* 虚拟地址 */
    u64 phys_addr;           /* 物理地址 */
    u32 size;                /* 内存池大小 */
    u32 used;                /* 已使用大小 */
    bool hugepage_enabled;   /* 是否启用大页 */
} zerocopy_pool_t;

/* 初始化零拷贝内存池 */
cf_ret_t zerocopy_pool_init(zerocopy_pool_t *pool, u32 size, bool use_hugepage);

/* 销毁内存池 */
void zerocopy_pool_destroy(zerocopy_pool_t *pool);

/* 初始化环形缓冲区 */
cf_ret_t ring_buffer_init(ring_buffer_t *ring, zerocopy_pool_t *pool, u32 size);

/* 入队（生产者） */
cf_ret_t ring_buffer_enqueue(ring_buffer_t *ring, pkt_desc_t *desc);

/* 出队（消费者） */
cf_ret_t ring_buffer_dequeue(ring_buffer_t *ring, pkt_desc_t *desc);

/* 获取可用空间 */
static inline u32 ring_buffer_free_count(ring_buffer_t *ring) {
    return ring->size - (ring->head - ring->tail);
}

#endif /* COREFORWARD_ZEROCOPY_H */

