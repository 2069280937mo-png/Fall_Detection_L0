/*******************************************************************************
 * @file        bq25175.c
 * @brief       BQ25175充电管理芯片驱动实现
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2025-10-07
 *
 * @details     实现BQ25175充电管理芯片的完整驱动功能：
 *              - GPIO状态检测（通过轮询方式，中断功能已禁用）
 *              - 充电状态检测（防抖、闪烁检测）
 *              - FreeRTOS任务监控
 *              - 故障诊断功能
 *              - 事件回调机制
 *
 * @note        实现要点：
 *              1. 防抖机制：充电接入/断开后延时500ms稳定
 *              2. 闪烁检测：2秒内检测电平变化，识别1Hz故障
 *              3. 线程安全：使用互斥锁保护共享状态
 *              4. 注意：中断功能当前已禁用（通过 #if 0），使用轮询方式检测STAT引脚
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-10-07    liangxiaohu     1.0.0     初始创建，从example移植并规范化
 *  2026-01-16    liangxiaohu     1.0.1     更新：中断功能已禁用，使用轮询方式检测STAT引脚
 *  2026-01-16    liangxiaohu     1.0.2     更新：修正硬件引脚信息为P21[3]（来自设备配置器）
 * @endverbatim
 ******************************************************************************/

#include "bq25175.h"
#include <string.h>
#include <stdio.h>

/*******************************************************************************
 * 本地宏定义
 ******************************************************************************/

/* 日志输出宏 */
#define BQ25175_LOG(...)        printf(__VA_ARGS__)
#define BQ25175_LOG_INFO(...)   printf("[BQ25175] " __VA_ARGS__)
#define BQ25175_LOG_WARN(...)   printf("[BQ25175 WARN] " __VA_ARGS__)
#define BQ25175_LOG_ERROR(...)  printf("[BQ25175 ERROR] " __VA_ARGS__)

/*******************************************************************************
 * 本地变量
 ******************************************************************************/

/* 模块状态 */
static volatile bq25175_status_t g_bq25175_status = {0};
static bq25175_config_t g_bq25175_config = {0};
static bool g_bq25175_initialized = false;

/* FreeRTOS同步 */
static SemaphoreHandle_t g_bq25175_mutex = NULL;
static TaskHandle_t g_status_monitor_task_handle = NULL;

/* 防抖和状态检测 */
static uint32_t g_last_interrupt_time_ms = 0;
static uint32_t g_debounce_start_time_ms = 0;
static bool g_debounce_active = false;
static uint32_t g_flash_count = 0;
static uint32_t g_flash_period_start_ms = 0;
static bool g_flash_detection_active = false;
static bool g_status_monitor_enabled = false;

/*******************************************************************************
 * 本地函数声明
 ******************************************************************************/

static void bq25175_gpio_init(void);
static void bq25175_interrupt_init(void);
static void bq25175_analyze_stable_status(void);
static void bq25175_update_charge_status(bq25175_charge_status_t new_status);
static uint32_t bq25175_get_tick_ms(void);
static void bq25175_diagnose_fault_condition(void);
static void bq25175_trigger_event(bq25175_event_t event);
static void bq25175_status_monitor_task(void *pvParameters);
static void bq25175_gpio_interrupt_handler(void);
static void bq25175_isr_handler(void);
static void bq25175_trigger_status_check(void);

