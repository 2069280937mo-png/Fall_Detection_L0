/*******************************************************************************
 * @file        ppg_app_cm33ns.c
 * @brief       PPG应用层实现 (CM33-NS 专用版)
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-03-12
 *
 * @details     该文件实现PPG心率传感器在CM33-NS上的应用层功能
 *              参考CM55 main.c中的PPG相关代码进行移植
 *
 * @note        本文件仅包含核心PPG功能，不包含UI相关代码
 *              UI交互通过IPC或共享内存与CM55通信（后续实现）
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         修改日志
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-03-12    liangxiaohu     1.0.0     初始创建，从CM55移植
 * @endverbatim
 ******************************************************************************/

/*******************************************************************************
 *                              头文件
 ******************************************************************************/
#include <stdio.h>
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"

#include "main.h"
#include "ppg_app_cm33ns.h"
#include "ppg.h"
#include "ppg_config.h"
#include "pah831x_drv.h"
#include "pah_sensor/pah831x_main.h"
#include "core_data_exchange_cm33ns.h"

/* SRAM 数据写入模块 - 用于向CM55上报传感器数据 */
#include "sensor_data_writer_cm33ns.h"

/* 日志控制模块 */
#include "log_control_cm33ns.h"

/* 健康数据Flash存储模块 */
#include "health_data_flash_cm33ns.h"

/*******************************************************************************
 *                              宏定义
 ******************************************************************************/

/* PPG数据上报任务配置 */
#define PPG_REPORT_TASK_PRIORITY        (tskIDLE_PRIORITY + 2)
#define PPG_REPORT_TASK_STACK_SIZE      (1024)
#define PPG_REPORT_TASK_NAME            "PPG_Report"
#define PPG_REPORT_INTERVAL_MS          (500)   /* 每500ms上报一次数据 */

/*******************************************************************************
 *                            全局变量
 ******************************************************************************/

/* 当前PPG工作模式 */
static volatile ppg_app_mode_t current_ppg_mode = PPG_APP_MODE_OFF;

/* PPG任务运行状态 */
static volatile bool ppg_task_running = false;

/* 数据上报任务句柄 */
static TaskHandle_t ppg_report_task_handle = NULL;

/* 数据上报任务运行标志 */
static volatile bool ppg_report_task_running = false;

/*******************************************************************************
 *                          函数实现
 ******************************************************************************/

/**
 * @fn          static void ppg_data_report_task(void *pvParameters)
 *******************************************************************************
 * @brief       PPG数据上报任务
 * @details     定期读取PPG传感器数据并写入SRAM共享区，供CM55读取显示
 *******************************************************************************/
