#ifndef COREFORWARD_TYPES_H
#define COREFORWARD_TYPES_H

#include <stdint.h>
#include <stdbool.h>

/* 基础类型定义 */
typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

/* 返回值定义 */
typedef enum {
    CF_OK = 0,
    CF_ERROR = -1,
    CF_ENOMEM = -2,
    CF_EINVAL = -3,
    CF_EBUSY = -4,
    CF_EAGAIN = -5
} cf_ret_t;

/* 报文描述符 - 64字节对齐 */
typedef struct __attribute__((aligned(64))) {
    void *data;              /* 报文数据指针 */
    u32 len;                 /* 报文长度 */
    u32 port;                /* 入端口 */
    u64 timestamp;           /* 时间戳 */
    u32 flow_hash;           /* 流哈希值 */
    u32 flags;               /* 标志位 */
    void *priv;              /* 私有数据 */
    u8 padding[24];          /* 填充到64字节 */
} pkt_desc_t;

/* 硬件表项类型 */
typedef enum {
    HW_ENTRY_MAC = 0,
    HW_ENTRY_ROUTE,
    HW_ENTRY_ACL,
    HW_ENTRY_MAX
} hw_entry_type_t;

#endif /* COREFORWARD_TYPES_H */

