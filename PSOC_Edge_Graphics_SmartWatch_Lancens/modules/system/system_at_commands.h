/*******************************************************************************
 * @file        system_at_commands.h
 * @brief       系统AT指令接口
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2025-10-07
 *
 * @details     提供系统级AT指令注册接口：
 *              - 版本查询（AT+VER）
 *              - 序列号查询（AT+SN）
 *              - 系统状态（AT+STATUS）
 *              - 帮助信息（AT+HELP）
 *              - 系统复位（AT+RST, AT+RESTART）
 *              - GPIO控制（AT+GPIO_SET, AT+GPIO_GET）
 *              - 产测模式（AT+TEST）
 *              - 产测报告（AT+AUTO_TEST, AT+TEST_REPORT）
 *              - 出厂设置（AT+FACTORY_RESET）
 *
 * @note        此模块不依赖log_control，使用标准printf输出
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-10-07    liangxiaohu     1.0.0     从example移植并规范化
 * @endverbatim
 ******************************************************************************/

#ifndef SYSTEM_AT_COMMANDS_H
#define SYSTEM_AT_COMMANDS_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * 函数原型
 ******************************************************************************/

/**
 * @brief 注册系统AT指令
 * @return true 成功, false 失败
 */
bool system_at_commands_register(void);

/**
 * @brief 获取固件版本字符串
 * @return 版本字符串指针
 */
const char* system_get_firmware_version(void);

/**
 * @brief 获取设备序列号
 * @return 序列号字符串指针
 */
const char* system_get_device_serial(void);

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_AT_COMMANDS_H */
