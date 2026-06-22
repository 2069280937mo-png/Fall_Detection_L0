/*******************************************************************************
 * @file        hibernate_shutdown_cm33ns.h
 * @brief       CM33-NS Hibernate 外设关闭回调模块头文件
 * @version     1.0.0
 * @date        2026-05-26
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#ifndef HIBERNATE_SHUTDOWN_CM33NS_H_
#define HIBERNATE_SHUTDOWN_CM33NS_H_

#include "cy_result.h"
#include "core_data_exchange_types.h"

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * @brief CM33-NS Hibernate 关闭回调
 * @details 当收到 CM55 的 CORE_POWER_STATE_HIBERNATE 通知时调用，
 *          关闭 CM33-NS 侧的 PPG/IMU/I2C/任务/中断。
 * @param new_state 新电源状态
 * @param old_state 旧电源状态
 * @param uart_divider UART 分频值（忽略）
 */
void cm33ns_hibernate_shutdown_cb(core_power_state_t new_state,
                                   core_power_state_t old_state,
                                   uint8_t uart_divider);

/**
 * @brief 初始化 Hibernate 关闭模块
 * @details 实际回调分发通过 uart_clock_sync_cm33ns.c 的单例回调完成，
 *          本函数保留作为初始化接口。
 * @return CY_RSLT_SUCCESS
 */
cy_rslt_t hibernate_shutdown_cm33ns_init(void);

#if defined(__cplusplus)
}
#endif

#endif /* HIBERNATE_SHUTDOWN_CM33NS_H_ */
