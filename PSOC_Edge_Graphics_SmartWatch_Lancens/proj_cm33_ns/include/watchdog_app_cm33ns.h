/*******************************************************************************
 * @file        watchdog_app_cm33ns.h
 * @brief       看门狗应用层头文件 (CM33-NS 专用版)
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-02-16
 *
 * @details     该头文件定义了看门狗应用层的接口 (CM33-NS 专用版)
 *              包括初始化、喂狗任务创建等功能的函数声明
 * @note        依赖 watchdog.h 提供的底层接口
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  日期          作者          版本      描述
 * ------------- --------------- --------- -------------------------------------
 *  2026-02-16    liangxiaohu     1.0.0     初始创建，从 main.c 分离
 * @endverbatim
 ******************************************************************************/

#ifndef WATCHDOG_APP_CM33NS_H_
#define WATCHDOG_APP_CM33NS_H_

#include <stdint.h>
#include "cy_result.h"
#include "FreeRTOS.h"
#include "task.h"

#if defined(__cplusplus)
extern "C" {
#endif

/*******************************************************************************
 *                          应用层接口函数
 *******************************************************************************/

/**
 * @brief  初始化看门狗应用 (CM33-NS 专用版)
 * @details 完成以下初始化步骤：
 *          1. 调用 wdt_init() 初始化看门狗硬件
 *          2. 创建看门狗喂狗任务
 * @return cy_rslt_t
 *         - CY_RSLT_SUCCESS : 初始化成功
 *         - 其他值 : 失败错误码
 * @note   仅在 ENABLE_WATCHDOG_cm33ns=1 时执行
 */
cy_rslt_t watchdog_app_init(void);

/**
 * @brief  获取看门狗喂狗任务句柄
 * @return 任务句柄，如果任务未创建则返回 NULL
 */
TaskHandle_t watchdog_app_get_task_handle(void);

/**
 * @brief  停止看门狗喂狗任务
 */
void watchdog_app_deinit(void);

#if defined(__cplusplus)
}
#endif

#endif /* WATCHDOG_APP_CM33NS_H_ */

/* [] END OF FILE */
