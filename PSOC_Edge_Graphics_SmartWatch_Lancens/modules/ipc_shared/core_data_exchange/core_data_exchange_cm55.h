/*******************************************************************************
 * @file        core_data_exchange_cm55.h
 * @brief       CM55 核心数据交换模块头文件
 * @version     1.0.0
 * @date        2026-02-28
 *
 * @details     基于现有 ipc_task 心跳测试成功的设计
 *              实现 CM55 侧的 IPC 数据交换，处理功耗状态发送
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#ifndef CORE_DATA_EXCHANGE_CM55_H_
#define CORE_DATA_EXCHANGE_CM55_H_

#include "FreeRTOS.h"
#include "task.h"
#include "cy_result.h"
#include "core_data_exchange_types.h"
#include <stdbool.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * Macros
 ******************************************************************************/

/*******************************************************************************
 * Macros - 打印级别控制（独立管控）
 ******************************************************************************/

/* 
 * 打印级别定义：
 * 0 = 静默模式：只打印错误和连接状态变化（最精简）
 * 1 = 正常模式：打印初始化、心跳、状态变化（推荐，默认）
 * 2 = 详细模式：打印所有信息包括每次收发（调试使用）
 */
#define CORE_DE_LOG_LEVEL_CM55              1   /* 默认使用正常模式 */

/* 打印级别分类宏 - 使用短前缀 */
#if CORE_DE_LOG_LEVEL_CM55 >= 0
#define CORE_DE_LOG_ERROR(fmt, ...)         printf("[IPCE55_E] " fmt "\r\n", ##__VA_ARGS__)
#else
#define CORE_DE_LOG_ERROR(fmt, ...)         ((void)0)
#endif

#if CORE_DE_LOG_LEVEL_CM55 >= 1
#define CORE_DE_LOG_INFO(fmt, ...)          printf("[IPCE55] " fmt "\r\n", ##__VA_ARGS__)
#else
#define CORE_DE_LOG_INFO(fmt, ...)          ((void)0)
#endif

#if CORE_DE_LOG_LEVEL_CM55 >= 2
#define CORE_DE_LOG_DEBUG(fmt, ...)         printf("[IPCE55_D] " fmt "\r\n", ##__VA_ARGS__)
#else
#define CORE_DE_LOG_DEBUG(fmt, ...)         ((void)0)
#endif

/*******************************************************************************
 * Macros - IPC 任务配置
 ******************************************************************************/

/* IPC 任务配置 */
#define CORE_DE_CM55_TASK_STACK_SIZE        (2048U)
#define CORE_DE_CM55_TASK_PRIORITY          (4U)
#define CORE_DE_CM55_TASK_NAME              "CoreDE_CM55"

/*******************************************************************************
 * Function Prototypes
 ******************************************************************************/

/**
 * @brief 初始化 CM55 核心数据交换模块
 * @return cy_rslt_t 成功返回 CY_RSLT_SUCCESS
 */
cy_rslt_t core_data_exchange_cm55_init(void);

/**
 * @brief 检查是否与 CM33 建立连接
 * @return bool true=已连接
 */
bool core_data_exchange_cm55_is_connected(void);

/**
 * @brief 暂停 IPC 心跳发送
 * @details 临时停止发送心跳，用于特殊场景（如OTA升级）
 * @param 无
 * @return 无
 * @note 调用后 CM55 将停止发送心跳，CM33NS 可能触发看门狗超时
 *       需要配合 CM33NS 侧的看门狗暂停使用
 * @since v1.0.1
 */
void core_data_exchange_cm55_pause_hb(void);

/**
 * @brief 恢复 IPC 心跳发送
 * @details 恢复之前暂停的心跳发送
 * @param 无
 * @return 无
 * @since v1.0.1
 */
void core_data_exchange_cm55_resume_hb(void);

