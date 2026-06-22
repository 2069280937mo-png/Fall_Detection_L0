/*******************************************************************************
 * @file        motor_vibrator.c
 * @brief       电机震动模块实现文件，提供震动马达控制功能
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-01-12
 *
 * @details     该文件实现了震动马达控制的具体功能
 *              包括GPIO初始化、震动控制、状态查询等功能
 * @note        需要包含cy_gpio.h和FreeRTOS头文件
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-12  liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "main.h"
#include "motor_vibrator.h"
#include "cy_gpio.h"
#include "FreeRTOS.h"
#include <stdio.h>

/*******************************************************************************
* Macros
*******************************************************************************/
#define MOTOR_VIBRATOR_LOG_ENABLED        1    /* 启用/禁用调试日志输出 */

#if MOTOR_VIBRATOR_LOG_ENABLED
    #define MOTOR_VIBRATOR_LOG_PRINTF(...)    printf(__VA_ARGS__)
#else
    #define MOTOR_VIBRATOR_LOG_PRINTF(...)
#endif

/*******************************************************************************
* Private Variables
*******************************************************************************/
static bool g_motor_vibrator_initialized = false;    /* 模块初始化状态标志 */

/* FreeRTOS软件定时器相关变量 */
static TimerHandle_t g_motor_vibrator_timer = NULL;  /* 用于自动停止震动的FreeRTOS软件定时器 */
static bool g_timer_active = false;                  /* 定时器活动状态标志 */

/*******************************************************************************
* Function Prototypes
*******************************************************************************/
static void motor_vibrator_timer_callback(TimerHandle_t xTimer);
static motor_vibrator_result_t motor_vibrator_start_auto_stop_timer(void);
static void motor_vibrator_stop_auto_stop_timer(void);

/*******************************************************************************
* Function Definitions
*******************************************************************************/

/*******************************************************************************
 * @fn          static void motor_vibrator_timer_callback(TimerHandle_t xTimer)
 *******************************************************************************
 * @brief       电机震动FreeRTOS软件定时器回调函数
 ******************************************************************************/
static void motor_vibrator_timer_callback(TimerHandle_t xTimer)
{
    (void)xTimer;

    motor_vibrator_stop();
    motor_vibrator_stop_auto_stop_timer();

    MOTOR_VIBRATOR_LOG_PRINTF("[MOTOR] Tmr done, stop\r\n");
}

/*******************************************************************************
 * @fn          static motor_vibrator_result_t motor_vibrator_start_auto_stop_timer(void)
 *******************************************************************************
 * @brief       启动电机震动自动停止定时器
 ******************************************************************************/
static motor_vibrator_result_t motor_vibrator_start_auto_stop_timer(void)
{
    /* 如果已有定时器在运行，则先停止它 */
    if (g_timer_active && g_motor_vibrator_timer != NULL)
    {
        xTimerStop(g_motor_vibrator_timer, 0);
        xTimerDelete(g_motor_vibrator_timer, 0);
        g_motor_vibrator_timer = NULL;
        g_timer_active = false;
    }

    /* 创建软件定时器 */
    g_motor_vibrator_timer = xTimerCreate(
        "MotorVibratorTimer",
        pdMS_TO_TICKS(MOTOR_VIBRATOR_AUTO_STOP_DELAY_MS), /* 500ms */
        pdFALSE,
        (void*)0,
        motor_vibrator_timer_callback
    );

    if (g_motor_vibrator_timer == NULL)
    {
        MOTOR_VIBRATOR_LOG_PRINTF("[MOTOR] Tmr create fail\r\n");
        return MOTOR_VIBRATOR_ERROR;
    }

    /* 启动定时器 */
    BaseType_t result = xTimerStart(g_motor_vibrator_timer, 0);
    if (result != pdPASS)
    {
        MOTOR_VIBRATOR_LOG_PRINTF("[MOTOR] Tmr start fail\r\n");
        xTimerDelete(g_motor_vibrator_timer, 0);
        g_motor_vibrator_timer = NULL;
        return MOTOR_VIBRATOR_ERROR;
    }

    g_timer_active = true;

    MOTOR_VIBRATOR_LOG_PRINTF("[MOTOR] Tmr start %dms\r\n", MOTOR_VIBRATOR_AUTO_STOP_DELAY_MS);
    return MOTOR_VIBRATOR_SUCCESS;
}

/*******************************************************************************
 * @fn          static void motor_vibrator_stop_auto_stop_timer(void)
 *******************************************************************************
 * @brief       停止并删除电机震动自动停止定时器
 ******************************************************************************/
static void motor_vibrator_stop_auto_stop_timer(void)
{
    if (g_motor_vibrator_timer != NULL)
    {
        xTimerStop(g_motor_vibrator_timer, 0);
        xTimerDelete(g_motor_vibrator_timer, 0);
        g_motor_vibrator_timer = NULL;
    }
    g_timer_active = false;
}

/*******************************************************************************
 * @fn          motor_vibrator_result_t motor_vibrator_init(void)
 *******************************************************************************
 * @brief       初始化电机震动模块
 ******************************************************************************/
motor_vibrator_result_t motor_vibrator_init(void)
{
    Cy_GPIO_Pin_FastInit(CYBSP_MOTOR_CTL_GPIO_0_PORT, CYBSP_MOTOR_CTL_GPIO_0_PIN,
                         CYBSP_MOTOR_CTL_GPIO_0_DRIVEMODE, 0U, HSIOM_SEL_GPIO);

    g_motor_vibrator_initialized = true;

    MOTOR_VIBRATOR_LOG_PRINTF("[MOTOR] Init OK\r\n");
    return MOTOR_VIBRATOR_SUCCESS;
}

