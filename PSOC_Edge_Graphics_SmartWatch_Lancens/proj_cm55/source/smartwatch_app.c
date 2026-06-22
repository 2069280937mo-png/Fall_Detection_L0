/*******************************************************************************
 * @file        smartwatch_app.c
 * @brief       智能手表应用程序核心实现 (基于 LVGL 图形库)
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2025-10-17
 *
 * @details     本文件实现智能手表应用的核心功能, 包括:
 *              - VGLite GPU 图形加速初始化与管理
 *              - LVGL 图形库的配置与线程安全封装
 *              - 触摸事件处理 (低功耗唤醒、激活模式响应)
 *              - 功耗状态管理 (HP/LP/ULP 三态切换)
 *              - 屏幕刷新任务调度 (根据功耗状态动态调整刷新率)
 *              - 帧传输任务 (针对 CO5300 MIPI DSI 显示屏)
 *              - 中断处理 (GPU/I2C/LPTimer)
 *
 * @note        硬件依赖:
 *              - MCU: PSOC Edge E84 (Cortex-M55 @400MHz)
 *              - 显示屏: CO5300 (MIPI DSI, 1 data lane)
 *              - 触控: CST820 (I²C 0x38)
 *              - 电源管理: TPS628438 LDO (P5[0] 控制)
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-10-17    liangxiaohu     1.0.0     重构主循环, 统一函数封装风格
 *  2024-XX-XX    Original        0.9.0     初始 Cypress 版本
 * @endverbatim
 ******************************************************************************/

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "smartwatch_app.h"

#include "lv_port_disp.h"
#include "lv_port_indev.h"

#include "lv_indev.h"
#include "lv_indev_private.h"

#include "vg_lite_platform.h"

#include "ui.h"
#include "app_state_manager.h"
#include "clock_cm55.h"

#include "app_logger.h"
#include "log_control.h"
#include "lv_api_map_v8.h"

#include "main_screens.h"
#include "fall_screen.h"
#include <stdio.h>

#if defined(MTB_DISPLAY_CO5300)
#include "mtb_display_co5300.h"
#elif defined(W4P3INCH_DISP)
#include "mtb_disp_dsi_waveshare_4p3.h"
#endif

#include "power.h"  /* 电源管理模块 - 用于触摸唤醒时恢复 HP 模式 */
#include "main.h"

/* SRAM 传感器数据读取模块 - 用于从CM33-NS读取PPG数据 */
#include "sensor_data_reader_cm55.h"

/* 步数历史管理模块 - CM55 独占管理历史区和 Flash 持久化 */
#include "step_history_reader_cm55.h"

/* CM55 时钟模块 */
#include "clock_cm55.h"



/*******************************************************************************
 * 跌倒检测 UI 触发函数 - 由 IPC 回调调用
 ******************************************************************************/
void trigger_fall_detection_ui(void)
{
    printf("[FALL-UI] Triggering fall detection UI\r\n");
    
    /* 跳转到SOS界面 */
    clean_up_and_start_calling();
    goto_screen(SCREEN_CALLING_SOS);
    
    /* 启动自动拨号倒计时 (10秒后自动拨打SOS) */
    start_auto_dial_prepare();
    
    printf("[FALL-UI] Fall screen displayed, auto-dial timer started\r\n");
}




/*******************************************************************************
* Macros
*******************************************************************************/
#if defined(W4P3INCH_DISP)  
#define USER_BTN1_IRQ_PRIORITY              (3U)
#endif /* W4P3INCH_DISP */

#define DEFAULT_SYSPM_CALLBACK_ORDER        (0U)
#define RESET_VAL                           (0U)
#define SET_VAL                             (1U)
#define LVGL_REFRESH_TIME_MS                (1000U)
#if defined(MTB_DISPLAY_CO5300)
#define SCREEN_REFRESH_TIME_MS              (50U)
#define LP_TASK_TIMER_DEFAULT_TIME          (1000U)
#define LP_TASK_TIMER_RESET_TIME            (9000U)
#define LVGL_REFRESH_TIME_MS                (9000U)
#elif defined(W4P3INCH_DISP)
#define LVGL_REFRESH_TIME_MS                (1000U)
#define HIGH_PERF_REFRESH_MIN_TIME_MS       (10U)
#define LOW_POWER_SCREEN_REFRESH_TIME_MS    (200U)
#endif 

/* Enabling or disabling a MCWDT requires a wait time of upto 2 CLK_LF cycles
 * to come into effect. This wait time value will depend on the actual CLK_LF
 * frequency set by the BSP.
 */
#define LPTIMER_1_WAIT_TIME_USEC            (62U)

/* Define the LPTimer interrupt priority number. '1' implies highest priority.
 */
#define APP_LPTIMER_INTERRUPT_PRIORITY      (1U)


/*******************************************************************************
* Global Variables
*******************************************************************************/
GFXSS_Type* base = (GFXSS_Type*) GFXSS;
extern cy_stc_gfx_context_t gfx_context;
cy_stc_scb_i2c_context_t i2c_context;

/* Heap memory for VGLite to allocate memory for buffers, command, and
   tessellation buffers */
CY_SECTION(".cy_gpu_buf") uint8_t vglite_mem[VGLITE_HEAP_SIZE] = { 0xFF };

volatile bool s_lvgl_initialized = false;
volatile uint8_t brightness      = DEFAULT_BRIGHTNESS_LEVEL;
volatile uint8_t screen_wkp_evt = 0;

#if defined(MTB_DISPLAY_CO5300)
TaskHandle_t rtos_frame_tx_task_handle = NULL;
#endif /* MTB_DISPLAY_CO5300 */

TaskHandle_t rtos_app_state_manager_task_handle = NULL;
TaskHandle_t rtos_app_task_handle = NULL;
SemaphoreHandle_t lvgl_mutex = NULL;

#if 0  // I2C 初始化已移至 main.c，此配置不再使用
/* SCB0 - I2C interrupt configuration */
const cy_stc_sysint_t i2c_scb_irq_cfg =
{
    .intrSrc      = CYBSP_TP_I2C_CONTROL_IRQ,
    .intrPriority = I2C_IRQ_PRIORITY,
};
#endif

