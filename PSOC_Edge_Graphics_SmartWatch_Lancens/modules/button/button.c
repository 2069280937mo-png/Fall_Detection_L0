/*******************************************************************************
 * @file        button.c
 * @brief       按键驱动模块实现 - 双按键中断驱动+状态机+事件回调（新版硬件）
 * @author      liangxiaohu
 * @version     2.1.0
 * @date        2026-01-19
 *
 * @details     实现基于GPIO中断+FreeRTOS任务+软件定时器的按键检测:
 *              工作流程:
 *              1. GPIO中断触发 -> ISR禁用中断并通知btn_task
 *              2. btn_task延时10ms去抖后读取GPIO电平
 *              3. 若确认按下则启动3秒定时器,轮询等待释放
 *              4. 释放时根据long_press_triggered标志判断短按/长按
 *              5. 调用event_callback()分发事件,重新使能中断
 *
 *              关键设计:
 *              - 中断风暴修复: ISR中立即禁用中断,任务处理完后重新使能
 *              - 超时保护: 轮询最长10秒,防止GPIO卡死导致任务挂起
 *              - 模块解耦: 电源管理已移至power模块,本模块仅负责输入检测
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
 *                   配置寄存器: GPIO_PRT8->CFG (bit[3])
 *              SW2: P8[4] - 高电平有效，外部下拉，上升沿中断
 *                   GPIO中断向量: ioss_interrupts_gpio_8_IRQn (共享)
 *                   配置寄存器: GPIO_PRT8->CFG (bit[4])
 *
 *              功能约束：
 *              - 永不使用DeepSleep（P8[3]/P8[4]不支持DeepSleep唤醒）
 *              - 使用CM55 CPU Sleep模式（通过 Cy_SysPm_CpuEnterSleep 实现）
 *
 * @note        依赖FreeRTOS+cybsp配置,GPIO定义来自cycfg_pins.h(BSP生成)
 * @warning     P8[3]/P8[4]不支持DeepSleep唤醒，仅能使用CM55 CPU Sleep模式
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-02-18    liangxiaohu     2.3.0     优化日志打印：使用 log_control 统一管理，精简冗余日志
 *  2026-01-19    liangxiaohu     2.1.0     修复GPIO配置参数，添加pullUpRes和nonSec字段
 *  2026-01-13    liangxiaohu     2.0.0     新版硬件支持：SW1低电平有效，SW2高电平有效
 *  2025-10-11    liangxiaohu     1.0.1     补充硬件电路原理和约束说明
 *  2025-10-10    liangxiaohu     1.0.0     简化按键驱动,分离电源管理至power模块
 * @endverbatim
 ******************************************************************************/

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "cybsp.h"
#include "button.h"
#include "cy_syslib.h"
#include "boot_reason_app_cm55.h"  /* 用于 g_boot_from_hibernate 标记 */
#include "log_control.h"           /* 日志控制模块 */
#include <string.h>

/*******************************************************************************
* 按键结构体
*******************************************************************************/
typedef struct {
    btn_state_t state;                   /* 当前状态机状态 */
    uint32_t press_tick;                 /* 按键按下时的tick */
    TimerHandle_t long_press_timer;      /* 3秒长按one-shot定时器 */
    bool long_press_triggered;           /* 长按是否已触发 */
} button_ctx_t;

/*******************************************************************************
* 静态变量
*******************************************************************************/
static button_ctx_t btn[2];              /* SW1(0) 和 SW2(1) */
static TaskHandle_t btn_task_handle = NULL;
static void (*event_callback)(uint8_t btn_id, btn_event_t event) = NULL;

#if BUTTON_ISR_FIX_INTERRUPT_STORM
/* 诊断变量 */
static volatile uint32_t isr_entry_count = 0;
static volatile uint32_t isr_sw1_count = 0;
static volatile uint32_t isr_sw2_count = 0;
static volatile uint32_t last_sw1_gpio = 0xFF;
static volatile uint32_t last_sw2_gpio = 0xFF;
#endif

/*******************************************************************************
* 静态函数声明
*******************************************************************************/
static void gpio_isr_handler(void);
static void btn_task(void *arg);
static void long_press_timer_callback(TimerHandle_t xTimer);
static inline bool read_button_raw(uint8_t btn_id);
static inline bool is_button_pressed(uint8_t btn_id, uint32_t raw_level);