/*******************************************************************************
 * @fn          bool bq25175_init(const bq25175_config_t* config)
 *******************************************************************************
 * @brief       初始化BQ25175充电管理模块
 * @details     完成以下初始化步骤：
 *              1. 创建互斥锁保护共享状态
 *              2. 保存配置参数
 *              3. 初始化GPIO为输入模式
 *              4. 配置GPIO中断（双边沿触发）
 *              5. 读取初始STAT引脚电平
 *              6. 创建状态监控任务（如果使能）
 * @param[in]   config  配置参数指针
 *              - event_callback: 事件回调函数
 *              - enable_interrupt: 是否启用中断
 *              - enable_status_monitor: 是否启用状态监控任务
 *              - status_check_interval_ms: 状态检测间隔
 * @return      bool
 *              - true  : 初始化成功
 *              - false : 初始化失败（参数错误、互斥锁创建失败、任务创建失败）
 * @note        必须在FreeRTOS调度器启动前调用
 * @see         bq25175_deinit(), bq25175_config_t
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25175_init(const bq25175_config_t* config)
{
    if (g_bq25175_initialized) {
        return true;
    }

    if (config == NULL) {
        return false;
    }

    /* 创建互斥锁 */
    g_bq25175_mutex = xSemaphoreCreateMutex();
    if (g_bq25175_mutex == NULL) {
        return false;
    }

    /* 保存配置 */
    memcpy(&g_bq25175_config, config, sizeof(bq25175_config_t));

    /* 初始化状态 */
    memset((void*)&g_bq25175_status, 0, sizeof(bq25175_status_t));
    g_bq25175_status.current_status = BQ25175_STATUS_UNKNOWN;
    g_bq25175_status.last_status = BQ25175_STATUS_UNKNOWN;

    /* 初始化GPIO */
    bq25175_gpio_init();

#if 0  //won't use interrupt any more
    /* 初始化中断 */
    if (config->enable_interrupt) {
        bq25175_interrupt_init();
    }
#endif
    /* 读取初始状态 */
    g_bq25175_status.stat_pin_level = bq25175_get_stat_pin_level();


    /* 创建状态监控任务 */
    if (config->enable_status_monitor) {
        if (xTaskCreate(bq25175_status_monitor_task, "BQ25175",
                       BQ25175_TASK_STACK_SIZE, NULL,
                       BQ25175_TASK_PRIORITY,
                       &g_status_monitor_task_handle) != pdPASS) {
            vSemaphoreDelete(g_bq25175_mutex);
            return false;
        }
        g_status_monitor_enabled = true;
    }

    g_bq25175_initialized = true;

    BQ25175_LOG_INFO("Initialized successfully v%s\r\n", BQ25175_VERSION_STRING);
    BQ25175_LOG_INFO("Initial STAT level = %s\r\n",
                     g_bq25175_status.stat_pin_level ? "HIGH" : "LOW");

    return true;
}

/*******************************************************************************
 * @fn          void bq25175_deinit(void)
 *******************************************************************************
 * @brief       反初始化BQ25175模块
 * @details     按顺序执行以下清理操作：
 *              1. 检查是否已初始化
 *              2. 删除状态监控任务
 *              3. 禁用GPIO中断
 *              4. 删除互斥锁
 *              5. 清除初始化标志
 * @return      无
 * @note        调用后模块需重新初始化才能使用
 * @see         bq25175_init()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void bq25175_deinit(void)
{
    if (!g_bq25175_initialized) {
        return;
    }

    /* 停止状态监控任务 */
    if (g_status_monitor_task_handle != NULL) {
        vTaskDelete(g_status_monitor_task_handle);
        g_status_monitor_task_handle = NULL;
    }

    /* 禁用中断 */
    NVIC_DisableIRQ(BQ25175_CH_INT_IRQ);
    Cy_GPIO_SetInterruptMask(BQ25175_CH_INT_PORT, BQ25175_CH_INT_PIN, 0);

    /* 删除互斥锁 */
    if (g_bq25175_mutex != NULL) {
        vSemaphoreDelete(g_bq25175_mutex);
        g_bq25175_mutex = NULL;
    }

    g_bq25175_initialized = false;
    g_status_monitor_enabled = false;

    BQ25175_LOG_INFO("Driver deinitialized\r\n");
}