/* GPU interrupt configuration */
const cy_stc_sysint_t gpu_int_config =
{
    .intrSrc      = GFXSS_GPU_IRQ,
    .intrPriority = GPU_INT_PRIORITY
};

#if defined(W4P3INCH_DISP)
/* Display controller interrupt configuration */
const cy_stc_sysint_t dc_int_config =
{
    .intrSrc      = GFXSS_DC_IRQ,
    .intrPriority = DC_INT_PRIORITY
};

/* USER BTN1 interrupt configuration */
const cy_stc_sysint_t user_btn1_irq_cfg =
{
    .intrSrc      = CYBSP_USER_BTN1_IRQ,
    .intrPriority = USER_BTN1_IRQ_PRIORITY
};
#endif /* W4P3INCH_DISP */

cy_stc_syspm_callback_params_t gfx_deep_sleep_app_params =
{
    .base = (GFXSS_Type*) GFXSS,
    .context = &gfx_context
};

cy_stc_syspm_callback_t gfx_deep_sleep_callback_cfg =
{
    .callback       = Cy_GFXSS_DeepSleepCallback,
    .type           = CY_SYSPM_DEEPSLEEP,
    .skipMode       = SYSPM_SKIP_MODE,
    .callbackParams = &gfx_deep_sleep_app_params,
    .prevItm        = NULL,
    .nextItm        = NULL,
    .order          = DEFAULT_SYSPM_CALLBACK_ORDER
};

/* GPU memory configuration */
vg_module_parameters_t gpu_mem_params = 
{
    .register_mem_base      = (uint32_t) GFXSS_GFXSS_GPU_GCNANO,
    .gpu_mem_base[0]        = RESET_VAL,
    .contiguous_mem_base[0] = (volatile void *) vglite_mem,
    .contiguous_mem_size[0] = VGLITE_HEAP_SIZE
};

/* LPTimer HAL object */
static mtb_hal_lptimer_t lptimer_obj;

#if defined(MTB_DISPLAY_CO5300)
TimerHandle_t lp_task_timer = NULL;
static int run_count = 0;
#endif /*defined(MTB_DISPLAY_CO5300)*/

#if defined(W4P3INCH_DISP)
/*******************************************************************************
 * @fn          static void dc_irq_handler(void)
 *******************************************************************************
 * @brief       显示控制器 (DC) 中断处理函数
 * @details     当显示控制器完成当前帧缓冲区传输后触发此中断
 *              主要操作:
 *              - 清除帧缓冲挂起标志 (fb_pending)
 *              - 清除 DC 中断标志位
 * @param       void
 * @return      void
 * @note        仅用于 W4P3INCH_DISP (4.3寸显示屏) 配置
 * @warning     中断上下文执行, 不可调用阻塞函数
 * @see         Cy_GFXSS_Clear_DC_Interrupt() - GFXSS 库函数
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void dc_irq_handler(void)
{
    fb_pending = false;
    Cy_GFXSS_Clear_DC_Interrupt(base, &gfx_context);
}
#endif /* W4P3INCH_DISP */


void rest_inactive_timer(void)
{
	xTimerReset(input_inactivity_timer, RESET_VAL);
}

#if defined(MTB_DISPLAY_CO5300)
/*******************************************************************************
 * @fn          static void frame_transfer_task(void *arg)
 *******************************************************************************
 * @brief       帧传输 FreeRTOS 任务
 * @details     负责将渲染完成的帧从显示控制器传输到 CO5300 MIPI DSI 显示屏
 *              工作流程:
 *              1. 等待任务通知 (由 GPU 渲染完成后触发)
 *              2. 调用 GFXSS 库函数执行帧传输
 *              3. 设置传输完成标志
 * @param[in]   arg  任务参数 (未使用)
 * @return      void (任务永不返回)
 * @note        仅用于 MTB_DISPLAY_CO5300 (1.43寸圆形显示屏) 配置
 *              任务优先级由 FRAME_TX_TASK_PRIORITY 定义
 * @warning     任务在无限循环中运行, 依赖任务通知机制唤醒
 * @see         Cy_GFXSS_Transfer_Frame() - 帧传输库函数
 * @see         smartwatch_app_init() - 任务创建位置
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void frame_transfer_task(void *arg)
{
    CY_UNUSED_PARAMETER(arg);

    frame_tx_done = true;

    for (;;)
    {
        if (pdPASS == xTaskNotifyWait(RESET_VAL, RESET_VAL, NULL, portMAX_DELAY))
        {
            Cy_GFXSS_Transfer_Frame((GFXSS_Type*) GFXSS, &gfx_context);

            frame_tx_done = true;
        }
    }
}
#endif /* MTB_DISPLAY_CO5300 */


