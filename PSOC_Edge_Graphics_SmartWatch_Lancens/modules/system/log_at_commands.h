/*******************************************************************************
 * @file        log_at_commands.h
 * @brief       日志控制AT指令接口
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-02-04
 *
 * @details     日志控制AT指令系统接口定义，提供以下功能：
 *              - 设置日志级别
 *              - 查询当前日志级别
 *              - 显示日志状态信息
 *
 * @note        需要与AT核心框架和日志控制系统配合使用
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-02-04    liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#ifndef LOG_AT_COMMANDS_H
#define LOG_AT_COMMANDS_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * 函数原型
 ******************************************************************************/

/**
 * @brief       注册日志控制AT指令
 * @return      bool true: 注册成功, false: 注册失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 */
bool log_at_commands_register(void);

#ifdef __cplusplus
}
#endif

#endif /* LOG_AT_COMMANDS_H */