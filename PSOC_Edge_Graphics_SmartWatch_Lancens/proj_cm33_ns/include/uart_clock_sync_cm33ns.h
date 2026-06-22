/*******************************************************************************
 * @file        uart_clock_sync_cm33ns.h
 * @brief       CM33 UART 时钟同步模块头文件
 * @version     1.0.0
 * @date        2026-03-04
 * 
 * @details     处理 CM33 与 CM55 之间的 UART 分频器同步
 *              由于 CM33 运行在 200MHz 而 CM55 运行在 400MHz，
 *              需要独立计算分频值
 ******************************************************************************/

#ifndef UART_CLOCK_SYNC_CM33NS_H_
#define UART_CLOCK_SYNC_CM33NS_H_

#include "cy_result.h"
#include "core_data_exchange_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 初始化 UART 时钟同步模块
 * @return cy_rslt_t 成功返回 CY_RSLT_SUCCESS
 * @note 注册功耗状态变更回调，自动调整 UART 分频器
 */
cy_rslt_t uart_clock_sync_cm33ns_init(void);

/**
 * @brief 直接设置正确的 UART 分频器（基于 CM33 实际时钟）
 * @return cy_rslt_t 成功返回 CY_RSLT_SUCCESS
 * @note 用于开机后首次修正分频器
 */
cy_rslt_t uart_clock_sync_apply_correct_divider(void);

#ifdef __cplusplus
}
#endif

#endif /* UART_CLOCK_SYNC_CM33NS_H_ */