/*******************************************************************************
 * @fn          static void gpu_irq_handler(void)
 *******************************************************************************
 * @brief       GPU 中断处理函数
 * @details     当 GPU 完成帧渲染合成后触发此中断
 *              处理流程:
 *              1. 清除 GFXSS GPU 中断标志
 *              2. 调用 VGLite 库的中断处理函数
 * @param       void
 * @return      void
 * @note        此中断用于 VGLite GPU 加速渲染
 *              中断优先级由 GPU_INT_PRIORITY 定义
 * @warning     中断上下文执行, 执行时间需尽可能短
 * @see         vg_lite_IRQHandler() - VGLite 库中断处理
 * @see         Cy_GFXSS_Clear_GPU_Interrupt() - GFXSS 库函数
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void gpu_irq_handler(void)
{
    Cy_GFXSS_Clear_GPU_Interrupt(base, &gfx_context);
    vg_lite_IRQHandler();
}


/*******************************************************************************
 * @fn          void i2c_interrupt_callback(void)
 *******************************************************************************
 * @brief       I2C 中断回调函数
 * @details     处理 I2C 总线中断, 使能 I2C 控制器高层功能正常工作
 *              此函数将中断转发给 Cypress SCB I2C 驱动处理
 * @param       void
 * @return      void
 * @note        本函数被 main.c 调用, 因此不能声明为 static
 *              I2C 总线用于与触控芯片 CST820 通信 (0x38)
 * @warning     中断上下文执行
 * @see         Cy_SCB_I2C_Interrupt() - SCB I2C 驱动中断处理
 * @see         CYBSP_TP_I2C_CONTROL_HW - I2C 硬件实例宏定义
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void i2c_interrupt_callback(void)
{
    Cy_SCB_I2C_Interrupt(CYBSP_TP_I2C_CONTROL_HW, &i2c_context);
}


/*******************************************************************************
 * @fn          static void lptimer_interrupt_handler(void)
 *******************************************************************************
 * @brief       低功耗定时器 (LPTimer) 中断处理函数
 * @details     处理 LPTIMER_1 实例的中断, 用于 FreeRTOS Tickless Idle 模式
 *              调用 HAL 库函数处理中断逻辑
 * @param       void
 * @return      void
 * @note        LPTIMER_1 用于实现 RTOS 无滴答空闲模式, 允许深度睡眠
 *              中断优先级由 APP_LPTIMER_INTERRUPT_PRIORITY 定义
 * @warning     中断上下文执行
 * @see         mtb_hal_lptimer_process_interrupt() - HAL 库中断处理
 * @see         setup_tickless_idle_timer() - LPTimer 初始化函数
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void lptimer_interrupt_handler(void)
{
    mtb_hal_lptimer_process_interrupt(&lptimer_obj);
}


/*******************************************************************************
 * @fn          __STATIC_INLINE void refresh_screen(void)
 *******************************************************************************
 * @brief       线程安全的屏幕刷新函数
 * @details     通过互斥锁保护, 安全调用 LVGL 的 lv_timer_handler()
 *              功能包括:
 *              - 重绘屏幕 (如果需要)
 *              - 处理输入设备事件
 *              - 执行动画效果
 *              - 根据功耗状态动态调整刷新周期
 * @param       void
 * @return      void
 * @note        函数使用 FreeRTOS 互斥锁 lvgl_mutex 保护 LVGL API 调用
 *              在低功耗状态下会调整定时器周期为 LVGL_REFRESH_TIME_MS
 * @warning     必须在 LVGL 初始化完成后调用
 * @see         lv_timer_handler() - LVGL 核心任务处理函数
 * @see         lvgl_mutex - LVGL 线程安全互斥锁
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

__STATIC_INLINE uint32_t refresh_screen(void)
{
    lv_display_t *disp        = NULL;  // 显示设备句柄，用于获取默认显示器
    lv_timer_t *anim_timer = NULL;     // 动画计时器句柄，用于管理动画刷新周期
    uint32_t ret           = RESET_VAL; // 返回值，存储 lv_timer_handler() 的执行结果

    // 获取互斥锁，确保线程安全，保护对LVGL API的并发访问
    if (xSemaphoreTake(lvgl_mutex, portMAX_DELAY) == pdTRUE)
    {
        // 调用LVGL核心定时器处理函数，执行以下操作：
        // - 处理待处理的UI任务
        // - 重绘需要更新的屏幕区域
        // - 处理输入设备事件
        // - 执行动画效果
        // - 返回下次刷新所需的毫秒数

        
        
        ret = lv_timer_handler();
        



        // 如果当前处于低功耗状态且状态转换已完成
        if ((LOW_POWER_STATE == active_state) && state_change_complete)
        {
            // 获取默认显示器对象
            disp = lv_display_get_default();

            // 获取显示器的刷新定时器
            lv_timer_t *refr_timer = lv_display_get_refr_timer(disp);
            if (refr_timer)
            {
                // 将刷新定时器周期设置为低功耗模式下的刷新间隔（节省电量）
                lv_timer_set_period(refr_timer, LVGL_REFRESH_TIME_MS);
            }

            // 获取全局动画定时器
            anim_timer = lv_anim_get_timer();
            // 将动画定时器周期也设置为低功耗模式下的刷新间隔
            lv_timer_set_period(anim_timer, LVGL_REFRESH_TIME_MS);

            // 标记状态转换已完成处理，重置状态变更完成标志
            state_change_complete = false;

        }
        // 如果不是低功耗状态但状态变化已完成
        else if (state_change_complete)
        {
            // 重置状态变更完成标志
            state_change_complete = false;
        }

        // 释放互斥锁，允许其他任务访问LVGL API
        xSemaphoreGive(lvgl_mutex);
    }

    // 返回lv_timer_handler()的执行结果（下次刷新所需的时间间隔）
    return ret;
}
#if 0
void refresh_screen_form_outside(void)
{
	//refresh_screen();
	lv_timer_handler();
}
#endif

#if 0//把一些过去旧的用不上的函数先屏蔽起来
/*******************************************************************************
 * @fn          bool touch_wakeup_from_lowpower(void)
 *******************************************************************************
 * @brief       从低功耗/超低功耗状态触摸唤醒处理
 * @details     检测到触摸事件且系统处于低功耗状态时, 执行完整的唤醒流程:
 *              1. 开启 MIPI DSI 显示屏
 *              2. 恢复 CPU 高性能模式 (400MHz)
 *              3. 更新系统状态标志
 *              4. 重启 10 秒无操作倒计时
 * @param       void
 * @return      true  - 成功执行唤醒操作
 *              false - 未满足唤醒条件 (未触摸或非低功耗状态)
 * @note        仅处理唤醒逻辑, 不响应具体触摸坐标
 * @warning     必须在 FreeRTOS 任务上下文中调用 (使用了 xTimerReset)
 * @see         input_inactivity_timer_callback() - 自动灭屏逻辑
 * @see         mtb_ctp_cst820_interrupt_handler() - 触摸中断源
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool touch_wakeup_from_lowpower(void)
{
	if ((touch_activity) && ((ULTRA_LOW_POWER_STATE == active_state)
	                      || (LOW_POWER_STATE == active_state)))
	{
		printf("[TOUCH_WAKEUP] 触摸唤醒: 亮屏 + 恢复 HP 模式\n");

		/* 1. 先亮屏: 退出睡眠模式, 开启 MIPI DSI 显示控制器 */
		//mtb_display_co5300_sleep_out(&base->GFXSS_MIPIDSI);  // 先退出睡眠模式
		Cy_SysLib_Delay(120);  // 等待睡眠模式完全退出
		mtb_display_co5300_on(&base->GFXSS_MIPIDSI);  // 再开启显示

		/* 2. 调用 power 模块恢复 HP 模式 (真正提升 CPU 频率至 400MHz) */
		power_switch_mode(POWER_MODE_HP);

		/* 3. 清除触摸事件标志并更新系统状态 */
		clear_touch_event();                      // 清除 CST820 的 touch_event 标志
		active_state = HIGH_PERFORMANCE_STATE;   // 切换到高性能状态
		display_active_timeout = false;          // 取消显示超时标志

		/* 4. 重置 10 秒无操作倒计时定时器, 重新开始计时 */
		xTimerReset(input_inactivity_timer, RESET_VAL);

		return true;
	}
	return false;
}


