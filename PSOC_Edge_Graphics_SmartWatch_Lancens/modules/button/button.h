/*******************************************************************************
 * @file        button.h
 * @brief       按键驱动模块头文件 - 负责双按键输入检测与事件分发
 * @author      liangxiaohu
 * @version     2.1.0
 * @date        2026-01-19
 *
 * @details     本模块提供SW1/SW2两个按键的短按、长按检测功能:
 *              - 硬件去抖: 10ms软件延时去抖
 *              - 长按阈值: 3秒触发长按事件
 *              - 事件回调: 通过注册回调函数分发SHORT_PRESS/LONG_PRESS事件
 *              - 状态机: IDLE -> DEBOUNCE -> PRESSED -> LONG_TRIGGERED -> IDLE
 *              - 中断驱动: GPIO中断+FreeRTOS任务+软件定时器协同工作
 *              注意: 电源管理功能已迁移至power模块,本模块仅负责按键输入
 *
 *              硬件配置（新版硬件 - 2026-01-13更新）：
 *              SW1: 按下时拉低，松开时拉高，有外部上拉电阻
 *              SW2: 按下时拉高，松开时拉低，有外部下拉电阻
 *              逻辑特性：
 *              - SW1: 按下=低电平(0)，释放=高电平(1)，低电平有效，下降沿中断
 *              - SW2: 按下=高电平(1)，释放=低电平(0)，高电平有效，上升沿中断
 *
 *              SW1: P8[3] - 低电平有效，外部上拉，下降沿中断
 *                   GPIO中断向量: ioss_interrupts_gpio_8_IRQn
 *              SW2: P8[4] - 高电平有效，外部下拉，上升沿中断
 *                   GPIO中断向量: ioss_interrupts_gpio_8_IRQn (共享)
 *
 * @note        初始化顺序: button_init() -> vTaskStartScheduler() -> button_start()
 * @warning     P8[3]/P8[4]不支持DeepSleep唤醒，仅能使用CM55 CPU Sleep模式
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-19    liangxiaohu     2.1.0     修复GPIO配置参数，添加pullUpRes和nonSec字段
 *  2026-01-13    liangxiaohu     2.0.0     新版硬件支持：SW1低电平有效，SW2高电平有效
 *  2025-10-11    liangxiaohu     1.0.1     补充硬件电路原理说明
 *  2025-10-10    liangxiaohu     1.0.0     简化按键驱动,分离电源管理功能
 * @endverbatim
 ******************************************************************************/

#ifndef BUTTON_H
#define BUTTON_H

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "cy_gpio.h"
#include "cy_sysint.h"
#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

/*******************************************************************************
* Macros
*******************************************************************************/
/* GPIO 引脚定义使用 BSP cycfg_pins.h 提供的宏：
 * - CYBSP_SW1_config (P8[3])
 * - CYBSP_SW2_config (P8[4])
 * 这些定义由 Device Configurator 自动生成
 */
#include "cycfg_pins.h"
#if 0
/* 调试开关 */
#define BUTTON_DEBUG_ENABLE           1U
#define BUTTON_ISR_FIX_INTERRUPT_STORM 1U

#if BUTTON_DEBUG_ENABLE
#define BTN_LOG_ISR(fmt, ...)     printf("[BTN_ISR] " fmt, ##__VA_ARGS__)
#define BTN_LOG_TASK(fmt, ...)    printf("[BTN_TASK] " fmt, ##__VA_ARGS__)
#define BTN_LOG_INFO(fmt, ...)    printf("[BUTTON] " fmt, ##__VA_ARGS__)
#else
#define BTN_LOG_ISR(fmt, ...)     ((void)0)
#define BTN_LOG_TASK(fmt, ...)    ((void)0)
#define BTN_LOG_INFO(fmt, ...)    ((void)0)
#endif
#endif
/* 按键参数 */
#define BTN_DEBOUNCE_MS           10U     /* 去抖时间 */
#define BTN_LONG_PRESS_MS         3000U   /* 长按阈值 3秒 */
#define BTN_MAX_PRESS_MS          10000U  /* 最大按压时间10秒（超时保护） */
#define BTN_POLL_INTERVAL_MS      50U     /* 按键轮询间隔（毫秒） */

/* 按键任务参数 */
#define BTN_TASK_STACK_SIZE       256U    /* 按键任务栈大小（字） */
#define BTN_TASK_PRIORITY         (tskIDLE_PRIORITY + 2)  /* 按键任务优先级 */

/* 按键ID */
#define BTN_SW1                   0U
#define BTN_SW2                   1U

