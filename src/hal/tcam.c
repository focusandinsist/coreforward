#include "hal/tcam.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * TCAM (Ternary Content Addressable Memory) 实现
 * 
 * TCAM vs SRAM 的本质区别：
 * 
 * 1. SRAM（软件 Hash 表）：
 *    - 需要计算 Hash 值，然后用地址访问
 *    - 时间复杂度：O(1) 平均，但有 Hash 冲突
 *    - 查找过程：Key -> Hash函数 -> 地址 -> 读取数据
 *    - 成本低，容量大
 * 
 * 2. TCAM（硬件查表）：
 *    - 所有表项并行比较，一个时钟周期完成
 *    - 时间复杂度：O(1) 最坏情况
 *    - 支持三态匹配（0, 1, X/don't care）
 *    - 成本高，功耗大，容量小
 */

/* 初始化 TCAM */
cf_ret_t tcam_init(tcam_table_t *tcam, u32 size) {
    if (!tcam || size == 0) {
        return CF_EINVAL;
    }
    
    memset(tcam, 0, sizeof(tcam_table_t));
    
    tcam->entries = (tcam_entry_t *)calloc(size, sizeof(tcam_entry_t));
    if (!tcam->entries) {
        return CF_ENOMEM;
    }
    
    tcam->size = size;
    tcam->used = 0;
    
    printf("[TCAM] Initialized: size=%u entries\n", size);
    return CF_OK;
}

/*
 * TCAM 添加表项
 * 
 * TCAM 的优势：支持掩码匹配
 * 例如：192.168.1.0/24 可以表示为
 *       key  = 0xC0A80100 (192.168.1.0)
 *       mask = 0xFFFFFF00 (255.255.255.0)
 */
cf_ret_t tcam_add_entry(tcam_table_t *tcam, u32 key, u32 mask, u32 priority, void *action) {
    if (!tcam || tcam->used >= tcam->size) {
        return CF_EBUSY;
    }
    
    /* TCAM 按优先级排序（高优先级在前） */
    u32 insert_pos = tcam->used;
    for (u32 i = 0; i < tcam->used; i++) {
        if (priority > tcam->entries[i].priority) {
            insert_pos = i;
            break;
        }
    }
    
    /* 移动后续表项 */
    if (insert_pos < tcam->used) {
        memmove(&tcam->entries[insert_pos + 1],
                &tcam->entries[insert_pos],
                (tcam->used - insert_pos) * sizeof(tcam_entry_t));
    }
    
    /* 插入新表项 */
    tcam_entry_t *entry = &tcam->entries[insert_pos];
    entry->key = key;
    entry->mask = mask;
    entry->priority = priority;
    entry->action = action;
    entry->valid = true;
    entry->hit_count = 0;
    
    tcam->used++;
    
    printf("[TCAM] Add entry: key=0x%08x, mask=0x%08x, priority=%u, pos=%u\n",
           key, mask, priority, insert_pos);
    
    return CF_OK;
}

/*
 * TCAM 查找（硬件并行查找）
 * 
 * 硬件实现：
 * 1. 输入的 key 同时广播到所有 TCAM 表项
 * 2. 每个表项并行进行三态比较：
 *    - 对于 mask 为 1 的位，比较 key 和 entry.key
 *    - 对于 mask 为 0 的位，忽略（don't care）
 * 3. 优先级编码器选择最高优先级的匹配项
 * 4. 一个时钟周期内完成
 * 
 * 软件模拟：顺序查找（因为已按优先级排序）
 */
cf_ret_t tcam_lookup(tcam_table_t *tcam, u32 key, tcam_entry_t **result) {
    if (!tcam || !result) {
        return CF_EINVAL;
    }
    
    u64 start_tsc = __builtin_ia32_rdtsc();
    
    /* 
     * 硬件 TCAM：所有表项并行比较
     * 软件模拟：顺序查找（已按优先级排序，找到第一个匹配即可）
     */
    for (u32 i = 0; i < tcam->used; i++) {
        tcam_entry_t *entry = &tcam->entries[i];
        
        if (!entry->valid) {
            continue;
        }
        
        /* 三态匹配：(key & mask) == (entry->key & mask) */
        if ((key & entry->mask) == (entry->key & entry->mask)) {
            *result = entry;
            entry->hit_count++;
            
            u64 end_tsc = __builtin_ia32_rdtsc();
            printf("[TCAM] Lookup hit: key=0x%08x matched entry[%u], cycles=%lu\n",
                   key, i, end_tsc - start_tsc);
            
            return CF_OK;
        }
    }
    
    u64 end_tsc = __builtin_ia32_rdtsc();
    printf("[TCAM] Lookup miss: key=0x%08x, cycles=%lu\n", key, end_tsc - start_tsc);
    
    return CF_ERROR;  /* 未找到 */
}