/*******************************************************************************
 * @fn          bool handle_touch_in_active_mode(void)
 *******************************************************************************
 * @brief       处理高性能模式下的触摸事件
 * @details     当系统处于激活状态 (非低功耗) 且检测到触摸时:
 *              - 若已在高性能模式: 刷新屏幕并重置倒计时
 *              - 若在其他状态: 切换到高性能模式 (异常情况)
 * @param       void
 * @return      true  - 处理了触摸事件
 *              false - 无触摸事件或显示已超时
 * @note        处理完成后会清除 touch_activity 标志
 * @warning     必须在 FreeRTOS 任务上下文中调用
 * @see         touch_wakeup_from_lowpower() - 低功耗唤醒处理
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool handle_touch_in_active_mode(void)
{
	if ((touch_activity) && (!display_active_timeout))
	{
		if (HIGH_PERFORMANCE_STATE == active_state)
		{
			/* 高性能模式下的正常触摸响应: 刷新屏幕并重置倒计时 */
			refresh_screen();
			xTimerReset(input_inactivity_timer, RESET_VAL);
		}
		else
		{
			/* 异常分支: 从非低功耗、非高性能状态切换到高性能模式 */
			LOG_WARNING("[WARN] Unexpected state: touch in active mode but not HP state\n");
			active_state = HIGH_PERFORMANCE_STATE;
			xTaskNotify(rtos_app_state_manager_task_handle, RESET_VAL, eNoAction);
		}

		touch_activity = false;  // 清除触摸事件标志
		return true;
	}
	return false;
}

/*******************************************************************************
 * @fn          void task_delay_by_power_state(void)
 *******************************************************************************
 * @brief       根据当前功耗状态执行任务延时
 * @details     根据系统功耗状态决定任务延时时间:
 *              - 超低功耗模式: 不延时 (任务将阻塞在唤醒事件上)
 *              - 其他模式: 延时 SCREEN_REFRESH_TIME_MS (50ms)
 * @param       void
 * @return      void
 * @note        超低功耗模式下不延时可避免不必要的 CPU 唤醒
 * @warning     延时时间影响屏幕刷新率, 修改需谨慎
 * @see         SCREEN_REFRESH_TIME_MS - 刷新间隔宏定义
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void task_delay_by_power_state(void)
{
	if (ULTRA_LOW_POWER_STATE != active_state)
	{
		vTaskDelay(pdMS_TO_TICKS(SCREEN_REFRESH_TIME_MS));
	}
}


/*******************************************************************************
 * @fn          bool handle_screen_refresh(void)
 *******************************************************************************
 * @brief       处理正常模式下的屏幕刷新
 * @details     当无触摸事件且未超时时, 执行 LVGL 屏幕刷新
 *              仅在非超低功耗状态下执行
 * @param       void
 * @return      true  - 执行了屏幕刷新
 *              false - 不满足刷新条件 (超低功耗或已超时)
 * @note        此函数处理 LVGL 的周期性刷新任务
 * @warning     在超低功耗状态下不执行刷新以节省功耗
 * @see         refresh_screen() - 实际的屏幕刷新实现
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool handle_screen_refresh(void)
{
	if (ULTRA_LOW_POWER_STATE != active_state)
	{
        LOG_DEBUG("handle_screen_refresh refresh_screen!\n\r");
		refresh_screen();
		return true;
	}
    LOG_DEBUG("handle_screen_refresh fail!\n\r");
	return false;
}
#endif

/*******************************************************************************
 * @fn          static void smartwatch_app_task(void *arg)
 *******************************************************************************
 * @brief       智能手表应用主任务
 * @details     FreeRTOS 任务, 负责:
 *              1. VGLite GPU 初始化与内存分配
 *              2. LVGL 图形库初始化
 *              3. 触控与显示驱动初始化
 *              4. UI 界面创建 (主屏/跌倒检测屏)
 *              5. 通知其他任务开始工作 (时间/计步)
 *              6. 进入主循环: 处理触摸、刷新屏幕、管理功耗
 * @param[in]   arg  任务参数 (未使用)
 * @return      void (任务永不返回)
 * @note        任务优先级由 APP_TASK_PRIORITY 定义
 *              主循环刷新率: 50ms (SCREEN_REFRESH_TIME_MS)
 * @warning     此任务在系统启动后必须成功运行, 否则手表功能失效
 * @see         lv_init() - LVGL 初始化
 * @see         vg_lite_init() - VGLite GPU 初始化
 * @see         touch_wakeup_from_lowpower() - 触摸唤醒处理
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
extern int touchpad_init_ok;
static void smartwatch_app_task(void *arg)
{
	
	/*test only*/
	TickType_t start, end;
	
	
    vg_lite_error_t result = VG_LITE_SUCCESS;
    volatile uint8_t brightness;
    LOG_INFO("Start smartwatch_app_task\n");
#if defined(W4P3INCH_DISP)
    uint32_t time_till_next = RESET_VAL;