/*******************************************************************************
 * @fn          bq25175_charge_status_t bq25175_get_charge_status(void)
 *******************************************************************************
 * @brief       获取当前充电状态
 * @return      bq25175_charge_status_t 当前充电状态枚举
 * @see         bq25175_charge_status_t
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bq25175_charge_status_t bq25175_get_charge_status(void)
{
    if (!g_bq25175_initialized) {
        return BQ25175_STATUS_UNKNOWN;
    }
    return g_bq25175_status.current_status;
}

/*******************************************************************************
 * @fn          bool bq25175_get_stat_pin_level(void)
 *******************************************************************************
 * @brief       读取STAT引脚电平
 * @return      bool STAT引脚电平 (true=高电平, false=低电平)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25175_get_stat_pin_level(void)
{
    if (!g_bq25175_initialized) {
        BQ25175_LOG_ERROR("bq25175_get_stat_pin_level: Driver not initialized\r\n");
        return false;
    }
    return (Cy_GPIO_Read(BQ25175_CH_INT_PORT, BQ25175_CH_INT_PIN) != 0);
}

bool bq25175_is_charging(void)
{
	//return false;
	return (bq25175_get_stat_pin_level()? false:true);
   // return (g_bq25175_status.current_status == BQ25175_STATUS_CHARGING);
}

bool bq25175_is_charge_complete(void)
{
	//return true;
	return (bq25175_get_stat_pin_level()? true:false);
    //return (g_bq25175_status.current_status == BQ25175_STATUS_CHARGE_COMPLETE);
}

bool bq25175_is_fault_detected(void)
{
    return g_bq25175_status.fault_detected;
}

/*******************************************************************************
 * @fn          bool bq25175_get_status_info(bq25175_status_t* status)
 *******************************************************************************
 * @brief       获取详细状态信息
 * @details     使用互斥锁保护，原子性地复制所有状态信息
 * @param[out]  status  状态信息结构体指针
 * @return      bool
 *              - true  : 获取成功
 *              - false : 未初始化或参数错误或互斥锁超时
 * @note        此函数线程安全
 * @see         bq25175_status_t
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25175_get_status_info(bq25175_status_t* status)
{
    if (!g_bq25175_initialized || status == NULL) {
        return false;
    }

    if (xSemaphoreTake(g_bq25175_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        memcpy(status, (const void*)&g_bq25175_status, sizeof(bq25175_status_t));
        xSemaphoreGive(g_bq25175_mutex);
        return true;
    }
    return false;
}

/*******************************************************************************
 * @fn          const char* bq25175_get_status_string(bq25175_charge_status_t status)
 *******************************************************************************
 * @brief       获取充电状态的中文字符串描述
 * @param[in]   status  充电状态枚举
 * @return      const char* 状态字符串
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
const char* bq25175_get_status_string(bq25175_charge_status_t status)
{
    switch (status) {
        case BQ25175_STATUS_CHARGING:
            return "正在充电";
        case BQ25175_STATUS_CHARGE_COMPLETE:
            return "充电完成";
        case BQ25175_STATUS_CHARGE_DISABLED:
            return "充电禁用";
        case BQ25175_STATUS_FAULT_1HZ:
            return "故障状态(1Hz闪烁)";
        case BQ25175_STATUS_UNKNOWN:
        default:
            return "未知状态";
    }
}

/*******************************************************************************
 * @fn          void bq25175_reset_statistics(void)
 *******************************************************************************
 * @brief       重置统计信息
 * @details     清零以下统计数据：
 *              - 总充电时间
 *              - 中断计数
 *              - 状态变化计数
 *              - 当前状态持续时间
 * @return      无
 * @note        此函数线程安全
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void bq25175_reset_statistics(void)
{
    if (!g_bq25175_initialized) {
        return;
    }

    if (xSemaphoreTake(g_bq25175_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        g_bq25175_status.total_charge_time_ms = 0;
        g_bq25175_status.interrupt_count = 0;
        g_bq25175_status.status_change_count = 0;
        g_bq25175_status.status_duration_ms = 0;
        xSemaphoreGive(g_bq25175_mutex);
    }

    BQ25175_LOG_INFO("Statistics reset\r\n");
}

/*******************************************************************************
 * @fn          void bq25175_print_status(void)
 *******************************************************************************
 * @brief       打印详细状态信息到串口
 * @details     输出以下信息：
 *              - 当前充电状态
 *              - STAT引脚电平
 *              - 是否正在充电
 *              - 是否检测到故障
 *              - 状态持续时间、总充电时间
 *              - 中断计数、状态变化次数
 * @return      无
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void bq25175_print_status(void)
{
    if (!g_bq25175_initialized) {
        BQ25175_LOG_INFO("Driver not initialized\r\n");
        return;
    }

    bq25175_status_t status;
    if (bq25175_get_status_info(&status)) {
        BQ25175_LOG("=== BQ25175 Charger Status ===\r\n");
        BQ25175_LOG("Current Status: %s\r\n", bq25175_get_status_string(status.current_status));
        BQ25175_LOG("STAT Pin Level: %s\r\n", status.stat_pin_level ? "HIGH" : "LOW");
        BQ25175_LOG("Is Charging: %s\r\n", status.is_charging_active ? "Yes" : "No");
        BQ25175_LOG("Fault Detected: %s\r\n", status.fault_detected ? "Yes" : "No");
        BQ25175_LOG("Status Duration: %lu ms\r\n", status.status_duration_ms);
        BQ25175_LOG("Total Charge Time: %lu ms\r\n", status.total_charge_time_ms);
        BQ25175_LOG("Interrupt Count: %lu\r\n", status.interrupt_count);
        BQ25175_LOG("Status Changes: %lu\r\n", status.status_change_count);
        BQ25175_LOG("==============================\r\n");
    }
}

void bq25175_trigger_fault_diagnosis(void)
{
    if (!g_bq25175_initialized) {
        BQ25175_LOG_ERROR("Not initialized!\r\n");
        return;
    }

    BQ25175_LOG_INFO("手动触发故障诊断...\r\n");
    bq25175_diagnose_fault_condition();
}

const char* bq25175_get_version(void)
{
    return BQ25175_VERSION_STRING;
}

bool bq25175_is_initialized(void)
{
    return g_bq25175_initialized;
}

void bq25175_set_event_callback(bq25175_event_callback_t callback)
{
    g_bq25175_config.event_callback = callback;
}

/*******************************************************************************
 * 本地函数实现
 ******************************************************************************/

