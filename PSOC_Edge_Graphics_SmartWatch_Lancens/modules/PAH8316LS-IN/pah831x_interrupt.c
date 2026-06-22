/*******************************************************************************
 * @file        pah831x_interrupt.c
 * @brief       PAH831X PPG传感器共享中断支持
 * @details     当PPG工作在中断模式(PAH831X_WORK_DRI)时，使用此模块配置GPIO中断
 *              通过gpio_shared_irq模块与LSM6DS3TR共享P9中断
 ******************************************************************************/

#include "pah831x_interrupt.h"
#include "gpio_shared_irq.h"
#include "pah_sensor/pah831x_main.h"  /* for pah_interrupt_handle() */
#include "cycfg_pins.h"
#include <stdio.h>

/* PPG中断回调函数 */
static void ppg_interrupt_callback(uint8_t pin_num, void *user_data)
{
    (void)pin_num;      /* Should be 0 for P9[0] */
    (void)user_data;    /* Not used */
    
    /* Call PAH831X main module interrupt handler */
    pah_interrupt_handle();
    
    /* Debug output */
    // printf("[PPG] Interrupt triggered on P9[%d]\r\n", pin_num);
}

/*******************************************************************************
 * @fn          cy_rslt_t pah831x_interrupt_init(void)
 *******************************************************************************
 * @brief       初始化PPG中断（使用共享IRQ模块）
 * @details     注册P9[0]的GPIO中断，与LSM6DS3TR共享ioss_interrupts_gpio_9_IRQn
 * @return      cy_rslt_t
 ******************************************************************************/
cy_rslt_t pah831x_interrupt_init(void)
{
    printf("[PPG] Initializing interrupt using shared IRQ module...\r\n");

    /* Use default configuration for PPG_INT (P9[0]) */
    gpio_shared_pin_cfg_t ppg_cfg = GPIO_SHARED_PPG_INT_CFG_DEFAULT;
    
    /* Register interrupt callback */
    cy_rslt_t result = gpio_shared_setup(&ppg_cfg, ppg_interrupt_callback, NULL);

    if (result == CY_RSLT_SUCCESS) {
        printf("[PPG] Interrupt initialized successfully on P9[0]\r\n");
    } else {
        printf("[PPG] ERROR: Failed to initialize interrupt (0x%08X)\r\n", result);
    }

    return result;
}

/*******************************************************************************
 * @fn          cy_rslt_t pah831x_interrupt_deinit(void)
 *******************************************************************************
 * @brief       反初始化PPG中断
 ******************************************************************************/
cy_rslt_t pah831x_interrupt_deinit(void)
{
    /* Unregister callback and disable interrupt */
    gpio_shared_unregister_callback(9, 0);  /* Port 9, Pin 0 */
    printf("[PPG] Interrupt deinitialized\r\n");
    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          cy_rslt_t pah831x_interrupt_enable(void)
 *******************************************************************************
 * @brief       启用PPG中断
 ******************************************************************************/
cy_rslt_t pah831x_interrupt_enable(void)
{
    return gpio_shared_enable_interrupt(9, 0);
}

/*******************************************************************************
 * @fn          cy_rslt_t pah831x_interrupt_disable(void)
 *******************************************************************************
 * @brief       禁用PPG中断
 ******************************************************************************/
cy_rslt_t pah831x_interrupt_disable(void)
{
    return gpio_shared_disable_interrupt(9, 0);
}