#endif /* defined(W4P3INCH_DISP) */

    CY_UNUSED_PARAMETER(arg);

    /* Allocate memory for VGLite from the vglite_heap_base */
    vg_lite_init_mem(&gpu_mem_params);

    /* Initialize the memory and data structures needed for VGLite draw/blit
       functions */
    result = vg_lite_init(DEFAULT_VG_LITE_TW_WIDTH, DEFAULT_VG_LITE_TW_HEIGHT);
    if (VG_LITE_SUCCESS != result)
    {
        /* 首次初始化失败时s_reference可能为0，调用vg_lite_close()会导致其下溢为负数，
         * 后续init将永久跳过HAL/GPU初始化。首次启动无需close清理。 */
        process_error((cy_rslt_t)result, "VGLite initialization failed. STOP.");
    }
    /* Initialize LVGL library */
    lv_init();
    lv_port_disp_init();
    lv_port_indev_init();

    brightness = DEFAULT_BRIGHTNESS_LEVEL;//默认亮度
    mtb_display_co5300_set_brightness(&base->GFXSS_MIPIDSI, SET_BRIGHTNESS(brightness));

    s_lvgl_initialized = true;
    
    if(touchpad_init_ok == 1)
    {
		//ui_init();
		create_home_screens();
		create_fall_screens();
	}



    /* Notify the clock_cm55_task that UI init is done */
    xTaskNotifyGive(clock_cm55_task_handle);

#if defined(MTB_DISPLAY_CO5300)
    /* Start input_inactivity_timer to track inactivity on display */
    if (pdPASS != input_inactivity_timer_start())
    {
        process_error(CY_RTOS_GENERAL_ERROR, "input_inactivity_timer start failed. STOP.");
    }
#elif defined(W4P3INCH_DISP)
    /* Ensure button interrupt is unmasked and enabled (handled in main too) */
    Cy_GPIO_ClearInterrupt(CYBSP_USER_BTN1_PORT, CYBSP_USER_BTN1_PIN);
    NVIC_ClearPendingIRQ(CYBSP_USER_BTN1_IRQ);
    Cy_GPIO_SetInterruptMask(CYBSP_USER_BTN1_PORT, CYBSP_USER_BTN1_PIN, CYBSP_BTN_OFF);
    NVIC_EnableIRQ(user_btn1_irq_cfg.intrSrc);
#endif

    /* \x1b[2J\x1b[;H - ANSI ESC sequence for clear screen */
    //printf("\x1b[2J\x1b[;H");
    LOG_INFO("****************** "
           "PSOC Edge MCU: Smartwatch Demo using LVGL "
           "****************** \r\n\n");

#if defined(USE_PERFORMANCE_MONITOR)
    /* Initialize FPS monitor module */
    performance_monitor_init();
#endif /* USE_PERFORMANCE_MONITOR */

    mtb_display_co5300_on(&base->GFXSS_MIPIDSI);

    /***************************************************************************
     * 主任务循环
     ***************************************************************************
     * 职责: 协调触摸事件、功耗管理和屏幕刷新
     *
     * 执行优先级:
     *   1. 低功耗唤醒 (最高优先级)
     *   2. 激活模式触摸响应
     *   3. 正常屏幕刷新
     *   4. 按功耗状态延时
     ***************************************************************************/
    for (;;)
    {
#if defined(MTB_DISPLAY_CO5300)
        if ( ULTRA_LOW_POWER_STATE == active_state )
        {  
            xTaskNotifyWait(RESET_VAL, RESET_VAL, NULL, portMAX_DELAY);
        }
        else if ( ( LOW_POWER_STATE == active_state ) )
        {
            xTaskNotifyWait(RESET_VAL, RESET_VAL, NULL, portMAX_DELAY);
            vTaskResume(clock_cm55_task_handle);
        }
        else if ( DEEP_SLEEP_STATE == active_state )
        {
            /* 阻塞等待唤醒通知，不执行任何刷新操作 */
            xTaskNotifyWait(RESET_VAL, RESET_VAL, NULL, portMAX_DELAY);
        }

        /* Input activity detected and display_active_timeout is false */
        if ((touch_activity) && (!display_active_timeout))
        {
            if (HIGH_PERFORMANCE_STATE != active_state)
            {
                active_state = HIGH_PERFORMANCE_STATE;
                xTaskNotify(rtos_app_state_manager_task_handle, RESET_VAL, eNoAction);
            }
            else
            {
				/*test only*/
				start = xTaskGetTickCount();
				
				
                refresh_screen();
                
       /*test only*/         
       end = xTaskGetTickCount();
        uint32_t cost_ms = (end - start);

      //  if (cost_ms > 5) {
            printf("lv_timer_handler 耗时: %lu ms\n", cost_ms);
      //  }

            }
            
            /* Reset/restart the input_inactivity_timer in any case when touch is detected */
            xTimerReset(input_inactivity_timer, RESET_VAL);
            
            touch_activity = false;
        }
#if defined(POWER_MODE_HP_SCREEN_OFF)
        /* HP_SCREEN_OFF 模式：屏幕关闭时的触摸唤醒处理 */
        else if (touch_activity && display_active_timeout)
        {
            /* 屏幕关闭时检测到触摸，唤醒屏幕 */
            LOG_INFO("[TOUCH_WAKEUP] Screen OFF -> ON\n");
            
            /* 清除屏幕关闭标志 */
            extern volatile bool screen_off_only;
            screen_off_only = false;
            
            /* 清除超时标志 */
            display_active_timeout = false;
            
            /* 切换回 HP 状态，通知 app_state_manager 重新亮屏 */
            active_state = HIGH_PERFORMANCE_STATE;
            xTaskNotify(rtos_app_state_manager_task_handle, RESET_VAL, eNoAction);
            
            /* 启动定时器 */
            xTimerStart(input_inactivity_timer, RESET_VAL);
            
            touch_activity = false;
        }
#endif
        else if ((ULTRA_LOW_POWER_STATE != active_state) && (!display_active_timeout))
        /* No input activity and display_active_timeout is false */
        {
            refresh_screen();
        }

        if (ULTRA_LOW_POWER_STATE != active_state)
        {
            vTaskDelay(pdMS_TO_TICKS(SCREEN_REFRESH_TIME_MS));
        }
#elif defined(W4P3INCH_DISP)
        switch (active_state)
        {
            case HIGH_PERFORMANCE_STATE:
                /* 
                * Refresh the screen and get the time (in ms) until the next update. 
                * In some cases, refresh_screen() may return 0, indicating an immediate 
                * refresh. However, taking a 0 ms delay causes continuous screen updates, 
                * leading to display flickering. 
                * 
                * To avoid this, when time_till_next is 0, we introduce a minimum delay 
                * (HIGH_PERF_REFRESH_MIN_TIME_MS) before the next refresh cycle. This ensures 
                * smoother display rendering and prevents flickering.
                */
                time_till_next = refresh_screen();
                if (time_till_next)
                {
                    vTaskDelay(pdMS_TO_TICKS(time_till_next));
                }
                else
                {
                    vTaskDelay(pdMS_TO_TICKS(HIGH_PERF_REFRESH_MIN_TIME_MS));
                }
                break;

            case LOW_POWER_STATE:
                refresh_screen();
                vTaskDelay(pdMS_TO_TICKS(LOW_POWER_SCREEN_REFRESH_TIME_MS));
                break;

            default:
                break;
        }

#endif

        /* 步数历史轮询：CM55 从 SRAM 实时区读取步数并更新历史区 */
        step_history_task_handler();

        #if 0
        /* ========== 优先级1: 处理低功耗唤醒 ========== */
        if (touch_wakeup_from_lowpower())
        {
            screen_wkp_evt = 1;  // 设置屏幕唤醒事件标志
        }
        /* ========== 优先级2: 处理激活模式下的触摸 ========== */
        else if (handle_touch_in_active_mode())
        {
            // 触摸事件已在函数内处理
        }
        /* ========== 优先级3: 正常屏幕刷新 ========== */
        else if (handle_screen_refresh())
        {
            // 屏幕刷新已完成
        }

        /* ========== 任务延时: 根据功耗状态决定延时时间 ========== */
        task_delay_by_power_state();
        #endif
    }
}


