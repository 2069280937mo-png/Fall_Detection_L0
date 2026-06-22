/*******************************************************************************
 * @file        hibernate_shutdown_cm33ns.c
 * @brief       CM33-NS Hibernate 外设关闭回调模块
 * @version     1.0.0
 * @date        2026-05-26
 *
 * @details     注册到 core_data_exchange 的电源状态回调，当收到 CM55 的
 *              Hibernate 通知时，关闭 CM33-NS 侧的外设和任务。
 * @note        所有新增代码包裹在 #if ENABLE_HIBERNATE_SHUTDOWN 中
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#include "main.h"

#if ENABLE_HIBERNATE_SHUTDOWN

#include "cybsp.h"
#include <stdio.h>
#include <FreeRTOS.h>
#include <task.h>

#if ENABLE_CORE_DATA_EXCHANGE_cm33ns
#include "core_data_exchange_cm33ns.h"
#endif

#if ENABLE_PPG_SENSOR_cm33ns
#include "ppg_app_cm33ns.h"
#endif

#if ENABLE_LSM6DS3TR_SENSOR_cm33ns
#include "lsm6ds3tr_app_cm33ns.h"
#endif

#if ENABLE_PPG_SENSOR_cm33ns || ENABLE_LSM6DS3TR_SENSOR_cm33ns
#include "sensor_data_writer_cm33ns.h"
#endif

#if ENABLE_WATCHDOG_cm33ns
#include "watchdog_app_cm33ns.h"
#endif

#if ENABLE_FALL_ALGORITHM_cm33ns
#include "fall_algorithm_app_cm33ns.h"
#endif

#if ENABLE_I2C_PERIPHERALS_cm33ns
#include "i2c_controller_cm33ns.h"
#endif

#include "log_control_cm33ns.h"

/* ============================================================================
 * Hibernate 关闭回调
 * ============================================================================ */
void cm33ns_hibernate_shutdown_cb(core_power_state_t new_state,
                                   core_power_state_t old_state,
                                   uint8_t uart_divider)
{
    (void)old_state;
    (void)uart_divider;

    if (new_state != CORE_POWER_STATE_HIBERNATE) {
        return;   /* 只处理 Hibernate */
    }

    printf("[CM33-HIBERNATE] Received hibernate notification, shutting down...\r\n");

    /* 1. 停止 PPG 算法与数据上报 */
#if ENABLE_PPG_SENSOR_cm33ns
    printf("[CM33-HIBERNATE] Stopping PPG...\r\n");
    ppg_app_stop_report_task();
    ppg_app_deinit();
#if ENABLE_PPG_SENSOR_cm33ns || ENABLE_LSM6DS3TR_SENSOR_cm33ns
    sensor_data_writer_deinit();
#endif
#endif

    /* 2. 停止 LSM6DS3TR 数据采集（直接挂起任务） */
#if ENABLE_LSM6DS3TR_SENSOR_cm33ns
    printf("[CM33-HIBERNATE] Stopping IMU...\r\n");
    extern TaskHandle_t lsm6ds3tr_task_handle;
    if (lsm6ds3tr_task_handle != NULL) {
        vTaskSuspend(lsm6ds3tr_task_handle);
    }
#endif

    /* 3. 关闭 I2C 总线 */
#if ENABLE_I2C_PERIPHERALS_cm33ns
    printf("[CM33-HIBERNATE] Deinitializing I2C...\r\n");
    Cy_SCB_I2C_DeInit(CYBSP_I2C_CONTROLLER_HW);
    Cy_SCB_I2C_DeInit(PPG_I2C_CONTROLLER_HW);
#endif

    /* 4. 挂起 RTOS 任务 */
    printf("[CM33-HIBERNATE] Suspending tasks...\r\n");
#if ENABLE_FALL_ALGORITHM_cm33ns
    {
        TaskHandle_t fall_task = fall_algorithm_app_get_task_handle();
        if (fall_task != NULL) {
            vTaskSuspend(fall_task);
        }
    }
#endif
#if ENABLE_WATCHDOG_cm33ns
    {
        TaskHandle_t wdog_task = watchdog_app_get_task_handle();
        if (wdog_task != NULL) {
            vTaskSuspend(wdog_task);
        }
    }
#endif
    /* 注意：IPC 任务需保持运行直到 ACK 发送完成 */

    /* 5. 关闭看门狗 */
#if ENABLE_WATCHDOG_cm33ns
    printf("[CM33-HIBERNATE] Disabling WDT...\r\n");
    watchdog_app_deinit();
#endif

    /* 6. 禁用非必要 NVIC 中断 */
#if ENABLE_I2C_PERIPHERALS_cm33ns
    NVIC_DisableIRQ(CYBSP_I2C_CONTROLLER_IRQ);
    NVIC_DisableIRQ(PPG_I2C_CONTROLLER_IRQ);
#endif
    /* 保留 IPC 中断，以便发送 ACK */

    printf("[CM33-HIBERNATE] Shutdown complete, ACK will be sent\r\n");
}

/* ============================================================================
 * 初始化：注册 Hibernate 关闭回调
 * ============================================================================ */
cy_rslt_t hibernate_shutdown_cm33ns_init(void)
{
    /* 注意：g_power_cb 是单例指针，当前已被 uart_clock_sync_cm33ns_init() 注册。
     * 实际分发逻辑在 uart_clock_sync_cm33ns.c 的回调中增加 Hibernate 分支。
     * 本函数保留作为初始化接口，未来可扩展为回调链注册。
     */
    LOG_INFO_CM33NS("[CM33] Hibernate shutdown callback registered (via uart_clock_sync dispatch)\r\n");
    return CY_RSLT_SUCCESS;
}

#endif /* ENABLE_HIBERNATE_SHUTDOWN */
