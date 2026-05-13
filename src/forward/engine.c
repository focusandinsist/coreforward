#define _GNU_SOURCE
#include "forward/engine.h"
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <sched.h>

/* 初始化转发引擎 */
cf_ret_t forward_engine_init(forward_engine_t *engine, engine_config_t *config) {
    if (!engine || !config) {
        return CF_EINVAL;
    }
    
    memset(engine, 0, sizeof(forward_engine_t));
    memcpy(&engine->config, config, sizeof(engine_config_t));
    
    /* 初始化零拷贝内存池 */
    u32 pool_size = config->ring_size * config->num_cores * sizeof(pkt_desc_t) * 2;
    cf_ret_t ret = zerocopy_pool_init(&engine->mem_pool, pool_size, config->enable_hugepage);
    if (ret != CF_OK) {
        return ret;
    }
    
    /* 初始化 HAL */
    ret = hal_init(&engine->hal, config->chip_type);
    if (ret != CF_OK) {
        zerocopy_pool_destroy(&engine->mem_pool);
        return ret;
    }
    
    /* 分配每核心上下文 */
    engine->cores = (core_context_t *)calloc(config->num_cores, sizeof(core_context_t));
    if (!engine->cores) {
        hal_destroy(&engine->hal);
        zerocopy_pool_destroy(&engine->mem_pool);
        return CF_ENOMEM;
    }
    
    /* 初始化每个核心 */
    for (u32 i = 0; i < config->num_cores; i++) {
        core_context_t *ctx = &engine->cores[i];
        ctx->core_id = i;
        
        /* 初始化接收和发送环 */
        ring_buffer_init(&ctx->rx_ring, &engine->mem_pool, config->ring_size);
        ring_buffer_init(&ctx->tx_ring, &engine->mem_pool, config->ring_size);
        
        /* 初始化路由表（无锁队列） */
        ctx->route_table = (lockless_queue_t *)malloc(sizeof(lockless_queue_t));
        lockless_queue_init(ctx->route_table);
    }
    
    return CF_OK;
}

/* 设置 CPU 亲和性 */
cf_ret_t set_cpu_affinity(u32 core_id) {
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(core_id, &cpuset);
    
    if (pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset) != 0) {
        return CF_ERROR;
    }
    
    return CF_OK;
}

/* 报文流哈希计算（5元组） */
u32 calculate_flow_hash(pkt_desc_t *pkt) {
    /* 简化版：实际需要解析 IP 头 */
    u32 hash = pkt->port;
    hash ^= (u32)(pkt->timestamp & 0xFFFFFFFF);
    return hash;
}

/* 报文处理主循环 */
void forward_engine_process_loop(core_context_t *ctx) {
    pkt_desc_t pkt;
    
    while (1) {
        /* 从接收环取报文 */
        if (ring_buffer_dequeue(&ctx->rx_ring, &pkt) == CF_OK) {
            /* 计算流哈希 */
            pkt.flow_hash = calculate_flow_hash(&pkt);
            
            /* TODO: 查路由表 */
            /* TODO: 查 MAC 表 */
            /* TODO: 转发决策 */
            
            /* 放入发送环 */
            if (ring_buffer_enqueue(&ctx->tx_ring, &pkt) != CF_OK) {
                ctx->drop_count++;
            } else {
                ctx->pkt_count++;
            }
        }
    }
}

/* 启动转发引擎 */
cf_ret_t forward_engine_start(forward_engine_t *engine) {
    if (!engine) {
        return CF_EINVAL;
    }
    
    engine->running = true;
    
    /* TODO: 为每个核心创建线程 */
    
    return CF_OK;
}

/* 停止转发引擎 */
void forward_engine_stop(forward_engine_t *engine) {
    if (engine) {
        engine->running = false;
    }
}

/* 销毁转发引擎 */
void forward_engine_destroy(forward_engine_t *engine) {
    if (!engine) {
        return;
    }
    
    if (engine->cores) {
        for (u32 i = 0; i < engine->config.num_cores; i++) {
            if (engine->cores[i].route_table) {
                free(engine->cores[i].route_table);
            }
        }
        free(engine->cores);
    }
    
    hal_destroy(&engine->hal);
    zerocopy_pool_destroy(&engine->mem_pool);
    
    memset(engine, 0, sizeof(forward_engine_t));
}

