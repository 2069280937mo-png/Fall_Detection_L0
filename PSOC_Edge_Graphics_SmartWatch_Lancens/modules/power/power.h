/*******************************************************************************
 * @file        power.h
 * @brief       电源管理模块头文件 - 休眠唤醒、电源模式切换
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2025-10-17
 *
 * @details     提供电源管理功能，包括高性能/低功耗/超低功耗/休眠模式切换，
 *              支持按键唤醒、任务挂起恢复、TPS628438 LDO电源控制等功能
 * @note        需要配合button模块和tps628438模块使用
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-10-10    liangxiaohu     1.0.0     初始创建
 *  2025-10-17    liangxiaohu     1.0.1     更新文件头注释格式
 * @endverbatim
 ******************************************************************************/

#ifndef POWER_H
#define POWER_H

#ifdef __cplusplus
extern "C" {
#endif

#if 0  /* 暂时未使用的头文件 */
#include "cy_result.h"
#include "cy_syspm.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdint.h>
#include <stdbool.h>
#endif

#include <stdint.h>
#include <stdio.h>

/*******************************************************************************
* 宏定义
*******************************************************************************/
/* 调试开关 */
#define POWER_DEBUG_ENABLE    1U

#if POWER_DEBUG_ENABLE
#define PWR_LOG(fmt, ...)     printf("[POWER] " fmt, ##__VA_ARGS__)
#else
#define PWR_LOG(fmt, ...)     ((void)0)
#endif

#if 0  /* 暂时未使用的枚举 */
/*******************************************************************************
* 枚举类型
*******************************************************************************/
typedef enum
{
    POWER_MODE_HP = 0,      /* 高性能模式 */
    POWER_MODE_LP,          /* 低功耗模式 */
    POWER_MODE_ULP,         /* 超低功耗模式 */
    POWER_MODE_SLEEP,       /* 休眠模式 */
    POWER_MODE_HIBERNATE    /* 休眠模式 */
} power_mode_t;
#endif

/*******************************************************************************
* 函数原型
*******************************************************************************/

#if 0  /* 暂时未使用的函数声明 */
/*******************************************************************************
 * @fn          cy_rslt_t power_init(void)
 *******************************************************************************
 * @brief       电源管理模块初始化
 * @details     初始化电源管理模块，设置默认电源模式为高性能模式(HP)，
 *              配置SOCMEM为DeepSleep模式，初始化休眠标志
 * @param       无
 * @return      CY_RSLT_SUCCESS - 初始化成功
 * @note        需要在FreeRTOS调度器启动前调用
 * @par         示例
 * @code
 *              // 在 main() 中初始化电源管理
 *              cy_rslt_t result = power_init();
 *              if (result == CY_RSLT_SUCCESS) {
 *                  printf("Power module initialized\n");
 *              }
 * @endcode
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t power_init(void);
#endif


#if 0  /* exit_sleep_mode暂时未使用 */
/*******************************************************************************
 * @fn          void exit_sleep_mode(void)
 *******************************************************************************
 * @brief       从休眠模式唤醒（内部函数，由中断自动调用）
 * @details     执行以下操作退出休眠：
 *              1. 计算休眠时长和统计信息
 *              2. 使能TPS628438 LDO，恢复3.3V供电
 *              3. 等待LDO输出稳定（100ms）
 *              4. 恢复所有外设任务
 *              5. 清除休眠标志，恢复到高性能模式
 * @param       无
 * @return      无
 * @note        该函数通常在GPIO中断中被调用，用户不需要手动调用
 * @see         enter_sleep_mode()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void exit_sleep_mode(void);
#endif  /* exit_sleep_mode */

#if 0  /* 暂时未使用的函数声明 */
/*******************************************************************************
 * @fn          void power_switch_mode(power_mode_t mode)
 *******************************************************************************
 * @brief       切换系统电源模式
 * @details     支持以下电源模式切换：
 *              - POWER_MODE_HP: 高性能模式 (400MHz, DPLL-LP)
 *              - POWER_MODE_LP: 低功耗模式 (140MHz, DPLL-LP)
 *              - POWER_MODE_ULP: 超低功耗模式 (50MHz, IHO)
 *              - POWER_MODE_HIBERNATE: 休眠模式 (PIN1_LOW唤醒)
 *              切换时自动调整RRAM电压、时钟分频、UART波特率
 * @param[in]   mode  目标电源模式，取值范围见power_mode_t枚举
 * @return      无
 * @note        切换模式会影响系统性能和功耗，需根据应用场景选择
 * @par         示例
 * @code
 *              // 切换到超低功耗模式
 *              power_switch_mode(POWER_MODE_ULP);
 * @endcode
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void power_switch_mode(power_mode_t mode);
#endif

#if 0  /* power_get_current_mode暂时未使用 */
/*******************************************************************************
 * @fn          power_mode_t power_get_current_mode(void)
 *******************************************************************************
 * @brief       获取当前系统电源模式
 * @details     返回当前系统所处的电源模式状态
 * @param       无
 * @return      power_mode_t  当前电源模式
 *              - POWER_MODE_HP: 高性能模式
 *              - POWER_MODE_LP: 低功耗模式
 *              - POWER_MODE_ULP: 超低功耗模式
 *              - POWER_MODE_SLEEP: 休眠模式
 *              - POWER_MODE_HIBERNATE: 休眠模式
 * @note        该函数可用于在切换模式前查询当前状态
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
power_mode_t power_get_current_mode(void);
#endif  /* power_get_current_mode */

/*******************************************************************************
 * @fn          void power_enter_hibernate_mode(void)
 *******************************************************************************
 * @brief       进入Hibernate深度休眠模式
 * @details     将系统切换到Hibernate模式，系统几乎完全关闭，
 *              仅保留GPIO唤醒功能，唤醒后系统会重新启动（类似于复位）
 * @param       无
 * @return      无（正常情况下不会返回，系统进入休眠）
 * @note        Hibernate模式功耗极低
 * @warning     进入Hibernate后所有RAM数据丢失，仅保留部分寄存器状态
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void power_enter_hibernate_mode(void);

/*******************************************************************************
 * @fn          void hibernate_preparation(void)
 *******************************************************************************
 * @brief       Hibernate 模式前的 GPIO 与电源准备工作
 * @details     与 deep_sleep_preparation() 的区别：
 *              - 不操作 WATCH_POWER_CTRL（避免触发硬关机）
 *              - 通过 IPC 通知 CM33NS 关闭其控制的外设（由调用方负责 IPC）
 *              - 仅关闭 CM55 直接控制的电源和外设 GPIO
 *              - 保留必要的唤醒中断源
 * @param       无
 * @return      无
 * @note        此函数应在 power_enter_hibernate_mode() 中替换 deep_sleep_preparation()
 * @since       v1.0.0
 * @author      developer_cn
 * @date        2026-05-27
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void hibernate_preparation(void);

#if 0  /* 暂时未使用的函数声明 */
/*******************************************************************************
 * @fn          void power_handle_button_event(uint8_t btn_id, uint8_t event_type)
 *******************************************************************************
 * @brief       按键事件处理回调函数（由button模块调用）
 * @details     根据按键ID和事件类型执行相应的电源管理操作：
 *              SW2按键：
 *                - 短按(event_type=0): 在HP模式下切换到ULP模式，
 *                                     在ULP模式下切换回HP模式
 *                - 长按(event_type=1): 进入休眠模式
 * @param[in]   btn_id      按键ID，取值：0=BTN_SW1, 1=BTN_SW2
 * @param[in]   event_type  事件类型，取值：0=短按, 1=长按
 * @return      无
 * @note        该函数由button模块的中断回调自动调用，用户无需手动调用
 * @par         示例
 * @code
 *              // 在button模块中注册回调
 *              // power_handle_button_event(1, 0); // SW2短按
 *              // power_handle_button_event(1, 1); // SW2长按
 * @endcode
 * @see         enter_sleep_mode(), power_switch_mode()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void power_handle_button_event(uint8_t btn_id, uint8_t event_type);
#endif

#ifdef __cplusplus
}
#endif

#endif /* POWER_H */