/*******************************************************************************
 * @fn          void setup_tickless_idle_timer(void)
 *******************************************************************************
 * @brief       配置 Tickless Idle 模式的低功耗定时器
 * @details     初始化流程:
 *              1. 配置并初始化 LPTimer 中断
 *              2. 初始化 LPTimer HAL 对象用于 RTOS Tickless Idle 模式
 *              3. 将 LPTimer 对象传递给 RTOS 抽象层库
 *
 *              功能说明:
 *              - LPTIMER_1 实例配置用于 CM55 CPU
 *              - 允许设备在空闲任务运行时进入深度睡眠
 *              - 支持 FreeRTOS 无滴答空闲模式
 * @param       void
 * @return      void
 * @note        必须在 FreeRTOS 调度器启动前调用
 *              LPTimer 使用 CLK_LF 时钟源, 需等待最多 2 个 CLK_LF 周期生效
 * @warning     初始化失败会调用 handle_error() 停止程序执行
 * @see         mtb_hal_lptimer_setup() - HAL 库 LPTimer 配置函数
 * @see         cyabs_rtos_set_lptimer() - RTOS 抽象层 LPTimer 设置
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void setup_tickless_idle_timer(void)
{
    /* Interrupt configuration structure for LPTimer */
    cy_stc_sysint_t lptimer_intr_cfg =
    {
        .intrSrc      = CYBSP_CM55_LPTIMER_1_IRQ,
        .intrPriority = APP_LPTIMER_INTERRUPT_PRIORITY
    };

    /* Initialize the LPTimer interrupt and specify the interrupt handler. */
    cy_en_sysint_status_t interrupt_init_status =
                                             Cy_SysInt_Init(&lptimer_intr_cfg,
                                                    lptimer_interrupt_handler);

    /* LPTimer interrupt initialization failed. Stop program execution. */
    if (CY_SYSINT_SUCCESS != interrupt_init_status)
    {
        handle_error();
    }

    /* Enable NVIC interrupt. */
    NVIC_EnableIRQ(lptimer_intr_cfg.intrSrc);

    /* Initialize the MCWDT block */
    cy_en_mcwdt_status_t mcwdt_init_status =
                                       Cy_MCWDT_Init(CYBSP_CM55_LPTIMER_1_HW,
                                                &CYBSP_CM55_LPTIMER_1_config);

    /* MCWDT initialization failed. Stop program execution. */
    if (CY_MCWDT_SUCCESS != mcwdt_init_status)
    {
        handle_error();
    }

    /* Enable MCWDT instance */
    Cy_MCWDT_Enable(CYBSP_CM55_LPTIMER_1_HW,
                    CY_MCWDT_CTR_Msk,
                    LPTIMER_1_WAIT_TIME_USEC);

    /* Setup LPTimer using the HAL object and desired configuration as defined
     * in the device configurator. */
    cy_rslt_t result = mtb_hal_lptimer_setup(&lptimer_obj,
                                             &CYBSP_CM55_LPTIMER_1_hal_config);

    /* LPTimer setup failed. Stop program execution. */
    if (CY_RSLT_SUCCESS != result)
    {
        handle_error();
    }

    /* Pass the LPTimer object to abstraction RTOS library that implements
     * tickless idle mode
     */
    cyabs_rtos_set_lptimer(&lptimer_obj);
}


#if defined(MTB_DISPLAY_CO5300)
/*******************************************************************************
* Function Name: lp_task_timer_callback
********************************************************************************
* Summary:
*  Callback function for the low power task timer (lp_task_timer). Increments  
*  the run_count each time the timer expires. After the first expiry, the 
*  timer period is changed from 1 second to 10 seconds. The function also 
*  notifies the rtos_app_task_handle task to perform further processing.
*
* Parameters:
*  timer : Timer handle (not used, marked as unused).
*
* Return:
*  None
*
*******************************************************************************/
void lp_task_timer_callback(TimerHandle_t timer)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    
    run_count++;
    CY_UNUSED_PARAMETER(timer);

    if (run_count == 1)
    {
        // Change period to 10 seconds after 1 runs
        xTimerChangePeriod(lp_task_timer, pdMS_TO_TICKS(LP_TASK_TIMER_RESET_TIME), 0);
    }

    xTaskNotifyFromISR(rtos_app_task_handle, 0, eNoAction, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}


