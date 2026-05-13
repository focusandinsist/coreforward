#ifndef COREFORWARD_LOCKLESS_QUEUE_H
#define COREFORWARD_LOCKLESS_QUEUE_H

#include "common/types.h"
#include <stdatomic.h>

/* 无锁队列节点 */
typedef struct lockless_node {
    void *data;
    struct lockless_node *next;
} lockless_node_t;

/* 无锁队列 */
typedef struct {
    atomic_uintptr_t head;
    atomic_uintptr_t tail;
    atomic_uint size;
} lockless_queue_t;

/* RCU 保护的路由表项 */
typedef struct route_entry {
    u32 dest_ip;
    u32 mask;
    u32 next_hop;
    u32 port;
    atomic_uint ref_count;
    struct route_entry *next;
} route_entry_t;

/* 初始化无锁队列 */
cf_ret_t lockless_queue_init(lockless_queue_t *queue);

/* 入队 */
cf_ret_t lockless_queue_enqueue(lockless_queue_t *queue, void *data);

/* 出队 */
void* lockless_queue_dequeue(lockless_queue_t *queue);

/* RCU 读锁 */
void rcu_read_lock(void);

/* RCU 读解锁 */
void rcu_read_unlock(void);

/* RCU 同步 */
void rcu_synchronize(void);

#endif /* COREFORWARD_LOCKLESS_QUEUE_H */

