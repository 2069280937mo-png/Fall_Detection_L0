/*******************************************************************************
 * @file        motor_vibrator.h
 * @brief       电机震动模块头文件，提供震动马达控制接口
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-01-12
 *
 * @details     该文件定义了震动马达控制的接口函数、数据类型和配置选项
 *              支持启动震动、停止震动、设置震动时长等功能
 * @note        需要在main.h中通过宏定义控制模块启用/禁用
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-12  liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#ifndef MOTOR_VIBRATOR_H
#define MOTOR_VIBRATOR_H

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "cy_result.h"
#include "cy_gpio.h"
#include "FreeRTOS.h"
#include "timers.h"

/*******************************************************************************
* Macros
*******************************************************************************/
/* 电机控制GPIO引脚定义 */
#define CYBSP_MOTOR_CTL_GPIO_0_PORT         P8_2_PORT
#define CYBSP_MOTOR_CTL_GPIO_0_PIN          P8_2_NUM
#define CYBSP_MOTOR_CTL_GPIO_0_DRIVEMODE    CY_GPIO_DM_STRONG_IN_OFF

/*******************************************************************************
* Data Types
*******************************************************************************/
/**
 * @brief 电机震动模块返回结果枚举
 */
typedef enum
{
    MOTOR_VIBRATOR_SUCCESS = 0,             /**< 操作成功 */
    MOTOR_VIBRATOR_ERROR,                   /**< 一般错误 */
    MOTOR_VIBRATOR_INVALID_PARAM,           /**< 参数无效 */
    MOTOR_VIBRATOR_NOT_INITIALIZED          /**< 模块未初始化 */
} motor_vibrator_result_t;


/*******************************************************************************
* Function Prototypes
*******************************************************************************/
/*******************************************************************************
 * @fn          motor_vibrator_result_t motor_vibrator_init(void)
 *******************************************************************************
 * @brief       初始化电机震动模块
 * @details     配置震动马达控制GPIO引脚为输出模式，默认设置为低电平（停止震动）
 * @return      motor_vibrator_result_t
 *              - MOTOR_VIBRATOR_SUCCESS : 初始化成功
 *              - 其他值 : 初始化失败
 * @note        必须在使用其他电机控制函数前调用此函数
 * @see         motor_vibrator_deinit(), motor_vibrator_start(), motor_vibrator_stop()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-12
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
motor_vibrator_result_t motor_vibrator_init(void);

/*******************************************************************************
 * @fn          motor_vibrator_result_t motor_vibrator_deinit(void)
 *******************************************************************************
 * @brief       反初始化电机震动模块
 * @details     将震动马达控制GPIO引脚设置为高阻态输入模式
 * @return      motor_vibrator_result_t
 *              - MOTOR_VIBRATOR_SUCCESS : 反初始化成功
 *              - 其他值 : 反初始化失败
 * @note        调用此函数后，需要重新调用motor_vibrator_init()才能再次使用模块
 * @see         motor_vibrator_init()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-12
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
motor_vibrator_result_t motor_vibrator_deinit(void);

/*******************************************************************************
 * @fn          motor_vibrator_result_t motor_vibrator_start(void)
 *******************************************************************************
 * @brief       启动电机震动
 * @details     将震动马达控制GPIO引脚设置为高电平，启动震动
 * @return      motor_vibrator_result_t
 *              - MOTOR_VIBRATOR_SUCCESS : 启动成功
 *              - 其他值 : 启动失败
 * @note        引脚拉高时电机震动，拉低时停止震动
 * @see         motor_vibrator_stop(), motor_vibrator_is_running()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-12
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
motor_vibrator_result_t motor_vibrator_start(void);

/*******************************************************************************
 * @fn          motor_vibrator_result_t motor_vibrator_stop(void)
 *******************************************************************************
 * @brief       停止电机震动
 * @details     将震动马达控制GPIO引脚设置为低电平，停止震动
 * @return      motor_vibrator_result_t
 *              - MOTOR_VIBRATOR_SUCCESS : 停止成功
 *              - 其他值 : 停止失败
 * @note        引脚拉高时电机震动，拉低时停止震动
 * @see         motor_vibrator_start(), motor_vibrator_is_running()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-12
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
motor_vibrator_result_t motor_vibrator_stop(void);

/*******************************************************************************
 * @fn          bool motor_vibrator_is_running(void)
 *******************************************************************************
 * @brief       检查电机是否正在震动
 * @details     读取震动马达控制GPIO引脚电平状态
 * @return      bool
 *              - true : 电机正在震动（引脚为高电平）
 *              - false : 电机未震动（引脚为低电平）
 * @note        实时读取GPIO状态，反映当前震动状态
 * @see         motor_vibrator_start(), motor_vibrator_stop()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-12
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool motor_vibrator_is_running(void);

/*******************************************************************************
 * @fn          motor_vibrator_result_t motor_vibrator_vibrate_for_time(uint32_t duration_ms)
 *******************************************************************************
 * @brief       控制电机震动指定时长
 * @details     启动电机震动，持续指定毫秒数后自动停止
 *              此函数会阻塞执行直到震动完成
 * @param[in]   duration_ms  震动持续时间，单位毫秒
 * @return      motor_vibrator_result_t
 *              - MOTOR_VIBRATOR_SUCCESS : 震动完成
 *              - 其他值 : 操作失败
 * @note        此函数会阻塞调用线程，直到震动完成
 * @warning     在中断上下文中使用此函数可能导致系统不稳定
 * @see         motor_vibrator_start(), motor_vibrator_stop()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-12
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
motor_vibrator_result_t motor_vibrator_vibrate_for_time(uint32_t duration_ms);

/*******************************************************************************
 * @fn          motor_vibrator_result_t motor_vibrator_start_with_auto_stop(void)
 *******************************************************************************
 * @brief       启动电机震动并设置2秒后自动停止
 * @details     启动电机震动，并启动一个定时器在2秒后自动停止震动
 * @return      motor_vibrator_result_t
 *              - MOTOR_VIBRATOR_SUCCESS : 启动成功
 *              - 其他值 : 操作失败
 * @note        此函数不会阻塞执行，震动将在2秒后自动停止
 * @see         motor_vibrator_start(), motor_vibrator_stop()
 * @since       v1.0.1
 * @author      liangxiaohu
 * @date        2026-01-13
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
motor_vibrator_result_t motor_vibrator_start_with_auto_stop(void);

#endif /* MOTOR_VIBRATOR_H */

