/*******************************************************************************
 * @file        clock_cm33ns.h
 * @brief       CM33-NS时钟模块函数原型定义，包含RTC功能
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-01-20
 *
 * @details     此头文件定义了用于初始化和获取RTC时间的函数原型。
 *              专用于CM33-NS核心，为心率历史数据提供时间戳功能。
 * @note        包含此头文件以访问CM33-NS时钟模块函数。
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-20   liangxiaohu     1.0.0     初始创建
 *  2026-03-13   liangxiaohu     1.1.0     分离为CM33-NS专用版本
 * @endverbatim
 ******************************************************************************/

#ifndef CLOCK_CM33NS_H
#define CLOCK_CM33NS_H

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "cy_pdl.h"
#include "cy_rtc.h"
#include "cy_result.h"


/*******************************************************************************
* Function prototypes
*******************************************************************************/
/**
 * 初始化CM33-NS时钟模块（RTC）
 */
void clock_cm33ns_init(void);

/**
 * 检查CM33-NS时钟模块是否已初始化
 * @return true if initialized, false otherwise
 */
bool clock_cm33ns_is_initialized(void);

/**
 * 获取当前RTC时间
 * @param time Pointer to store the current time
 * @return CY_RSLT_SUCCESS on success, error code otherwise
 */
cy_rslt_t clock_cm33ns_get_time(cy_stc_rtc_config_t *time);

/**
 * 设置RTC时间为指定值
 * @param time Pointer to the time structure to set
 * @return CY_RSLT_SUCCESS on success, error code otherwise
 */
cy_rslt_t clock_cm33ns_set_time(cy_stc_rtc_config_t *time);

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
cy_rslt_t clock_cm33ns_set_time_from_components(int sec, int min, int hour, int mday, int month, int year);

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
bool clock_cm33ns_validate_date_time(int sec, int min, int hour, int mday, int month, int year);


#if defined(__cplusplus)
}
#endif /* __cplusplus */

#endif /* CLOCK_CM33NS_H */

/* [] END OF FILE */
