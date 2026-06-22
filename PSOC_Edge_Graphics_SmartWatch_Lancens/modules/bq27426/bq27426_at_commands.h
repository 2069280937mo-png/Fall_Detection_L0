/*******************************************************************************
 * @file        bq27426_at_commands.h
 * @brief       BQ27426电量计AT指令接口
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2025-10-07
 *
 * @details     提供BQ27426电量计相关的AT指令注册接口：
 *              - 电池信息查询（电压、电流、SOC、温度等）
 *              - Qmax学习状态监控
 *              - 电池健康度和老化补偿
 *              - 产测配置指令（化学ID、设计容量等）
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-10-07    liangxiaohu     1.0.0     从example移植并规范化
 * @endverbatim
 ******************************************************************************/

#ifndef BQ27426_AT_COMMANDS_H
#define BQ27426_AT_COMMANDS_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * 函数原型
 ******************************************************************************/

/**
 * @brief 注册BQ27426电量计AT指令
 * @return true 成功, false 失败
 */
bool bq27426_at_commands_register(void);

/**
 * @brief 注册BQ27426 Data Flash AT指令（Golden Image导出/导入）
 * @return true 成功, false 失败
 */
bool bq27426_df_at_commands_register(void);

#ifdef __cplusplus
}
#endif

#endif /* BQ27426_AT_COMMANDS_H */
