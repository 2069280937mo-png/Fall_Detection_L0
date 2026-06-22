/*******************************************************************************
 * @file        fall_algorithm_app_cm33ns.h
 * @brief       跌倒检测算法应用层头文件 (CM33-NS 专用版)
 * @author      kimi
 * @version     1.0.0
 * @date        2026-03-24
 *
 * @details     该文件定义了跌倒检测算法在CM33-NS上的应用层接口
 *              通过接收LSM6DS3TR传感器数据(50Hz)进行实时跌倒检测
 *              
 *              架构说明：
 *              - LSM6DS3TR以50Hz采集加速度数据
 *              - 数据同时供应给PPG算法和跌倒检测算法
 *              - 跌倒检测使用fall-algorithm-features模块的pipeline
 *              - 检测到跌倒事件后，通过IPC或SRAM上报给CM55
 *
 * @note        需要ENABLE_FALL_ALGORITHM_cm33ns=1才能启用
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         修改日志
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-03-24    kimi            1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#ifndef FALL_ALGORITHM_APP_CM33NS_H_
#define FALL_ALGORITHM_APP_CM33NS_H_

#include <stdint.h>
#include <stdbool.h>
#include "cy_result.h"
#include "FreeRTOS.h"
#include "task.h"

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 *                          数据类型定义
 ******************************************************************************/

/**
 * @brief 跌倒事件类型
 */
typedef enum {
    FALL_EVENT_NONE_cm33ns = 0,      /* 无跌倒事件 */
    FALL_EVENT_DETECTED_cm33ns = 1   /* 检测到跌倒 */
} fall_event_cm33ns_t;

/**
 * @brief 跌倒检测回调函数类型
 * @param event 跌倒事件类型
 * @param timestamp_ms 事件发生时间戳(毫秒)
 */
typedef void (*fall_detection_cb_cm33ns_t)(fall_event_cm33ns_t event, uint32_t timestamp_ms);

/*******************************************************************************
 *                          应用层接口函数
 ******************************************************************************/

/**
 * @brief  初始化跌倒检测算法应用 (CM33-NS 专用版)
 * @details 完成以下初始化步骤：
 *          1. 初始化跌倒检测pipeline (fall_pipeline_init)
 *          2. 创建跌倒检测处理任务
 *          3. 初始化IPC上报机制(如果启用)
 * @return cy_rslt_t
 *         - CY_RSLT_SUCCESS : 初始化成功
 *         - CY_RSLT_TYPE_ERROR : 初始化失败
 * @note   仅在 ENABLE_FALL_ALGORITHM_cm33ns=1 时执行
 * @see    fall_pipeline_init()
 */
cy_rslt_t fall_algorithm_app_init(void);

/**
 * @brief  反初始化跌倒检测算法应用
 * @details 停止跌倒检测任务并释放资源
 * @return cy_rslt_t
 *         - CY_RSLT_SUCCESS : 反初始化成功
 */
cy_rslt_t fall_algorithm_app_deinit(void);

/**
 * @brief  输入加速度数据到跌倒检测算法
 * @details 将LSM6DS3TR采集的加速度数据输入跌倒检测pipeline
 *          此函数由LSM6DS3TR任务调用(50Hz频率)
 * @param[in] acc_data 加速度数据 [X, Y, Z]，原始值(int16_t)
 * @param[in] timestamp_ms 时间戳(毫秒)
 * @return 
 *         - true : 检测到跌倒
 *         - false : 未检测到跌倒
 * @note   此函数在中断或任务上下文中调用，需要保证线程安全
 * @see    lsm6ds3tr_task()
 */
bool fall_algorithm_input_data(int16_t *acc_data, uint32_t timestamp_ms);

/**
 * @brief  注册跌倒检测回调函数
 * @details 注册一个回调函数，当检测到跌倒事件时会被调用
 * @param[in] callback 回调函数指针，NULL表示取消注册
 * @return 
 *         - true : 注册成功
 *         - false : 注册失败
 */
bool fall_algorithm_register_callback(fall_detection_cb_cm33ns_t callback);

/**
 * @brief  获取跌倒检测任务句柄
 * @return 任务句柄，如果任务未创建则返回NULL
 */
TaskHandle_t fall_algorithm_app_get_task_handle(void);

/**
 * @brief  检查跌倒检测是否正在运行
 * @return 
 *         - true : 正在运行
 *         - false : 未运行
 */
bool fall_algorithm_is_running(void);

/**
 * @brief  用户取消跌倒报警
 * @details 当用户手动取消跌倒报警时调用此函数
 *          会重置跌倒检测pipeline的状态
 * @note   通常由CM55通过IPC调用
 */
void fall_algorithm_user_cancel(void);

/**
 * @brief  用户确认跌倒报警
 * @details 当用户确认跌倒报警时调用此函数
 * @note   通常由CM55通过IPC调用
 */
void fall_algorithm_user_confirm(void);

/**
 * @brief  获取跌倒记录数据
 * @details 获取跌倒发生前后的加速度数据记录
 *          用于后续分析或上传到服务器
 * @return 指向记录数据的指针
 */
const void *fall_algorithm_get_record(void);

/**
 * @brief  获取跌倒记录数据大小
 * @return 记录数据大小(字节)
 */
uint32_t fall_algorithm_get_record_size(void);

#ifdef __cplusplus
}
#endif

#endif /* FALL_ALGORITHM_APP_CM33NS_H_ */

/* [] END OF FILE */