/*******************************************************************************
 * @fn          static void bq25175_gpio_init(void)
 *******************************************************************************
 * @brief       初始化STAT引脚GPIO配置
 * @details     配置P21[3]为：
 *              - 输入模式（高阻态）
 *              - 外部硬件提供100kΩ上拉到1.8V
 *              - 注意：中断功能当前已禁用，使用轮询方式检测状态变化
 * @return      无
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void bq25175_gpio_init(void)
{
    cy_stc_gpio_pin_config_t pin_config = {
        .outVal = 0,
        .driveMode = CY_GPIO_DM_HIGHZ,
        .hsiom = HSIOM_SEL_GPIO,
        .intEdge = CY_GPIO_INTR_BOTH,
        .intMask = 0,
        .vtrip = CY_GPIO_VTRIP_CMOS,
        .slewRate = CY_GPIO_SLEW_FAST,
        .driveSel = CY_GPIO_DRIVE_1_2,
        .vregEn = 0,
        .ibufMode = 0,
        .vtripSel = 0,
        .vrefSel = 0,
        .vohSel = 0
    };

    Cy_GPIO_Pin_Init(BQ25175_CH_INT_PORT, BQ25175_CH_INT_PIN, &pin_config);
    BQ25175_LOG_INFO("GPIO P21[3] initialized (input, external pull-up)\r\n");
}

/*******************************************************************************
 * @fn          static void bq25175_interrupt_init(void)
 *******************************************************************************
 * @brief       初始化GPIO中断（当前未使用，通过 #if 0 禁用）
 * @details     配置GPIO中断：
 *              - 中断源：ioss_interrupts_gpio_21_IRQn (来自设备配置器)
 *              - 优先级：3
 *              - 触发方式：双边沿
 *              - 回调函数：bq25175_gpio_interrupt_handler
 * @return      无
 * @note        当前驱动使用轮询方式检测STAT引脚，中断功能已禁用
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void bq25175_interrupt_init(void)
{

    cy_stc_sysint_t int_config = {
        .intrSrc = BQ25175_CH_INT_IRQ,
        .intrPriority = BQ25175_INT_PRIORITY
    };

    Cy_SysInt_Init(&int_config, bq25175_gpio_interrupt_handler);
    Cy_GPIO_ClearInterrupt(BQ25175_CH_INT_PORT, BQ25175_CH_INT_PIN);

    Cy_GPIO_SetInterruptMask(BQ25175_CH_INT_PORT, BQ25175_CH_INT_PIN, 1);
    NVIC_EnableIRQ(BQ25175_CH_INT_IRQ);

    BQ25175_LOG_INFO("Interrupt initialized (both edge trigger)\r\n");

}

/*******************************************************************************
 * @fn          static void bq25175_analyze_stable_status(void)
 *******************************************************************************
 * @brief       分析稳定后的充电状态
 * @details     根据闪烁检测结果判断充电状态：
 *              - 闪烁3-8次 (1Hz) → 故障状态
 *              - 无闪烁 + 高电平 → 充电完成/禁用
 *              - 无闪烁 + 低电平 → 正在充电
 *              - 其他闪烁模式 → 不符合规格，记录警告
 * @return      无
 * @note        在防抖延时和闪烁检测周期后调用
 * @see         bq25175_update_charge_status()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void bq25175_analyze_stable_status(void)
{
    uint32_t period = BQ25175_FLASH_DETECT_MS;
    float frequency = (float)g_flash_count / (period / 1000.0f) / 2.0f;

    BQ25175_LOG_INFO("Stable status analysis - Flash count: %lu in %lums (freq: %.2fHz)\r\n",
                    g_flash_count, period, frequency);

    /* 根据BQ25175规格书判断状态 */
    if (g_flash_count >= BQ25175_FLASH_1HZ_MIN &&
        g_flash_count <= BQ25175_FLASH_1HZ_MAX) {
        /* 1Hz闪烁 = 故障状态 */
        bq25175_update_charge_status(BQ25175_STATUS_FAULT_1HZ);
        BQ25175_LOG_ERROR("1Hz flash detected - FAULT status!\r\n");
        BQ25175_LOG_ERROR("  Flash count: %lu in %lums (freq: %.2fHz)\r\n", g_flash_count, period, frequency);
        bq25175_diagnose_fault_condition();
    } else if (g_flash_count == 0) {
        /* 无闪烁 = 稳定电平状态 */
        bq25175_charge_status_t status;
        if (g_bq25175_status.stat_pin_level) {
            status = BQ25175_STATUS_CHARGE_COMPLETE;
            BQ25175_LOG_INFO("Stable HIGH level - Charge Complete/Disabled\r\n");
        } else {
            status = BQ25175_STATUS_CHARGING;
            BQ25175_LOG_INFO("Stable LOW level - Charging\r\n");
        }
        bq25175_update_charge_status(status);
    } else {
        /* 其他闪烁模式 = 不符合BQ25175规格 */
        BQ25175_LOG_WARN("Unexpected flash pattern (count: %lu, freq: %.2fHz)\r\n",
                        g_flash_count, frequency);
        BQ25175_LOG_WARN("  BQ25175 spec only supports: Stable HIGH/LOW or 1Hz flash\r\n");
    }
}

