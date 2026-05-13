#ifndef COREFORWARD_INTERRUPT_H
#define COREFORWARD_INTERRUPT_H

#include "common/types.h"

/* 软中断类型 */
typedef enum {
    SOFTIRQ_NET_RX = 0,     /* 网络接收 */
    SOFTIRQ_NET_TX = 1,     /* 网络发送 */
    SOFTIRQ_TIMER = 2,      /* 定时器 */
    MAX_SOFTIRQ_TYPES = 8
} softirq_type_t;

/* 软中断处理函数类型 */
typedef void (*softirq_handler_t)(void *data);

/* 软中断上下文 */
typedef struct {
    softirq_handler_t handler;  /* 处理函数 */
    void *data;                 /* 私有数据 */
    volatile bool pending;      /* 是否挂起 */
    u64 count;                  /* 执行次数 */
} softirq_context_t;

/* 硬件中断处理函数（上半部） */
void network_irq_handler(void *dev);

/* 触发软中断 */
void raise_softirq(softirq_type_t type);

/* 网络接收软中断处理函数 */
void net_rx_softirq_handler(void *data);

/* 注册软中断处理函数 */
cf_ret_t register_softirq(softirq_type_t type, softirq_handler_t handler, void *data);

/* 初始化软中断子系统 */
cf_ret_t softirq_init(void);

/* 销毁软中断子系统 */
void softirq_destroy(void);

#endif /* COREFORWARD_INTERRUPT_H */

