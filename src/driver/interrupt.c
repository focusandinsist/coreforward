#include "driver/interrupt.h"
#include "driver/dma_driver.h"
#include <stdio.h>
#include <pthread.h>
#include <unistd.h>

/*
 * Linux 网络中断处理机制
 * 
 * 中断分为两部分：
 * 1. 上半部（Top Half / Hard IRQ）：在中断上下文中执行，必须快速完成
 * 2. 下半部（Bottom Half / Soft IRQ）：延迟处理，可以被抢占
 * 
 * 网络子系统使用 NET_RX_SOFTIRQ 软中断处理接收报文
 */

/* 全局软中断上下文 */
static softirq_context_t g_softirq_ctx[MAX_SOFTIRQ_TYPES];
static pthread_t g_softirq_threads[MAX_SOFTIRQ_TYPES];
static volatile bool g_softirq_running = false;

/* 
 * 硬件中断处理函数（上半部）
 * 
 * 特点：
 * 1. 在中断上下文中执行，不能睡眠
 * 2. 禁止其他中断（或同优先级中断）
 * 3. 必须尽快完成，通常只做最少的工作
 * 4. 触发软中断（下半部）来完成实际的报文处理
 */
void network_irq_handler(void *dev) {
    /* 
     * 上半部只做三件事：
     * 1. 确认中断（ACK）
     * 2. 禁用网卡中断（避免中断风暴）
     * 3. 触发软中断
     */
    
    printf("[IRQ-Top] Hardware interrupt triggered\n");
    
    /* 1. 读取中断状态寄存器并清除 */
    // ioread32(dev->regs + INT_STATUS);
    // iowrite32(INT_ACK, dev->regs + INT_STATUS);
    
    /* 2. 禁用网卡中断 */
    // iowrite32(0, dev->regs + INT_ENABLE);
    
    /* 3. 触发软中断（NET_RX_SOFTIRQ） */
    raise_softirq(SOFTIRQ_NET_RX);
    
    /* 上半部结束，返回到被中断的代码 */
}

/* 
 * 触发软中断
 * 
 * 实际内核中通过设置 per-CPU 的软中断位图来触发
 */
void raise_softirq(softirq_type_t type) {
    if (type >= MAX_SOFTIRQ_TYPES) {
        return;
    }
    
    softirq_context_t *ctx = &g_softirq_ctx[type];
    
    /* 原子地设置 pending 标志 */
    __sync_bool_compare_and_swap(&ctx->pending, false, true);
    
    printf("[IRQ-Raise] Softirq %d raised\n", type);
}

/* 
 * 软中断处理线程（模拟 ksoftirqd）
 * 
 * 在实际内核中，软中断在以下时机执行：
 * 1. 硬件中断返回时（irq_exit）
 * 2. 系统调用返回时
 * 3. ksoftirqd 内核线程中（当软中断负载过高时）
 */
static void* softirq_thread(void *arg) {
    softirq_type_t type = *(softirq_type_t *)arg;
    softirq_context_t *ctx = &g_softirq_ctx[type];
    
    printf("[Softirq-%d] Thread started\n", type);
    
    while (g_softirq_running) {
        /* 检查是否有挂起的软中断 */
        if (ctx->pending) {
            /* 清除 pending 标志 */
            __sync_bool_compare_and_swap(&ctx->pending, true, false);
            
            /* 执行软中断处理函数 */
            if (ctx->handler) {
                ctx->handler(ctx->data);
            }
            
            ctx->count++;
        }
        
        /* 避免 CPU 空转 */
        usleep(1000);  /* 1ms */
    }
    
    printf("[Softirq-%d] Thread stopped\n", type);
    return NULL;
}

/* 
 * 网络接收软中断处理函数（下半部）
 * 
 * 这是 NET_RX_SOFTIRQ 的实际处理逻辑
 * 对应内核中的 net_rx_action() 函数
 */
void net_rx_softirq_handler(void *data) {
    dma_controller_t *dma = (dma_controller_t *)data;
    
    printf("[Softirq-RX] Processing packets...\n");
    
    /* 
     * NAPI (New API) 轮询机制：
     * 在软中断中批量处理多个报文，而不是每个报文都触发一次中断
     */
    int budget = 64;  /* 每次软中断最多处理 64 个报文 */
    int processed = 0;
    
    while (processed < budget) {
        pkt_desc_t pkt;
        
        /* 从 DMA 环中取出报文 */
        if (dma_fetch_packet(dma, &pkt) != CF_OK) {
            break;  /* 没有更多报文 */
        }
        
        /* 
         * 报文处理流程：
         * 1. 分配 sk_buff 结构
         * 2. 解析以太网头、IP 头
         * 3. 查找路由表
         * 4. 传递给上层协议栈（netif_receive_skb）
         */
        
        printf("[Softirq-RX] Packet %d: len=%u, data=%p\n", 
               processed, pkt.len, pkt.data);
        
        /* 这里应该调用协议栈处理 */
        // netif_receive_skb(skb);
        
        processed++;
    }
    
    /* 如果处理完所有报文，重新启用网卡中断 */
    if (processed < budget) {
        printf("[Softirq-RX] All packets processed, re-enable IRQ\n");
        // iowrite32(INT_ENABLE_RX, dev->regs + INT_ENABLE);
    } else {
        /* 如果还有报文，继续触发软中断 */
        printf("[Softirq-RX] More packets pending, reschedule softirq\n");
        raise_softirq(SOFTIRQ_NET_RX);
    }
}

/* 注册软中断处理函数 */
cf_ret_t register_softirq(softirq_type_t type, softirq_handler_t handler, void *data) {
    if (type >= MAX_SOFTIRQ_TYPES) {
        return CF_EINVAL;
    }
    
    softirq_context_t *ctx = &g_softirq_ctx[type];
    ctx->handler = handler;
    ctx->data = data;
    ctx->pending = false;
    ctx->count = 0;
    
    return CF_OK;
}

/* 初始化软中断子系统 */
cf_ret_t softirq_init(void) {
    g_softirq_running = true;
    
    /* 为每种软中断创建处理线程 */
    for (int i = 0; i < MAX_SOFTIRQ_TYPES; i++) {
        softirq_type_t *type = malloc(sizeof(softirq_type_t));
        *type = i;
        
        if (pthread_create(&g_softirq_threads[i], NULL, softirq_thread, type) != 0) {
            return CF_ERROR;
        }
    }
    
    printf("[Softirq] Subsystem initialized\n");
    return CF_OK;
}

/* 销毁软中断子系统 */
void softirq_destroy(void) {
    g_softirq_running = false;
    
    for (int i = 0; i < MAX_SOFTIRQ_TYPES; i++) {
        pthread_join(g_softirq_threads[i], NULL);
    }
    
    printf("[Softirq] Subsystem destroyed\n");
}