/* 按键硬件配置 - 新版硬件 (2026-01-13) */
#define BTN_SW1_ACTIVE_LEVEL      0U      /* SW1低电平有效 (按下=0) */
#define BTN_SW2_ACTIVE_LEVEL      1U      /* SW2高电平有效 (按下=1) */
#define BTN_SW1_IDLE_LEVEL        1U      /* SW1空闲电平 (释放=1) */
#define BTN_SW2_IDLE_LEVEL        0U      /* SW2空闲电平 (释放=0) */

/*******************************************************************************
* 枚举类型
*******************************************************************************/
/* 按键状态机 */
typedef enum {
    BTN_IDLE = 0,
    BTN_DEBOUNCE,
    BTN_PRESSED,
    BTN_LONG_TRIGGERED,
    BTN_RELEASED
} btn_state_t;

/* 按键事件类型 */
typedef enum {
    BTN_EVENT_SHORT_PRESS = 0,
    BTN_EVENT_LONG_PRESS,
    BTN_EVENT_HOLD
} btn_event_t;

/*******************************************************************************
* Function Prototypes
*******************************************************************************/

/*******************************************************************************
 * @fn          cy_rslt_t button_init(void)
 *******************************************************************************
 * @brief       初始化按键驱动硬件和软件资源（新版硬件）
 * @details     执行以下初始化步骤:
 *              1. 配置P8[3](SW1)为输入上拉GPIO，下降沿中断
 *              2. 配置P8[4](SW2)为输入下拉GPIO，上升沿中断
 *              3. 配置GPIO_PRT8中断向量,优先级3
 *              4. 创建两个3秒one-shot定时器用于长按检测
 *              5. 延时50ms等待电路稳定并诊断GPIO初始电平
 *              6. 清除中断标志并使能NVIC中断
 * @return      CY_RSLT_SUCCESS - 初始化成功
 *              CY_RSLT_TYPE_ERROR - 定时器创建失败
 *              其他 - GPIO/中断初始化失败
 * @note        必须在vTaskStartScheduler()之前调用
 * @warning     新版硬件SW1空闲电平为高，SW2空闲电平为低
 *              若检测到异常电平则打印WARNING
 * @see         button_start()
 * @since       v2.0.0
 * @author      liangxiaohu
 * @date        2026-01-13
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t button_init(void);

/*******************************************************************************
 * @fn          cy_rslt_t button_start(void)
 *******************************************************************************
 * @brief       启动按键检测FreeRTOS任务
 * @details     创建优先级为tskIDLE_PRIORITY+2的按键任务:
 *              - 任务名: "BtnTask"
 *              - 栈大小: 256字(1KB)
 *              - 任务通过xTaskNotifyWait()阻塞等待GPIO中断通知
 *              - 唤醒后执行去抖/轮询/事件分发逻辑
 * @return      CY_RSLT_SUCCESS - 任务创建成功
 *              CY_RSLT_TYPE_ERROR - 任务创建失败
 * @note        必须在FreeRTOS调度器启动后调用,通常在main()的app_task中调用
 * @see         button_init(), btn_task()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-10
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t button_start(void);

/*******************************************************************************
 * @fn          void button_register_callback(void (*callback)(uint8_t, btn_event_t))
 *******************************************************************************
 * @brief       注册按键事件回调函数,接收SHORT_PRESS/LONG_PRESS事件
 * @details     回调函数在btn_task上下文中同步调用:
 *              - SHORT_PRESS: 按键释放时持续时间<3秒
 *              - LONG_PRESS: 按键释放时已触发3秒定时器
 *              回调原型: void callback(uint8_t btn_id, btn_event_t event)
 * @param[in]   callback  回调函数指针,参数:
 *                        btn_id - BTN_SW1(0)或BTN_SW2(1)
 *                        event  - BTN_EVENT_SHORT_PRESS或BTN_EVENT_LONG_PRESS
 * @return      无
 * @note        可传入NULL取消注册;回调中不应执行耗时操作(会阻塞按键任务)
 * @par         示例
 * @code
 *              void my_btn_handler(uint8_t btn_id, btn_event_t event) {
 *                  if (btn_id == BTN_SW1 && event == BTN_EVENT_LONG_PRESS) {
 *                      power_enter_sleep();  // 长按进入休眠
 *                  }
 *              }
 *              button_register_callback(my_btn_handler);
 * @endcode
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-10
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void button_register_callback(void (*callback)(uint8_t btn_id, btn_event_t event));

#ifdef __cplusplus
}
#endif

#endif /* BUTTON_H */