/*******************************************************************************
 * @file        clock_cm55.h
 * @brief       CM55时钟模块函数原型定义，包含RTC功能和UI时间更新
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-01-20
 *
 * @details     此头文件定义了用于初始化和更新UI中时间和日期显示的函数原型。
 *              专用于CM55核心，包含LVGL UI时间更新任务。
 * @note        包含此头文件以访问CM55时钟模块函数。
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-20   liangxiaohu     1.0.0     初始创建
 *  2026-03-13   liangxiaohu     1.1.0     分离为CM55专用版本
 * @endverbatim
 ******************************************************************************/

#ifndef CLOCK_CM55_H
#define CLOCK_CM55_H

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "rtos.h"
#include "cy_pdl.h"
#include "cy_rtc.h"


/*******************************************************************************
* Macros
*******************************************************************************/
#define CLOCK_CM55_TASK_PRIORITY        (configMAX_PRIORITIES * 3 / 7)
#define CLOCK_CM55_TASK_NAME            ("Clock Task")
#define CLOCK_CM55_TASK_STACK_SIZE      (configMINIMAL_STACK_SIZE)


/*******************************************************************************
* Global Variables
*******************************************************************************/
/* CM55时钟任务句柄 - 定义在clock_cm55.c中 */
extern TaskHandle_t clock_cm55_task_handle;

/* 兼容旧代码的宏定义 */
#define clock_task_handle clock_cm55_task_handle

/*******************************************************************************
* Function prototypes
*******************************************************************************/
/**
 * 初始化CM55时钟模块包括RTC和时间更新任务
 */
void clock_cm55_init(void);

/**
 * CM55时钟主FreeRTOS任务，用于更新UI中的时间和日期
 * @param arg Task argument (unused)
 */
void clock_cm55_task(void *arg);

/**
 * 检查CM55时钟模块是否已初始化
 * @return true if initialized, false otherwise
 */
bool clock_cm55_is_initialized(void);

/**
 * 获取当前RTC时间
 * @param time Pointer to store the current time
 * @return CY_RSLT_SUCCESS on success, error code otherwise
 */
cy_rslt_t clock_cm55_get_time(cy_stc_rtc_config_t *time);

/**
 * 设置RTC时间为指定值
 * @param time Pointer to the time structure to set
 * @return CY_RSLT_SUCCESS on success, error code otherwise
 */
cy_rslt_t clock_cm55_set_time(cy_stc_rtc_config_t *time);

/**
 * 使用单独的时间组件设置RTC时间（带验证）
 * @param sec Seconds [0-59]
 * @param min Minutes [0-59]
 * @param hour Hours [0-23]
 * @param mday Day of month [1-31]
 * @param month Month [1-12]
 * @param year Year value
 * @return CY_RSLT_SUCCESS on success, error code otherwise
 */
cy_rslt_t clock_cm55_set_time_from_components(int sec, int min, int hour, int mday, int month, int year);

/**
 * 验证日期和时间值
 * @param sec Second value [0-59]
 * @param min Minute value [0-59]
 * @param hour Hour value [0-23]
 * @param mday Day of month [1-31]
 * @param month Month [1-12]
 * @param year Year value (> 0)
 * @return true if valid, false otherwise
 */
bool clock_cm55_validate_date_time(int sec, int min, int hour, int mday, int month, int year);

/**
 * 计算给定日期是星期几
 * @param day Day of month [1-31]
 * @param month Month [1-12]
 * @param year Year value
 * @return Day of week (0 = Sunday, 1 = Monday, ..., 6 = Saturday)
 */
int clock_cm55_get_day_of_week(int day, int month, int year);

/**
 * 计算给定日期在月份中的第几周
 * @param day Day of month [1-31]
 * @param month Month [1-12]
 * @param year Year value
 * @return Week of month (0 to 5)
 */
int clock_cm55_get_week_of_month(int day, int month, int year);

/**
 * 将当前时间以人类可读格式打印到缓冲区
 * @param buffer Buffer to store the formatted time string
 * @param buffer_size Size of the buffer
 * @return CY_RSLT_SUCCESS on success, error code otherwise
 */
cy_rslt_t clock_cm55_print_current_time(char* buffer, size_t buffer_size);

/**
 * 与WiFi时间服务器同步RTC时间（预留接口）
 * @return CY_RSLT_SUCCESS on success, error code otherwise
 */
cy_rslt_t clock_cm55_sync_with_wifi(void);


#if defined(__cplusplus)
}
#endif /* __cplusplus */

#endif /* CLOCK_CM55_H */

/* [] END OF FILE */
