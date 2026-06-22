/*******************************************************************************
 * @file        health_data_at_commands.h
 * @brief       健康数据AT指令接口
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-04-24
 *
 * @details     提供AT指令打印SRAM和Flash中的健康数据
 *              - AT+HEALTHSRAM  : 打印SRAM中所有健康数据
 *              - AT+HEALTHFLASH : 打印Flash中所有健康数据
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#ifndef HEALTH_DATA_AT_COMMANDS_H_
#define HEALTH_DATA_AT_COMMANDS_H_

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 注册健康数据AT指令
 * @return true 注册成功, false 注册失败
 */
bool health_data_at_commands_register(void);

#ifdef __cplusplus
}
#endif

#endif /* HEALTH_DATA_AT_COMMANDS_H_ */