/*******************************************************************************
* Function Name: stop_and_reset_timer
********************************************************************************
* Summary:
*  Stops the low power task timer (lp_task_timer) and resets its period back to 1 second.
*  The timer is not restarted after this call. Also resets the runCount variable.
*
* Parameters:
*  None
*
* Return:
*  void
*
*******************************************************************************/
void stop_and_reset_timer(void)
{
    BaseType_t status;

    /* Reset count */
    run_count = 0;

    /* Reset timer period back to 1 second */
    status= xTimerChangePeriod(lp_task_timer, pdMS_TO_TICKS(LP_TASK_TIMER_DEFAULT_TIME), 0);
    if (!status)
    {
        LOG_ERROR("Failed to reset timer period!\n");
    }

    /* Stop the timer */
    status= xTimerStop(lp_task_timer, 0);
    if (!status)
    {
        LOG_ERROR("Failed to stop timer!\n");
    }
}


/*******************************************************************************
* Function Name: lp_task_timer_init
********************************************************************************
* Summary:
*  Creates and initializes the low power timer (lp_task_timer) with a 1 second 
*  period.The timer runs in auto-reload mode and executes 
*  lp_task_timer_callback() on expiry.
*
* Parameters:
*  None
*
* Return:
*  None
*
*******************************************************************************/
void lp_task_timer_init(void)
{
    /* Create timer to derive and publish graphics frames per sec data */
    lp_task_timer = xTimerCreate("LP timer",
                                      pdMS_TO_TICKS(LP_TASK_TIMER_DEFAULT_TIME),
                                      pdTRUE, NULL,
                                      lp_task_timer_callback);

    CY_ASSERT(NULL != lp_task_timer);

}
#endif /*defined(MTB_DISPLAY_CO5300)*/
/*******************************************************************************
 * @fn          cy_rslt_t smartwatch_app_init(void)
 *******************************************************************************
 * @brief       智能手表应用初始化函数
 * @details     执行以下初始化操作:
 *              1. 配置图形子系统深度睡眠回调
 *              2. 创建 LVGL 线程安全互斥锁
 *              3. 配置 MIPI DSI 显示接口
 *              4. 初始化 GFXSS 图形子系统
 *              5. 创建 FreeRTOS 任务:
 *                 - smartwatch_app_task (主应用任务)
 *                 - frame_transfer_task (帧传输任务, CO5300 专用)
 *                 - app_state_manager_task (状态管理任务)
 *              6. 初始化 GPU/DC 中断
 *              7. 初始化时间日期与计步任务
 * @param       void
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS: 初始化成功
 *              - 其他值: 初始化失败, 错误码指示具体失败原因
 * @note        本函数在 main() 中调用, 必须在 RTOS 调度器启动前执行
 * @warning     任何初始化失败都会调用 process_error() 停止程序
 * @see         Cy_GFXSS_Init() - GFXSS 初始化函数
 * @see         xTaskCreate() - FreeRTOS 任务创建函数
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t smartwatch_app_init(void)
{
    cy_rslt_t  result                 = CY_RSLT_SUCCESS;
    BaseType_t task_status            = RESET_VAL;
    cy_en_gfx_status_t status         = CY_GFX_SUCCESS;
#if 0  // I2C 初始化已移至 main.c
    cy_en_scb_i2c_status_t i2c_status = CY_SCB_I2C_SUCCESS;
#endif

    /* Prevent CPU to go to DeepSleep */
    mtb_hal_syspm_lock_deepsleep();

    /* Configure graphics subsystem deepsleep callback */
    Cy_SysPm_RegisterCallback(&gfx_deep_sleep_callback_cfg);
#if 0
    /* Configure SCB as I2C controller. Its used to interface with touch controller
     * and display initialization. 
     */
    i2c_status = Cy_SCB_I2C_Init(CYBSP_TP_I2C_CONTROL_HW, &CYBSP_TP_I2C_CONTROL_config, &i2c_context);
    //i2c_status = Cy_SCB_I2C_Init(SCB5, &CYBSP_I2C_CONTROLLER_config, &i2c_context);
    if (CY_SCB_I2C_SUCCESS != i2c_status)
    {
        process_error((cy_rslt_t)i2c_status, "I2C initialization failed. STOP.");
    }
    else 
    {
		LOG_INFO( "I2C initialization passed.\n");
	}

    /* Interrupt initialization for SCB block */
    Cy_SysInt_Init(&i2c_scb_irq_cfg, &i2c_interrupt_callback);
    NVIC_EnableIRQ(i2c_scb_irq_cfg.intrSrc);

    /* Enable I2C - */
    Cy_SCB_I2C_Enable(CYBSP_TP_I2C_CONTROL_HW);
    LOG_INFO( "Enable I2C Control\n");
#endif
    /* To make lvgl thread safe */
    lvgl_mutex = xSemaphoreCreateMutex();

    /* Overwrite device-configurator generated
     * MIPI DSI configuration with driver defined configurations
     */
#if defined(MTB_DISPLAY_CO5300)
    GFXSS_config.mipi_dsi_cfg = &mtb_display_co5300_gfx_mipi_dsi_config;

#elif defined(W4P3INCH_DISP)

    GFXSS_config.dc_cfg->ovl0_layer_config->layer_enable = false;

    GFXSS_config.dc_cfg->gfx_layer_config->pos_x        = 0;
    GFXSS_config.dc_cfg->gfx_layer_config->pos_y        = 0;
    GFXSS_config.dc_cfg->gfx_layer_config->layer_enable = true;
    GFXSS_config.dc_cfg->display_type                   = GFX_DISP_TYPE_DSI_DPI;
    GFXSS_config.dc_cfg->display_format                 = vivD24;
    GFXSS_config.dc_cfg->display_width                  = MTB_DISP_WAVESHARE_4P3_HOR_RES;
    GFXSS_config.dc_cfg->display_height                 = MTB_DISP_WAVESHARE_4P3_VER_RES;
    GFXSS_config.mipi_dsi_cfg                           = &mtb_disp_waveshare_4p3_dsi_config;
