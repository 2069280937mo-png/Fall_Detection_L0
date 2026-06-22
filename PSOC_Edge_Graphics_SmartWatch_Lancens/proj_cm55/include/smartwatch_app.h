/*******************************************************************************
 * @file        smartwatch_app.h
 * @brief       智能手表应用头文件 - 常量定义与 API 接口声明
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2025-10-17
 *
 * @details     本头文件提供智能手表应用的公共接口, 包括:
 *              - 宏定义 (亮度、缓冲区大小、GPU 配置等)
 *              - 全局变量声明 (图形上下文、I2C 上下文、LVGL 状态等)
 *              - 函数原型 (初始化、定时器配置、触摸处理等)
 *
 * @note        本文件被多个模块包含, 修改需谨慎考虑依赖关系
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-10-17    liangxiaohu     1.0.0     添加触摸与功耗管理函数声明
 *  2024-XX-XX    Original        0.9.0     初始 Cypress 版本
 * @endverbatim
 ******************************************************************************/

#ifndef INCLUDE_SMARTWATCH_APP_H
#define INCLUDE_SMARTWATCH_APP_H

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "rtos.h"
#include "cy_pdl.h"
#include "cy_graphics.h"
#include "main.h"


/*******************************************************************************
* Macros
*******************************************************************************/
#define TICK_VAL                            (1U)

#define APP_BUFFER_COUNT                    (2U)
/* 64 KB */
#define DEFAULT_GPU_CMD_BUFFER_SIZE         ((64U) * (1024U))
#define GPU_TESSELLATION_BUFFER_SIZE        ((MY_DISP_VER_RES) * 128U)


#define VGLITE_HEAP_SIZE                    (((DEFAULT_GPU_CMD_BUFFER_SIZE) * \
                                              (APP_BUFFER_COUNT)) + \
                                             ((GPU_TESSELLATION_BUFFER_SIZE) * \
                                              (APP_BUFFER_COUNT)))

#define I2C_IRQ_PRIORITY                    (2U)


#define MAX_BRIGHTNESS_PERCENT              (100U)
#define MIN_BRIGHTNESS_PERCENT              (10U)
#define LP_MODE_BRIGHTNESS_PERCENT          (30U)     // LP模式下设置为30%亮度，适中且节能

/* Macro to calculate brightness count. 
 * 255 is the max PWM period for 7" display. 
 * The max value of brightness control register for 1.43" round display is 255. 
 */
#define SET_BRIGHTNESS(percentage)       ((uint8_t)(((percentage) * 255) / 100))


/*******************************************************************************
* Global Variables
*******************************************************************************/
extern GFXSS_Type* base;
extern volatile uint8_t brightness;
extern cy_stc_gfx_context_t gfx_context;
extern cy_stc_scb_i2c_context_t i2c_context;
extern volatile bool s_lvgl_initialized;
extern volatile uint8_t screen_wkp_evt;
extern bool handle_screen_refresh(void);
#if defined(MTB_DISPLAY_CO5300)
extern TimerHandle_t lp_task_timer;
#endif /*defined(MTB_DISPLAY_CO5300)*/
/*******************************************************************************
* Function Prototypes
*******************************************************************************/
void setup_tickless_idle_timer(void);
cy_rslt_t smartwatch_app_init(void);
#if defined(MTB_DISPLAY_CO5300)
void stop_and_reset_timer(void);
#endif /*defined(MTB_DISPLAY_CO5300)*/
/* 触摸和功耗管理函数 */
bool touch_wakeup_from_lowpower(void);
bool handle_touch_in_active_mode(void);

void task_delay_by_power_state(void);
void rest_inactive_timer(void);

void turn_on_the_screen(void);
void turn_off_the_screen(void);


#if defined(__cplusplus)
}
#endif /* __cplusplus */

#endif /* INCLUDE_SMARTWATCH_APP_H */

/* [] END OF FILE */
