/*******************************************************************************
 * @file        at_input_control.c
 * @brief       AT指令输入控制实现
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-02-04
 *
 * @details     实现AT指令与系统输入控制的接口，包括：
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

#include "at_input_control.h"
#include "FreeRTOS.h"
#include "timers.h"
#include "rtos.h"  /* 包含input_inactivity_timer的声明 */
#include <stdio.h>

/* 定义重置值 */
#ifndef RESET_VALUE
#define RESET_VALUE 0
#endif

/*******************************************************************************
 * @fn          bool at_reset_input_inactivity_timer(void)
 *******************************************************************************
 * @brief       重置输入非活动定时器
 * @details     重置输入非活动定时器，防止系统因无输入而进入休眠状态
 *              此函数主要用于AT指令响应时重置休眠定时器，保持系统活跃
 * @return      bool true: 重置成功, false: 重置失败（定时器不存在或未初始化）
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool at_reset_input_inactivity_timer(void)
{
    /* 检查定时器句柄是否有效 */
    if (input_inactivity_timer == NULL) {
        printf("[AT_INPUT_CTRL] ERROR: Input inactivity timer not initialized\r\n");
        return false;
    }

    /* 重置输入非活动定时器 */
    BaseType_t result = xTimerReset(input_inactivity_timer, RESET_VALUE);
    
    if (result == pdPASS) {
        printf("[AT_INPUT_CTRL] Input inactivity timer reset successfully\r\n");
        return true;
    } else {
        printf("[AT_INPUT_CTRL] ERROR: Failed to reset input inactivity timer\r\n");
        return false;
    }
}