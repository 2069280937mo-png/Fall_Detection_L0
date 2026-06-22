/*******************************************************************************
 * File Name: gpio_shared_irq.c
 * Description: GPIO Shared IRQ Mgr Implementation
 * Principle: Maintain CB table per Port, dispatch by IRQ status
 * Copyright 2026 Cypress Semiconductor Corporation
 * SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#include "gpio_shared_irq.h"
#include <string.h>
#include <stdio.h>

/* ============================================
 * Internal Data Structures
 * ============================================ */

/** Port IRQ Context */
typedef struct {
    IRQn_Type                       irqn;           /**< NVIC IRQ num */
    GPIO_PRT_Type                  *port_base;      /**< Port base */
    uint8_t                         port_num;       /**< Port num */
    bool                            is_initialized; /**< Init flag */
    gpio_shared_callback_entry_t    callbacks[GPIO_SHARED_MAX_CALLBACKS_PER_PORT]; /**< CB table */
} gpio_shared_port_context_t;

/** Module Global Context */
static struct {
    gpio_shared_port_context_t ports[GPIO_SHARED_MAX_PORTS];
    bool module_initialized;
} g_gpio_shared_ctx = {0};

/* ============================================
 * Internal Func Declarations
 * ============================================ */
static gpio_shared_port_context_t* get_port_context(uint8_t port_num);
static void gpio_shared_irq_handler(uint8_t port_idx);
static void gpio_shared_port9_irq_handler(void);

/* ============================================
 * 中断处理函数（硬件入口）
 * ============================================ */

/**
 * @brief Port 9 中断处理入口（硬件 ISR）
 * @details 这是 NVIC 直接调用的函数，由 startup 文件中的向量表指向
 */
static void gpio_shared_port9_irq_handler(void)
{
    gpio_shared_irq_handler(0);  /* Port 9 对应索引 0 */
}

/** IRQ dispatcher: check status, dispatch to CB */
static void gpio_shared_irq_handler(uint8_t port_idx)
{
    if (port_idx >= GPIO_SHARED_MAX_PORTS) {
        return;
    }

    gpio_shared_port_context_t *ctx = &g_gpio_shared_ctx.ports[port_idx];
    
    if (!ctx->is_initialized) {
        return;
    }

    uint32_t intr_status = GPIO_PRT_INTR(ctx->port_base);
    
    for (uint8_t i = 0; i < GPIO_SHARED_MAX_CALLBACKS_PER_PORT; i++) {
        gpio_shared_callback_entry_t *entry = &ctx->callbacks[i];
        
        if (entry->is_active && entry->callback != NULL) {
            uint8_t pin_num = entry->pin_num;
            
            if (intr_status & (1UL << pin_num)) {
                Cy_GPIO_ClearInterrupt(ctx->port_base, pin_num);
                entry->callback(pin_num, entry->user_data);
            }
        }
    }
}

/* ============================================
 * Internal Helper Funcs
 * ============================================ */

/** Get Port context by port num */
static gpio_shared_port_context_t* get_port_context(uint8_t port_num)
{
    for (uint8_t i = 0; i < GPIO_SHARED_MAX_PORTS; i++) {
        if (g_gpio_shared_ctx.ports[i].port_num == port_num && 
            g_gpio_shared_ctx.ports[i].is_initialized) {
            return &g_gpio_shared_ctx.ports[i];
        }
    }
    return NULL;
}

/** Find or create Port context */
static gpio_shared_port_context_t* init_port_context(uint8_t port_num, 
                                                      IRQn_Type irqn,
                                                      GPIO_PRT_Type *port_base)
{
    gpio_shared_port_context_t *ctx = get_port_context(port_num);
    if (ctx != NULL) {
        return ctx;
    }

    /* Find free slot */
    for (uint8_t i = 0; i < GPIO_SHARED_MAX_PORTS; i++) {
        if (!g_gpio_shared_ctx.ports[i].is_initialized) {
            ctx = &g_gpio_shared_ctx.ports[i];
            ctx->port_num = port_num;
            ctx->irqn = irqn;
            ctx->port_base = port_base;
            ctx->is_initialized = true;
            
            /* 清空回调表 */
            memset(ctx->callbacks, 0, sizeof(ctx->callbacks));
            
            return ctx;
        }
    }
    
    return NULL;  /* 没有空闲槽位 */
}

/* ============================================
 * Public API Implementation
 * ============================================ */

cy_rslt_t gpio_shared_irq_init(void)
{
    if (g_gpio_shared_ctx.module_initialized) {
        return CY_RSLT_SUCCESS;
    }

    memset(&g_gpio_shared_ctx, 0, sizeof(g_gpio_shared_ctx));
    g_gpio_shared_ctx.module_initialized = true;
    
    printf("[GPIO_SHR] Init OK\r\n");
    return CY_RSLT_SUCCESS;
}

