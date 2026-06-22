/*******************************************************************************
 * @file        uart_clock_sync_cm33ns.c
 * @brief       CM33 UART 时钟同步模块实现
 * @version     1.0.0
 * @date        2026-03-04
 * 
 * @details     CM33 运行在 200MHz (HF0)，CM55 运行在 400MHz
 *              当 CM55 切换功耗时，CM33 需要保持自己的 UART 分频值
 ******************************************************************************/

#include "uart_clock_sync_cm33ns.h"
#include "main.h"
#include "cybsp.h"
#include "cy_sysclk.h"
#include <stdio.h>
#include "log_control_cm33ns.h"

#if ENABLE_CORE_DATA_EXCHANGE_cm33ns
#include "core_data_exchange_cm33ns.h"
#endif

#if ENABLE_HIBERNATE_SHUTDOWN
#include "hibernate_shutdown_cm33ns.h"
#endif

/* 
 * CM33 UART 分频值 - 基于 CM33 实际时钟 (200MHz HF0)
 * CM33 使用 HF0 = 200MHz (400MHz / 2)，不随 CM55 频率变化
 * 
 * 波特率 115200，oversample 14，需要 UART 时钟 1.6128 MHz
 * 分频值 = 200MHz / 1.6128MHz = 124
 */
#define CM33_UART_DIV_HP_200MHZ     124U  /* 200MHz / 1.6128MHz = 124 */

/**
 * @brief UART 分频器更新回调函数
 * @note 注册到 core_data_exchange 模块，当 CM55 切换功耗时调用
 *       关键：忽略 CM55 传来的分频值（基于 400MHz），使用 CM33 自己的值（基于 200MHz）
 */
static void cm33ns_uart_update_divider_cb(core_power_state_t new_state,
                                           core_power_state_t old_state,
                                           uint8_t uart_divider_from_cm55)
{
#if ENABLE_HIBERNATE_SHUTDOWN
    /* Hibernate 状态分发：优先处理外设关闭，跳过 UART 分频 */
    if (new_state == CORE_POWER_STATE_HIBERNATE) {
        cm33ns_hibernate_shutdown_cb(new_state, old_state, uart_divider_from_cm55);
        return;
    }
#endif

    /* 忽略 CM55 传来的分频值，CM33 始终使用 200MHz 对应的值 */
    (void)uart_divider_from_cm55;
    (void)new_state;  /* CM33 时钟不随 CM55 功耗状态变化 */
    (void)old_state;
    
    uint32_t cm33_sysclk = Cy_SysClk_ClkHfGetFrequency(CY_CFG_SYSCLK_CLKHF0);
    
    LOG_INFO_CM33NS("[CM33] UART sync: SysClk=%lu MHz, using divider=%d\r\n", 
           cm33_sysclk / 1000000, CM33_UART_DIV_HP_200MHZ);

    /* 等待当前 UART 传输完成 */
    while (!Cy_SCB_UART_IsTxComplete(CYBSP_DEBUG_UART_HW));
    Cy_SysLib_Delay(2);

    /* 更新分频器：禁用 -> 设置 -> 启用 */
    Cy_SysClk_PeriPclkDisableDivider(
        (en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM,
        CYBSP_DEBUG_UART_CLK_DIV_HW,
        CYBSP_DEBUG_UART_CLK_DIV_NUM);
    
    Cy_SysClk_PeriPclkSetDivider(
        (en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM,
        CYBSP_DEBUG_UART_CLK_DIV_HW,
        CYBSP_DEBUG_UART_CLK_DIV_NUM,
        CM33_UART_DIV_HP_200MHZ);
    
    Cy_SysClk_PeriPclkEnableDivider(
        (en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM,
        CYBSP_DEBUG_UART_CLK_DIV_HW,
        CYBSP_DEBUG_UART_CLK_DIV_NUM);

    LOG_INFO_CM33NS("[CM33] UART divider updated to %d\r\n", CM33_UART_DIV_HP_200MHZ);
}

cy_rslt_t uart_clock_sync_cm33ns_init(void)
{
    cy_rslt_t result = CY_RSLT_SUCCESS;
    
#if ENABLE_CORE_DATA_EXCHANGE_cm33ns
    /* 新版：注册到 core_data_exchange 模块 */
    result = core_data_exchange_cm33ns_register_power_cb(
        cm33ns_uart_update_divider_cb);
    
    if (result != CY_RSLT_SUCCESS) {
        LOG_ERROR_CM33NS("[CM33] Failed to register UART callback (new API)\r\n");
        return result;
    }
    LOG_INFO_CM33NS("[CM33] UART clock sync registered (core_data_exchange)\r\n");

#else
    LOG_INFO_CM33NS("[CM33] WARNING: No IPC API enabled for UART sync\r\n");
#endif
    
    return CY_RSLT_SUCCESS;
}

cy_rslt_t uart_clock_sync_apply_correct_divider(void)
{
    uint32_t cm33_sysclk = Cy_SysClk_ClkHfGetFrequency(CY_CFG_SYSCLK_CLKHF0);
    
    LOG_INFO_CM33NS("[CM33] Applying correct UART divider: %d for %lu MHz\r\n", 
           CM33_UART_DIV_HP_200MHZ, cm33_sysclk / 1000000);

    /* 等待当前 UART 传输完成 */
    while (!Cy_SCB_UART_IsTxComplete(CYBSP_DEBUG_UART_HW));
    Cy_SysLib_Delay(2);

    /* 更新分频器 */
    Cy_SysClk_PeriPclkDisableDivider(
        (en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM,
        CYBSP_DEBUG_UART_CLK_DIV_HW,
        CYBSP_DEBUG_UART_CLK_DIV_NUM);
    
    Cy_SysClk_PeriPclkSetDivider(
        (en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM,
        CYBSP_DEBUG_UART_CLK_DIV_HW,
        CYBSP_DEBUG_UART_CLK_DIV_NUM,
        CM33_UART_DIV_HP_200MHZ);
    
    Cy_SysClk_PeriPclkEnableDivider(
        (en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM,
        CYBSP_DEBUG_UART_CLK_DIV_HW,
        CYBSP_DEBUG_UART_CLK_DIV_NUM);

    return CY_RSLT_SUCCESS;
}

