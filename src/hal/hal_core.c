#include "hal/hal_interface.h"
#include <stdlib.h>
#include <string.h>

/* 全局 HAL 驱动注册表 */
static hal_ops_t *hal_drivers[CHIP_UNKNOWN] = {NULL};

/* 外部驱动声明 */
extern hal_ops_t* get_broadcom_hal_ops(void);

/* 注册 HAL 驱动 */
cf_ret_t hal_register_driver(chip_type_t type, hal_ops_t *ops) {
    if (type >= CHIP_UNKNOWN || !ops) {
        return CF_EINVAL;
    }
    
    hal_drivers[type] = ops;
    return CF_OK;
}

/* 初始化 HAL */
cf_ret_t hal_init(hal_context_t *ctx, chip_type_t type) {
    if (!ctx || type >= CHIP_UNKNOWN) {
        return CF_EINVAL;
    }
    
    memset(ctx, 0, sizeof(hal_context_t));
    ctx->chip_type = type;
    
    /* 自动注册驱动（如果未注册） */
    if (!hal_drivers[CHIP_BROADCOM]) {
        hal_register_driver(CHIP_BROADCOM, get_broadcom_hal_ops());
    }
    
    /* 获取驱动操作表 */
    ctx->ops = hal_drivers[type];
    if (!ctx->ops) {
        return CF_ERROR;
    }
    
    /* 分配芯片上下文 */
    switch (type) {
        case CHIP_BROADCOM:
            ctx->chip_ctx = malloc(256);  /* 根据实际需要调整 */
            break;
        case CHIP_MARVELL:
            ctx->chip_ctx = malloc(256);
            break;
        default:
            return CF_EINVAL;
    }
    
    if (!ctx->chip_ctx) {
        return CF_ENOMEM;
    }
    
    /* 调用驱动初始化 */
    return ctx->ops->init(ctx->chip_ctx);
}

/* 销毁 HAL */
void hal_destroy(hal_context_t *ctx) {
    if (!ctx) {
        return;
    }
    
    if (ctx->ops && ctx->ops->destroy) {
        ctx->ops->destroy(ctx->chip_ctx);
    }
    
    if (ctx->chip_ctx) {
        free(ctx->chip_ctx);
    }
    
    memset(ctx, 0, sizeof(hal_context_t));
}

