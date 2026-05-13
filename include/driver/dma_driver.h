#ifndef COREFORWARD_DMA_DRIVER_H
#define COREFORWARD_DMA_DRIVER_H

#include "common/types.h"

/* DMA 描述符状态 */
typedef enum {
    DMA_DESC_OWNED_BY_CPU = 0,   /* CPU 拥有，可以填充数据 */
    DMA_DESC_OWNED_BY_DMA = 1    /* DMA 拥有，正在传输或已完成 */
} dma_desc_status_t;

/* 
 * DMA 描述符（硬件格式）
 * 
 * 这是网卡硬件和驱动之间的接口
 * 网卡 DMA 引擎读取这个结构来知道：
 * 1. 数据应该写到哪里（buffer_addr）
 * 2. 数据有多长（length）
 * 3. 下一个描述符在哪里（next_desc_phys）
 */
typedef struct __attribute__((aligned(16))) {
    u64 buffer_addr;        /* 报文缓冲区物理地址 */
    u32 length;             /* 报文长度 */
    u32 status;             /* 描述符状态 */
    u32 flags;              /* 标志位（如 EOP, SOP） */
    u64 next_desc_phys;     /* 下一个描述符的物理地址 */
} dma_desc_t;

/* DMA 控制器 */
typedef struct {
    void *ring_base_virt;   /* 环形缓冲区虚拟地址 */
    u64 ring_base_phys;     /* 环形缓冲区物理地址 */
    u32 ring_size;          /* 环大小 */
    
    dma_desc_t *desc_ring;  /* 描述符环 */
    
    volatile u32 head;      /* DMA 写入位置（硬件更新） */
    volatile u32 tail;      /* CPU 读取位置（软件更新） */
    
    bool irq_pending;       /* 中断挂起标志 */
} dma_controller_t;

/* 初始化 DMA 控制器 */
cf_ret_t dma_controller_init(dma_controller_t *dma, void *ring_base, u64 ring_phys, u32 ring_size);

/* DMA 接收报文（模拟硬件行为） */
cf_ret_t dma_rx_packet(dma_controller_t *dma, void *pkt_data, u32 pkt_len);

/* CPU 从 DMA 环中取出报文 */
cf_ret_t dma_fetch_packet(dma_controller_t *dma, pkt_desc_t *pkt);

/* 虚拟地址转物理地址 */
u64 virt_to_phys(void *virt_addr);

/* 销毁 DMA 控制器 */
void dma_controller_destroy(dma_controller_t *dma);

#endif /* COREFORWARD_DMA_DRIVER_H */

