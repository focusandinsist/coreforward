#include "lockless/queue.h"
#include <stdlib.h>
#include <string.h>

/* 初始化无锁队列 */
cf_ret_t lockless_queue_init(lockless_queue_t *queue) {
    if (!queue) {
        return CF_EINVAL;
    }
    
    /* 创建哨兵节点 */
    lockless_node_t *sentinel = (lockless_node_t *)malloc(sizeof(lockless_node_t));
    if (!sentinel) {
        return CF_ENOMEM;
    }
    
    sentinel->data = NULL;
    sentinel->next = NULL;
    
    atomic_store(&queue->head, (uintptr_t)sentinel);
    atomic_store(&queue->tail, (uintptr_t)sentinel);
    atomic_store(&queue->size, 0);
    
    return CF_OK;
}

/* 入队（Michael-Scott 无锁队列算法） */
cf_ret_t lockless_queue_enqueue(lockless_queue_t *queue, void *data) {
    if (!queue || !data) {
        return CF_EINVAL;
    }
    
    lockless_node_t *node = (lockless_node_t *)malloc(sizeof(lockless_node_t));
    if (!node) {
        return CF_ENOMEM;
    }
    
    node->data = data;
    node->next = NULL;
    
    while (1) {
        lockless_node_t *tail = (lockless_node_t *)atomic_load(&queue->tail);
        lockless_node_t *next = tail->next;
        
        if (tail == (lockless_node_t *)atomic_load(&queue->tail)) {
            if (next == NULL) {
                /* 尝试链接新节点 */
                if (__sync_bool_compare_and_swap(&tail->next, NULL, node)) {
                    /* 成功，尝试移动 tail */
                    __sync_bool_compare_and_swap(&queue->tail, (uintptr_t)tail, (uintptr_t)node);
                    atomic_fetch_add(&queue->size, 1);
                    return CF_OK;
                }
            } else {
                /* 帮助其他线程移动 tail */
                __sync_bool_compare_and_swap(&queue->tail, (uintptr_t)tail, (uintptr_t)next);
            }
        }
    }
}

/* 出队 */
void* lockless_queue_dequeue(lockless_queue_t *queue) {
    if (!queue) {
        return NULL;
    }
    
    while (1) {
        lockless_node_t *head = (lockless_node_t *)atomic_load(&queue->head);
        lockless_node_t *tail = (lockless_node_t *)atomic_load(&queue->tail);
        lockless_node_t *next = head->next;
        
        if (head == (lockless_node_t *)atomic_load(&queue->head)) {
            if (head == tail) {
                if (next == NULL) {
                    return NULL;  /* 队列空 */
                }
                /* 帮助移动 tail */
                __sync_bool_compare_and_swap(&queue->tail, (uintptr_t)tail, (uintptr_t)next);
            } else {
                void *data = next->data;
                if (__sync_bool_compare_and_swap(&queue->head, (uintptr_t)head, (uintptr_t)next)) {
                    atomic_fetch_sub(&queue->size, 1);
                    free(head);  /* 释放旧的哨兵节点 */
                    return data;
                }
            }
        }
    }
}

/* RCU 简化实现（实际应使用 liburcu） */
static __thread u32 rcu_read_depth = 0;

void rcu_read_lock(void) {
    rcu_read_depth++;
    __sync_synchronize();
}

void rcu_read_unlock(void) {
    __sync_synchronize();
    rcu_read_depth--;
}

void rcu_synchronize(void) {
    /* 简化版：等待所有读者退出临界区 */
    __sync_synchronize();
    /* TODO: 实际需要等待所有 CPU 的 grace period */
}