/*******************************************************************************
 * @fn          static void bq25175_update_charge_status(bq25175_charge_status_t new_status)
 *******************************************************************************
 * @brief       更新充电状态并触发事件
 * @details     当状态发生变化时：
 *              1. 保存旧状态到 last_status
 *              2. 更新 current_status
 *              3. 递增状态变化计数
 *              4. 重置状态持续时间
 *              5. 更新充电活动标志和故障标志
 *              6. 触发相应的事件回调
 * @param[in]   new_status  新的充电状态
 * @return      无
 * @note        状态未变化时不触发任何操作
 * @see         bq25175_trigger_event()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void bq25175_update_charge_status(bq25175_charge_status_t new_status)
{
    if (g_bq25175_status.current_status != new_status) {
        g_bq25175_status.last_status = g_bq25175_status.current_status;
        g_bq25175_status.current_status = new_status;
        g_bq25175_status.status_change_count++;
        g_bq25175_status.status_duration_ms = 0;

        g_bq25175_status.is_charging_active = (new_status == BQ25175_STATUS_CHARGING);
        g_bq25175_status.fault_detected = (new_status == BQ25175_STATUS_FAULT_1HZ);

        /* 触发事件 */
        switch (new_status) {
            case BQ25175_STATUS_CHARGING:
                bq25175_trigger_event(BQ25175_EVENT_CHARGE_START);
                break;
            case BQ25175_STATUS_CHARGE_COMPLETE:
                bq25175_trigger_event(BQ25175_EVENT_CHARGE_COMPLETE);
                break;
            case BQ25175_STATUS_CHARGE_DISABLED:
                bq25175_trigger_event(BQ25175_EVENT_CHARGE_DISABLED);
                break;
            case BQ25175_STATUS_FAULT_1HZ:
                bq25175_trigger_event(BQ25175_EVENT_FAULT_DETECTED);
                break;
            default:
                break;
        }
        bq25175_trigger_event(BQ25175_EVENT_STATUS_CHANGE);

        BQ25175_LOG_INFO("Status changed: %s -> %s\r\n",
                         bq25175_get_status_string(g_bq25175_status.last_status),
                         bq25175_get_status_string(new_status));
    }
}

