/*******************************************************************************
 * @file        core_data_exchange_cm33ns.h
 * @brief       CM33 NS 核心数据交换模块头文件
 * @version     1.0.0
 * @date        2026-02-28
 *
 * @details     基于现有 ipc_task 心跳测试成功的设计
 *              实现 CM33 侧的 IPC 数据交换，处理与 CM55 的功耗状态同步
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#ifndef CORE_DATA_EXCHANGE_CM33NS_H_
#define CORE_DATA_EXCHANGE_CM33NS_H_

#include "FreeRTOS.h"
#include "task.h"
#include "cy_result.h"
#include "core_data_exchange_types.h"
#include <stdbool.h>
#include <stdio.h>

/* 连接状态（供 ipc_watchdog_pipe_cm33ns.c 的 ISR 设置） */
extern volatile bool g_connected;

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * Macros - 打印级别控制（独立管控）
 ******************************************************************************/

/* 
 * 打印级别定义：
 * 0 = 静默模式：只打印错误和连接状态变化（最精简）
 * 1 = 正常模式：打印初始化、心跳、状态变化（推荐，默认）
 * 2 = 详细模式：打印所有信息包括每次收发（调试使用）
 */
#define CORE_DE_LOG_LEVEL_CM33NS            1   /* 默认使用正常模式 */

/* 打印级别分类宏 - 使用短前缀 */
#if CORE_DE_LOG_LEVEL_CM33NS >= 0
#define CORE_DE_LOG_ERROR(fmt, ...)         printf("[IPCE33_E] " fmt "\r\n", ##__VA_ARGS__)
#else
#define CORE_DE_LOG_ERROR(fmt, ...)         ((void)0)
#endif

#if CORE_DE_LOG_LEVEL_CM33NS >= 1
#define CORE_DE_LOG_INFO(fmt, ...)          printf("[IPCE33] " fmt "\r\n", ##__VA_ARGS__)
#else
#define CORE_DE_LOG_INFO(fmt, ...)          ((void)0)
#endif

#if CORE_DE_LOG_LEVEL_CM33NS >= 2
#define CORE_DE_LOG_DEBUG(fmt, ...)         printf("[IPCE33_D] " fmt "\r\n", ##__VA_ARGS__)
#else
#define CORE_DE_LOG_DEBUG(fmt, ...)         ((void)0)
#endif

/*******************************************************************************
 * Macros - IPC 任务配置
 ******************************************************************************/

/* IPC 任务配置 */
#define CORE_DE_CM33_TASK_STACK_SIZE        (2048U)
#define CORE_DE_CM33_TASK_PRIORITY          (4U)
#define CORE_DE_CM33_TASK_NAME              "CoreDE_CM33"

/*******************************************************************************
 * 回调函数类型定义
 ******************************************************************************/

/**
 * @brief 功耗状态变更回调函数
 * @param new_state 新功耗状态
 * @param old_state 原功耗状态
 * @param uart_divider UART 分频器值
 */
typedef void (*core_de_power_state_cb_t)(core_power_state_t new_state,
                                          core_power_state_t old_state,
                                          uint8_t uart_divider);

/**
 * @brief PPG 控制回调函数
 * @param ppg_cmd PPG 命令 (0=停止, 1=启动HR, 2=启动SpO2)
 * @note 用于接收 CM55 发送的 PPG 控制命令
 */
typedef void (*core_de_ppg_control_cb_t)(uint8_t ppg_cmd);

/*******************************************************************************
 * Function Prototypes
 ******************************************************************************/

/**
 * @brief 初始化 CM33 核心数据交换模块
 * @return cy_rslt_t 成功返回 CY_RSLT_SUCCESS
 */
cy_rslt_t core_data_exchange_cm33ns_init(void);

/**
 * @brief 检查是否与 CM55 建立连接
 * @return bool true=已连接
 */
bool core_data_exchange_cm33ns_is_connected(void);

/**
 * @brief 注册功耗状态变更回调
 * @param cb 回调函数指针
 * @return cy_rslt_t 成功返回 CY_RSLT_SUCCESS
 * @note 此回调在功耗状态变更时被调用，用于更新 UART 分频器
 */