/*******************************************************************************
 * @fn          motor_vibrator_result_t motor_vibrator_start(void)
 *******************************************************************************
 * @brief       启动电机震动
 ******************************************************************************/
motor_vibrator_result_t motor_vibrator_start(void)
{
    if (!g_motor_vibrator_initialized)
    {
        return MOTOR_VIBRATOR_NOT_INITIALIZED;
    }

    Cy_GPIO_Write(CYBSP_MOTOR_CTL_GPIO_0_PORT,
                  CYBSP_MOTOR_CTL_GPIO_0_PIN,
                  1);

    MOTOR_VIBRATOR_LOG_PRINTF("[MOTOR] Start\r\n");
    return MOTOR_VIBRATOR_SUCCESS;
}

/*******************************************************************************
 * @fn          motor_vibrator_result_t motor_vibrator_stop(void)
 *******************************************************************************
 * @brief       停止电机震动
 ******************************************************************************/
motor_vibrator_result_t motor_vibrator_stop(void)
{
    if (!g_motor_vibrator_initialized)
    {
        return MOTOR_VIBRATOR_NOT_INITIALIZED;
    }

    Cy_GPIO_Write(CYBSP_MOTOR_CTL_GPIO_0_PORT,
                  CYBSP_MOTOR_CTL_GPIO_0_PIN,
                  0);

    MOTOR_VIBRATOR_LOG_PRINTF("[MOTOR] Stop\r\n");
    return MOTOR_VIBRATOR_SUCCESS;
}

/*******************************************************************************
 * @fn          motor_vibrator_result_t motor_vibrator_start_with_auto_stop(void)
 *******************************************************************************
 * @brief       启动电机震动并设置自动停止
 ******************************************************************************/
motor_vibrator_result_t motor_vibrator_start_with_auto_stop(void)
{
    motor_vibrator_result_t result;

    if (!g_motor_vibrator_initialized)
    {
        return MOTOR_VIBRATOR_NOT_INITIALIZED;
    }

    result = motor_vibrator_start();
    if (MOTOR_VIBRATOR_SUCCESS != result)
    {
        return result;
    }

    result = motor_vibrator_start_auto_stop_timer();
    if (MOTOR_VIBRATOR_SUCCESS != result)
    {
        /* 定时器启动失败，但震动已启动 */
        return MOTOR_VIBRATOR_SUCCESS;
    }

    return MOTOR_VIBRATOR_SUCCESS;
}

/* ============================================================================
 * 以下函数当前未使用，已屏蔽以节省代码空间
 * ============================================================================ */
#if 0


/*******************************************************************************
 * @fn          motor_vibrator_result_t motor_vibrator_deinit(void)
 *******************************************************************************
 * @brief       反初始化电机震动模块
 ******************************************************************************/
motor_vibrator_result_t motor_vibrator_deinit(void)
{
    if (!g_motor_vibrator_initialized)
    {
        return MOTOR_VIBRATOR_NOT_INITIALIZED;
    }

    Cy_GPIO_SetDrivemode(CYBSP_MOTOR_CTL_GPIO_0_PORT,
                         CYBSP_MOTOR_CTL_GPIO_0_PIN,
                         CY_GPIO_DM_HIGHZ);

    g_motor_vibrator_initialized = false;

    MOTOR_VIBRATOR_LOG_PRINTF("[MOTOR] Deinit OK\r\n");
    return MOTOR_VIBRATOR_SUCCESS;
}

/*******************************************************************************
 * @fn          bool motor_vibrator_is_running(void)
 *******************************************************************************
 * @brief       检查电机是否正在震动
 ******************************************************************************/
bool motor_vibrator_is_running(void)
{
    if (!g_motor_vibrator_initialized)
    {
        return false;
    }

    uint32_t pin_state = Cy_GPIO_Read(CYBSP_MOTOR_CTL_GPIO_0_PORT,
                                      CYBSP_MOTOR_CTL_GPIO_0_PIN);

    return (pin_state == 1) ? true : false;
}
#endif

/*******************************************************************************
 * @fn          static void motor_vibrator_delay_ms(uint32_t ms)
 *******************************************************************************
 * @brief       毫秒级延时函数（阻塞式）
 ******************************************************************************/
static void motor_vibrator_delay_ms(uint32_t ms)
{
    if (ms > 0)
    {
        Cy_SysLib_Delay(ms);
    }
}

/*******************************************************************************
 * @fn          motor_vibrator_result_t motor_vibrator_vibrate_for_time(uint32_t duration_ms)
 *******************************************************************************
 * @brief       控制电机震动指定时长（阻塞式）
 * @note        此函数会阻塞调用线程，如需非阻塞请使用 motor_vibrator_start_with_auto_stop()
 ******************************************************************************/
motor_vibrator_result_t motor_vibrator_vibrate_for_time(uint32_t duration_ms)
{
    motor_vibrator_result_t result;

    if (!g_motor_vibrator_initialized)
    {
        return MOTOR_VIBRATOR_NOT_INITIALIZED;
    }

    result = motor_vibrator_start();
    if (MOTOR_VIBRATOR_SUCCESS != result)
    {
        return result;
    }

    motor_vibrator_delay_ms(duration_ms);
    MOTOR_VIBRATOR_LOG_PRINTF("[MOTOR] Vibe %lums\r\n", duration_ms);

    result = motor_vibrator_stop();
    if (MOTOR_VIBRATOR_SUCCESS != result)
    {
        return result;
    }

    return MOTOR_VIBRATOR_SUCCESS;
}


/* [] END OF FILE */