static uint32_t bq25175_get_tick_ms(void)
{
    return (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
}

/*******************************************************************************
 * @fn          static void bq25175_trigger_event(bq25175_event_t event)
 *******************************************************************************
 * @brief       触发事件回调
 * @param[in]   event  事件类型
 * @return      无
 * @note        回调函数在调用者上下文中执行，需注意线程安全
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void bq25175_trigger_event(bq25175_event_t event)
{
    if (g_bq25175_config.event_callback != NULL) {
        g_bq25175_config.event_callback(event, (const bq25175_status_t*)&g_bq25175_status);
    }
}

/*******************************************************************************
 * @fn          static void bq25175_diagnose_fault_condition(void)
 *******************************************************************************
 * @brief       诊断BQ25175故障状态
 * @details     当检测到1Hz闪烁时，输出详细诊断信息：
 *              1. 硬件连接状态（STAT引脚、中断配置）
 *              2. 信号分析（中断次数、闪烁统计）
 *              3. BQ25175常见故障原因
 *              4. 检查建议
 * @return      无
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void bq25175_diagnose_fault_condition(void)
{
    BQ25175_LOG_ERROR("=== BQ25175 1Hz方波故障诊断 ===\r\n");

    BQ25175_LOG_ERROR("1. 硬件连接检查:\r\n");
    BQ25175_LOG_ERROR("   STAT引脚: P21[3] (当前电平: %s)\r\n",
                     g_bq25175_status.stat_pin_level ? "HIGH" : "LOW");
    BQ25175_LOG_ERROR("   中断配置: 双边沿触发\r\n");
    BQ25175_LOG_ERROR("   上拉电阻: 100kΩ到1.8V (外部硬件)\r\n");

    BQ25175_LOG_ERROR("2. 信号分析:\r\n");
    BQ25175_LOG_ERROR("   中断总次数: %lu\r\n", g_bq25175_status.interrupt_count);
    BQ25175_LOG_ERROR("   最近闪烁次数: %lu (在%dms内)\r\n",
                     g_flash_count, BQ25175_FLASH_DETECT_MS);
    BQ25175_LOG_ERROR("   1Hz范围: %d-%d次闪烁\r\n",
                     BQ25175_FLASH_1HZ_MIN, BQ25175_FLASH_1HZ_MAX);

    BQ25175_LOG_ERROR("3. BQ25175芯片1Hz故障常见原因:\r\n");
    BQ25175_LOG_ERROR("   a) 输入电压异常 (VIN < 4.5V 或 > 5.5V)\r\n");
    BQ25175_LOG_ERROR("   b) 电池连接问题 (VBAT引脚开路或短路)\r\n");
    BQ25175_LOG_ERROR("   c) 芯片过温保护 (结温 > 125°C)\r\n");
    BQ25175_LOG_ERROR("   d) PROG引脚设置错误 (充电电流设置)\r\n");
    BQ25175_LOG_ERROR("   e) 芯片损坏或焊接不良\r\n");

    BQ25175_LOG_ERROR("4. 检查建议:\r\n");
    BQ25175_LOG_ERROR("   - 用万用表测量VIN引脚电压 (应为5V±10%%)\r\n");
    BQ25175_LOG_ERROR("   - 检查VBAT引脚是否有电池连接 (应为3.7V左右)\r\n");
    BQ25175_LOG_ERROR("   - 确认PROG引脚电阻值 (1.2kΩ对应1A充电电流)\r\n");
    BQ25175_LOG_ERROR("   - 检查芯片周围温度是否过高\r\n");
    BQ25175_LOG_ERROR("   - 如持续故障，考虑更换BQ25175芯片\r\n");

    BQ25175_LOG_ERROR("=== 故障诊断完成 ===\r\n");
}

/*******************************************************************************
 * @fn          static void bq25175_status_monitor_task(void *pvParameters)
 *******************************************************************************
 * @brief       BQ25175状态监控任务
 * @details     FreeRTOS任务，周期性执行以下操作：
 *              1. 等待中断通知或超时
 *              2. 更新状态持续时间和总充电时间
 *              3. 调用状态检测函数
 *              - 防抖处理
 *              - 闪烁检测
 *              - 状态更新
 * @param[in]   pvParameters  任务参数（未使用）
 * @return      无（任务永不退出）
 * @note        任务优先级：BQ25175_TASK_PRIORITY
 *              栈大小：BQ25175_TASK_STACK_SIZE
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void bq25175_status_monitor_task(void *pvParameters)
{
    (void)pvParameters;

    const TickType_t xFrequency = pdMS_TO_TICKS(BQ25175_CHECK_INTERVAL_MS);
    TickType_t xLastWakeTime = xTaskGetTickCount();

    BQ25175_LOG_INFO("Status monitor task started\r\n");

    for (;;) {
	#if   0  //added temparily
      BQ25175_LOG_INFO(" STAT pin now %s\r\n",
                         bq25175_get_stat_pin_level() ? "HIGH" : "LOW");
    #endif
        /* 等待中断通知或超时 */
        ulTaskNotifyTake(pdFALSE, xFrequency);


        if (g_status_monitor_enabled) {
            /* 更新统计信息 */
            if (xSemaphoreTake(g_bq25175_mutex, pdMS_TO_TICKS(10)) == pdTRUE) {
                g_bq25175_status.status_duration_ms += BQ25175_CHECK_INTERVAL_MS;

                if (g_bq25175_status.is_charging_active) {
                    g_bq25175_status.total_charge_time_ms += BQ25175_CHECK_INTERVAL_MS;
                }

                xSemaphoreGive(g_bq25175_mutex);
            }

            /* 触发状态检查 */
			//BQ25175_LOG_INFO("bq25175_trigger_status_check();\r\n");
            bq25175_trigger_status_check();
        }

        vTaskDelayUntil(&xLastWakeTime, xFrequency);
    }
}

