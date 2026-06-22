/*******************************************************************************
 * @file        at_uart_task.h
 * @brief       AT指令UART接收任务接口
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2025-10-07
 *
 * @details     提供UART字符接收和AT指令缓冲处理：
 *              - UART中断接收
 *              - 字符缓冲
 *              - 命令行解析
 *              - FreeRTOS任务调度
 *
 * @note        此任务需要UART中断支持
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-10-07    liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#ifndef AT_UART_TASK_H
#define AT_UART_TASK_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * 函数原型
 ******************************************************************************/

/**
 * @brief 初始化AT UART任务
 * @return true 成功, false 失败
 */
bool at_uart_task_init(void);

/**
 * @brief AT UART接收任务（FreeRTOS任务）
 * @param pvParameters 任务参数（未使用）
 */
void at_uart_task(void* pvParameters);

/**
 * @brief UART字符接收回调（供UART中断调用）
 * @param ch 接收到的字符
 */
void at_uart_char_received(uint8_t ch);

/**
 * @brief 启用/禁用AT指令处理
 * @param enable true启用, false禁用
 */
void at_uart_enable(bool enable);

#ifdef __cplusplus
}
#endif

#endif /* AT_UART_TASK_H */