volatile bool sw2_long_press_confirmed = false;

/*******************************************************************************
 * @fn          cy_rslt_t button_init(void)
 *******************************************************************************
 * @brief       初始化按键硬件（GPIO、中断、定时器）
 * @details     执行实际的硬件初始化：
 *              1. 配置P8[3]为输入上拉GPIO，下降沿中断（SW1低电平有效）
 *              2. 配置P8[4]为输入下拉GPIO，上升沿中断（SW2高电平有效）
 *              3. 配置GPIO_PRT8中断，优先级3
 *              4. 创建两个one-shot定时器(3秒,用于长按检测)
 *              5. 延时50ms等待电路稳定
 *              6. 使能中断
 * @return      CY_RSLT_SUCCESS - 所有步骤成功
 *              其他值 - 初始化失败
 * @note        此函数现在由btn_task调用，确保SW1松开后才初始化GPIO和中断
 * @see         btn_task()
 * @since       v2.2.0
 * @author      liangxiaohu
 * @date        2026-02-17
 ******************************************************************************/
cy_rslt_t button_init(void)
{
    cy_rslt_t result;
    cy_stc_gpio_pin_config_t gpio_cfg_sw1, gpio_cfg_sw2;

    LOG_INFO("Btn init\r\n");

    /* 初始化按键上下文（保留任务句柄和回调） */
    memset(btn, 0, sizeof(btn));
    /* 注意：不要清零 btn_task_handle 和 event_callback，
     * 因为它们可能在 button_start() 中已被设置 */
    // btn_task_handle = NULL;  /* 保留原值 */
    // event_callback = NULL;   /* 保留原值 */

    /* ========== 配置SW1 (P8[3]) - 低电平有效，外部上拉，下降沿中断 ========== */
    gpio_cfg_sw1.outVal    = 1;  /* 默认输出高电平（内部上拉） */
    gpio_cfg_sw1.driveMode = CY_GPIO_DM_HIGHZ;  /* 上拉模式 */
    gpio_cfg_sw1.hsiom     = CYBSP_SW1_HSIOM;
    gpio_cfg_sw1.intEdge   = CY_GPIO_INTR_FALLING;  /* 下降沿中断（按下时从1->0） */
    gpio_cfg_sw1.intMask   = 1UL;  /* 使能中断 */
    gpio_cfg_sw1.vtrip     = CY_GPIO_VTRIP_CMOS;
    gpio_cfg_sw1.slewRate  = CY_GPIO_SLEW_FAST;
    gpio_cfg_sw1.driveSel  = CY_GPIO_DRIVE_1_2;
    gpio_cfg_sw1.vregEn    = 0UL;
    gpio_cfg_sw1.ibufMode  = 0UL;
    gpio_cfg_sw1.vtripSel  = 0UL;
    gpio_cfg_sw1.vrefSel   = 0UL;
    gpio_cfg_sw1.vohSel    = 0UL;
    gpio_cfg_sw1.pullUpRes = CY_GPIO_PULLUP_RES_DISABLE;  /* 禁用内部上拉电阻 */
    gpio_cfg_sw1.nonSec    = 1;                          /* 非安全寄存器 */

    result = Cy_GPIO_Pin_Init(CYBSP_SW1_PORT, CYBSP_SW1_PIN, &gpio_cfg_sw1);
    if (result != CY_RSLT_SUCCESS) {
        LOG_ERROR("SW1 GPIO fail 0x%08lX\r\n", result);
        return result;
    }
    LOG_INFO("SW1 cfg ok\r\n");

    /* ========== 配置SW2 (P8[4]) - 高电平有效，外部下拉，上升沿中断 ========== */
    gpio_cfg_sw2.outVal    = 0;  /* 默认输出低电平 */
    gpio_cfg_sw2.driveMode = CY_GPIO_DM_HIGHZ;  /* 下拉模式 */
    gpio_cfg_sw2.hsiom     = CYBSP_SW2_HSIOM;
    gpio_cfg_sw2.intEdge   = CY_GPIO_INTR_RISING;  /* 上升沿中断（按下时从0->1） */
    gpio_cfg_sw2.intMask   = 1UL;  /* 使能中断 */
    gpio_cfg_sw2.vtrip     = CY_GPIO_VTRIP_CMOS;
    gpio_cfg_sw2.slewRate  = CY_GPIO_SLEW_FAST;
    gpio_cfg_sw2.driveSel  = CY_GPIO_DRIVE_1_2;
    gpio_cfg_sw2.vregEn    = 0UL;
    gpio_cfg_sw2.ibufMode  = 0UL;
    gpio_cfg_sw2.vtripSel  = 0UL;
    gpio_cfg_sw2.vrefSel   = 0UL;
    gpio_cfg_sw2.vohSel    = 0UL;
    gpio_cfg_sw2.pullUpRes = CY_GPIO_PULLUP_RES_DISABLE;  /* 禁用内部上拉电阻 */
    gpio_cfg_sw2.nonSec    = 1;                          /* 非安全寄存器 */

    result = Cy_GPIO_Pin_Init(CYBSP_SW2_PORT, CYBSP_SW2_PIN, &gpio_cfg_sw2);
    if (result != CY_RSLT_SUCCESS) {
        LOG_ERROR("SW2 GPIO fail 0x%08lX\r\n", result);
        return result;
    }
    LOG_INFO("SW2 cfg ok\r\n");

    /* ========== 配置共享的GPIO_PRT8中断 ========== */
    cy_stc_sysint_t int_cfg = {
        .intrSrc      = ioss_interrupts_gpio_8_IRQn,
        .intrPriority = 3U
    };
    result = Cy_SysInt_Init(&int_cfg, gpio_isr_handler);
    if (result != CY_RSLT_SUCCESS) {
        LOG_ERROR("Int init fail 0x%08lX\r\n", result);
        return result;
    }
    LOG_INFO("Int cfg ok\r\n");

    /* ========== 创建长按定时器 ========== */
    btn[BTN_SW1].long_press_timer = xTimerCreate(
        "SW1_LP",
        pdMS_TO_TICKS(BTN_LONG_PRESS_MS),
        pdFALSE,              /* one-shot */
        (void *)BTN_SW1,      /* 定时器ID */
        long_press_timer_callback
    );
    
    btn[BTN_SW2].long_press_timer = xTimerCreate(
        "SW2_LP",
        pdMS_TO_TICKS(BTN_LONG_PRESS_MS),
        pdFALSE,
        (void *)BTN_SW2,
        long_press_timer_callback
    );

    if (!btn[BTN_SW1].long_press_timer || !btn[BTN_SW2].long_press_timer) {
        LOG_ERROR("Timer create fail\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
    LOG_INFO("Timer ok\r\n");

    /* ========== 等待电路稳定 ========== */
    Cy_SysLib_Delay(50);

    /* ========== 诊断GPIO状态 ========== */
    uint32_t sw1_init = Cy_GPIO_Read(GPIO_PRT8, 3U);
    uint32_t sw2_init = Cy_GPIO_Read(GPIO_PRT8, 4U);
    
    

    /* SW1应该为高电平（上拉，空闲状态） */
    if (sw1_init == 0) {
        LOG_WARNING("SW1 stuck LOW\r\n");
    }
    
    /* SW2应该为低电平（下拉，空闲状态） */
    if (sw2_init == 1) {
        LOG_WARNING("SW2 stuck HIGH\r\n");
    }

    /* ========== 使能中断 ========== */
    Cy_GPIO_ClearInterrupt(GPIO_PRT8, 3U);
    Cy_GPIO_ClearInterrupt(GPIO_PRT8, 4U);
    NVIC_EnableIRQ(ioss_interrupts_gpio_8_IRQn);
    
    LOG_INFO("Init ok\r\n");

    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          cy_rslt_t button_start(void)
 *******************************************************************************
 * @brief       创建并启动按键检测FreeRTOS任务
 * @details     任务参数:
 *              - 名称: "BtnTask"
 *              - 栈大小: 256字(1024字节)
 *              - 优先级: tskIDLE_PRIORITY+2
 *              - 入口函数: btn_task()
 *              任务阻塞在xTaskNotifyWait()等待GPIO中断通知,
 *              收到通知后执行去抖/轮询/回调分发逻辑
 * @return      CY_RSLT_SUCCESS - xTaskCreate成功
 *              CY_RSLT_TYPE_ERROR - xTaskCreate失败(内存不足等)
 * @note        必须在vTaskStartScheduler()后调用,通常在app_task中初始化
 * @see         button_init(), btn_task()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-10
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t button_start(void)
{
    LOG_INFO("Task start\r\n");

    BaseType_t ret = xTaskCreate(
        btn_task,
        "BtnTask",
        BTN_TASK_STACK_SIZE,  /* 栈大小 */
        NULL,
        BTN_TASK_PRIORITY,    /* 优先级 */
        &btn_task_handle
    );

    if (ret != pdPASS) {
        LOG_ERROR("Task create fail\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    LOG_INFO("Task started\r\n");
    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          void button_register_callback(void (*callback)(uint8_t, btn_event_t))
 *******************************************************************************
 * @brief       注册按键事件回调函数
 * @details     将回调函数指针保存至静态变量event_callback,
 *              btn_task在检测到SHORT_PRESS或LONG_PRESS事件时同步调用
 * @param[in]   callback  函数指针,原型void (*)(uint8_t btn_id, btn_event_t event)
 *                        传NULL可取消注册
 * @return      无
 * @note        回调在btn_task上下文中同步执行,不应执行耗时操作
 * @see         btn_task(), BTN_EVENT_SHORT_PRESS, BTN_EVENT_LONG_PRESS
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-10
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void button_register_callback(void (*callback)(uint8_t btn_id, btn_event_t event))
{
    event_callback = callback;
    LOG_INFO("CB reg: %s\r\n", callback ? "Y" : "N");
}

/*******************************************************************************
 * @fn          static void gpio_isr_handler(void)
 *******************************************************************************
 * @brief       GPIO_PRT8共享中断处理函数(P8[3]和P8[4])
 * @details     ISR执行流程:
 *              1. 立即禁用触发中断的引脚中断掩码(防止抖动期间重复进入)
 *              2. 遍历检查P8端口所有引脚的中断状态
 *              3. 若P8[3](SW1)触发:读GPIO电平,清中断,记录press_tick,设状态为DEBOUNCE
 *              4. 若P8[4](SW2)触发:同上
 *              5. 通过xTaskNotifyFromISR通知btn_task(bit0=SW1, bit1=SW2)
 *              6. 清除所有未处理的P8中断,调用portYIELD_FROM_ISR
 *
 *              关键设计:
 *              - 禁用中断: ISR中立即禁用,任务处理完成后重新使能(防中断风暴)
 *              - 诊断统计: 若BUTTON_ISR_FIX_INTERRUPT_STORM=1则累计isr_entry_count等
 * @return      无
 * @note        中断优先级3,由button_init()注册至ioss_interrupts_gpio_8_IRQn
 * @warning     ISR中不应执行耗时操作,仅做状态记录和任务通知
 * @see         btn_task(), button_init()
 * @since       v2.0.0
 * @author      liangxiaohu
 * @date        2026-01-13
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void gpio_isr_handler(void)
{
    BaseType_t higher_woken = pdFALSE;
    uint32_t port8_int_status;
    bool sw1_triggered = false;
    bool sw2_triggered = false;

#if BUTTON_ISR_FIX_INTERRUPT_STORM
    isr_entry_count++;
#endif

    /* 读取P8端口的中断状态 */
    port8_int_status = 0;
    for (uint8_t pin = 0; pin < 8; pin++) {
        if (Cy_GPIO_GetInterruptStatus(GPIO_PRT8, pin)) {
            port8_int_status |= (1U << pin);
        }
    }

    /* 检查P8[3] SW1 - 下降沿中断 */
    if (Cy_GPIO_GetInterruptStatus(GPIO_PRT8, 3U)) {
        uint32_t gpio_level = Cy_GPIO_Read(GPIO_PRT8, 3U);

#if BUTTON_ISR_FIX_INTERRUPT_STORM
        /* 立即禁用SW1中断，防止抖动期间重复进入 */
        Cy_GPIO_SetInterruptMask(GPIO_PRT8, 3U, 0);
        isr_sw1_count++;
        last_sw1_gpio = gpio_level;
#else
        LOG_DEBUG("SW1 INT GPIO=%lu\r\n", gpio_level);
#endif

        Cy_GPIO_ClearInterrupt(GPIO_PRT8, 3U);
        sw1_triggered = true;

        /* 记录按下时间戳 */
        btn[BTN_SW1].press_tick = xTaskGetTickCountFromISR();
        btn[BTN_SW1].state = BTN_DEBOUNCE;
        btn[BTN_SW1].long_press_triggered = false;

        /* 通知任务 */
        if (btn_task_handle) {
            xTaskNotifyFromISR(btn_task_handle, (1U << BTN_SW1), eSetBits, &higher_woken);
        }
    }

    /* 检查P8[4] SW2 - 上升沿中断 */
    if (Cy_GPIO_GetInterruptStatus(GPIO_PRT8, 4U)) {
        uint32_t gpio_level = Cy_GPIO_Read(GPIO_PRT8, 4U);

#if BUTTON_ISR_FIX_INTERRUPT_STORM
        /* 立即禁用SW2中断，防止抖动期间重复进入 */
        Cy_GPIO_SetInterruptMask(GPIO_PRT8, 4U, 0);
        isr_sw2_count++;
        last_sw2_gpio = gpio_level;
#else
        LOG_DEBUG("SW2 INT GPIO=%lu\r\n", gpio_level);
#endif

        Cy_GPIO_ClearInterrupt(GPIO_PRT8, 4U);
        sw2_triggered = true;

        btn[BTN_SW2].press_tick = xTaskGetTickCountFromISR();
        btn[BTN_SW2].state = BTN_DEBOUNCE;
        btn[BTN_SW2].long_press_triggered = false;

        if (btn_task_handle) {
            xTaskNotifyFromISR(btn_task_handle, (1U << BTN_SW2), eSetBits, &higher_woken);
        }
    }

    /* 检查是否有其他未处理的P8中断 */
    uint32_t unhandled = port8_int_status & ~((sw1_triggered ? (1U << 3) : 0) |
                                              (sw2_triggered ? (1U << 4) : 0));
    if (unhandled != 0) {
#if !BUTTON_ISR_FIX_INTERRUPT_STORM
        LOG_DEBUG("Unhandled P8=0x%02lX\r\n", unhandled);
#endif
        /* 清除未处理的中断 */
        for (uint8_t pin = 0; pin < 8; pin++) {
            if ((unhandled & (1U << pin)) && Cy_GPIO_GetInterruptStatus(GPIO_PRT8, pin)) {
                Cy_GPIO_ClearInterrupt(GPIO_PRT8, pin);
            }
        }
    }

#if !BUTTON_ISR_FIX_INTERRUPT_STORM
    if (port8_int_status != 0) {
        LOG_DEBUG("\r\n");
    }
#endif

    portYIELD_FROM_ISR(higher_woken);
}

/*******************************************************************************
 * @fn          static void btn_task(void *arg)
 *******************************************************************************
 * @brief       按键处理FreeRTOS任务入口函数（新版硬件）
 * @details     任务主循环逻辑:
 *              1. 阻塞在xTaskNotifyWait(portMAX_DELAY)等待ISR通知
 *              2. 收到通知后检查notify_value(bit0=SW1, bit1=SW2)
 *              3. 对每个按键执行:
 *                 - 延时10ms去抖
 *                 - 读GPIO确认是否真实按下(根据硬件配置判断有效电平)
 *                 - 若按下:设状态为PRESSED,启动3秒定时器,轮询等待释放
 *                 - 释放时:停止定时器,根据long_press_triggered判断事件类型
 *                 - 调用event_callback()分发事件
 *                 - 清中断标志,重新使能中断
 *              4. 轮询超时保护:最长等待10秒(BTN_MAX_PRESS_MS),防止GPIO卡死
 *
 *              状态转换:
 *              IDLE -> DEBOUNCE(ISR设置) -> PRESSED -> LONG_TRIGGERED(3s定时器) -> IDLE
 * @param[in]   arg  未使用(传NULL)
 * @return      无(死循环)
 * @note        任务优先级tskIDLE_PRIORITY+2,栈大小256字(1KB)
 * @warning     回调函数中不应执行耗时操作,会阻塞按键任务
 * @see         gpio_isr_handler(), long_press_timer_callback()
 * @since       v2.0.0
 * @author      liangxiaohu
 * @date        2026-01-13
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void btn_task(void *arg)
{
    (void)arg;
    uint32_t notify_value;

    LOG_INFO("Task start\r\n");

    /* 如果是 Hibernate 唤醒，先等待 SW1 松开 */
    if (g_boot_from_hibernate) {
        LOG_INFO("Hib wake, wait SW1\r\n");
        
        /* 等待 SW1 松开（低电平=按下） */
        while (!Cy_GPIO_Read(GPIO_PRT8, 3U)) {
            vTaskDelay(pdMS_TO_TICKS(10));
        }
        
        LOG_INFO("SW1 rel, init\r\n");
        g_boot_from_hibernate = false;
    }

    /* 初始化按键硬件（GPIO、中断、定时器） */
    cy_rslt_t result = button_init();
    if (result != CY_RSLT_SUCCESS) {
        LOG_ERROR("Btn init fail 0x%08lX\r\n", result);
        vTaskDelete(NULL);
        return;
    }

    LOG_INFO("HW: SW1=L, SW2=H\r\n");

    for (;;) {
        if (xTaskNotifyWait(0, 0xFFFFFFFF, &notify_value, portMAX_DELAY) == pdTRUE) {

#if BUTTON_ISR_FIX_INTERRUPT_STORM
            /* 打印ISR诊断信息 */
            LOG_INFO("ISR: T=%lu S1=%lu S2=%lu\r\n", isr_entry_count, isr_sw1_count, isr_sw2_count);
#endif

            LOG_INFO("Notify: 0x%02lX\r\n", notify_value);

            /* 处理SW1 (低电平有效) */
            if (notify_value & (1U << BTN_SW1)) {
                LOG_INFO("Proc SW1\r\n");

#if !BUTTON_ISR_FIX_INTERRUPT_STORM
                Cy_GPIO_SetInterruptMask(GPIO_PRT8, 3U, 0);
#else
                /* ISR已经禁用了中断 */
#endif

                /* 去抖延时 */
                LOG_INFO("SW1 deb %dms\r\n", BTN_DEBOUNCE_MS);
                vTaskDelay(pdMS_TO_TICKS(BTN_DEBOUNCE_MS));

                bool pressed = read_button_raw(BTN_SW1);
                uint32_t gpio_level = Cy_GPIO_Read(GPIO_PRT8, 3U);
                LOG_INFO("SW1 deb: GPIO=%lu P=%d\r\n", gpio_level, pressed);

                if (pressed) {
                    /* 进入Pressed状态，启动3秒定时器 */
                    btn[BTN_SW1].state = BTN_PRESSED;
                    xTimerStart(btn[BTN_SW1].long_press_timer, 0);
                    LOG_INFO("SW1 P, timer start\r\n");

                    /* 轮询等待释放或超时保护 */
                    uint32_t poll_count = 0;
                    const uint32_t max_polls = BTN_MAX_PRESS_MS / BTN_POLL_INTERVAL_MS;
                    while (read_button_raw(BTN_SW1) && poll_count < max_polls) {
                        vTaskDelay(pdMS_TO_TICKS(BTN_POLL_INTERVAL_MS));
                        poll_count++;
                        if (poll_count % 20 == 0) {  /* 每1秒打印一次 */
                            uint32_t gpio_raw = Cy_GPIO_Read(GPIO_PRT8, 3U);
                            LOG_INFO("SW1 still %lums GPIO=%lu\r\n", poll_count * BTN_POLL_INTERVAL_MS, gpio_raw);
                        }
                    }

                    /* 超时检测 */
                    if (poll_count >= max_polls) {
                        LOG_WARNING("SW1 to %lums\r\n", poll_count * BTN_POLL_INTERVAL_MS);
                    }

                    /* 释放后停止定时器 */
                    xTimerStop(btn[BTN_SW1].long_press_timer, 0);
                    LOG_INFO("SW1 rel %lums\r\n", poll_count * BTN_POLL_INTERVAL_MS);

                    /* 判断短按/长按并调用回调 */
                    if (btn[BTN_SW1].long_press_triggered) {
                        LOG_INFO("SW1 LP\r\n");
                        if (event_callback) {
                            event_callback(BTN_SW1, BTN_EVENT_LONG_PRESS);
                        }
                    } else {
                        LOG_INFO("SW1 SP\r\n");
                        if (event_callback) {
                            event_callback(BTN_SW1, BTN_EVENT_SHORT_PRESS);
                        }
                    }

                    btn[BTN_SW1].state = BTN_IDLE;
                } else {
                    /* 抖动干扰，忽略 */
                    LOG_INFO("SW1 bounce\r\n");
                    btn[BTN_SW1].state = BTN_IDLE;
                }

                /* 清除中断标志，重新使能中断 */
                Cy_GPIO_ClearInterrupt(GPIO_PRT8, 3U);
                Cy_GPIO_SetInterruptMask(GPIO_PRT8, 3U, 1);
            }

            /* 处理SW2 (高电平有效) */
            if (notify_value & (1U << BTN_SW2)) {
                LOG_INFO("Proc SW2\r\n");

#if !BUTTON_ISR_FIX_INTERRUPT_STORM
                Cy_GPIO_SetInterruptMask(GPIO_PRT8, 4U, 0);
#else
                /* ISR已经禁用了中断 */
#endif

                LOG_INFO("SW2 deb %dms\r\n", BTN_DEBOUNCE_MS);
                vTaskDelay(pdMS_TO_TICKS(BTN_DEBOUNCE_MS));

                bool pressed = read_button_raw(BTN_SW2);
                uint32_t gpio_level = Cy_GPIO_Read(GPIO_PRT8, 4U);
                LOG_INFO("SW2 deb: GPIO=%lu P=%d\r\n", gpio_level, pressed);

                if (pressed) {
                    btn[BTN_SW2].state = BTN_PRESSED;
                    xTimerStart(btn[BTN_SW2].long_press_timer, 0);
                    LOG_INFO("SW2 P, timer start\r\n");

                    uint32_t poll_count = 0;
                    const uint32_t max_polls = BTN_MAX_PRESS_MS / BTN_POLL_INTERVAL_MS;
                    while (read_button_raw(BTN_SW2) && poll_count < max_polls) {
                        vTaskDelay(pdMS_TO_TICKS(BTN_POLL_INTERVAL_MS));
                        poll_count++;
                        if (poll_count % 20 == 0) {
                            uint32_t gpio_raw = Cy_GPIO_Read(GPIO_PRT8, 4U);
                            LOG_INFO("SW2 still %lums GPIO=%lu\r\n", poll_count * BTN_POLL_INTERVAL_MS, gpio_raw);
                            if (poll_count == 60) 
                            {
                            		sw2_long_press_confirmed = true;
                            		if (event_callback) 
                            		{
                            			event_callback(BTN_SW2, BTN_EVENT_LONG_PRESS);
                            		}
                            		
                            	}
                        }
                    }

                    /* 超时检测 */
                    if (poll_count >= max_polls) {
                        LOG_WARNING("SW2 to %lums\r\n", poll_count * BTN_POLL_INTERVAL_MS);
                    }

                    xTimerStop(btn[BTN_SW2].long_press_timer, 0);
                    LOG_INFO("SW2 rel %lums\r\n", poll_count * BTN_POLL_INTERVAL_MS);

                    /* 判断短按/长按并调用回调 */
                    if (btn[BTN_SW2].long_press_triggered) {
                        LOG_INFO("SW2 LP\r\n");
                        #if 0
                        if (event_callback) {
                            event_callback(BTN_SW2, BTN_EVENT_LONG_PRESS);
                        }
                        #endif
                    } else {
                        LOG_INFO("SW2 SP\r\n");
                        if (event_callback) {
                            event_callback(BTN_SW2, BTN_EVENT_SHORT_PRESS);
                        }
                    }

                    btn[BTN_SW2].state = BTN_IDLE;
                } else {
                    LOG_INFO("SW2 bounce\r\n");
                    btn[BTN_SW2].state = BTN_IDLE;
                }

                /* 清除中断标志，重新使能中断 */
                Cy_GPIO_ClearInterrupt(GPIO_PRT8, 4U);
                Cy_GPIO_SetInterruptMask(GPIO_PRT8, 4U, 1);
            }

            LOG_INFO("Event done\r\n");
        }
    }
}

/*******************************************************************************
 * @fn          static void long_press_timer_callback(TimerHandle_t xTimer)
 *******************************************************************************
 * @brief       长按检测定时器回调函数(3秒one-shot定时器)
 * @details     定时器在按键按下时启动,3秒后触发本回调:
 *              1. 从定时器ID获取btn_id(0=SW1, 1=SW2)
 *              2. 设置btn[btn_id].long_press_triggered = true
 *              3. 更新状态为BTN_LONG_TRIGGERED
 *              4. 打印"LONG press triggered (≥3s)"诊断日志
 *              btn_task轮询检测到释放时,会根据该标志判断触发LONG_PRESS事件
 * @param[in]   xTimer  定时器句柄,ID存储btn_id(通过pvTimerGetTimerID获取)
 * @return      无
 * @note        在FreeRTOS定时器服务任务上下文中执行,不应执行耗时操作
 * @see         btn_task(), button_init()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-10
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void long_press_timer_callback(TimerHandle_t xTimer)
{
    uint8_t btn_id = (uint8_t)(uintptr_t)pvTimerGetTimerID(xTimer);

    btn[btn_id].long_press_triggered = true;
    btn[btn_id].state = BTN_LONG_TRIGGERED;

    if (btn_id == BTN_SW1) {
        LOG_INFO("SW1 LP trig >=3s\r\n");
    } else {
        LOG_INFO("SW2 LP trig >=3s\r\n");
    }
}

/*******************************************************************************
 * @fn          static inline bool read_button_raw(uint8_t btn_id)
 *******************************************************************************
 * @brief       读取按键GPIO原始电平状态并判断是否按下（新版硬件）
 * @details     根据btn_id选择引脚:
 *              - BTN_SW1(0) -> P8[3] - 低电平有效 (按下=0)
 *              - BTN_SW2(1) -> P8[4] - 高电平有效 (按下=1)
 *              调用Cy_GPIO_Read读取GPIO电平,根据硬件配置判断是否按下
 * @param[in]   btn_id  按键ID: BTN_SW1(0)或BTN_SW2(1)
 * @return      true - 按键按下
 *              false - 按键释放
 * @note        inline函数,编译器可能内联优化
 * @see         btn_task()
 * @since       v2.0.0
 * @author      liangxiaohu
 * @date        2026-01-13
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static inline bool read_button_raw(uint8_t btn_id)
{
    uint32_t pin = (btn_id == BTN_SW1) ? 3U : 4U;
    uint32_t raw = Cy_GPIO_Read(GPIO_PRT8, pin);
    
    /* 新版硬件：SW1低电平有效，SW2高电平有效 */
    if (btn_id == BTN_SW1) {
        /* SW1: 按下=低电平(0)，释放=高电平(1) */
        return (raw == BTN_SW1_ACTIVE_LEVEL);  /* 0表示按下 */
    } else {
        /* SW2: 按下=高电平(1)，释放=低电平(0) */
        return (raw == BTN_SW2_ACTIVE_LEVEL);  /* 1表示按下 */
    }
}

/*******************************************************************************
 * @fn          static inline bool is_button_pressed(uint8_t btn_id, uint32_t raw_level)
 *******************************************************************************
 * @brief       判断指定电平是否为按键按下状态（辅助函数）
 * @details     根据按键ID和硬件配置判断给定的电平是否表示按键按下
 * @param[in]   btn_id     按键ID: BTN_SW1(0)或BTN_SW2(1)
 * @param[in]   raw_level  GPIO原始电平值 (0或1)
 * @return      true - 表示按键按下
 *              false - 表示按键释放
 * @note        用于中断处理等需要直接判断电平的场景
 * @see         gpio_isr_handler()
 * @since       v2.0.0
 * @author      liangxiaohu
 * @date        2026-01-13
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static inline bool is_button_pressed(uint8_t btn_id, uint32_t raw_level)
{
    /* 新版硬件：SW1低电平有效，SW2高电平有效 */
    if (btn_id == BTN_SW1) {
        /* SW1: 按下=低电平(0) */
        return (raw_level == BTN_SW1_ACTIVE_LEVEL);
    } else {
        /* SW2: 按下=高电平(1) */
        return (raw_level == BTN_SW2_ACTIVE_LEVEL);
    }
}

/* [] END OF FILE */