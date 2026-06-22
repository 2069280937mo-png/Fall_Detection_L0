/*******************************************************************************
 * @file        heap_usage.h
 * @brief       堆内存和任务栈使用统计头文件
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-03-10
 *
 * @details     提供堆内存使用情况和FreeRTOS任务栈使用情况的统计功能
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#ifndef HEAP_USAGE_H
#define HEAP_USAGE_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 打印堆内存和任务栈使用情况
 * 
 * @param msg 自定义消息，显示在报告头部
 */
void print_heap_usage(char *msg);

#ifdef __cplusplus
}
#endif

#endif /* HEAP_USAGE_H */
