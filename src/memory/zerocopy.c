#include "memory/zerocopy.h"
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>

/* 初始化零拷贝内存池 */
cf_ret_t zerocopy_pool_init(zerocopy_pool_t *pool, u32 size, bool use_hugepage) {
    if (!pool || size == 0) {
        return CF_EINVAL;
    }
    
    memset(pool, 0, sizeof(zerocopy_pool_t));
    pool->size = size;
    pool->hugepage_enabled = use_hugepage;
    
    if (use_hugepage) {
        /* 使用大页内存 */
        pool->virt_addr = mmap(NULL, size, 
                               PROT_READ | PROT_WRITE,
                               MAP_PRIVATE | MAP_ANONYMOUS | MAP_HUGETLB,
                               -1, 0);
        if (pool->virt_addr == MAP_FAILED) {
            /* 降级到普通内存 */
            pool->hugepage_enabled = false;
            pool->virt_addr = mmap(NULL, size,
                                   PROT_READ | PROT_WRITE,
                                   MAP_PRIVATE | MAP_ANONYMOUS,
                                   -1, 0);
        }
    } else {
        /* 普通内存 */
        pool->virt_addr = mmap(NULL, size,
                               PROT_READ | PROT_WRITE,
                               MAP_PRIVATE | MAP_ANONYMOUS,
                               -1, 0);
    }
    
    if (pool->virt_addr == MAP_FAILED) {
        return CF_ENOMEM;
    }
    
    /* TODO: 获取物理地址（需要内核模块支持） */
    pool->phys_addr = 0;
    
    return CF_OK;
}

/* 销毁内存池 */
void zerocopy_pool_destroy(zerocopy_pool_t *pool) {
    if (pool && pool->virt_addr) {
        munmap(pool->virt_addr, pool->size);
        memset(pool, 0, sizeof(zerocopy_pool_t));
    }
}

/* 初始化环形缓冲区 */
cf_ret_t ring_buffer_init(ring_buffer_t *ring, zerocopy_pool_t *pool, u32 size) {
    if (!ring || !pool || (size & (size - 1)) != 0) {
        return CF_EINVAL;  /* size 必须是 2 的幂 */
    }
    
    memset(ring, 0, sizeof(ring_buffer_t));
    ring->size = size;
    ring->mask = size - 1;
    
    /* 从内存池分配描述符数组 */
    u32 alloc_size = size * sizeof(pkt_desc_t);
    if (pool->used + alloc_size > pool->size) {
        return CF_ENOMEM;
    }
    
    ring->descs = (pkt_desc_t *)((u8 *)pool->virt_addr + pool->used);
    ring->dma_base = pool->virt_addr;
    ring->dma_phys_addr = pool->phys_addr;
    
    pool->used += alloc_size;
    
    return CF_OK;
}

/* 入队（无锁，单生产者） */
cf_ret_t ring_buffer_enqueue(ring_buffer_t *ring, pkt_desc_t *desc) {
    u32 head = ring->head;
    u32 next_head = (head + 1) & ring->mask;
    
    if (next_head == ring->tail) {
        return CF_EBUSY;  /* 队列满 */
    }
    
    /* 拷贝描述符 */
    memcpy(&ring->descs[head], desc, sizeof(pkt_desc_t));
    
    /* 内存屏障，确保数据写入完成后再更新 head */
    __sync_synchronize();
    ring->head = next_head;
    
    return CF_OK;
}

/* 出队（无锁，单消费者） */
cf_ret_t ring_buffer_dequeue(ring_buffer_t *ring, pkt_desc_t *desc) {
    u32 tail = ring->tail;
    
    if (tail == ring->head) {
        return CF_EAGAIN;  /* 队列空 */
    }
    
    /* 拷贝描述符 */
    memcpy(desc, &ring->descs[tail], sizeof(pkt_desc_t));
    
    /* 内存屏障 */
    __sync_synchronize();
    ring->tail = (tail + 1) & ring->mask;
    
    return CF_OK;
}

