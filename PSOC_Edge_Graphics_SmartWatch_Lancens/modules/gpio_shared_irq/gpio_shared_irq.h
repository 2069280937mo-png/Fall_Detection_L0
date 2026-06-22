/*******************************************************************************
 * File Name: gpio_shared_irq.h
 * Description: GPIO Shared IRQ Mgr - Multi-pin sharing one IRQ vector
 * Usage: P9[0] PPG_INT, P9[1] LSM6DS3TR_INT share ioss_interrupts_gpio_9_IRQn
 * Copyright 2026 Cypress Semiconductor Corporation
 * SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#ifndef GPIO_SHARED_IRQ_H
#define GPIO_SHARED_IRQ_H

#include "cy_pdl.h"
#include "cybsp.h"
#include "cy_gpio.h"
#include "cy_sysint.h"

#if defined(__cplusplus)
extern "C" {
#endif

/* ============================================
 * Const Defs
 * ============================================ */

/** Max callbacks per Port */
#define GPIO_SHARED_MAX_CALLBACKS_PER_PORT  8U

/** Max shared Ports */
#define GPIO_SHARED_MAX_PORTS               1U

/* ============================================
 * Type Defs
 * ============================================ */

/** GPIO IRQ CB func type */
typedef void (*gpio_shared_callback_t)(uint8_t pin_num, void *user_data);

/** GPIO Shared IRQ Cfg Struct */
typedef struct {
    GPIO_PRT_Type   *port;              /**< Port base addr */
    uint8_t          port_num;          /**< Port num (e.g. 9=P9) */
    uint8_t          pin_num;           /**< Pin num (0-7) */
    IRQn_Type        irqn;              /**< NVIC IRQ num */
    uint8_t          intr_priority;     /**< IRQ prio (0-7) */
    uint32_t         intr_edge;         /**< Trigger edge (CY_GPIO_INTR_xxx) */
    uint32_t         drive_mode;        /**< Drive mode (CY_GPIO_DM_xxx) */
} gpio_shared_pin_cfg_t;

/** GPIO Shared IRQ CB Entry */
typedef struct {
    uint8_t                  pin_num;       /**< Pin num */
    gpio_shared_callback_t   callback;      /**< CB func */
    void                    *user_data;     /**< User data */
    bool                     is_active;     /**< Active flag */
} gpio_shared_callback_entry_t;

/* ============================================
 * Func Declarations
 * ============================================ */

/** Init GPIO shared IRQ module */
cy_rslt_t gpio_shared_irq_init(void);

/** Reg CB for pin */
cy_rslt_t gpio_shared_register_callback(uint8_t port_num, 
                                         uint8_t pin_num,
                                         gpio_shared_callback_t callback, 
                                         void *user_data);

/** Unreg CB for pin */
cy_rslt_t gpio_shared_unregister_callback(uint8_t port_num, uint8_t pin_num);

/** Enable pin IRQ */
cy_rslt_t gpio_shared_enable_interrupt(uint8_t port_num, uint8_t pin_num);

/** Disable pin IRQ */
cy_rslt_t gpio_shared_disable_interrupt(uint8_t port_num, uint8_t pin_num);

/** One-shot setup: cfg pin + reg CB + en IRQ 
 *  Example:
 *    gpio_shared_pin_cfg_t cfg = GPIO_SHARED_LSM6DS3TR_INT_CFG_DEFAULT;
 *    gpio_shared_setup(&cfg, my_callback, NULL);
 */
cy_rslt_t gpio_shared_setup(const gpio_shared_pin_cfg_t *pin_cfg,
                            gpio_shared_callback_t callback,
                            void *user_data);

/** Get Port IRQ status (which pin triggered)
 * @param[out] pin_mask   引脚中断状态位掩码 (bit0=pin0, bit1=pin1...)
 * 
 * @return cy_rslt_t
 *         - CY_RSLT_SUCCESS: 获取成功
 *         - CY_RSLT_TYPE_ERROR: 参数错误
 */
cy_rslt_t gpio_shared_get_interrupt_status(uint8_t port_num, uint8_t *pin_mask);

/**
 * @brief 清除指定引脚的中断标志
 * @details 手动清除 GPIO 中断标志位
 * 
 * @param[in] port       GPIO Port 基地址
 * @param[in] pin_num    Pin num
 */
static inline void gpio_shared_clear_interrupt(GPIO_PRT_Type *port, uint8_t pin_num)
{
    Cy_GPIO_ClearInterrupt(port, pin_num);
}

/** Read pin level: 0=Low, non0=High */
static inline uint8_t gpio_shared_read_pin(GPIO_PRT_Type *port, uint8_t pin_num)
{
    return Cy_GPIO_Read(port, pin_num);
}

/* ============================================
 * Pre-defined Port Config Macros
 * ============================================ */

/** Port 9 Shared IRQ (PPG + LSM6DS3TR) */
#define GPIO_SHARED_PORT9_IRQN          ioss_interrupts_gpio_9_IRQn
#define GPIO_SHARED_PORT9_BASE          GPIO_PRT9

/** PPG_INT (P9[0]) Default Cfg */
#define GPIO_SHARED_PPG_INT_CFG_DEFAULT {   \
    .port = GPIO_PRT9,                      \
    .port_num = 9,                          \
    .pin_num = 0,                           \
    .irqn = ioss_interrupts_gpio_9_IRQn,    \
    .intr_priority = 3,                     \
    .intr_edge = CY_GPIO_INTR_FALLING,      \
    .drive_mode = CY_GPIO_DM_HIGHZ          \
}

/** LSM6DS3TR_INT (P9[1]) Default Cfg */
#define GPIO_SHARED_LSM6DS3TR_INT_CFG_DEFAULT { \
    .port = GPIO_PRT9,                          \
    .port_num = 9,                              \
    .pin_num = 1,                               \
    .irqn = ioss_interrupts_gpio_9_IRQn,        \
    .intr_priority = 3,                         \
    .intr_edge = CY_GPIO_INTR_RISING,           \
    .drive_mode = CY_GPIO_DM_PULLUP            \
}

#if defined(__cplusplus)
}
#endif

#endif /* GPIO_SHARED_IRQ_H */
