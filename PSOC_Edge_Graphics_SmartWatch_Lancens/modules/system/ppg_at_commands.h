/*******************************************************************************
 * @file        ppg_at_commands.h
 * @brief       PPG传感器测试AT指令接口
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-02-04
 *
 * @details     PPG传感器测试AT指令系统接口定义，提供以下功能：
 *              - 启动PPG传感器测试任务
 *              - 停止PPG传感器测试任务
 *              - 查询PPG传感器测试状态
 *              - 支持多种测试模式（漏光测试、灰卡测试等）
 *
 * @note        需要与AT核心框架和PPG传感器工厂测试模块配合使用
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-02-04    liangxiaohu     1.0.0     初始创建，从graycard_at_commands.h重构而来
 * @endverbatim
 ******************************************************************************/

#ifndef PPG_AT_COMMANDS_H
#define PPG_AT_COMMANDS_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * 函数原型
 ******************************************************************************/

/**
 * @brief       注册PPG传感器测试AT指令
 * @return      bool true: 注册成功, false: 注册失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 */
bool ppg_at_commands_register(void);

#ifdef __cplusplus
}
#endif

#endif /* PPG_AT_COMMANDS_H */