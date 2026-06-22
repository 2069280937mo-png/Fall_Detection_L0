/*******************************************************************************
 * @file        at_platform.h
 * @brief       AT指令平台适配层接口
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2025-10-07
 *
 * @details     提供AT指令系统的平台相关接口：
 *              - UART发送/接收
 *              - 系统延时
 *              - 系统复位
 *              - GPIO控制
 *
 * @note        不同平台需要实现这些接口函数
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-10-07    liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#ifndef AT_PLATFORM_H
#define AT_PLATFORM_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * 函数原型
 ******************************************************************************/

/**
 * @brief 初始化AT平台
 * @return true 成功, false 失败
 */
bool at_platform_init(void);

/**
 * @brief 通过UART发送数据
 * @param data 数据指针
 * @param length 数据长度
 * @return 实际发送的字节数
 */
int at_uart_send(const uint8_t* data, int length);

/**
 * @brief 延时函数
 * @param ms 延时毫秒数
 */
void at_platform_delay_ms(uint32_t ms);

/**
 * @brief 系统复位
 */
void at_platform_system_reset(void);

/**
 * @brief GPIO控制
 * @param pin GPIO引脚号
 * @param value 输出值 (0或1)
 * @return 0 成功, -1 失败
 */
int at_platform_gpio_set(int pin, int value);

/**
 * @brief GPIO读取
 * @param pin GPIO引脚号
 * @return GPIO状态 (0或1), -1表示错误
 */
int at_platform_gpio_get(int pin);

#ifdef __cplusplus
}
#endif

#endif /* AT_PLATFORM_H */