/*******************************************************************************
 * @fn          static void bq25175_trigger_status_check(void)
 *******************************************************************************
 * @brief       触发状态检查（防抖与闪烁检测）
 * @details     状态机逻辑：
 *              1. 防抖阶段：等待500ms稳定
 *              2. 闪烁检测阶段：2秒内统计电平变化
 *              3. 状态分析阶段：根据闪烁次数判断状态
 * @return      无
 * @note        由状态监控任务周期性调用
 * @see         bq25175_analyze_stable_status()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void bq25175_trigger_status_check(void)
{
    if (!g_bq25175_initialized) {
        return;
    }

    uint32_t current_time = bq25175_get_tick_ms();

    /* 防抖延时检查 */
    if (g_debounce_active) {// in debounce already
        uint32_t debounce_elapsed = current_time - g_debounce_start_time_ms;
        if (debounce_elapsed < BQ25175_DEBOUNCE_DELAY_MS) {
            /* 防抖延时未完成 */
            return;
        }

        /* 防抖延时完成 */
        g_debounce_active = false;

        bool current_stat_level = bq25175_get_stat_pin_level();
        g_bq25175_status.stat_pin_level = current_stat_level;//record current level

        BQ25175_LOG_INFO("Debounce completed (%lums) - STAT pin now %s\r\n",
                        debounce_elapsed, current_stat_level ? "HIGH" : "LOW");

        /* 开始闪烁检测 */
        g_flash_detection_active = true;
        g_flash_period_start_ms = current_time;
        g_flash_count = 0;
        BQ25175_LOG_INFO("Starting flash detection period (%dms)\r\n",
                         BQ25175_FLASH_DETECT_MS);
        return;
    }

    /* 闪烁检测周期检查 */
    if (g_flash_detection_active) {
        uint32_t flash_elapsed = current_time - g_flash_period_start_ms;
        if (flash_elapsed >= BQ25175_FLASH_DETECT_MS) {//2s elapsed, enough for conclusion
            /* 闪烁检测周期结束 */
            g_flash_detection_active = false;
            BQ25175_LOG_INFO("Flash detection completed (%lums) - analyzing status\r\n", flash_elapsed);
            bq25175_analyze_stable_status();
        } else {
            /* 检测电平变化 */
            bool current_level = bq25175_get_stat_pin_level();
            if (current_level != g_bq25175_status.stat_pin_level) {
                g_flash_count++;
                g_bq25175_status.stat_pin_level = current_level;
                BQ25175_LOG_INFO("STAT pin level changed to %s, Flash count: %lu\r\n",
                                 current_level ? "HIGH" : "LOW", g_flash_count);
            }
        }
    }
}