/**
 * @brief 检查 IPC 心跳是否已暂停
 * @return bool true=已暂停, false=正常发送
 * @since v1.0.1
 */
bool core_data_exchange_cm55_is_hb_paused(void);

/**
 * @brief 发送功耗状态通知到 CM33
 * @param new_state 新功耗状态
 * @param old_state 原功耗状态
 * @return cy_rslt_t 成功返回 CY_RSLT_SUCCESS
 * @note 此函数会自动计算对应的 UART 分频器
 */
cy_rslt_t core_data_exchange_cm55_send_power_state(core_power_state_t new_state,
                                                    core_power_state_t old_state);

/**
 * @brief 获取当前功耗状态
 * @return core_power_state_t 当前功耗状态
 */
core_power_state_t core_data_exchange_cm55_get_power_state(void);

/**
 * @brief 发送 PPG 控制命令到 CM33-NS
 * @param ppg_cmd PPG 命令 (PPG_CMD_STOP=0, PPG_CMD_START_HR=1, PPG_CMD_START_SPO2=2)
 * @return cy_rslt_t 成功返回 CY_RSLT_SUCCESS
 * @note 用于控制 CM33-NS 上的 PPG 传感器启停和模式切换
 *       - PPG_CMD_STOP (0): 停止 PPG 测量
 *       - PPG_CMD_START_HR (1): 启动心率测量
 *       - PPG_CMD_START_SPO2 (2): 启动血氧测量
 */
cy_rslt_t core_data_exchange_cm55_send_ppg_control(uint8_t ppg_cmd);

/**
 * @brief 发送充电状态通知到 CM33-NS
 * @param is_charging true=正在充电, false=未充电
 * @return cy_rslt_t 成功返回 CY_RSLT_SUCCESS
 * @note 在充电状态变化时调用，用于通知 CM33-NS 暂停/恢复自动健康监测
 */
cy_rslt_t core_data_exchange_cm55_send_charger_status(bool is_charging);

cy_rslt_t core_data_exchange_cm55_send_cmd(uint8_t cmd, uint32_t data);
cy_rslt_t core_data_exchange_cm55_request_wdog_pause(void);
cy_rslt_t core_data_exchange_cm55_request_wdog_resume(void);

/**
 * @brief 发送健康数据保存命令到 CM33-NS
 * @return cy_rslt_t 成功返回 CY_RSLT_SUCCESS
 * @note 在以下情况调用：
 *       1. 系统即将进入 hibernate 模式前
 *       2. 电池电压过低即将关机前
 *       3. 需要立即保存健康数据时
 * @since v1.1.0
 */
cy_rslt_t core_data_exchange_cm55_send_health_data_save(void);

/**
 * @brief 发送暂停自动健康监测命令到 CM33-NS
 * @return cy_rslt_t 成功返回 CY_RSLT_SUCCESS
 * @note OTA 等场景调用，通知 CM33-NS 停止自动心率/血氧后台测量
 */
cy_rslt_t core_data_exchange_cm55_send_auto_health_pause(void);

/**
 * @brief 发送恢复自动健康监测命令到 CM33-NS
 * @return cy_rslt_t 成功返回 CY_RSLT_SUCCESS
 */
cy_rslt_t core_data_exchange_cm55_send_auto_health_resume(void);

/**
 * @brief 发送工厂测试命令到 CM33-NS
 * @param test_cmd 测试命令 (FACTORY_TEST_CMD_GREY_CARD=1, FACTORY_TEST_CMD_LEAKAGE=2)
 * @return cy_rslt_t 成功返回 CY_RSLT_SUCCESS
 * @note 通过 IPC 触发 CM33-NS 执行 PPG 工厂测试（灰卡/漏光）
 */
cy_rslt_t core_data_exchange_cm55_send_factory_test(uint8_t test_cmd);

#ifdef __cplusplus
}
#endif

#endif /* CORE_DATA_EXCHANGE_CM55_H_ */