static void ppg_data_report_task(void *pvParameters)
{
    (void)pvParameters;
    
    LOG_INFO_CM33NS("[PPG-REPORT] Task started\r\n");
    
    ppg_report_task_running = true;
    
    while (ppg_report_task_running) {
        /* 只在PPG运行且有有效数据时上报 */
        if (ppg_task_running && current_ppg_mode != PPG_APP_MODE_OFF) {
            /* 读取当前PPG数据 */
            uint8_t hr = pah831x_get_latest_hr_value();
            uint8_t spo2 = pah831x_get_latest_spo2_value();
            uint8_t trust_level = pah831x_get_latest_hr_trust_level();  /* 心率信任等级 (0-4) */
            uint16_t touch_value = get_pah831x_touch_value();
            uint8_t is_touched = get_ppg_data_out().is_touched;
            uint8_t touch_flag = (is_touched == 1) ? 1 : 0;  /* 1 = TOUCH_STATUS__ON，基于硬件 touch_flag */
            uint8_t spo2_opt_flag = (uint8_t)pah831x_get_spo2_opt_flag();
            
            /* 上报到SRAM共享区（CM55会从这里读取） */
            printf("[PPG-CM33] is_touched=%d, touch_flag=%d, touch_value=%d\r\n", is_touched, touch_flag, touch_value);
            printf("[PPG-REPORT] Writing to SRAM: HR=%d, SpO2=%d, Trust=%d, Touch=%d(%d), Opt=%d\r\n", 
                   hr, spo2, trust_level, touch_flag, touch_value, spo2_opt_flag);
            
            ppg_sensor_data_t ppg_data = {0};
            ppg_data.hr_value = hr;
            ppg_data.spo2_value = spo2;
            ppg_data.hr_quality = trust_level;
            ppg_data.touch_flag = touch_flag;
            ppg_data.touch_value = touch_value;
            ppg_data.spo2_opt_flag = spo2_opt_flag;
            sensor_data_update_ppg_raw(&ppg_data);
            
            /* 同时更新PPG状态 */
            sensor_data_set_ppg_mode((uint8_t)current_ppg_mode);
            sensor_data_set_ppg_running(true);
            
            /* 调试输出（可选，可注释掉减少打印） */
            // printf("[PPG-REPORT] HR=%d, SpO2=%d\r\n", hr, spo2);
        } else {
            /* PPG未运行，上报停止状态 */
            sensor_data_set_ppg_running(false);
            sensor_data_set_ppg_mode(0);
        }
        
        /* 延时等待下一次上报 */
        vTaskDelay(pdMS_TO_TICKS(PPG_REPORT_INTERVAL_MS));
    }
    
    LOG_INFO_CM33NS("[PPG-REPORT] Task stopped\r\n");
    // 句柄清零移至 stop 函数，任务仍须自删
    vTaskDelete(NULL);
}

/**
 * @fn          cy_rslt_t ppg_app_start_report_task(void)
 *******************************************************************************
 * @brief       启动PPG数据上报任务
 *******************************************************************************/
