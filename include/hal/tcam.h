#ifndef COREFORWARD_TCAM_H
#define COREFORWARD_TCAM_H

#include "common/types.h"

/*
 * TCAM 表项
 * 
 * TCAM 支持三态匹配：
 * - 0: 必须匹配 0
 * - 1: 必须匹配 1
 * - X: 不关心（don't care）
 * 
 * 通过 key 和 mask 实现：
 * - mask 为 1 的位需要匹配
 * - mask 为 0 的位不关心
 */
typedef struct {
    u32 key;            /* 匹配键值 */
    u32 mask;           /* 掩码（1=需要匹配，0=don't care） */
    u32 priority;       /* 优先级（数值越大优先级越高） */
    void *action;       /* 匹配后的动作 */
    bool valid;         /* 表项是否有效 */
    u64 hit_count;      /* 命中次数 */
} tcam_entry_t;

/* TCAM 表 */
typedef struct {
    tcam_entry_t *entries;  /* 表项数组（按优先级排序） */
    u32 size;               /* 表大小 */
    u32 used;               /* 已使用表项数 */
} tcam_table_t;

/* Hash 表节点（对比用） */
typedef struct hash_node {
    u32 key;
    void *value;
    struct hash_node *next;
} hash_node_t;

/* Hash 桶 */
typedef struct {
    hash_node_t *head;
    u32 count;
} hash_bucket_t;

/* Hash 表 */
typedef struct {
    hash_bucket_t *buckets;
    u32 size;
    u32 used;
    u32 collision_count;
} hash_table_t;

/* TCAM 操作 */
cf_ret_t tcam_init(tcam_table_t *tcam, u32 size);
cf_ret_t tcam_add_entry(tcam_table_t *tcam, u32 key, u32 mask, u32 priority, void *action);
cf_ret_t tcam_lookup(tcam_table_t *tcam, u32 key, tcam_entry_t **result);
void tcam_destroy(tcam_table_t *tcam);

/* Hash 表操作（对比用） */
cf_ret_t hash_table_init(hash_table_t *ht, u32 size);
cf_ret_t hash_table_add(hash_table_t *ht, u32 key, void *value);
cf_ret_t hash_table_lookup(hash_table_t *ht, u32 key, void **value);
void hash_table_destroy(hash_table_t *ht);

#endif /* COREFORWARD_TCAM_H */

