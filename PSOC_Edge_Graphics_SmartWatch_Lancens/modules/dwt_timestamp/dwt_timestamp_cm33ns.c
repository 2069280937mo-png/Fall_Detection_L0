/*******************************************************************************
 * @file        dwt_timestamp_cm33ns.c
 * @brief       CM33-NS FreeRTOS Run-Time Stats 时基实现
 * @details     使用 FreeRTOS Tick Count 作为时基，避免 DWT 32 位溢出导致统计失真。
 *              FreeRTOS vTaskGetRunTimeStats 要求计数器在系统运行期间单调递增、
 *              不回零；DWT_CYCCNT 每 14.3 秒溢出回零，不满足该要求。
 ******************************************************************************/

#include "FreeRTOS.h"
#include "task.h"

/*******************************************************************************
* Function Name: setup_run_time_stats_timer
********************************************************************************
* @brief  Run-Time Stats 时基初始化（无需额外操作，Tick 由 FreeRTOS 维护）
*******************************************************************************/
void setup_run_time_stats_timer(void)
{
    /* FreeRTOS Tick 已在内核启动时自动运行 */
}

/*******************************************************************************
* Function Name: get_run_time_counter_value
********************************************************************************
* @brief  返回当前 FreeRTOS Tick Count，供 Run-Time Stats 使用
* @note   32 位 Tick 在 1kHz 下约 49.7 天溢出一次，远满足统计需求
*******************************************************************************/
uint32_t get_run_time_counter_value(void)
{
    return xTaskGetTickCount();
}