#endif

    GFXSS_config.dc_cfg->gfx_layer_config->buffer_address    = frame_buffer1;
    GFXSS_config.dc_cfg->gfx_layer_config->uv_buffer_address = frame_buffer1;

    GFXSS_config.dc_cfg->gfx_layer_config->width  = MY_DISP_HOR_RES;
    GFXSS_config.dc_cfg->gfx_layer_config->height = MY_DISP_VER_RES;

    /* Updated GFXSS clk/CLK_HF1 */
    GFXSS_config.clockHz = Cy_SysClk_ClkHfGetFrequency(CY_CFG_SYSCLK_CLKHF1);

    /* Initializes the graphics subsystem according to the configuration */
    status = Cy_GFXSS_Init(base, &GFXSS_config, &gfx_context);
    if (CY_GFX_SUCCESS != status)
    {
        process_error((cy_rslt_t)status, "Gfxss initialization failed. STOP.");
    }

    /* Create Smartwatch app FreeRTOS Task */
    task_status = xTaskCreate(smartwatch_app_task, APP_TASK_NAME,
                                                   APP_TASK_STACK_SIZE,
                                                   NULL,
                                                   APP_TASK_PRIORITY,
                                                   &rtos_app_task_handle);
    if (pdPASS != task_status)
    {
        process_error(CY_RTOS_GENERAL_ERROR, "smartwatch_app_task creation failed. STOP.");
    }

#if defined(MTB_DISPLAY_CO5300)
    /* Create frame transfer FreeRTOS Task */
    task_status = xTaskCreate(frame_transfer_task, FRAME_TX_TASK_NAME,
                                                   FRAME_TX_TASK_STACK_SIZE,
                                                   NULL,
                                                   FRAME_TX_TASK_PRIORITY,
                                                   &rtos_frame_tx_task_handle);

    if (pdPASS != task_status)
    {
        process_error(CY_RTOS_GENERAL_ERROR, "frame_transfer_task creation failed. STOP.");
    }
#endif /* MTB_DISPLAY_CO5300 */

    /* Create application state manager FreeRTOS Task */
    task_status = xTaskCreate(app_state_manager_task, APP_STATE_MANAGER_TASK_NAME, APP_STATE_MANAGER_TASK_STACK_SIZE,
            NULL, APP_STATE_MANAGER_TASK_PRIORITY, &rtos_app_state_manager_task_handle);

    if (pdPASS != task_status)
    {
        process_error(CY_RTOS_GENERAL_ERROR, "app_state_manager_task creation failed. STOP.");
    }

    /* Intialize GPU interrupt */
    result = (cy_rslt_t)Cy_SysInt_Init(&gpu_int_config, gpu_irq_handler);
    if (CY_RSLT_SUCCESS != result)
    {
        process_error(result, "GPU interrupt registration failed. STOP.");
    }
    /* Enable GPU interrupt */
    Cy_GFXSS_Enable_GPU_Interrupt(base);

    /* Enable GPU interrupt in NVIC */
    NVIC_EnableIRQ(gpu_int_config.intrSrc);

    /* Clear pending GPU interrupt in NVIC */
    NVIC_ClearPendingIRQ(gpu_int_config.intrSrc);
    
#if defined(MTB_DISPLAY_CO5300)
    lp_task_timer_init();
#endif /*MTB_DISPLAY_CO5300*/

#if defined(W4P3INCH_DISP)
    /* Intialize Display Controller (DC) interrupt */
    result = (cy_rslt_t)Cy_SysInt_Init(&dc_int_config, dc_irq_handler);
    if (CY_RSLT_SUCCESS != result)
    {
        process_error(result, "DC interrupt registration failed. STOP.");
    }

    /* Enable DC interrupt in NVIC */
    NVIC_EnableIRQ(dc_int_config.intrSrc);

    /* Clear pending DC interrupt in NVIC */
    NVIC_ClearPendingIRQ(dc_int_config.intrSrc);
#endif /* W4P3INCH_DISP */

    /* 初始化 SRAM 传感器数据读取模块 - 用于从CM33-NS读取PPG数据 */
    result = sensor_data_reader_init();
    if (CY_RSLT_SUCCESS != result) {
        LOG_WARNING("[SW_APP] WARNING: Sensor data reader init failed\r\n");
        /* 非关键功能，失败不阻塞初始化 */
    } else {
        LOG_INFO("[SW_APP] Sensor data reader initialized\r\n");
    }

    /* Initialization complete, allow CPU to go to DeepSleep */
    printf("[DEBUG] smartwatch_app_init complete, unlocking deepsleep\n");
    mtb_hal_syspm_unlock_deepsleep();

    return result;
}

void turn_on_the_screen(void)
{
	mtb_display_co5300_on(&base->GFXSS_MIPIDSI);
}

void turn_off_the_screen(void)
{
	mtb_display_co5300_off(&base->GFXSS_MIPIDSI);
}

/*******************************************************************************
 * @fn          void vApplicationTickHook(void)
 *******************************************************************************
 * @brief       FreeRTOS 系统滴答钩子函数
 * @details     在系统滴答中断处理完成后, 由 RTOS 自动调用
 *              主要职责:
 *              - 周期性调用 lv_tick_inc() 更新 LVGL 内部时钟
 *              - 确保 LVGL 动画、定时器等功能正常工作
 * @param       void
 * @return      void
 * @note        调用周期: 每个 RTOS Tick (通常 1ms)
 *              仅在 LVGL 初始化完成后 (s_lvgl_initialized == true) 才执行
 * @warning     钩子函数在中断上下文中执行, 必须尽可能短小精悍
 * @see         lv_tick_inc() - LVGL 时钟增量函数
 * @see         TICK_VAL - 滴答值宏定义 (1ms)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-17
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void vApplicationTickHook(void)
{
    if (s_lvgl_initialized)
    {
        /* Call lv_tick_inc periodically for the internal timing of LVGL */
        lv_tick_inc(TICK_VAL);
    }
}

/* [] END OF FILE */