/*******************************************************************************
 * @fn          static void bq25175_gpio_interrupt_handler(void)
 *******************************************************************************
 * @brief       GPIO中断服务函数
 * @details     NVIC中断入口，完成以下操作：
 *              1. 清除GPIO中断标志
 *              2. 调用模块中断处理函数
 * @return      无
 * @note        在中断上下文中执行，需快速返回
 * @see         bq25175_isr_handler()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void bq25175_gpio_interrupt_handler(void)
{
    //BQ25175_LOG_INFO("start: Cy_GPIO_ClearInterrupt\r\n");
	Cy_GPIO_SetInterruptMask(BQ25175_CH_INT_PORT, BQ25175_CH_INT_PIN, 0);//close the door right away
#if 1
    /* 清除中断标志 */
    Cy_GPIO_ClearInterrupt(BQ25175_CH_INT_PORT, BQ25175_CH_INT_PIN);
    //BQ25175_LOG_INFO("end: Cy_GPIO_ClearInterrupt\r\n");

    /* 调用模块中断处理 */
    bq25175_isr_handler();
#endif

}

/*******************************************************************************
 * @fn          static void bq25175_isr_handler(void)
 *******************************************************************************
 * @brief       模块中断处理函数
 * @details     在中断上下文中执行：
 *              1. 递增中断计数
 *              2. 读取STAT引脚电平
 *              3. 检测电平变化
 *              4. 启动防抖延时（如果电平改变）
 *              5. 通知状态监控任务
 * @return      无
 * @note        在中断上下文中执行
 * @see         bq25175_gpio_interrupt_handler()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void bq25175_isr_handler(void)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    uint32_t current_time = bq25175_get_tick_ms();

    /* 更新中断统计 */
    g_bq25175_status.interrupt_count++;

    /* 读取STAT引脚电平 */
    bool current_level = bq25175_get_stat_pin_level();
    bool level_changed = (current_level != g_bq25175_status.stat_pin_level);
	BQ25175_LOG_INFO("STAT pin changed");

    g_bq25175_status.stat_pin_level = current_level;

    if (level_changed) {//level change detected
        /* 启动防抖延时 */
        if (!g_debounce_active) {
            g_debounce_active = true;
            g_debounce_start_time_ms = current_time;
            BQ25175_LOG_INFO("STAT pin changed to %s - Debounce started (%dms)\r\n",
                            current_level ? "HIGH" : "LOW", BQ25175_DEBOUNCE_DELAY_MS);
        }

        /* 重置闪烁检测 */
        g_flash_detection_active = false;
        g_flash_count = 0;

        g_last_interrupt_time_ms = current_time;

        /* 通知状态监控任务 */
        if (g_status_monitor_task_handle != NULL) {
            vTaskNotifyGiveFromISR(g_status_monitor_task_handle, &xHigherPriorityTaskWoken);
        }
    }

    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}
