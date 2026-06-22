/*******************************************************************************
 * @file        clock_monitor_cm33ns.h
 * @brief       CM33 时钟监控任务头文件
 * @version     1.0.0
 * @date        2026-03-04
 ******************************************************************************/

#ifndef CLOCK_MONITOR_CM33NS_H_
#define CLOCK_MONITOR_CM33NS_H_

#include "cy_result.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 初始化时钟监控任务
 * @return cy_rslt_t 成功返回 CY_RSLT_SUCCESS
 * @note 该任务会每秒打印一次当前系统时钟频率，用于诊断 UART 问题
 */
cy_rslt_t clock_monitor_init(void);

#ifdef __cplusplus
}
#endif

#endif /* CLOCK_MONITOR_CM33NS_H_ */