cy_rslt_t core_data_exchange_cm33ns_register_power_cb(core_de_power_state_cb_t cb);

/**
 * @brief 注册 PPG 控制回调
 * @param cb 回调函数指针
 * @return cy_rslt_t 成功返回 CY_RSLT_SUCCESS
 * @note 此回调在收到 CM55 的 PPG 控制命令时被调用
 *       回调参数：0=停止, 1=启动心率, 2=启动血氧
 */
cy_rslt_t core_data_exchange_cm33ns_register_ppg_control_cb(core_de_ppg_control_cb_t cb);

/**
 * @brief 获取当前功耗状态
 * @return core_power_state_t 当前功耗状态
 */
core_power_state_t core_data_exchange_cm33ns_get_power_state(void);

/**
 * @brief 检查功耗状态是否已同步
 * @return bool true=已同步
 */
bool core_data_exchange_cm33ns_is_power_state_synced(void);

/**
 * @brief 请求 CM55 发送当前功耗状态
 * @return cy_rslt_t 成功返回 CY_RSLT_SUCCESS
 */
cy_rslt_t core_data_exchange_cm33ns_request_power_state(void);

/*******************************************************************************
 * @brief 请求 CM55 发送电池电量 (SOC)
 * @return cy_rslt_t 成功返回 CY_RSLT_SUCCESS
 * @note 异步请求，数据通过 CORE_MSG_BAT_SOC_RSP 返回
 *       使用流程：
 *       1. 调用本函数发送请求
 *       2. 轮询 core_data_exchange_cm33ns_is_bat_soc_updated() 检查响应
 *       3. 调用 core_data_exchange_cm33ns_get_bat_soc() 获取数值
 ******************************************************************************/
cy_rslt_t core_data_exchange_cm33ns_request_bat_soc(void);

/*******************************************************************************
 * @brief 请求 CM55 发送电池电压
 * @return cy_rslt_t 成功返回 CY_RSLT_SUCCESS
 * @note 异步请求，数据通过 CORE_MSG_BAT_VOLTAGE_RSP 返回
 *       使用流程：
 *       1. 调用本函数发送请求
 *       2. 轮询 core_data_exchange_cm33ns_is_bat_voltage_updated() 检查响应
 *       3. 调用 core_data_exchange_cm33ns_get_bat_voltage() 获取数值
 ******************************************************************************/
cy_rslt_t core_data_exchange_cm33ns_request_bat_voltage(void);

/*******************************************************************************
 * @brief 获取电池电量 (SOC)
 * @return uint16_t 电池电量百分比 (0-100)，0xFFFF=无效/未获取
 * @note 先调用 core_data_exchange_cm33ns_request_bat_soc() 并等待响应后再读取
 ******************************************************************************/
uint16_t core_data_exchange_cm33ns_get_bat_soc(void);

/*******************************************************************************
 * @brief 获取电池电压
 * @return uint16_t 电池电压 (mV)，0xFFFF=无效/未获取
 * @note 先调用 core_data_exchange_cm33ns_request_bat_voltage() 并等待响应后再读取
 ******************************************************************************/
uint16_t core_data_exchange_cm33ns_get_bat_voltage(void);

/*******************************************************************************
 * @brief 检查电池电量是否已更新
 * @return bool true=已更新，读取后自动清除标志
 ******************************************************************************/
bool core_data_exchange_cm33ns_is_bat_soc_updated(void);

/*******************************************************************************
 * @brief 检查电池电压是否已更新
 * @return bool true=已更新，读取后自动清除标志
 ******************************************************************************/
bool core_data_exchange_cm33ns_is_bat_voltage_updated(void);

/*******************************************************************************
 * @brief 获取当前充电状态
 * @return bool true=正在充电, false=未充电
 * @note 通过 IPC 从 CM55 同步的充电状态，默认 false
 ******************************************************************************/
bool core_data_exchange_cm33ns_is_charging(void);

#ifdef __cplusplus
}
#endif

#endif /* CORE_DATA_EXCHANGE_CM33NS_H_ */