cy_rslt_t ppg_app_start_report_task(void)
{
    if (ppg_report_task_handle != NULL) {
        /* 任务已存在，直接返回成功 */
        return CY_RSLT_SUCCESS;
    }
    
    BaseType_t result = xTaskCreate(
        ppg_data_report_task,
        PPG_REPORT_TASK_NAME,
        PPG_REPORT_TASK_STACK_SIZE,
        NULL,
        PPG_REPORT_TASK_PRIORITY,
        &ppg_report_task_handle
    );
    
    if (result != pdPASS) {
        printf("[PPG-APP] ERROR: Failed to create report task\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
    
    printf("[PPG-APP] Report task created\r\n");
    return CY_RSLT_SUCCESS;
}

/**
 * @fn          void ppg_app_stop_report_task(void)
 *******************************************************************************
 * @brief       停止PPG数据上报任务
 *******************************************************************************/
void ppg_app_stop_report_task(void)
{
    if (ppg_report_task_handle != NULL) {
        ppg_report_task_running = false;
        TaskHandle_t handle = ppg_report_task_handle;
        ppg_report_task_handle = NULL;
        vTaskDelete(handle);
    }
}

/**
 * @fn          cy_rslt_t ppg_app_init(void)
 *******************************************************************************
 * @brief       PPG应用层初始化
 *******************************************************************************/
cy_rslt_t ppg_app_init(void)
{
    cy_rslt_t result;

    printf("[PPG-APP] Initializing PPG sensor...\r\n");

    /* 初始化PPG传感器模块 */
    result = ppg_init();
    if (CY_RSLT_SUCCESS != result)
    {
        printf("[PPG-APP] ERROR: PPG sensor initialization failed: 0x%08lX\r\n", result);
        return result;
    }

    /* 初始化SRAM数据写入模块（用于向CM55上报数据） */
    result = sensor_data_writer_init();
    if (CY_RSLT_SUCCESS != result) {
        printf("[PPG-APP] WARNING: Sensor data writer init failed: 0x%08lX\r\n", result);
        /* 数据上报非关键功能，失败不阻塞PPG初始化 */
    } else {
        printf("[PPG-APP] Sensor data writer initialized\r\n");
    }

    /* 启动数据上报任务 */
    result = ppg_app_start_report_task();
    if (CY_RSLT_SUCCESS != result) {
        printf("[PPG-APP] WARNING: Failed to start report task\r\n");
    }

    /* 自动初始化 IPC 远程控制回调 */
    result = ppg_app_init_ipc_control();
    if (CY_RSLT_SUCCESS != result) {
        printf("[PPG-APP] ERROR: Failed to register PPG IPC callback\r\n");
    } else {
        printf("[PPG-APP] PPG IPC remote control enabled\r\n");
    }

    printf("[PPG-APP] PPG sensor initialized successfully\r\n");

    /* 初始化健康数据Flash存储模块 */
    result = health_data_flash_init();
    if (CY_RSLT_SUCCESS != result) {
        printf("[PPG-APP] WARNING: Health data flash init failed: 0x%08lX\r\n", result);
        /* Flash存储非关键功能，失败不阻塞PPG初始化 */
    } else {
        printf("[PPG-APP] Health data flash storage initialized\r\n");
    }

    /* 初始化自动健康监测任务（后台自动测量心率和血氧） */
    result = pah831x_drv_init_auto_health();
    if (CY_RSLT_SUCCESS != result) {
        printf("[PPG-APP] WARNING: Auto health monitoring init failed: 0x%08lX\r\n", result);
    } else {
        printf("[PPG-APP] Auto health monitoring initialized\r\n");
    }

    /* 初始化状态 */
    current_ppg_mode = PPG_APP_MODE_OFF;
    ppg_task_running = false;

    return CY_RSLT_SUCCESS;
}

/**
 * @fn          cy_rslt_t ppg_app_deinit(void)
 *******************************************************************************
 * @brief       PPG应用层反初始化
 *******************************************************************************/
cy_rslt_t ppg_app_deinit(void)
{
    /* 先停止数据上报任务 */
    ppg_app_stop_report_task();

    /* 停止PPG任务 */
    ppg_app_stop();

    /* 反初始化PPG模块 */
    cy_rslt_t result = ppg_deinit();
    if (CY_RSLT_SUCCESS != result)
    {
        printf("[PPG-APP] WARNING: PPG deinit failed: 0x%08lX\r\n", result);
    }

    /* 去初始化SRAM数据写入模块 */
    sensor_data_writer_deinit();

    current_ppg_mode = PPG_APP_MODE_OFF;
    ppg_task_running = false;

    return CY_RSLT_SUCCESS;
}

/**
 * @fn          cy_rslt_t ppg_app_start_hr(void)
 *******************************************************************************
 * @brief       启动心率测量任务
 *******************************************************************************/
cy_rslt_t ppg_app_start_hr(void)
{
    cy_rslt_t result;

    /* 【独立历史条目】开始新的测量会话，确保每次测量创建独立历史条目 */
    health_data_start_new_measurement();

    /* 调用PPG驱动函数启动心率任务 */
    result = pah831x_drv_start_hr_task();

    if (result == CY_RSLT_SUCCESS) {
        current_ppg_mode = PPG_APP_MODE_HR;
        ppg_task_running = true;
        printf("[PPG-APP] Heart Rate measurement task started\r\n");
    } else {
        printf("[PPG-APP] ERROR: Failed to start Heart Rate measurement task\r\n");
        ppg_task_running = false;
    }

    return result;
}

/**
 * @fn          cy_rslt_t ppg_app_start_spo2(void)
 *******************************************************************************
 * @brief       启动血氧测量任务
 *******************************************************************************/
cy_rslt_t ppg_app_start_spo2(void)
{
    cy_rslt_t result;

    /* 【独立历史条目】开始新的测量会话，确保每次测量创建独立历史条目 */
    health_data_start_new_measurement();

    /* 调用PPG驱动函数启动血氧任务 */
    result = pah831x_drv_start_spo2_task();

    if (result == CY_RSLT_SUCCESS) {
        current_ppg_mode = PPG_APP_MODE_SPO2;
        ppg_task_running = true;
        printf("[PPG-APP] SpO2 measurement task started\r\n");
    } else {
        printf("[PPG-APP] ERROR: Failed to start SpO2 measurement task\r\n");
        ppg_task_running = false;
    }

    return result;
}

/**
 * @fn          cy_rslt_t ppg_app_stop(void)
 *******************************************************************************
 * @brief       停止PPG测量任务
 * @details     使用安全的方式停止PPG任务，先关闭算法再停止硬件
 *******************************************************************************/
cy_rslt_t ppg_app_stop(void)
{
    /* 使用安全的PPG停止方法：
     * 1. 首先安全地设置PPG enable标志，让任务循环关闭算法
     * 2. 短暂延时确保任务循环有机会检测状态变化并关闭算法
     * 3. 然后完全停止PPG硬件
     * 4. 最后挂起PPG任务
     */

    /* 第一步：安全地设置PPG enable标志，让任务循环关闭算法 */
    safe_stop_ppg_only();

    /* 第二步：添加短暂延时，确保任务循环有机会检测状态变化 */
    vTaskDelay(pdMS_TO_TICKS(20));

    /* 第三步：停止PPG硬件 */
    pah_sensor_stop();

    /* 第四步：挂起PPG任务 */
    pah831x_drv_suspend_task();

    /* 更新状态 */
    current_ppg_mode = PPG_APP_MODE_OFF;
    ppg_task_running = false;

    /* 立即上报停止状态到SRAM（让CM55立即知道） */
    sensor_data_set_ppg_running(false);
    sensor_data_set_ppg_mode(0);
    sensor_data_update_ppg(0, 0, 0);  /* 清空数据 */

    printf("[PPG-APP] PPG measurement task stopped\r\n");
    return CY_RSLT_SUCCESS;
}

/**
 * @fn          void ppg_app_set_mode(uint8_t mode)
 *******************************************************************************
 * @brief       设置PPG工作模式（带参数版本）
 * @details     参考CM55中的 set_ppg_mode_by_health_monitor_with_param() 实现
 *******************************************************************************/
void ppg_app_set_mode(uint8_t mode)
{
    cy_rslt_t result;
    ppg_app_mode_t target_mode = PPG_APP_MODE_OFF;

    printf("[PPG-APP] Setting mode to %d (Current mode: %d, Running: %d)\r\n", 
           mode, current_ppg_mode, ppg_task_running);

    /* 映射模式参数到PPG模式 */
    switch(mode) {
        case 0: /* IDLE */
            target_mode = PPG_APP_MODE_OFF;
            break;
        case 1: /* HR Measurement */
            target_mode = PPG_APP_MODE_HR;
            break;
        case 2: /* SpO2 Measurement */
            target_mode = PPG_APP_MODE_SPO2;
            break;
        default:
            printf("[PPG-APP] Unknown health monitor mode: %d, switching to OFF\r\n", mode);
            target_mode = PPG_APP_MODE_OFF;
            break;
    }

    /* 如果目标模式与当前模式不同，且当前不是OFF模式，先停止当前PPG任务 */
    if (target_mode != current_ppg_mode && current_ppg_mode != PPG_APP_MODE_OFF) {
        result = ppg_app_stop();
        if (result == CY_RSLT_SUCCESS) {
            /* 停止成功 */
        } else {
            printf("[PPG-APP] Warning: Failed to stop current PPG task, but continuing with mode switch\r\n");
        }
        current_ppg_mode = PPG_APP_MODE_OFF;
    }

    /* 根据目标模式切换PPG */
    switch (target_mode) {
        case PPG_APP_MODE_OFF:
            /* 如果目标是OFF，执行停止操作 */
            result = ppg_app_stop();
            if (result == CY_RSLT_SUCCESS) {
                current_ppg_mode = target_mode;
            }
            break;

        case PPG_APP_MODE_HR:
            result = ppg_app_start_hr();
            if (result == CY_RSLT_SUCCESS) {
                current_ppg_mode = target_mode;
            } else {
                current_ppg_mode = PPG_APP_MODE_OFF;
            }
            break;

        case PPG_APP_MODE_SPO2:
            result = ppg_app_start_spo2();
            if (result == CY_RSLT_SUCCESS) {
                current_ppg_mode = target_mode;
            } else {
                current_ppg_mode = PPG_APP_MODE_OFF;
            }
            break;

        default:
            printf("[PPG-APP] Unknown target mode, switching to OFF\r\n");
            current_ppg_mode = PPG_APP_MODE_OFF;
            ppg_app_stop();
            break;
    }
}

/**
 * @fn          uint8_t ppg_app_get_hr_value(void)
 *******************************************************************************
 * @brief       获取最新的心率值
 *******************************************************************************/
uint8_t ppg_app_get_hr_value(void)
{
    return pah831x_get_latest_hr_value();
}

/**
 * @fn          uint8_t ppg_app_get_spo2_value(void)
 *******************************************************************************
 * @brief       获取最新的血氧值
 *******************************************************************************/
uint8_t ppg_app_get_spo2_value(void)
{
    return pah831x_get_latest_spo2_value();
}

/**
 * @fn          ppg_app_mode_t ppg_app_get_current_mode(void)
 *******************************************************************************
 * @brief       获取当前PPG工作模式
 *******************************************************************************/
ppg_app_mode_t ppg_app_get_current_mode(void)
{
    return current_ppg_mode;
}

/**
 * @fn          bool ppg_app_is_running(void)
 *******************************************************************************
 * @brief       检查PPG任务是否正在运行
 *******************************************************************************/
bool ppg_app_is_running(void)
{
    return ppg_task_running;
}

/**
 * @fn          void ppg_ipc_control_handler(uint8_t ppg_cmd)
 *******************************************************************************
 * @brief       IPC PPG控制命令处理函数
 * @details     接收来自CM55的PPG控制命令，调用ppg_app_set_mode执行相应操作
 * @param       ppg_cmd: PPG控制命令
 *              - 0: 停止PPG测量 (PPG_CMD_STOP)
 *              - 1: 启动心率测量 (PPG_CMD_START_HR)
 *              - 2: 启动血氧测量 (PPG_CMD_START_SPO2)
 *******************************************************************************/
static void ppg_ipc_control_handler(uint8_t ppg_cmd)
{
    printf("[PPG-IPC] RCV CMD=%d\r\n", ppg_cmd);

    /* 参数校验：只有0-2是有效命令 */
    if (ppg_cmd > 2) {
        printf("[PPG-IPC] Invalid cmd %d, ignored\r\n", ppg_cmd);
        return;
    }

    /* 调用现有的ppg_app_set_mode函数执行模式切换
     * ppg_app_set_mode内部会处理状态管理和停止/启动逻辑
     */
    ppg_app_set_mode(ppg_cmd);

    printf("[PPG-IPC] CMD=%d processed, mode=%d\r\n", ppg_cmd, current_ppg_mode);
}

/**
 * @fn          cy_rslt_t ppg_app_init_ipc_control(void)
 *******************************************************************************
 * @brief       初始化PPG的IPC远程控制
 * @details     注册IPC回调函数，接收来自CM55的PPG控制命令
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 注册成功
 *              - CY_RSLT_TYPE_ERROR : 注册失败
 *******************************************************************************/
cy_rslt_t ppg_app_init_ipc_control(void)
{
    cy_rslt_t result;

    result = core_data_exchange_cm33ns_register_ppg_control_cb(ppg_ipc_control_handler);

    if (result == CY_RSLT_SUCCESS) {
        printf("[PPG-IPC] IPC callback registered\r\n");
    } else {
        printf("[PPG-IPC] ERROR: Failed to register IPC callback, ret=%lu\r\n", result);
    }

    return result;
}

/* [] END OF FILE */
