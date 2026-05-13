#include "forward/engine.h"
#include <stdio.h>
#include <signal.h>
#include <unistd.h>

static forward_engine_t g_engine;
static volatile bool g_running = true;

void signal_handler(int sig) {
    printf("\n[Main] Received signal %d, shutting down...\n", sig);
    g_running = false;
}

int main(int argc, char *argv[]) {
    printf("=== CoreForward 转发引擎 ===\n");
    
    /* 注册信号处理 */
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    /* 配置转发引擎 */
    engine_config_t config = {
        .num_cores = 4,
        .ring_size = 4096,
        .enable_hugepage = true,
        .enable_cpu_affinity = true,
        .chip_type = CHIP_BROADCOM
    };
    
    /* 初始化 */
    printf("[Main] Initializing engine with %u cores...\n", config.num_cores);
    cf_ret_t ret = forward_engine_init(&g_engine, &config);
    if (ret != CF_OK) {
        printf("[Main] Failed to initialize engine: %d\n", ret);
        return -1;
    }
    
    /* 启动 */
    printf("[Main] Starting engine...\n");
    ret = forward_engine_start(&g_engine);
    if (ret != CF_OK) {
        printf("[Main] Failed to start engine: %d\n", ret);
        forward_engine_destroy(&g_engine);
        return -1;
    }
    
    printf("[Main] Engine running. Press Ctrl+C to stop.\n");
    
    /* 主循环 */
    while (g_running) {
        sleep(1);
        
        /* 打印统计信息 */
        u64 total_pkt = 0, total_drop = 0;
        for (u32 i = 0; i < config.num_cores; i++) {
            total_pkt += g_engine.cores[i].pkt_count;
            total_drop += g_engine.cores[i].drop_count;
        }
        
        printf("[Stats] Packets: %lu, Drops: %lu\n", total_pkt, total_drop);
    }
    
    /* 清理 */
    printf("[Main] Stopping engine...\n");
    forward_engine_stop(&g_engine);
    forward_engine_destroy(&g_engine);
    
    printf("[Main] Shutdown complete.\n");
    return 0;
}

