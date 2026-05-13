#ifndef COREFORWARD_ENGINE_H
#define COREFORWARD_ENGINE_H

#include "common/types.h"
#include "memory/zerocopy.h"
#include "lockless/queue.h"
#include "hal/hal_interface.h"

/* 转发引擎配置 */
typedef struct {
    u32 num_cores;           /* CPU 核心数 */
    u32 ring_size;           /* 环形缓冲区大小 */
    bool enable_hugepage;    /* 启用大页内存 */
    bool enable_cpu_affinity;/* 启用 CPU 亲和性 */
    chip_type_t chip_type;   /* 芯片类型 */
} engine_config_t;

/* 每核心上下文 */
typedef struct {
    u32 core_id;             /* 核心 ID */
    ring_buffer_t rx_ring;   /* 接收环 */
    ring_buffer_t tx_ring;   /* 发送环 */
    lockless_queue_t *route_table; /* 路由表 */
    u64 pkt_count;           /* 处理报文数 */
    u64 drop_count;          /* 丢包数 */
} core_context_t;

/* 转发引擎 */
typedef struct {
    engine_config_t config;
    core_context_t *cores;   /* 每核心上下文数组 */
    zerocopy_pool_t mem_pool;/* 零拷贝内存池 */
    hal_context_t hal;       /* HAL 上下文 */
    volatile bool running;   /* 运行状态 */
} forward_engine_t;

/* 初始化转发引擎 */
cf_ret_t forward_engine_init(forward_engine_t *engine, engine_config_t *config);

/* 启动转发引擎 */
cf_ret_t forward_engine_start(forward_engine_t *engine);

/* 停止转发引擎 */
void forward_engine_stop(forward_engine_t *engine);

/* 销毁转发引擎 */
void forward_engine_destroy(forward_engine_t *engine);

/* 报文处理主循环（每核心） */
void forward_engine_process_loop(core_context_t *ctx);

/* 设置 CPU 亲和性 */
cf_ret_t set_cpu_affinity(u32 core_id);

/* 报文流哈希计算 */
u32 calculate_flow_hash(pkt_desc_t *pkt);

#endif /* COREFORWARD_ENGINE_H */

