#ifndef COREFORWARD_HAL_INTERFACE_H
#define COREFORWARD_HAL_INTERFACE_H

#include "common/types.h"

/* 硬件芯片类型 */
typedef enum {
    CHIP_BROADCOM,
    CHIP_MARVELL,
    CHIP_CUSTOM,
    CHIP_UNKNOWN
} chip_type_t;

/* MAC 地址表项 */
typedef struct {
    u8 mac[6];
    u16 vlan;
    u32 port;
    u32 flags;
} mac_entry_t;

/* 路由表项 */
typedef struct {
    u32 dest_ip;
    u32 mask;
    u32 next_hop;
    u32 port;
} route_entry_hw_t;

/* HAL 操作接口 */
typedef struct hal_ops {
    /* 初始化 */
    cf_ret_t (*init)(void *chip_ctx);
    
    /* 销毁 */
    void (*destroy)(void *chip_ctx);
    
    /* MAC 表操作 */
    cf_ret_t (*mac_add)(void *chip_ctx, mac_entry_t *entry);
    cf_ret_t (*mac_del)(void *chip_ctx, mac_entry_t *entry);
    cf_ret_t (*mac_lookup)(void *chip_ctx, u8 *mac, u16 vlan, mac_entry_t *entry);
    
    /* 路由表操作 */
    cf_ret_t (*route_add)(void *chip_ctx, route_entry_hw_t *entry);
    cf_ret_t (*route_del)(void *chip_ctx, route_entry_hw_t *entry);
    cf_ret_t (*route_lookup)(void *chip_ctx, u32 dest_ip, route_entry_hw_t *entry);
    
    /* 硬件表项溢出处理 */
    cf_ret_t (*handle_overflow)(void *chip_ctx, hw_entry_type_t type);
    
} hal_ops_t;

/* HAL 上下文 */
typedef struct {
    chip_type_t chip_type;
    void *chip_ctx;
    hal_ops_t *ops;
} hal_context_t;

/* 注册 HAL 驱动 */
cf_ret_t hal_register_driver(chip_type_t type, hal_ops_t *ops);

/* 初始化 HAL */
cf_ret_t hal_init(hal_context_t *ctx, chip_type_t type);

/* 销毁 HAL */
void hal_destroy(hal_context_t *ctx);

#endif /* COREFORWARD_HAL_INTERFACE_H */

