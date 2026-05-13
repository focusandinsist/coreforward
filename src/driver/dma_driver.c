#include "driver/dma_driver.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* 
 * DMA 驱动实现 - 模拟网卡 DMA 工作原理
 * 
 * 核心概念：
 * 1. DMA 控制器直接访问内存，不经过 CPU
 * 2. 使用物理地址进行数据传输
 * 3. 通过描述符链表管理多个传输任务
 */

/* 初始化 DMA 控制器 */
cf_ret_t dma_controller_init(dma_controller_t *dma, void *ring_base, u64 ring_phys, u32 ring_size) {
    if (!dma || !ring_base) {
        return CF_EINVAL;
    }
    
    memset(dma, 0, sizeof(dma_controller_t));
    
    dma->ring_base_virt = ring_base;
    dma->ring_base_phys = ring_phys;
    dma->ring_size = ring_size;
    dma->head = 0;
    dma->tail = 0;
    
    /* 初始化 DMA 描述符链表 */
    dma->desc_ring = (dma_desc_t *)malloc(ring_size * sizeof(dma_desc_t));
    if (!dma->desc_ring) {
        return CF_ENOMEM;
    }
    
    /* 构建描述符链表（环形） */
    for (u32 i = 0; i < ring_size; i++) {
        dma_desc_t *desc = &dma->desc_ring[i];
        desc->buffer_addr = 0;  /* 待填充 */
        desc->length = 0;
        desc->status = DMA_DESC_OWNED_BY_CPU;
        desc->flags = 0;
        
        /* 链接到下一个描述符 */
        if (i == ring_size - 1) {
            desc->next_desc_phys = ring_phys;  /* 环形：最后一个指向第一个 */
        } else {
            desc->next_desc_phys = ring_phys + (i + 1) * sizeof(dma_desc_t);
        }
    }
    
    printf("[DMA] Controller initialized: ring_size=%u, phys_addr=0x%lx\n", 
           ring_size, ring_phys);
    
    return CF_OK;
}

/* 
 * DMA 接收报文（模拟硬件行为）
 * 
 * 工作流程：
 * 1. 网卡接收到报文后，触发 DMA 控制器
 * 2. DMA 读取当前描述符，获取目标内存地址
 * 3. DMA 直接将报文数据写入内存（不经过 CPU）
 * 4. 更新描述符状态为 DMA_DESC_OWNED_BY_DMA
 * 5. 触发硬件中断通知 CPU
 */
cf_ret_t dma_rx_packet(dma_controller_t *dma, void *pkt_data, u32 pkt_len) {
    if (!dma || !pkt_data || pkt_len == 0) {
        return CF_EINVAL;
    }
    
    u32 head = dma->head;
    dma_desc_t *desc = &dma->desc_ring[head];
    
    /* 检查描述符是否可用 */
    if (desc->status == DMA_DESC_OWNED_BY_DMA) {
        return CF_EBUSY;  /* 描述符被 DMA 占用 */
    }
    
    /* 模拟 DMA 传输：直接写入内存 */
    if (desc->buffer_addr == 0) {
        /* 分配接收缓冲区 */
        desc->buffer_addr = (u64)malloc(2048);  /* 标准以太网帧大小 */
    }
    
    /* DMA 直接内存写入（不经过 CPU 缓存） */
    memcpy((void *)desc->buffer_addr, pkt_data, pkt_len);
    desc->length = pkt_len;
    desc->status = DMA_DESC_OWNED_BY_DMA;  /* 标记为 DMA 已完成 */
    
    /* 更新 head 指针 */
    dma->head = (head + 1) % dma->ring_size;
    
    /* 模拟触发硬件中断 */
    dma->irq_pending = true;
    
    printf("[DMA] RX packet: len=%u, desc_idx=%u, buffer=0x%lx\n", 
           pkt_len, head, desc->buffer_addr);
    
    return CF_OK;
}

/* 
 * CPU 从 DMA 环中取出报文
 * 
 * 这个函数在中断处理程序（下半部）中被调用
 */
cf_ret_t dma_fetch_packet(dma_controller_t *dma, pkt_desc_t *pkt) {
    if (!dma || !pkt) {
        return CF_EINVAL;
    }
    
    u32 tail = dma->tail;
    dma_desc_t *desc = &dma->desc_ring[tail];
    
    /* 检查是否有新报文 */
    if (desc->status != DMA_DESC_OWNED_BY_DMA) {
        return CF_EAGAIN;  /* 没有新报文 */
    }
    
    /* 填充报文描述符 */
    pkt->data = (void *)desc->buffer_addr;
    pkt->len = desc->length;
    pkt->timestamp = __builtin_ia32_rdtsc();  /* 读取 TSC 时间戳 */
    
    /* 归还描述符给 CPU */
    desc->status = DMA_DESC_OWNED_BY_CPU;
    
    /* 更新 tail 指针 */
    dma->tail = (tail + 1) % dma->ring_size;
    
    return CF_OK;
}

/* 
 * 获取 DMA 物理地址（通过 /proc/self/pagemap）
 * 
 * 实际项目中需要内核模块支持
 */
u64 virt_to_phys(void *virt_addr) {
    /* 简化实现：实际需要读取 /proc/self/pagemap */
    return (u64)virt_addr;  /* 用户态无法直接获取物理地址 */
}

/* 销毁 DMA 控制器 */
void dma_controller_destroy(dma_controller_t *dma) {
    if (!dma) {
        return;
    }
    
    if (dma->desc_ring) {
        /* 释放所有缓冲区 */
        for (u32 i = 0; i < dma->ring_size; i++) {
            if (dma->desc_ring[i].buffer_addr) {
                free((void *)dma->desc_ring[i].buffer_addr);
            }
        }
        free(dma->desc_ring);
    }
    
    memset(dma, 0, sizeof(dma_controller_t));
}