cy_rslt_t gpio_shared_register_callback(uint8_t port_num, 
                                         uint8_t pin_num,
                                         gpio_shared_callback_t callback, 
                                         void *user_data)
{
    if (!g_gpio_shared_ctx.module_initialized) {
        printf("[GPIO_SHR] ERR: No init\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    if (pin_num >= GPIO_SHARED_MAX_CALLBACKS_PER_PORT || callback == NULL) {
        printf("[GPIO_SHR] ERR: Bad pin %d\r\n", pin_num);
        return CY_RSLT_TYPE_ERROR;
    }

    gpio_shared_port_context_t *ctx = get_port_context(port_num);
    if (ctx == NULL) {
        printf("[GPIO_SHR] ERR: P%d no init\r\n", port_num);
        return CY_RSLT_TYPE_ERROR;
    }

    gpio_shared_callback_entry_t *target_entry = NULL;
    
    for (uint8_t i = 0; i < GPIO_SHARED_MAX_CALLBACKS_PER_PORT; i++) {
        if (ctx->callbacks[i].is_active && ctx->callbacks[i].pin_num == pin_num) {
            target_entry = &ctx->callbacks[i];
            break;
        }
        if (target_entry == NULL && !ctx->callbacks[i].is_active) {
            target_entry = &ctx->callbacks[i];
        }
    }

    if (target_entry == NULL) {
        printf("[GPIO_SHR] ERR: P%d[%d] no slot\r\n", port_num, pin_num);
        return CY_RSLT_TYPE_ERROR;
    }

    target_entry->pin_num = pin_num;
    target_entry->callback = callback;
    target_entry->user_data = user_data;
    target_entry->is_active = true;

    printf("[GPIO_SHR] Reg OK: P%d[%d]\r\n", port_num, pin_num);
    return CY_RSLT_SUCCESS;
}

cy_rslt_t gpio_shared_unregister_callback(uint8_t port_num, uint8_t pin_num)
{
    if (!g_gpio_shared_ctx.module_initialized) {
        return CY_RSLT_TYPE_ERROR;
    }

    gpio_shared_port_context_t *ctx = get_port_context(port_num);
    if (ctx == NULL) {
        return CY_RSLT_TYPE_ERROR;
    }

    for (uint8_t i = 0; i < GPIO_SHARED_MAX_CALLBACKS_PER_PORT; i++) {
        if (ctx->callbacks[i].is_active && ctx->callbacks[i].pin_num == pin_num) {
            ctx->callbacks[i].is_active = false;
            ctx->callbacks[i].callback = NULL;
            ctx->callbacks[i].user_data = NULL;
            printf("[GPIO_SHR] Unreg: P%d[%d]\r\n", port_num, pin_num);
            return CY_RSLT_SUCCESS;
        }
    }

    return CY_RSLT_TYPE_ERROR;
}

cy_rslt_t gpio_shared_enable_interrupt(uint8_t port_num, uint8_t pin_num)
{
    if (!g_gpio_shared_ctx.module_initialized) {
        return CY_RSLT_TYPE_ERROR;
    }

    gpio_shared_port_context_t *ctx = get_port_context(port_num);
    if (ctx == NULL) {
        return CY_RSLT_TYPE_ERROR;
    }

    gpio_shared_callback_entry_t *entry = NULL;
    for (uint8_t i = 0; i < GPIO_SHARED_MAX_CALLBACKS_PER_PORT; i++) {
        if (ctx->callbacks[i].is_active && ctx->callbacks[i].pin_num == pin_num) {
            entry = &ctx->callbacks[i];
            break;
        }
    }

    if (entry == NULL) {
        printf("[GPIO_SHR] ERR: P%d[%d] no CB\r\n", port_num, pin_num);
        return CY_RSLT_TYPE_ERROR;
    }

    /* Reg NVIC ISR (only once) */
    static bool nvic_registered = false;
    if (!nvic_registered) {
        cy_stc_sysint_t irq_cfg = {
            .intrSrc = ctx->irqn,
            .intrPriority = 3
        };
        
        cy_israddress isr_handler = (ctx->port_num == 9) ? 
                                    gpio_shared_port9_irq_handler : NULL;
        
        if (isr_handler == NULL) {
            return CY_RSLT_TYPE_ERROR;
        }

        Cy_SysInt_Init(&irq_cfg, isr_handler);
        NVIC_EnableIRQ(ctx->irqn);
        nvic_registered = true;
        printf("[GPIO_SHR] NVIC en: P%d (IRQ=%d)\r\n", port_num, ctx->irqn);
    }

    /* Enable GPIO pin IRQ mask */
    Cy_GPIO_SetInterruptMask(ctx->port_base, pin_num, 1);
    printf("[GPIO_SHR] En: P%d[%d]\r\n", port_num, pin_num);

    return CY_RSLT_SUCCESS;
}

cy_rslt_t gpio_shared_disable_interrupt(uint8_t port_num, uint8_t pin_num)
{
    gpio_shared_port_context_t *ctx = get_port_context(port_num);
    if (ctx == NULL) {
        return CY_RSLT_TYPE_ERROR;
    }

    Cy_GPIO_SetInterruptMask(ctx->port_base, pin_num, 0);
    printf("[GPIO_SHR] Dis: P%d[%d]\r\n", port_num, pin_num);

    return CY_RSLT_SUCCESS;
}

cy_rslt_t gpio_shared_setup(const gpio_shared_pin_cfg_t *pin_cfg,
                            gpio_shared_callback_t callback,
                            void *user_data)
{
    if (pin_cfg == NULL || callback == NULL) {
        return CY_RSLT_TYPE_ERROR;
    }

    cy_rslt_t result;

    /* Step 1: Init module */
    if (!g_gpio_shared_ctx.module_initialized) {
        result = gpio_shared_irq_init();
        if (result != CY_RSLT_SUCCESS) {
            return result;
        }
    }

    /* Step 2: Get/create Port context */
    gpio_shared_port_context_t *ctx = init_port_context(
        pin_cfg->port_num, 
        pin_cfg->irqn, 
        pin_cfg->port
    );
    
    if (ctx == NULL) {
        printf("[GPIO_SHR] ERR: P%d ctx fail\r\n", pin_cfg->port_num);
        return CY_RSLT_TYPE_ERROR;
    }

    /* Step 3: Cfg GPIO pin */
    cy_stc_gpio_pin_config_t pin_config = {
        .outVal = 0,
        .driveMode = pin_cfg->drive_mode,
        .hsiom = HSIOM_SEL_GPIO,
        .intEdge = pin_cfg->intr_edge,
        .intMask = 0,
        .vtrip = CY_GPIO_VTRIP_CMOS,
        .slewRate = CY_GPIO_SLEW_FAST,
        .driveSel = CY_GPIO_DRIVE_1_2,
        .vregEn = 0,
        .ibufMode = 0,
        .vtripSel = 0,
        .vrefSel = 0,
        .vohSel = 0
    };

    result = Cy_GPIO_Pin_Init(pin_cfg->port, pin_cfg->pin_num, &pin_config);
    if (result != CY_RSLT_SUCCESS) {
        printf("[GPIO_SHR] ERR: P%d[%d] init fail\r\n", 
               pin_cfg->port_num, pin_cfg->pin_num);
        return result;
    }

    /* Step 4: Reg CB */
    result = gpio_shared_register_callback(
        pin_cfg->port_num, 
        pin_cfg->pin_num, 
        callback, 
        user_data
    );
    
    if (result != CY_RSLT_SUCCESS) {
        return result;
    }

    /* Step 5: Clear pending IRQ */
    Cy_GPIO_ClearInterrupt(pin_cfg->port, pin_cfg->pin_num);

    /* Step 6: En IRQ */
    result = gpio_shared_enable_interrupt(pin_cfg->port_num, pin_cfg->pin_num);
    
    if (result == CY_RSLT_SUCCESS) {
        printf("[GPIO_SHR] OK: P%d[%d] e=%d\r\n", 
               pin_cfg->port_num, pin_cfg->pin_num, pin_cfg->intr_edge);
    }

    return result;
}

cy_rslt_t gpio_shared_get_interrupt_status(uint8_t port_num, uint8_t *pin_mask)
{
    if (pin_mask == NULL) {
        return CY_RSLT_TYPE_ERROR;
    }

    gpio_shared_port_context_t *ctx = get_port_context(port_num);
    if (ctx == NULL) {
        return CY_RSLT_TYPE_ERROR;
    }

    uint32_t intr_status = GPIO_PRT_INTR(ctx->port_base);
    *pin_mask = (uint8_t)(intr_status & 0xFF);

    return CY_RSLT_SUCCESS;
}

/* ============================================
 * Debug/Diag Funcs
 * ============================================ */

#ifdef GPIO_SHARED_DEBUG
/**
 * @brief 打印当前注册状态（调试用）
 */
void gpio_shared_dump_status(void)
{
    printf("\r\n======== GPIO_SHR Status ========\r\n");
    printf("Init: %s\r\n", 
           g_gpio_shared_ctx.module_initialized ? "Y" : "N");
    
    for (uint8_t i = 0; i < GPIO_SHARED_MAX_PORTS; i++) {
        gpio_shared_port_context_t *ctx = &g_gpio_shared_ctx.ports[i];
        
        if (!ctx->is_initialized) {
            continue;
        }
        
        printf("\r\nP%d (IRQ=%d):\r\n", ctx->port_num, ctx->irqn);
        
        for (uint8_t j = 0; j < GPIO_SHARED_MAX_CALLBACKS_PER_PORT; j++) {
            gpio_shared_callback_entry_t *entry = &ctx->callbacks[j];
            
            if (entry->is_active) {
                printf("  [%d]: ACT, CB=%p\r\n",
                       entry->pin_num, 
                       (void*)entry->callback);
            }
        }
    }
    printf("=================================\r\n\r\n");
}
#endif /* GPIO_SHARED_DEBUG */
