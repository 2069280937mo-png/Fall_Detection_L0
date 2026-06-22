/*******************************************************************************
 * @file        at_input_control.h
 * @brief       AT指令输入控制接口
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-02-04
 *
 * @details     提供AT指令与系统输入控制的接口，包括：
 *              - 重置输入非活动定时器（防止进入休眠）
 *
 * @note        需要与FreeRTOS和应用状态管理模块配合使用
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-02-04    liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#ifndef AT_INPUT_CONTROL_H
#define AT_INPUT_CONTROL_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * 函数原型
 ******************************************************************************/

/**
 * @brief       重置输入非活动定时器
 * @details     重置输入非活动定时器，防止系统因无输入而进入休眠状态
 * @return      bool true: 重置成功, false: 重置失败（定时器不存在或未初始化）
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 */
bool at_reset_input_inactivity_timer(void);

#ifdef __cplusplus
}
#endif

#endif /* AT_INPUT_CONTROL_H */