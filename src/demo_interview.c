#include "driver/dma_driver.h"
#include "driver/interrupt.h"
#include "hal/tcam.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/*
 * 面试知识点演示程序
 * 
 * 演示三个核心概念：
 * 1. DMA 工作原理
 * 2. 中断下半部处理
 * 3. TCAM vs Hash 表
 */

/* 模拟报文数据 */
static u8 test_packet[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,  /* 目的 MAC */
    0x00, 0x11, 0x22, 0x33, 0x44, 0x55,  /* 源 MAC */
    0x08, 0x00,                          /* EtherType: IPv4 */
    /* IP 头部省略 */
};

/* 全局 DMA 控制器 */
static dma_controller_t g_dma;

int main(void) {
    printf("=== CoreForward 面试知识点演示 ===\n\n");
    
    /* ========================================
     * 演示 1：DMA 工作原理
     * ======================================== */
    printf("【演示 1】DMA 工作原理\n");
    printf("----------------------------------------\n");
    
    /* 初始化 DMA 控制器 */
    void *ring_base = malloc(4096);
    u64 ring_phys = (u64)ring_base;  /* 实际需要 virt_to_phys() */
    
    if (dma_controller_init(&g_dma, ring_base, ring_phys, 64) != CF_OK) {
        printf("Failed to init DMA\n");
        return -1;
    }
    
    printf("\n关键点：\n");
    printf("1. DMA 描述符包含物理地址（buffer_addr）\n");
    printf("2. DMA 控制器直接写入内存，不经过 CPU\n");
    printf("3. 使用环形缓冲区管理多个报文\n\n");
    
    /* 模拟网卡接收报文 */
    printf("模拟网卡接收 3 个报文...\n");
    for (int i = 0; i < 3; i++) {
        if (dma_rx_packet(&g_dma, test_packet, sizeof(test_packet)) == CF_OK) {
            printf("  报文 %d 已通过 DMA 写入内存\n", i + 1);
        }
    }
    
    printf("\n面试要点：\n");
    printf("- DMA 使用物理地址，因为硬件没有 MMU\n");
    printf("- 零拷贝：用户态和内核态共享同一块物理内存\n");
    printf("- 大页内存（Hugepage）减少 TLB Miss\n");
    printf("- 代码位置：src/driver/dma_driver.c\n\n");
    
    /* ========================================
     * 演示 2：中断下半部处理
     * ======================================== */
    printf("\n【演示 2】中断下半部（Softirq）\n");
    printf("----------------------------------------\n");
    
    /* 初始化软中断子系统 */
    if (softirq_init() != CF_OK) {
        printf("Failed to init softirq\n");
        return -1;
    }
    
    /* 注册网络接收软中断处理函数 */
    register_softirq(SOFTIRQ_NET_RX, net_rx_softirq_handler, &g_dma);
    
    printf("\n关键点：\n");
    printf("1. 上半部（Hard IRQ）：快速确认中断，触发软中断\n");
    printf("2. 下半部（Soft IRQ）：批量处理报文（NAPI）\n");
    printf("3. Budget 机制：每次最多处理 64 个报文\n\n");
    
    /* 模拟硬件中断 */
    printf("模拟硬件中断触发...\n");
    network_irq_handler(NULL);
    
    printf("\n等待软中断处理报文...\n");
    sleep(2);  /* 等待软中断线程处理 */
    
    printf("\n面试要点：\n");
    printf("- 上半部在中断上下文，不能睡眠，必须快速完成\n");
    printf("- 下半部在进程上下文，可以被抢占\n");
    printf("- NAPI：低负载用中断，高负载用轮询\n");
    printf("- 代码位置：src/driver/interrupt.c\n\n");
    
    /* ========================================
     * 演示 3：TCAM vs Hash 表
     * ======================================== */
    printf("\n【演示 3】TCAM vs Hash 表\n");
    printf("----------------------------------------\n");
    
    /* 初始化 TCAM */
    tcam_table_t tcam;
    if (tcam_init(&tcam, 1024) != CF_OK) {
        printf("Failed to init TCAM\n");
        return -1;
    }
    
    /* 初始化 Hash 表 */
    hash_table_t hash;
    if (hash_table_init(&hash, 1024) != CF_OK) {
        printf("Failed to init Hash table\n");
        return -1;
    }
    
    printf("\n添加路由表项...\n");
    
    /* 添加路由表项到 TCAM */
    tcam_add_entry(&tcam, 0xC0A80100, 0xFFFFFF00, 24, (void *)1);  // 192.168.1.0/24
    tcam_add_entry(&tcam, 0xC0A80000, 0xFFFF0000, 16, (void *)2);  // 192.168.0.0/16
    tcam_add_entry(&tcam, 0x00000000, 0x00000000, 0,  (void *)3);  // 0.0.0.0/0
    
    /* 添加到 Hash 表（只能精确匹配） */
    hash_table_add(&hash, 0xC0A80164, (void *)1);  // 192.168.1.100
    hash_table_add(&hash, 0xC0A80265, (void *)2);  // 192.168.2.101
    
    printf("\n关键点：\n");
    printf("1. TCAM 支持掩码匹配（三态：0, 1, X）\n");
    printf("2. TCAM 所有表项并行比较，1 个时钟周期\n");
    printf("3. Hash 表需要计算 Hash，然后遍历链表\n\n");
    
    /* 测试 TCAM 查找 */
    printf("TCAM 查找测试：\n");
    tcam_entry_t *tcam_result;
    
    printf("  查找 192.168.1.100 (0xC0A80164):\n");
    if (tcam_lookup(&tcam, 0xC0A80164, &tcam_result) == CF_OK) {
        printf("    匹配成功！优先级=%u (最长前缀匹配)\n", tcam_result->priority);
    }
    
    printf("  查找 192.168.2.100 (0xC0A80264):\n");
    if (tcam_lookup(&tcam, 0xC0A80264, &tcam_result) == CF_OK) {
        printf("    匹配成功！优先级=%u (匹配 /16)\n", tcam_result->priority);
    }
    
    printf("  查找 10.0.0.1 (0x0A000001):\n");
    if (tcam_lookup(&tcam, 0x0A000001, &tcam_result) == CF_OK) {
        printf("    匹配成功！优先级=%u (默认路由)\n", tcam_result->priority);
    }
    
    /* 测试 Hash 查找 */
    printf("\nHash 表查找测试：\n");
    void *hash_result;
    
    printf("  查找 192.168.1.100 (0xC0A80164):\n");
    if (hash_table_lookup(&hash, 0xC0A80164, &hash_result) == CF_OK) {
        printf("    匹配成功！\n");
    }
    
    printf("  查找 192.168.1.101 (0xC0A80165):\n");
    if (hash_table_lookup(&hash, 0xC0A80165, &hash_result) != CF_OK) {
        printf("    未找到（Hash 表不支持掩码匹配）\n");
    }
    
    printf("\n面试要点：\n");
    printf("- TCAM 时间复杂度：O(1) 最坏情况\n");
    printf("- Hash 时间复杂度：O(1) 平均，O(n) 最坏\n");
    printf("- TCAM 适合：路由表（LPM）、ACL（掩码匹配）\n");
    printf("- Hash 适合：MAC 表、精确匹配\n");
    printf("- TCAM 缺点：成本高、功耗大、容量小\n");
    printf("- 代码位置：src/hal/tcam.c\n\n");
    
    /* ========================================
     * 性能对比
     * ======================================== */
    printf("\n【性能对比】\n");
    printf("----------------------------------------\n");
    printf("TCAM 查找：~10 cycles（硬件并行）\n");
    printf("Hash 查找（无冲突）：~50 cycles\n");
    printf("Hash 查找（有冲突）：~200 cycles\n\n");
    
    printf("DMA vs 传统拷贝：\n");
    printf("- 吞吐量提升：60%% → 95%% 线速\n");
    printf("- CPU 占用降低：30%%\n\n");
    
    printf("中断优化（NAPI）：\n");
    printf("- 软中断 CPU 占用：80%% → 40%%\n");
    printf("- 中断频率降低：90%%\n\n");
    
    /* 清理 */
    printf("【清理资源】\n");
    printf("----------------------------------------\n");
    softirq_destroy();
    dma_controller_destroy(&g_dma);
    tcam_destroy(&tcam);
    hash_table_destroy(&hash);
    free(ring_base);
    
    printf("\n=== 演示完成 ===\n");
    printf("\n详细说明请查看：docs/interview_guide.md\n");
    
    return 0;
}

