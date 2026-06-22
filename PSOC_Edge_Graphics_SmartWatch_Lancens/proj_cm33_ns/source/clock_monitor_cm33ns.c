/*******************************************************************************
 * @file        clock_monitor_cm33ns.c
 * @brief       CM33 时钟监控任务 - 用于诊断 UART 乱码问题
 * @version     1.0.0
 * @date        2026-03-04
 ******************************************************************************/

#include "clock_monitor_cm33ns.h"
#include "cybsp.h"
#include "cy_sysclk.h"
#include <stdio.h>
#include "log_control_cm33ns.h"

/* FreeRTOS 头文件 */
#include "FreeRTOS.h"
#include "task.h"

/* 任务句柄 */
static TaskHandle_t clock_monitor_task_handle = NULL;

/* 
 * 读取 UART 当前分频值的辅助函数
 * CM33 使用 200MHz，正确分频值应该是 124
 */
static uint32_t read_uart_divider(void)
{
    /* 实际读取分频值 */
    uint32_t div = Cy_SysClk_PeriPclkGetDivider(
        (en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM,
        CYBSP_DEBUG_UART_CLK_DIV_HW,
        CYBSP_DEBUG_UART_CLK_DIV_NUM);
    return div;
}

/**
 * @brief 时钟监控任务
 * @param pvParameters 任务参数（未使用）
 */
static void clock_monitor_task(void *pvParameters)
{
    (void)pvParameters;
    
    /* 等待系统稳定 */
    vTaskDelay(pdMS_TO_TICKS(1000));
    
    LOG_INFO_CM33NS("[CLK_MON] Clock Monitor Task Started\r\n");
    LOG_INFO_CM33NS("[CLK_MON] Will print clock info every 1 second\r\n\n");
    
    for (;;)
    {
        /* 获取各个时钟的频率 */
        uint32_t clk_hf0_freq = Cy_SysClk_ClkHfGetFrequency(0U);  /* HF0 - CM33 通常使用这个 */
        uint32_t clk_hf1_freq = Cy_SysClk_ClkHfGetFrequency(1U);  /* HF1 - CM55 通常使用这个 */
        uint32_t clk_hf3_freq = Cy_SysClk_ClkHfGetFrequency(3U);  /* HF3 */
        uint32_t sys_core_clock = SystemCoreClock;                 /* 系统核心时钟 */
        
        /* 计算 UART 实际时钟 */
        uint32_t uart_div = read_uart_divider();
        uint32_t uart_input_clk = clk_hf0_freq;  /* UART 连接到 HF0 */
        
        /* 
         * UART 波特率计算：
         * Baud = (UART Input Clock) / Divider / Oversample
         * Oversample = 14 (从 BSP 配置)
         */
        
        LOG_INFO_CM33NS("[CLK_MON] ========================================\r\n");
        LOG_INFO_CM33NS("[CLK_MON] HF0 (CM33) : %lu Hz (%lu MHz)\r\n", 
               clk_hf0_freq, clk_hf0_freq / 1000000);
        LOG_INFO_CM33NS("[CLK_MON] HF1 (CM55) : %lu Hz (%lu MHz)\r\n", 
               clk_hf1_freq, clk_hf1_freq / 1000000);
        LOG_INFO_CM33NS("[CLK_MON] HF3        : %lu Hz (%lu MHz)\r\n", 
               clk_hf3_freq, clk_hf3_freq / 1000000);
        LOG_INFO_CM33NS("[CLK_MON] SysCoreClk : %lu Hz (%lu MHz)\r\n", 
               sys_core_clock, sys_core_clock / 1000000);
        LOG_INFO_CM33NS("[CLK_MON] UART Div   : %lu (should be 124 for 200MHz)\r\n", uart_div);
        LOG_INFO_CM33NS("[CLK_MON] Expected   : 115200 baud @ oversample=14\r\n");
        
        /* 计算实际波特率 */
        if (uart_div > 0) {
            uint32_t actual_baud = uart_input_clk / uart_div / 14;
            uint32_t expected_div = uart_input_clk / 115200 / 14;
            LOG_INFO_CM33NS("[CLK_MON] Actual baud: ~%lu baud\r\n", actual_baud);
            LOG_INFO_CM33NS("[CLK_MON] Expected div: %lu for 115200 baud\r\n", expected_div);
            
            if (actual_baud > 115500 || actual_baud < 114900) {
                LOG_WARNING_CM33NS("[CLK_MON] Baud rate mismatch! Check divider.\r\n");
            } else {
                LOG_INFO_CM33NS("[CLK_MON] OK: Baud rate correct\r\n");
            }
        }
        
        LOG_INFO_CM33NS("[CLK_MON] ========================================\r\n\n");
        
        /* 每秒打印一次 */
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

/**
 * @brief 初始化时钟监控任务
 * @return cy_rslt_t 成功返回 CY_RSLT_SUCCESS
 */
cy_rslt_t clock_monitor_init(void)
{
    if (clock_monitor_task_handle != NULL) {
        return CY_RSLT_SUCCESS;  /* 已经初始化 */
    }
    
    BaseType_t result = xTaskCreate(
        clock_monitor_task,
        "ClockMon",
        1024U,                          /* 栈大小 */
        NULL,                           /* 参数 */
        tskIDLE_PRIORITY + 1,           /* 优先级（低优先级） */
        &clock_monitor_task_handle
    );
    
    if (result != pdPASS) {
        LOG_ERROR_CM33NS("[CLK_MON] Failed to create task\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
    
    return CY_RSLT_SUCCESS;
}