/*
 * 软件 Hash 表实现（对比用）
 */
cf_ret_t hash_table_init(hash_table_t *ht, u32 size) {
    if (!ht || size == 0) {
        return CF_EINVAL;
    }
    
    memset(ht, 0, sizeof(hash_table_t));
    
    ht->buckets = (hash_bucket_t *)calloc(size, sizeof(hash_bucket_t));
    if (!ht->buckets) {
        return CF_ENOMEM;
    }
    
    ht->size = size;
    ht->used = 0;
    
    printf("[Hash] Initialized: size=%u buckets\n", size);
    return CF_OK;
}

/* 简单的 Hash 函数 */
static inline u32 hash_func(u32 key, u32 size) {
    /* Knuth's multiplicative hash */
    return (key * 2654435761U) % size;
}

/*
 * Hash 表添加
 * 
 * 需要处理冲突：链表法或开放寻址法
 */
cf_ret_t hash_table_add(hash_table_t *ht, u32 key, void *value) {
    if (!ht) {
        return CF_EINVAL;
    }
    
    u32 hash = hash_func(key, ht->size);
    hash_bucket_t *bucket = &ht->buckets[hash];
    
    /* 检查是否已存在 */
    hash_node_t *node = bucket->head;
    while (node) {
        if (node->key == key) {
            node->value = value;  /* 更新 */
            return CF_OK;
        }
        node = node->next;
    }
    
    /* 添加新节点（链表头插入） */
    node = (hash_node_t *)malloc(sizeof(hash_node_t));
    if (!node) {
        return CF_ENOMEM;
    }
    
    node->key = key;
    node->value = value;
    node->next = bucket->head;
    bucket->head = node;
    bucket->count++;
    
    ht->used++;
    ht->collision_count += (bucket->count > 1) ? 1 : 0;
    
    printf("[Hash] Add: key=0x%08x, hash=%u, bucket_count=%u\n",
           key, hash, bucket->count);
    
    return CF_OK;
}

/*
 * Hash 表查找
 * 
 * 需要：
 * 1. 计算 Hash 值
 * 2. 访问对应桶
 * 3. 遍历链表（如果有冲突）
 */
cf_ret_t hash_table_lookup(hash_table_t *ht, u32 key, void **value) {
    if (!ht || !value) {
        return CF_EINVAL;
    }
    
    u64 start_tsc = __builtin_ia32_rdtsc();
    
    u32 hash = hash_func(key, ht->size);
    hash_bucket_t *bucket = &ht->buckets[hash];
    
    /* 遍历链表 */
    hash_node_t *node = bucket->head;
    u32 steps = 0;
    while (node) {
        steps++;
        if (node->key == key) {
            *value = node->value;
            
            u64 end_tsc = __builtin_ia32_rdtsc();
            printf("[Hash] Lookup hit: key=0x%08x, hash=%u, steps=%u, cycles=%lu\n",
                   key, hash, steps, end_tsc - start_tsc);
            
            return CF_OK;
        }
        node = node->next;
    }
    
    u64 end_tsc = __builtin_ia32_rdtsc();
    printf("[Hash] Lookup miss: key=0x%08x, cycles=%lu\n", key, end_tsc - start_tsc);
    
    return CF_ERROR;
}

/* 销毁 TCAM */
void tcam_destroy(tcam_table_t *tcam) {
    if (tcam && tcam->entries) {
        free(tcam->entries);
        memset(tcam, 0, sizeof(tcam_table_t));
    }
}

/* 销毁 Hash 表 */
void hash_table_destroy(hash_table_t *ht) {
    if (!ht || !ht->buckets) {
        return;
    }
    
    for (u32 i = 0; i < ht->size; i++) {
        hash_node_t *node = ht->buckets[i].head;
        while (node) {
            hash_node_t *next = node->next;
            free(node);
            node = next;
        }
    }
    
    free(ht->buckets);
    memset(ht, 0, sizeof(hash_table_t));
}

