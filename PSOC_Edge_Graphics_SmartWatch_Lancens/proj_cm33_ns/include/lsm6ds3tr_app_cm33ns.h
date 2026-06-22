/*******************************************************************************
 * @file        lsm6ds3tr_app_cm33ns.h
 * @brief       LSM6DS3TR六轴传感器应用层头文件 (CM33-NS 专用版)
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-02-15
 *
 * @details     该头文件定义了LSM6DS3TR六轴传感器应用层的接口 (CM33-NS 专用版)
 *              包括初始化、数据读取任务创建等功能的函数声明
 * @note        依赖 lsm6ds3tr_adapter.h 提供的底层接口
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-02-15    liangxiaohu     1.0.0     为 CM33-NS 定制
 * @endverbatim
 ******************************************************************************/

#ifndef LSM6DS3TR_APP_CM33NS_H_
#define LSM6DS3TR_APP_CM33NS_H_

#include <stdint.h>
#include "cy_result.h"
#include "FreeRTOS.h"
#include "task.h"

#if defined(__cplusplus)
extern "C" {
#endif

/*******************************************************************************
 *                          应用层配置宏定义
 ******************************************************************************/

/* FreeRTOS Task Priorities */
#ifndef LSM6DS3TR_TASK_PRIORITY
#define LSM6DS3TR_TASK_PRIORITY     (tskIDLE_PRIORITY + 2)
#endif

/* FreeRTOS Task Stack Sizes (in words) */
#ifndef LSM6DS3TR_TASK_STACK_SIZE
#define LSM6DS3TR_TASK_STACK_SIZE   (4096)
#endif

/* 任务句柄外部声明 */
extern TaskHandle_t lsm6ds3tr_task_handle;

/*******************************************************************************
 *                          应用层接口函数
 ******************************************************************************/

/**
 * @brief  初始化LSM6DS3TR六轴传感器应用 (CM33-NS 专用版)
 * @details 完成以下初始化步骤：
 *          1. 调用 lsm6ds3tr_c_hia_init() 初始化LSM6DS3TR传感器
 *          2. 创建LSM6DS3TR数据读取任务
 * @return cy_rslt_t
 *         - CY_RSLT_SUCCESS : 初始化成功
 *         - 其他值 : 失败错误码
 * @note   仅在 ENABLE_LSM6DS3TR_SENSOR_cm33ns=1 时执行
 */
cy_rslt_t lsm6ds3tr_app_init(void);

/**
 * @brief  获取LSM6DS3TR任务句柄
 * @return 任务句柄，如果任务未创建则返回NULL
 */
TaskHandle_t lsm6ds3tr_app_get_task_handle(void);

#if defined(__cplusplus)
}
#endif

#endif /* LSM6DS3TR_APP_CM33NS_H_ */

/* [] END OF FILE */