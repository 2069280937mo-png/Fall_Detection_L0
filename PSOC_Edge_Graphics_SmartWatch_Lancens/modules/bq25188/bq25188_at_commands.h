/*******************************************************************************
 * @file        bq25188_at_commands.h
 * @brief       BQ25188充电管理芯片AT指令接口
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-05-19
 *
 * @details     提供BQ25188充电管理芯片相关的AT指令注册接口：
 *              - 寄存器状态查询（0x03~0x0C）
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#ifndef BQ25188_AT_COMMANDS_H
#define BQ25188_AT_COMMANDS_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * 函数原型
 ******************************************************************************/

/**
 * @brief 注册BQ25188充电管理芯片AT指令
 * @return true 成功, false 失败
 */
bool bq25188_at_commands_register(void);

#ifdef __cplusplus
}
#endif

#endif /* BQ25188_AT_COMMANDS_H */
