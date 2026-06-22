/*******************************************************************************
 * @file        main.c
 * @brief       CM55核心主程序 - 智能手表应用入口
 * @author      liangxiaohu
 * @version     1.3.2
 * @date        2026-01-18
 *
 * @details     本文件是PSOC Edge E84智能手表项目的CM55核心主程序
 *              主要功能包括：
 *              - 系统基础初始化（BSP、中断、调试UART）
 *              - 按键驱动初始化与任务创建
 *              - I2C外设初始化（触摸屏CST820、电量计BQ27426）
 *              - BQ27426电量计监控任务
 *              - BQ25175/BQ25188充电管理任务
 *              - AT指令系统（UART串口命令行）
 *              - 用户数据存储模块（外部Flash数据存储）
 *              - PSRAM数据存储模块（外部PSRAM数据存储）
 *              - 智能手表应用框架初始化
 *              - FreeRTOS任务调度器启动
 *
 * @note        编译前请确认以下功能开关：
 *              - ENABLE_HEARTBEAT_TASK: 心跳调试任务
 *              - ENABLE_BUTTON_DRIVER: 按键驱动
 *              - ENABLE_I2C_PERIPHERALS: I2C外设
 *              - ENABLE_BQ27426_BATTERY: BQ27426电量计
 *              - ENABLE_BQ25175_CHARGER: BQ25175充电管理
 *              - ENABLE_BQ25188_CHARGER: BQ25188充电管理
 *              - ENABLE_AT_COMMAND_SYSTEM: AT指令系统
 *              - ENABLE_USER_DATA_STORAGE: 用户数据存储模块
 *              - ENABLE_PSRAM_DATA_STORAGE: PSRAM数据存储模块
 *              - ENABLE_MOTOR_VIBRATOR: 电机震动模块
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-10-07    liangxiaohu     1.0.0     初始创建
 *  2025-10-07    liangxiaohu     1.1.0     新增AT指令系统支持
 *  2026-01-09    liangxiaohu     1.2.0     新增用户数据存储模块支持
 *  2026-01-10    liangxiaohu     1.3.0     新增PSRAM数据存储模块支持
 *  2026-01-18    liangxiaohu     1.3.1     新增I2C Finder任务
 * @endverbatim
 ******************************************************************************/

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "cybsp.h"
#include "cy_retarget_io.h"
#include "FreeRTOS.h"
#include "task.h"

#include "main.h"

#include "dwt_timestamp.h"
#include "smartwatch_app.h"
#include "app_logger.h"
#include "app_state_manager.h"
#include "clock_cm55.h"
#include "button.h"
#include "power.h"
#include "bq27426.h"
#include "bq25175.h"
#include "bq25188.h"
#include "at_core.h"
#include "at_platform.h"
#include "at_uart_task.h"
#include "system_at_commands.h"
#include "bq27426_at_commands.h"
#include "bq25188_at_commands.h"
#include "health_data_at_commands.h"
#if ENABLE_PPG_SENSOR
#include "ppg_at_commands.h"
#endif
#include "mtb_ctp_cst820.h"  // Include for the I2C configuration structure
#include "healthwatch_version.h"
#include "log_control.h"
//wifi插入进来的
#include "cy_pdl.h"
#include "cy_time.h"
#include "cyabs_rtos.h"
#include "cyabs_rtos_impl.h"
#include "wifi.h"
#include "cy_log.h"
#include "cy_ota_api.h"
#include <stdio.h>
// #include "mqtt_task.h"
#include "cycfg_peripherals.h"
// #include "wiced_bt_stack.h"
// #include "wiced_bt_dev.h"
// #include "wiced_bt_ble.h"
// #include "cybsp_bt_config.h"
// #include "cycfg_bt_settings.h"
#include "mtb_kvstore.h"
// #include "app_bt_event_handler.h"
// #include "app_bt_gatt_handler.h"
// #include "app_bt_utils.h"
// #include "app_bt_bonding.h"
#include "bt.h"
#include "hia_log.h"

/* SRAM manager headers */
#if ENABLE_SRAM_DATA_STORAGE
#include "sram_data_storage.h"
#include "sram_manager.h"
#endif

/* Health data reader for Scheme B */
#if ENABLE_USER_DATA_STORAGE
#include "health_data_reader_cm55.h"
#endif

/* IPC communication header */
#include "ipc_communication_cm55.h"

/* 核心数据交换模块头文件 - 新版简化版 (基于 ipc_task 心跳测试) */
#if ENABLE_CORE_DATA_EXCHANGE_cm55
#include "core_data_exchange_cm55.h"
#endif

/* Generated source headers for PPG I2C controller */
#include "cycfg_peripherals.h"
#include "cycfg_pins.h"

/* Sensors */
#include "lsm6ds3tr_adapter.h"
#include "mmc5603nj.h"
/* UI */
#include "main_screens.h"

#if ENABLE_PPG_SENSOR
/* PPG sensor driver */
#include "ppg.h"
#include "ppg_config.h"

/* PPG algorithm header files - for HR, SHRD and SPO2 algorithm enable/disable functions */
#include "pah_hrd_alg.h"
#include "pah_shrd_alg.h"
#include "pah_spo2_alg.h"

/* PPG sensor and low-level interface definitions */
#include "pah831x.h"
#include "pah_sensor/pah831x_main.h"

/* Health history data module */
#endif /* ENABLE_PPG_SENSOR */

/* User data storage module */
#if ENABLE_USER_DATA_STORAGE
#include "user_data_storage.h"
#include "flash_manager.h"
#endif

/* Motor vibrator module header */
#if ENABLE_MOTOR_VIBRATOR
#include "motor_vibrator.h"
#endif

/* Boot reason detection module */
#include "boot_reason_app_cm55.h"

#if ENABLE_MEM_MONITOR_CM55
#include "heap_usage.h"
#endif /* ENABLE_MEM_MONITOR_CM55 */

/* I2C Finder module header */
#if ENABLE_I2C_FINDER_TASK_CM55
#include "i2c_finder.h"
#endif

/* RRAM shared storage for CM33-CM55 communication */
#include "rram_shared.h"
#include "cy_time.h"

#include "wifi_factory_reset.h"

// #ifdef ENABLE_PPG_SENSOR
// /* PPG task mode configuration - ensure only one mode is enabled */
// #define PPG_TASK_MODE_RAW_DATA        0   /* Raw data acquisition mode */
// #define PPG_TASK_MODE_HRD_TEST        1   /* HRD algorithm test mode (based on test_library_HRD_V307009) - currently enabled */
// #define PPG_TASK_MODE_HRD_ALGORITHM   0   /* HRD algorithm heart rate detection mode (based on vendor example) */
// #endif

/* FreeRTOS Task Priorities */
#define HEARTBEAT_TASK_PRIORITY     (tskIDLE_PRIORITY + 2)
#define BQ27426_TASK_PRIORITY       (tskIDLE_PRIORITY + 1)
#define BQ25175_TASK_PRIORITY       (tskIDLE_PRIORITY + 1)
#define AT_UART_TASK_PRIORITY       (tskIDLE_PRIORITY + 3)
#define PPG_TASK_PRIORITY           (tskIDLE_PRIORITY + 3)
#define LSM6DS3TR_TASK_PRIORITY     (tskIDLE_PRIORITY + 2)

#define FLASH_WRITE_TASK_PRIORITY  (tskIDLE_PRIORITY + 4)


/* FreeRTOS Task Stack Sizes (in words) */
#define HEARTBEAT_TASK_STACK_SIZE   (512)
#define BQ27426_TASK_STACK_SIZE     (512)
#define BQ25175_TASK_STACK_SIZE     (512)
#define AT_UART_TASK_STACK_SIZE     (1024)
#ifdef PPG_TASK_STACK_SIZE
#undef PPG_TASK_STACK_SIZE
#endif
#define PPG_TASK_STACK_SIZE         (2048)
#define LSM6DS3TR_TASK_STACK_SIZE   (1024)

#define FLASH_WRITE_TASK_STACK_SIZE (1024)

/* Common Macros */
#define RESET_VALUE                       (0U)
#define SET_VALUE                         (1U)

/*******************************************************************************
* Function Prototypes
*******************************************************************************/
/*******************************************************************************
* Global Variables
*******************************************************************************/
/* I2C context variable - shared with smartwatch_app.c */
extern cy_stc_scb_i2c_context_t i2c_context;
extern bool factory_rest;

/* PPG I2C context variable */
cy_stc_scb_i2c_context_t ppg_i2c_context;

/* Display and sensor I2C context variable - for display, LSM6DS3TR, MMC5603NJ and other devices */
cy_stc_scb_i2c_context_t disp_sensor_i2c_context;

/* I2C interrupt callback function - defined in smartwatch_app.c */
extern void i2c_interrupt_callback(void);
#if ENABLE_PPG_SENSOR
/* PPG I2C interrupt callback function - defined at the end of file */
void ppg_i2c_interrupt_callback(void);
#endif

/* PPG mode enumeration */
typedef enum {
    PPG_MODE_OFF = 0,
    PPG_MODE_HR,      /* Heart rate mode */
    PPG_MODE_SPO2,    /* SpO2 mode */
    PPG_MODE_COUNT    /* Mode count, used for looping */
} ppg_mode_t;

/* PPG related global variables - kept outside #if for IPC control function */
static ppg_mode_t current_ppg_mode = PPG_MODE_OFF;
static bool ppg_task_running = false;
#if ENABLE_PPG_SENSOR
static TaskHandle_t ppg_task_handle = NULL;
#endif

/* Task handles */
TaskHandle_t bq27426_task_handle = NULL;
TaskHandle_t heartbeat_task_handle = NULL;
TaskHandle_t lsm6ds3tr_task_handle = NULL;
/* RTC HAL object */
static mtb_hal_rtc_t rtc_obj;
/* External task handle references - defined in smartwatch_app.c */
extern TaskHandle_t rtos_app_state_manager_task_handle;
/*******************************************************************************
* Function Name: setup_clib_support
********************************************************************************
* Summary:
* 1. This function configures and initializes the Real-Time Clock
* 2. It then initializes the RTC HAL object to enable CLIB support library to
*    work with the provided Real-Time Clock (RTC) module.
*
* Parameters:
*  void
*
* Return:
*  void
*
*******************************************************************************/
static void setup_clib_support(void)
{
    /* Initialize the ModusToolbox CLIB support library */
    mtb_clib_support_init(&rtc_obj);
}

/*===========带宽测试==================*/
//void iperf_console_init(void);
//#include "wifi_config.h"
 /*===========带宽测试==================*/
 static void wifi_bootstrap_task(void* arg)
{
    (void)arg;
    /* 等待系统稳定 */
    //vTaskDelay(pdMS_TO_TICKS(500));
    HIA_LOG_INFO("wifi_bootstrap_task start\n");
    wifi_init();
    vTaskDelete(NULL);
    HIA_LOG_INFO("wifi_bootstrap_task end\n");
}

static void bluetooth_bootstrap_task(void* arg)
{
    (void)arg;
    /* 等待系统稳定 */
    // vTaskDelay(pdMS_TO_TICKS(2000));
    bt_init();
    vTaskDelete(NULL);
}

/*******************************************************************************
* Function Prototypes
*******************************************************************************/
#if ENABLE_BQ27426_BATTERY
static void bq27426_task(void *pvParameters);
#endif

#if ENABLE_BQ25175_CHARGER
static cy_rslt_t init_bq25175_charger(void);
static void bq25175_event_handler(bq25175_event_t event, const bq25175_status_t* status);
#endif

#if ENABLE_BQ25188_CHARGER
static cy_rslt_t init_bq25188_charger(void);
static void bq25188_event_handler(bq25188_event_t event, const bq25188_status_t* status);
#endif

#if ENABLE_HEARTBEAT_TASK
static void heartbeat_task(void *arg);
#endif

/* PPG control functions */
static cy_rslt_t start_ppg_hr_task(void);
static cy_rslt_t start_ppg_spo2_task(void);
static cy_rslt_t stop_ppg_task(void);
//static void switch_ppg_mode(void);

/* Health monitor mode variable declaration */
extern uint8_t health_monitor_mode;  // PPG modes, 0: idle, 1: hr measurement, 2: spo2 measurement

/* Button event callback function */
static void button_event_handler(uint8_t btn_id, btn_event_t event);

/* I2C interrupt callback function declaration */
void disp_sensor_i2c_interrupt_callback(void);

#if ENABLE_LSM6DS3TR_SENSOR_CM55
/* LSM6DS3TR sensor related functions */
static cy_rslt_t init_lsm6ds3tr_sensor(void);
static void lsm6ds3tr_task(void *pvParameters);
#endif

#if ENABLE_MOTOR_VIBRATOR
/* Motor vibrator module related functions */
static cy_rslt_t init_motor_vibrator(void);
#endif

/*******************************************************************************
* Function Definitions
*******************************************************************************/

#if ENABLE_BQ27426_BATTERY
#if ENABLE_BQ27426_MONITOR_TASK

/* 低电压关机阈值 (mV) */
#define BATTERY_SHUTDOWN_THRESHOLD_MV   3200

/*******************************************************************************
 * @fn          void bq27426_task(void *pvParameters)
 *******************************************************************************
 * @brief       BQ27426电池监控任务
 * @details     周期性读取电池电压，实现低电压自动关机保护：
 *              - 每5秒读取一次电池电压
 *              - 电压低于3.2V时触发硬关机
 *              - 通过拉高CYBSP_WATCH_POWER_CTRL引脚7秒触发GLF76321关机
 * @param[in]   pvParameters  FreeRTOS任务参数 (未使用)
 * @return      无 (任务永不退出，触发关机后进入死循环等待断电)
 * @note        此任务优先级为 tskIDLE_PRIORITY+1，栈大小512字
 *              低电压关机时会强制打印警告信息（不受ENABLE_BQ27426_LOG控制）
 * @see         bq27426.h, BQ27426_TASK_PRIORITY
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void bq27426_task(void *pvParameters)
{
    (void)pvParameters;
    uint32_t last_soc_update_tick = 0;
    uint8_t log_counter = 0;  /* 日志打印计数器 */
    
    LOG_INFO("[BQ27426] Task started (cache update interval: 5s, log interval: 10s)\r\n");

    for (;;)
    {
        uint32_t current_tick = xTaskGetTickCount();
        
        /* 读取电池电压（低电压检测需要实时电压） */
        uint16_t voltage = bq27426_get_voltage();
        
        /* 每 5 秒更新一次 SOC 缓存 */
        if ((current_tick - last_soc_update_tick) >= pdMS_TO_TICKS(5000)) {
            bq27426_update_soc_cache();
            last_soc_update_tick = current_tick;

            /* 调试打印：每5秒输出一次完整电池信息 */
            int16_t current = bq27426_get_average_current();
            uint16_t soc = bq27426_get_soc();
            uint16_t rem_cap = bq27426_get_remaining_capacity();
            uint16_t full_cap = bq27426_get_full_charge_capacity();
            printf("[BQ27426-DEBUG] V=%dmV, I=%dmA, SOC=%d%%, Rem=%dmAh, Full=%dmAh\r\n",
                   voltage, current, soc, rem_cap, full_cap);
        }

        /* 低电压检测：电压低于阈值且大于0（防止I2C通信失败误触发） */
        if (voltage < BATTERY_SHUTDOWN_THRESHOLD_MV && voltage > 0)
        {
            /* 低电压警告：强制打印，不受ENABLE_BQ27426_LOG控制 */
            printf("[BATTERY-WARNING] Low voltage detected: %dmV, shutting down...\r\n", voltage);

#if ENABLE_CORE_DATA_EXCHANGE_cm55
            /* 紧急保存健康数据到 Flash */
            printf("\r\n[BATTERY-WARNING] ====================================\r\n");
            printf("[BATTERY-WARNING] Low voltage shutdown, saving health data...\r\n");
            
            cy_rslt_t save_result = core_data_exchange_cm55_send_health_data_save();
            if (save_result == CY_RSLT_SUCCESS) {
                printf("[BATTERY-WARNING] IPC save command sent OK, waiting 500ms...\r\n");
                /* 等待一小段时间让 CM33-NS 完成保存 */
                vTaskDelay(pdMS_TO_TICKS(500));
                printf("[BATTERY-WARNING] Wait completed, proceeding to shutdown\r\n");
            } else {
                printf("[BATTERY-WARNING] IPC save command failed: %lu (proceed anyway)\r\n", save_result);
            }
            printf("[BATTERY-WARNING] ====================================\r\n\r\n");
#endif

            /* 拉高关机控制引脚，触发GLF76321硬关机（拉高7秒后自动关机） */
            Cy_GPIO_Write(CYBSP_WATCH_POWER_CTRL_PORT, CYBSP_WATCH_POWER_CTRL_PIN, 1);

            /* 延时7秒，等待硬件关机 */
            vTaskDelay(pdMS_TO_TICKS(7000));

            /* 如果7秒后还在运行（异常情况），强制进入Hibernate */
            printf("[BATTERY-WARNING] Hardware shutdown failed, entering hibernate\r\n");
#if ENABLE_HIBERNATE_SHUTDOWN
            power_enter_hibernate_mode();//完整的保存软关机流程
#else
            Cy_SysPm_SystemEnterHibernate();
#endif
        }

#if ENABLE_BQ27426_LOG
        /* 每 10 秒打印一次电池信息（使用缓存值，不触发 I2C 读取） */
        if (++log_counter >= 10) {
            log_counter = 0;
            int16_t current = bq27426_get_average_current();
            uint16_t soc = bq27426_get_soc();  /* 返回缓存值 */
            LOG_INFO(" V=%dmV, I=%dmA, SOC=%d%% (cached)\r\n", voltage, current, soc);
        }
#endif

        /* Update learning monitor (cycle detection and progress tracking) */
        bq27426_learning_monitor_update();

        /* Output GPC data log if enabled (CSV format for CEDV calibration) */
        bq27426_data_log_update();

        /* 任务循环周期：1秒（比之前更频繁，确保及时更新） */
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
#endif
#endif /* ENABLE_BQ27426_BATTERY */


#if ENABLE_HEARTBEAT_TASK
/*******************************************************************************
 * @fn          void heartbeat_task(void *arg)
 *******************************************************************************
 * @brief       心跳调试任务
 * @details     周期性打印心跳计数，用于验证CM55核心和FreeRTOS调度器正常运行
 *              每秒递增计数并通过UART输出，便于开发阶段监控系统状态
 * @param[in]   arg  FreeRTOS任务参数 (未使用)
 * @return      无 (任务永不退出)
 * @note        仅在 ENABLE_HEARTBEAT_TASK=1 时编译
 *              优先级为 tskIDLE_PRIORITY+2，高于电量计任务
 *              用于监控其他任务（如I2C扫描）是否阻塞系统
 * @warning     正式发布版本建议关闭此任务以节省资源
 * @see         HEARTBEAT_TASK_PRIORITY, HEARTBEAT_TASK_STACK_SIZE
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void heartbeat_task(void *arg)
{
    (void)arg;
    uint32_t heartbeat_count = 0;

    //printf("[HEARTBEAT] Task started\r\n");

    for (;;)
    {
        LOG_INFO("[HEARTBEAT] Tick #%lu\r\n", heartbeat_count++);
        vTaskDelay(pdMS_TO_TICKS(1000));  /* 1 second delay */
    }
}
#endif /* ENABLE_HEARTBEAT_TASK */

#if ENABLE_BUTTON_HIBERNATE_TEST
/*******************************************************************************
* Macros
*******************************************************************************/
#define USER_BTN1_IRQ_PRIORITY            (7U)
/* Interrupt config structure */
cy_stc_sysint_t btn_intr_cfg =
{
    CYBSP_SW1_IRQ,      /* Interrupt source */
    USER_BTN1_IRQ_PRIORITY   /* Interrupt priority */
};

/*******************************************************************************
* Function Name: configure_gpio_btn
********************************************************************************
* Summary:
*  Clears pending button interrupts and configures the NVIC for USER BTN1/BTN2
*  on the PSOC Edge E84 kit. Registers the interrupt handler for USER BTN1 and
*  enables the IRQ line for button events.
*
* Parameters:
*  void
*
* Return:
*  void
*
********************************************************************************/
void configure_gpio_btn(void)
{
    /* CYBSP_USER_BTN1 (SW2) and CYBSP_USER_BTN2 (SW4) share the same port in the
    * PSoC Edge E84 evaluation kit and hence they share the same NVIC IRQ line.
    * Since both are configured in the BSP via the Device Configurator, the
    * interrupt flags for both the buttons are set right after they get initialized
    * through the call to cybsp_init(). The flags must be cleared before initializing
    * the interrupt, otherwise the interrupt line will be constantly asserted.
    */
    Cy_GPIO_ClearInterrupt(CYBSP_SW1_PORT, CYBSP_SW1_PIN);
    NVIC_ClearPendingIRQ(CYBSP_SW1_IRQ);

    Cy_GPIO_ClearInterrupt(CYBSP_SW2_PORT, CYBSP_SW2_PIN);
    NVIC_ClearPendingIRQ(CYBSP_SW2_IRQ);


    /* Initialize the interrupt and register interrupt callback */
    cy_en_sysint_status_t btn_interrupt_init_status = Cy_SysInt_Init(&btn_intr_cfg,
            &user_button_1_interrupt_handler);
    if(CY_SYSINT_SUCCESS != btn_interrupt_init_status)
    {
        LOG_ERROR("Failed to initialize GPIO Interrupt\n");
        handle_error();
    }

    /* Enable the interrupt in the NVIC */
    NVIC_EnableIRQ(btn_intr_cfg.intrSrc);

}
#endif


/*******************************************************************************
 * @fn          cy_rslt_t init_button_driver(void)
 *******************************************************************************
 * @brief       初始化按键驱动系统
 * @details     完成以下操作：
 *              1. 调用 button_start() 启动按键扫描任务
 *              2. 硬件初始化延迟到任务中，在SW1松开后执行（防止Hibernate唤醒误触发）
 *              支持短按、长按检测，长按进入休眠、短按唤醒功能
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - 其他值 : 失败错误码
 * @note        仅在 ENABLE_BUTTON_DRIVER=1 时执行实际初始化
 * @see         button.h, button_start()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static cy_rslt_t init_button_driver(void)
{
#if ENABLE_BUTTON_DRIVER
    cy_rslt_t result;

    /* 
     * Start button task.
     * Note: Hardware initialization (GPIO/interrupt) is now deferred to btn_task,
     * to ensure interrupts are enabled only after SW1 is released after Hibernate wake-up.
     */
    result = button_start();
    if (CY_RSLT_SUCCESS != result)
    {
        LOG_ERROR("[MAIN] ERROR: Button task start failed: 0x%08lX\r\n", result);
        return result;
    }
    
    /* Register button event callback */
    button_register_callback(button_event_handler);

    LOG_INFO("[MAIN] Button driver initialized successfully\r\n");
    return CY_RSLT_SUCCESS;
#else
    return CY_RSLT_SUCCESS;
#endif
}


/*******************************************************************************
 * @fn          cy_rslt_t init_i2c_controller(void)
 *******************************************************************************
 * @brief       初始化I2C总线控制器
 * @details     初始化PSOC I2C硬件模块，用于以下外设通信：
 *              - TP I2C: CST820 电容触摸屏 (I2C地址 0x15)
 *              - TP I2C: BQ25188 充电管理芯片 (I2C地址 0x6A)
 *              - PPG I2C: PPG传感器 (心率传感器)
 *              - BQ27426 电量计芯片 (I2C地址 0x55)
 *              - BQ25175 充电管理芯片 (I2C地址 0x6B)
 *              - I2C扫描器 (测试工具，扫描所有地址)
 *              配置流程：
 *              1. 调用 Cy_SCB_I2C_Init() 初始化I2C硬件为I2C主模式
 *              2. 配置I2C中断优先级为3
 *              3. 注册中断回调函数
 *              4. 使能I2C模块
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - 其他值 : 失败错误码
 * @note        仅在 ENABLE_I2C_PERIPHERALS=1 时执行
 *              使用共享上下文 i2c_context 和 ppg_i2c_context
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static cy_rslt_t init_i2c_controller(void)
{
#if ENABLE_I2C_PERIPHERALS
    //===========================================================================================//
    cy_rslt_t result;
    #if ENABLE_I2C_FINDER_TASK_CM55 || ENABLE_TP_I2C_CONTROL || ENABLE_BQ27426_BATTERY || ENABLE_BQ25188_CHARGER
    //printf("[MAIN] Initializing I2C controllers...\r\n");

    /* Initialize TP I2C hardware (for touch screen, BQ25188 charger, etc.) */
    result = Cy_SCB_I2C_Init(CYBSP_TP_I2C_CONTROL_HW, &CYBSP_TP_I2C_CONTROL_config, &i2c_context);
    if (CY_SCB_I2C_SUCCESS != result)
    {
        LOG_ERROR("[MAIN] ERROR: TP I2C Init failed: 0x%08lX\r\n", result);
        return result;
    }

    /* Configure TP I2C interrupt */
    cy_stc_sysint_t tp_i2c_irq_cfg = {
        .intrSrc      = CYBSP_TP_I2C_CONTROL_IRQ,
        .intrPriority = 3,
    };

    result = Cy_SysInt_Init(&tp_i2c_irq_cfg, &i2c_interrupt_callback);
    if (CY_SYSINT_SUCCESS != result)
    {
        LOG_ERROR("[MAIN] ERROR: TP I2C Interrupt Init failed: 0x%08lX\r\n", result);
        return result;
    }

    NVIC_EnableIRQ(tp_i2c_irq_cfg.intrSrc);

    /* Enable TP I2C */
    Cy_SCB_I2C_Enable(CYBSP_TP_I2C_CONTROL_HW);

    //printf("[MAIN] TP I2C controller initialized successfully\r\n");
    #endif

    //===========================================================================================//
    /* Initialize PPG I2C hardware (for heart rate sensor, etc.) */
    #if ENABLE_I2C_FINDER_TASK_CM55 || ENABLE_PPG_SENSOR
    result = Cy_SCB_I2C_Init(PPG_I2C_CONTROLLER_HW, &PPG_I2C_CONTROLLER_config, &ppg_i2c_context);
    if (CY_SCB_I2C_SUCCESS != result)
    {
        LOG_ERROR("[MAIN] ERROR: PPG I2C Init failed: 0x%08lX\r\n", result);
        return result;
    }

    #if ENABLE_PPG_SENSOR
    /* Configure PPG I2C interrupt */
    cy_stc_sysint_t ppg_i2c_irq_cfg = {
        .intrSrc      = PPG_I2C_CONTROLLER_IRQ,
        .intrPriority = 3,
    };

    result = Cy_SysInt_Init(&ppg_i2c_irq_cfg, &ppg_i2c_interrupt_callback);
    if (CY_SYSINT_SUCCESS != result)
    {
        LOG_ERROR("[MAIN] ERROR: PPG I2C Interrupt Init failed: 0x%08lX\r\n", result);
        return result;
    }

    NVIC_EnableIRQ(ppg_i2c_irq_cfg.intrSrc);
    #endif

    /* Enable PPG I2C */
    Cy_SCB_I2C_Enable(PPG_I2C_CONTROLLER_HW);

    //printf("[MAIN] PPG I2C controller initialized successfully\r\n");
    #endif
    //===========================================================================================//
    #if ENABLE_LSM6DS3TR_SENSOR_CM55 || ENABLE_MMC5603NJ_SENSOR || ENABLE_I2C_FINDER_TASK_CM55
    /* Initialize display and sensor I2C hardware (for LSM6DS3TR, MMC5603NJ, etc.) */
    result = Cy_SCB_I2C_Init(CYBSP_I2C_CONTROLLER_HW, &CYBSP_I2C_CONTROLLER_config, &disp_sensor_i2c_context);
    if (CY_SCB_I2C_SUCCESS != result)
    {
        LOG_ERROR("[MAIN] ERROR: LSM,MMC/Sensor I2C Init failed: 0x%08lX\r\n", result);
        return result;
    }

    /* Configure display and sensor I2C interrupt */
    cy_stc_sysint_t disp_sensor_i2c_irq_cfg = {
        .intrSrc      = CYBSP_I2C_CONTROLLER_IRQ,
        .intrPriority = 3,
    };

    result = Cy_SysInt_Init(&disp_sensor_i2c_irq_cfg, &disp_sensor_i2c_interrupt_callback);
    if (CY_SYSINT_SUCCESS != result)
    {
        LOG_ERROR("[MAIN] ERROR: LSM,MMC/Sensor I2C Interrupt Init failed: 0x%08lX\r\n", result);
        return result;
    }

    NVIC_EnableIRQ(disp_sensor_i2c_irq_cfg.intrSrc);

    /* Enable display and sensor I2C */
    Cy_SCB_I2C_Enable(CYBSP_I2C_CONTROLLER_HW);
    
    //printf("[MAIN] LSM,MMC/Sensor I2C controller (for LSM6DS3TR, MMC5603NJ) initialized successfully\r\n");
    #endif
    //===========================================================================================//
    LOG_INFO("[MAIN] I2C controller initialized successfully\r\n");
    return CY_SCB_I2C_SUCCESS;
#else
    return CY_SCB_I2C_SUCCESS;
#endif
}


/*******************************************************************************
 * @fn          cy_rslt_t init_bq27426_battery(void)
 *******************************************************************************
 * @brief       初始化BQ27426电量计并创建监控任务
 * @details     完成以下步骤：
 *              1. 初始化硬关机控制引脚 CYBSP_WATCH_POWER_CTRL（默认低电平）
 *              2. 调用 bq27426_init() 初始化芯片（检测I2C通信）
 *              3. 读取设备类型和固件版本号
 *              4. 创建 bq27426_task 低电压监控任务（5秒周期）
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - CY_RSLT_TYPE_ERROR : 芯片通信失败或任务创建失败
 * @note        仅在 ENABLE_BQ27426_BATTERY=1 时执行
 *              初始化失败不会阻止系统启动，仅打印警告
 * @see         bq27426.h, bq27426_task(), BQ27426_TASK_PRIORITY
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static cy_rslt_t init_bq27426_battery(void)
{
#if ENABLE_BQ27426_BATTERY
    BaseType_t task_result;
    cy_rslt_t result;

    /* 1. 初始化硬关机控制引脚 CYBSP_WATCH_POWER_CTRL */
    /* 配置为强推挽输出，初始低电平（不触发关机） */
    result = Cy_GPIO_Pin_Init(CYBSP_WATCH_POWER_CTRL_PORT, CYBSP_WATCH_POWER_CTRL_PIN, 
                              &CYBSP_WATCH_POWER_CTRL_config);
    if (result != CY_RSLT_SUCCESS)
    {
        printf("[MAIN] WARNING: Failed to init WATCH_POWER_CTRL pin: 0x%08lX\r\n", result);
        /* 非致命错误，继续初始化电量计 */
    }
    else
    {
        /* 确保引脚初始为低电平（不触发关机） */
        Cy_GPIO_Write(CYBSP_WATCH_POWER_CTRL_PORT, CYBSP_WATCH_POWER_CTRL_PIN, 0);
#if ENABLE_BQ27426_LOG
        printf("[MAIN] WATCH_POWER_CTRL pin initialized (default LOW)\r\n");
#endif
    }

    /* 2. 初始化 BQ27426 电量计 */
    if (bq27426_init())
    {
        /* 读取并显示设备信息 */
        uint16_t device_type = bq27426_get_device_type();
        uint16_t fw_version = bq27426_get_fw_version();
        LOG_INFO("[MAIN] BQ27426 Device Type: 0x%04X, FW Version: 0x%04X\r\n",
               device_type, fw_version);

#if ENABLE_BQ27426_MONITOR_TASK
        /* 3. 创建电池监控任务（低电压检测） */
        task_result = xTaskCreate(bq27426_task,
                                  "BQ27426",
                                  BQ27426_TASK_STACK_SIZE,
                                  NULL,
                                  BQ27426_TASK_PRIORITY,
                                  &bq27426_task_handle);

        if (pdPASS != task_result)
        {
            LOG_ERROR("[MAIN] ERROR: Failed to create BQ27426 task\r\n");
            return CY_RSLT_TYPE_ERROR;
        }
        #endif
        LOG_INFO("[MAIN] BQ27426 initialized successfully\r\n");
        return CY_RSLT_SUCCESS;
    }
    else
    {
        LOG_WARNING("[MAIN] WARNING: BQ27426 Init failed\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
#else
    return CY_RSLT_SUCCESS;
#endif
}


#if ENABLE_BQ25175_CHARGER
/*******************************************************************************
 * @fn          void bq25175_event_handler(bq25175_event_t event, const bq25175_status_t* status)
 *******************************************************************************
 * @brief       BQ25175充电事件回调函数
 * @details     处理BQ25175充电管理芯片的各种事件：
 *              - 开始充电
 *              - 充电完成
 *              - 充电禁用
 *              - 故障检测
 *              - 状态变化
 * @param[in]   event   事件类型
 * @param[in]   status  当前状态信息指针
 * @return      无
 * @note        此函数在BQ25175驱动内部调用，可能在中断或任务上下文中执行
 * @see         bq25175_event_t, bq25175_status_t
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void bq25175_event_handler(bq25175_event_t event, const bq25175_status_t* status)
{
    switch (event) {
        case BQ25175_EVENT_CHARGE_START:
            LOG_INFO("[BQ25175] Event: Charge Started\r\n");
            break;
        case BQ25175_EVENT_CHARGE_COMPLETE:
            LOG_INFO("[BQ25175] Event: Charge Complete\r\n");
            break;
        case BQ25175_EVENT_CHARGE_DISABLED:
            LOG_INFO("[BQ25175] Event: Charge Disabled\r\n");
            break;
        case BQ25175_EVENT_FAULT_DETECTED:
            LOG_ERROR("[BQ25175] Event: Fault Detected!\r\n");
            if (status) {
                LOG_INFO("[BQ25175] Interrupt count: %lu, Status changes: %lu\r\n",
                       status->interrupt_count, status->status_change_count);
            }
            break;
        case BQ25175_EVENT_STATUS_CHANGE:
            if (status) {
                LOG_INFO("[BQ25175] Event: Status changed -> %s\r\n",
                       bq25175_get_status_string(status->current_status));
            }
            break;
        default:
            break;
    }
}

/*******************************************************************************
 * @fn          cy_rslt_t init_bq25175_charger(void)
 *******************************************************************************
 * @brief       初始化BQ25175充电管理芯片
 * @details     完成以下初始化步骤：
 *              1. 配置BQ25175参数（事件回调、中断、状态监控）
 *              2. 调用 bq25175_init() 初始化驱动
 *              3. 打印初始充电状态
 *              BQ25175会自动创建状态监控任务
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - CY_RSLT_TYPE_ERROR : 初始化失败
 * @note        仅在 ENABLE_BQ25175_CHARGER=1 时执行
 *              初始化失败不会阻止系统启动
 * @see         bq25175.h, bq25175_init()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static cy_rslt_t init_bq25175_charger(void)
{
    //printf("[MAIN] Initializing BQ25175 charger management chip...\r\n");

    /* Configure BQ25175 parameters */
    bq25175_config_t config = {
        .event_callback = bq25175_event_handler,
        .enable_interrupt = true,
        .enable_status_monitor = true,
        .status_check_interval_ms = 2000  // Check every 2 seconds
    };

    /* Initialize BQ25175 */
    if (bq25175_init(&config)) {
        /* Read and display initial status */
        bq25175_charge_status_t status = bq25175_get_charge_status();
        LOG_INFO("[MAIN] BQ25175 initialized successfully\r\n");
        LOG_INFO("[MAIN] Initial charge status: %s\r\n", bq25175_get_status_string(status));
        LOG_INFO("[MAIN] STAT pin level: %s\r\n", bq25175_get_stat_pin_level() ? "HIGH" : "LOW");

        return CY_RSLT_SUCCESS;
    }
    else
    {
        LOG_WARNING("[MAIN] WARNING: BQ25175 Init failed\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
}
#endif /* ENABLE_BQ25175_CHARGER */

#if ENABLE_BQ25188_CHARGER
/*******************************************************************************
 * @fn          static void bq25188_event_handler(bq25188_event_t event, const bq25188_status_t* status)
 *******************************************************************************
 * @brief       BQ25188充电事件回调函数
 * @details     处理BQ25188充电管理芯片的各种事件：
 *              - BQ25188_EVENT_CHARGE_START: 开始充电事件
 *              - BQ25188_EVENT_CHARGE_COMPLETE: 充电完成事件
 *              - BQ25188_EVENT_CHARGE_DISABLED: 充电禁用事件
 *              - BQ25188_EVENT_FAULT_DETECTED: 故障检测事件
 *              - BQ25188_EVENT_STATUS_CHANGE: 状态变化事件
 * @param[in]   event 事件类型
 * @param[in]   status 状态信息指针
 * @return      void
 * @note        此函数在BQ25188驱动内部调用，可能在中断或任务上下文中执行
 * @see         bq25188_event_t, bq25188_status_t
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-16
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void bq25188_event_handler(bq25188_event_t event, const bq25188_status_t* status)
{
    switch (event)
    {
        case BQ25188_EVENT_CHARGE_START:
            LOG_INFO("[BQ25188] Event: Charge Started\r\n");
            core_data_exchange_cm55_send_charger_status(true);
            core_data_exchange_cm55_send_auto_health_pause();
            break;
        case BQ25188_EVENT_CHARGE_COMPLETE:
            LOG_INFO("[BQ25188] Event: Charge Complete\r\n");
            core_data_exchange_cm55_send_charger_status(false);
            core_data_exchange_cm55_send_auto_health_resume();
            break;
        case BQ25188_EVENT_CHARGE_DISABLED:
            LOG_INFO("[BQ25188] Event: Charge Disabled\r\n");
            core_data_exchange_cm55_send_charger_status(false);
            core_data_exchange_cm55_send_auto_health_resume();
            break;
        case BQ25188_EVENT_FAULT_DETECTED:
            LOG_ERROR("[BQ25188] Event: Fault Detected!\r\n");
            LOG_ERROR("[BQ25188] Fault details: TS=%s, VIN_OVP=%s, BUVLO=%s, BAT_OCP=%s\r\n",
                   status->ts_fault ? "YES" : "NO",
                   status->vin_ovp_fault ? "YES" : "NO",
                   status->buvlo_fault ? "YES" : "NO",
                   status->bat_ocp_fault ? "YES" : "NO");
            break;
        case BQ25188_EVENT_STATUS_CHANGE:
            LOG_INFO("[BQ25188] Event: Status changed -> %s\r\n",
                   bq25188_get_status_string(status->charge_status));
            core_data_exchange_cm55_send_charger_status(status->is_charging);
            break;
        default:
            break;
    }
}

/*******************************************************************************
 * @fn          cy_rslt_t init_bq25188_charger(void)
 *******************************************************************************
 * @brief       初始化BQ25188充电管理芯片
 * @details     完成以下步骤：
 *              1. 配置BQ25188参数（事件回调、中断、状态监控）
 *              2. 调用 bq25188_init() 初始化驱动
 *              3. 读取并显示初始状态
 *              BQ25188会自动创建状态监控任务
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - CY_RSLT_TYPE_ERROR : 初始化失败
 * @note        仅在 ENABLE_BQ25188_CHARGER=1 时执行
 *              初始化失败不会阻止系统启动
 * @see         bq25188.h, bq25188_init()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-16
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static cy_rslt_t init_bq25188_charger(void)
{
    //printf("[MAIN] Initializing BQ25188 charger management chip...\r\n");

    /* Configure BQ25188 parameters */
    bq25188_config_t config = {
        .event_callback = bq25188_event_handler,
        .enable_interrupt = false,  // BQ25188 uses register polling
        .enable_status_monitor = true,
        .status_check_interval_ms = BQ25188_DEFAULT_CHECK_INTERVAL  // Check every 2 seconds
    };

    /* Initialize BQ25188 */
    if (bq25188_init(&config)) {
        /* Read and display initial status */
        bq25188_charge_status_t status = bq25188_get_charge_status();
        uint8_t chip_id;
        bool id_ok = bq25188_get_chip_id(&chip_id);

        LOG_INFO("[MAIN] BQ25188 initialized successfully\r\n");
        LOG_INFO("[MAIN] Initial charge status: %s\r\n", bq25188_get_status_string(status));
        LOG_INFO("[MAIN] Chip ID: 0x%02X (%s)\r\n", chip_id, id_ok ? "OK" : "FAIL");
        LOG_INFO("[MAIN] BQ25188 Driver Version: %s\r\n", bq25188_get_version());

        return CY_RSLT_SUCCESS;
    }
    else
    {
        LOG_WARNING("[MAIN] WARNING: BQ25188 Init failed\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
}
#endif /* ENABLE_BQ25188_CHARGER */


/*******************************************************************************
 * @fn          cy_rslt_t init_at_command_system(void)
 *******************************************************************************
 * @brief       初始化AT指令系统
 * @details     完成以下步骤：
 *              1. 初始化AT平台适配层
 *              2. 初始化AT核心框架
 *              3. 初始化AT UART任务
 *              4. 注册系统AT指令
 *              5. 注册BQ27426电池AT指令
 *              6. 创建AT UART接收任务
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - CY_RSLT_TYPE_ERROR : 初始化失败
 * @note        仅在 ENABLE_AT_COMMAND_SYSTEM=1 时执行
 * @see         at_core.h, at_platform.h, at_uart_task.h
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static cy_rslt_t init_at_command_system(void)
{
#if ENABLE_AT_COMMAND_SYSTEM
    BaseType_t task_result;

    //printf("[MAIN] Initializing AT command system...\r\n");

    /* 1. Initialize AT platform adapter layer */
    if (!at_platform_init()) {
        LOG_ERROR("[MAIN] ERROR: AT platform init failed\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    /* 2. Initialize AT core framework */
    if (!at_core_init()) {
        LOG_ERROR("[MAIN] ERROR: AT core init failed\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    /* 3. Initialize AT UART task */
    if (!at_uart_task_init()) {
        LOG_ERROR("[MAIN] ERROR: AT UART task init failed\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    /* 4. Register system AT commands */
    if (!system_at_commands_register()) {
        LOG_ERROR("[MAIN] ERROR: Failed to register system AT commands\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    /* 5. Register BQ27426 battery AT commands */
    if (!bq27426_at_commands_register()) {
        LOG_ERROR("[MAIN] ERROR: Failed to register battery AT commands\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    /* 5.0 Register BQ25188 charger AT commands */
    if (!bq25188_at_commands_register()) {
        LOG_ERROR("[MAIN] ERROR: Failed to register BQ25188 AT commands\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    /* 5.1 Register BQ27426 Data Flash AT commands (Golden Image export/import) */
    if (!bq27426_df_at_commands_register()) {
        printf("[MAIN] ERROR: Failed to register battery DF AT commands\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

#if ENABLE_PPG_SENSOR
    /* 6. Register PPG sensor test AT commands */
    if (!ppg_at_commands_register()) {
        LOG_ERROR("[MAIN] ERROR: Failed to register PPG sensor test AT commands\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
#endif

    /* 6.1 Register health data dump AT commands */
    if (!health_data_at_commands_register()) {
        LOG_ERROR("[MAIN] ERROR: Failed to register health data AT commands\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    /* 7. Create AT UART receive task */
    task_result = xTaskCreate(at_uart_task,
                              "AT_UART",
                              AT_UART_TASK_STACK_SIZE,
                              NULL,
                              AT_UART_TASK_PRIORITY,
                              NULL);

    if (pdPASS != task_result) {
        LOG_ERROR("[MAIN] ERROR: Failed to create AT UART task\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    LOG_INFO("[MAIN] AT command system initialized successfully\r\n");
    return CY_RSLT_SUCCESS;
#else
    return CY_RSLT_SUCCESS;
#endif
}


#if ENABLE_MEM_MONITOR_CM55
/*******************************************************************************
 * @fn          static void mem_monitor_task(void *pvParameters)
 *******************************************************************************
 * @brief       内存监控任务 - 定期打印堆和任务栈使用情况
 * @details     周期性打印系统内存使用情况，用于监控系统健康状态
 *              1. 等待系统完全启动 (10秒)
 *              2. 每5秒打印一次堆内存和任务栈使用情况
 * @param[in]   pvParameters  FreeRTOS任务参数 (未使用)
 * @return      无 (任务永不退出)
 * @note        仅在调试时使用，正式发布版本建议关闭以节省资源
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-10
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void mem_monitor_task(void *pvParameters)
{
    (void)pvParameters;
    /* 等待系统完全启动 */
    vTaskDelay(pdMS_TO_TICKS(10000)); 
    for (;;)
    {
        print_heap_usage("Periodic System Health Check");
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}
#endif /* ENABLE_MEM_MONITOR_CM55 */

/*******************************************************************************
 * @fn          void create_debug_tasks(void)
 *******************************************************************************
 * @brief       创建调试辅助任务
 * @details     根据编译开关创建以下调试任务：
 *              - heartbeat_task: 心跳任务，每秒打印计数
 *              用于开发阶段验证调度器和系统运行状态
 * @return      无
 * @note        仅在对应功能开关使能时创建任务
 *              正式版本建议关闭以节省资源
 * @warning     任务创建失败会打印错误但不会停止系统
 * @see         ENABLE_HEARTBEAT_TASK, heartbeat_task()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void create_debug_tasks(void)
{
#if ENABLE_HEARTBEAT_TASK
    BaseType_t xReturned = xTaskCreate(
        heartbeat_task,
        "Heartbeat",
        HEARTBEAT_TASK_STACK_SIZE,
        NULL,
        HEARTBEAT_TASK_PRIORITY,
        &heartbeat_task_handle
    );

    if (pdPASS == xReturned)
    {
        LOG_INFO("[MAIN] Heartbeat task created\r\n");
    }
    else
    {
        LOG_ERROR("[MAIN] ERROR: Failed to create heartbeat task\r\n");
    }
#endif
}


#if ENABLE_SRAM_DATA_STORAGE
/* FreeRTOS Task Priorities and Stack Sizes for PSRAM Test */
#define SRAM_TEST_TASK_PRIORITY     (tskIDLE_PRIORITY + 2)
#define SRAM_TEST_TASK_STACK_SIZE   (1024)

/*******************************************************************************
 * @fn          void psram_test_task(void *arg)
 *******************************************************************************
 * @brief       PSRAM测试任务
 * @details     周期性执行PSRAM读写测试，验证PSRAM功能正常
 *              1. 初始化PSRAM数据存储模块
 *              2. 执行写入测试数据
 *              3. 执行读取并验证数据
 *              4. 每5秒循环一次
 * @param[in]   arg  FreeRTOS任务参数 (未使用)
 * @return      无 (任务永不退出)
 * @note        仅在 ENABLE_PSRAM_DATA_STORAGE=1 时编译
 *              优先级为 tskIDLE_PRIORITY+2
 * @warning     正式发布版本建议关闭此任务以节省资源
 * @see         PSRAM_TEST_TASK_PRIORITY, PSRAM_TEST_TASK_STACK_SIZE
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-10
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void sram_test_task(void *arg)
{
    (void)arg;
    uint32_t test_count = 0;
    cy_rslt_t result;

    //printf("[SRAM_TEST] Task started\r\n");

    // Initialize SRAM data storage
    result = sram_data_init();
    if (result != CY_RSLT_SUCCESS) {
        LOG_ERROR("[SRAM_TEST] ERROR: SRAM data storage init failed: 0x%08lX\r\n", result);
        vTaskDelete(NULL); // Delete this task if initialization fails
        return;
    }

    //printf("[SRAM_TEST] SRAM data storage initialized successfully\r\n");

    for (;;)
    {
        LOG_INFO("[SRAM_TEST] Starting test cycle #%lu\r\n", test_count++);

        // Prepare test data
        uint8_t test_data[] = {0xDE, 0xAD, 0xBE, 0xEF, 0xBA, 0xDC, 0xF0, 0x0D};
        uint8_t read_buffer[sizeof(test_data)];

        LOG_INFO("[SRAM_TEST] Writing test data to SRAM...\r\n");
        result = sram_data_write(0, test_data, sizeof(test_data));
        if (result != CY_RSLT_SUCCESS) {
            LOG_ERROR("[SRAM_TEST] ERROR: Write operation failed: 0x%08lX\r\n", result);
        } else {
            LOG_INFO("[SRAM_TEST] Write operation completed successfully\r\n");

            LOG_INFO("[SRAM_TEST] Reading test data from SRAM...\r\n");
            result = sram_data_read(0, read_buffer, sizeof(read_buffer));
            if (result != CY_RSLT_SUCCESS) {
                LOG_ERROR("[SRAM_TEST] ERROR: Read operation failed: 0x%08lX\r\n", result);
            } else {
                LOG_INFO("[SRAM_TEST] Read operation completed successfully\r\n");

                // Compare written and read data
                bool data_match = (memcmp(test_data, read_buffer, sizeof(test_data)) == 0);
                if (data_match) {
                    LOG_INFO("[SRAM_TEST] SUCCESS: Data integrity verified\r\n");
                    LOG_INFO("[SRAM_TEST] Written data: ");
                    sram_data_print_hex(test_data, sizeof(test_data));
                    LOG_INFO("[SRAM_TEST] Read data: ");
                    sram_data_print_hex(read_buffer, sizeof(read_buffer));
                } else {
                    LOG_ERROR("[SRAM_TEST] ERROR: Data mismatch detected!\r\n");
                    LOG_INFO("[SRAM_TEST] Written data: ");
                    sram_data_print_hex(test_data, sizeof(test_data));
                    LOG_INFO("[SRAM_TEST] Read data: ");
                    sram_data_print_hex(read_buffer, sizeof(read_buffer));
                }
            }
        }

        LOG_INFO("[SRAM_TEST] Test cycle #%lu completed\r\n", test_count-1);
        vTaskDelay(pdMS_TO_TICKS(5000));  /* 5 second delay */
    }
}

/*******************************************************************************
 * @fn          void create_psram_test_task(void)
 *******************************************************************************
 * @brief       创建PSRAM测试任务
 * @details     根据ENABLE_PSRAM_DATA_STORAGE开关决定是否创建PSRAM测试任务
 *              任务负责周期性验证PSRAM读写功能
 * @return      无
 * @note        仅在 ENABLE_PSRAM_DATA_STORAGE=1 时创建任务
 * @see         psram_test_task(), PSRAM_TEST_TASK_PRIORITY
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-10
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void create_sram_test_task(void)
{
    BaseType_t xReturned = xTaskCreate(
        sram_test_task,
        "SRAM_Test",
        SRAM_TEST_TASK_STACK_SIZE,
        NULL,
        SRAM_TEST_TASK_PRIORITY,
        NULL
    );

    if (pdPASS == xReturned)
    {
        LOG_INFO("[MAIN] SRAM test task created\r\n");
    }
    else
    {
        LOG_ERROR("[MAIN] ERROR: Failed to create SRAM test task\r\n");
    }
}
#endif




/*******************************************************************************
 * @fn          void Create_I2C_Finder_Task(void)
 *******************************************************************************
 * @brief       创建I2C Finder任务
 * @details     根据编译开关创建I2C Finder任务，用于扫描I2C总线上的设备地址
 * @return      无
 * @note        仅在 ENABLE_I2C_FINDER_TASK_CM55=1 时创建任务
 * @see         I2C_Finder_Task()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-18
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void Create_I2C_Finder_Task(void)
{
#if ENABLE_I2C_FINDER_TASK_CM55
    BaseType_t xReturned;

    //printf("[MAIN] Creating I2C Finder task...\r\n");

    // Create I2C Finder task
    xReturned = xTaskCreate(
        I2C_Finder_Task,
        "I2CFinder",
        1024,  // Appropriate stack size for scan operations
        NULL,
        tskIDLE_PRIORITY + 1,  // Lower priority
        NULL
    );

    if (pdPASS == xReturned)
    {
        LOG_INFO("[MAIN] I2C Finder task created successfully\r\n");
    }
    else
    {
        LOG_ERROR("[MAIN] ERROR: Failed to create I2C Finder task\r\n");
    }
#else
    //printf("[MAIN] I2C Finder task disabled by macro ENABLE_I2C_FINDER_TASK\r\n");
#endif
}


#if ENABLE_PPG_SENSOR
/*******************************************************************************
 * @fn          cy_rslt_t start_ppg_hr_task(void)
 *******************************************************************************
 * @brief       启动PPG心率测量任务
 * @details     调用PPG驱动函数启动心率测量任务
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 任务启动成功
 *              - 其他值 : 任务启动失败
 * @note        该函数会先停止当前运行的PPG任务，然后启动心率任务
 *******************************************************************************/
static cy_rslt_t start_ppg_hr_task(void)
{
    //printf("[PPG] Starting Heart Rate measurement task...\r\n");
    // Use original scheme
    // Call PPG driver function to start heart rate task
    cy_rslt_t result = pah831x_drv_start_hr_task();

    if (result == CY_RSLT_SUCCESS) {
        current_ppg_mode = PPG_MODE_HR;
        ppg_task_running = true;
        //printf("[PPG] Heart Rate measurement task started successfully\r\n");
    } else {
        LOG_ERROR("[PPG] ERROR: Failed to start Heart Rate measurement task\r\n");
        ppg_task_running = false;
    }

    return result;
}


/*******************************************************************************
 * @fn          cy_rslt_t start_ppg_spo2_task(void)
 *******************************************************************************
 * @brief       启动PPG血氧测量任务
 * @details     调用PPG驱动函数启动血氧测量任务
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 任务启动成功
 *              - 其他值 : 任务启动失败
 * @note        该函数会先停止当前运行的PPG任务，然后启动血氧任务
 *******************************************************************************/
static cy_rslt_t start_ppg_spo2_task(void)
{
    //printf("[PPG] Starting SpO2 measurement task...\r\n");

    // Use original scheme
    // Call PPG driver function to start SpO2 task
    cy_rslt_t result = pah831x_drv_start_spo2_task();

    if (result == CY_RSLT_SUCCESS) {
        current_ppg_mode = PPG_MODE_SPO2;
        ppg_task_running = true;
        //printf("[PPG] SpO2 measurement task started successfully\r\n");
    } else {
        LOG_ERROR("[PPG] ERROR: Failed to start SpO2 measurement task\r\n");
        ppg_task_running = false;
    }

    return result;

}


/*******************************************************************************
 * @fn          cy_rslt_t stop_ppg_task(void)
 *******************************************************************************
 * @brief       停止PPG测量任务
 * @details     调用PPG驱动函数停止当前运行的PPG任务
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 任务停止成功
 *              - 其他值 : 任务停止失败
 *******************************************************************************/
static cy_rslt_t stop_ppg_task(void)
{
    //printf("[PPG] Stopping current measurement task...\r\n");

    // New scheme: use safe PPG stop method, only set PPG enable flag
    // Let pah831x_hr_task_loop or pah831x_spo2_task_loop detect state change and safely close algorithm
    // Then call complete_stop_ppg_system to fully stop PPG hardware
    safe_stop_ppg_only(); // First safely set PPG enable flag, let task loop close algorithm

    // Add short delay to ensure task loop has chance to detect state change and close algorithm
    vTaskDelay(pdMS_TO_TICKS(20));

    // Then fully stop PPG hardware (algorithm should have been safely closed by now)
    pah_sensor_stop();

    // Finally, suspend PPG task (pause task but keep memory allocation)
    // Use dedicated function to suspend task because current_ppg_task_handle is static variable
    pah831x_drv_suspend_task();

    // Update status
    ppg_task_running = false;
    //printf("[PPG] Measurement task stopped safely using new method\r\n");
    return CY_RSLT_SUCCESS;
}
#endif /* ENABLE_PPG_SENSOR */

#if 0
/*******************************************************************************
 * @fn          void switch_ppg_mode(void)
 *******************************************************************************
 * @brief       切换PPG测量模式
 * @details     循环切换PPG工作模式：关闭 -> 心率 -> 血氧 -> 关闭 ...
 *******************************************************************************/
static void switch_ppg_mode(void)
{
    cy_rslt_t result;

    // Enter next mode
    current_ppg_mode = (ppg_mode_t)((current_ppg_mode + 1) % PPG_MODE_COUNT);

    switch (current_ppg_mode) {
        case PPG_MODE_OFF:
            result = stop_ppg_task();
            if (result == CY_RSLT_SUCCESS) {
                printf("[PPG] Mode switched to: OFF\r\n");
            } else {
                printf("[PPG] ERROR: Failed to switch to OFF mode\r\n");
            }
            break;

        case PPG_MODE_HR:
            result = start_ppg_hr_task();
            if (result == CY_RSLT_SUCCESS) {
                printf("[PPG] Mode switched to: HEART RATE\r\n");
            } else {
                printf("[PPG] ERROR: Failed to switch to HEART RATE mode\r\n");
                current_ppg_mode = PPG_MODE_OFF; // Revert to OFF state
            }
            break;

        case PPG_MODE_SPO2:
            result = start_ppg_spo2_task();
            if (result == CY_RSLT_SUCCESS) {
                printf("[PPG] Mode switched to: SPO2\r\n");
            } else {
                printf("[PPG] ERROR: Failed to switch to SPO2 mode\r\n");
                current_ppg_mode = PPG_MODE_OFF; // Revert to OFF state
            }
            break;

        default:
            printf("[PPG] Unknown mode, switching to OFF\r\n");
            current_ppg_mode = PPG_MODE_OFF;
            stop_ppg_task();
            break;
    }
}
#endif

/*******************************************************************************
 * @fn          void set_ppg_mode_by_health_monitor_with_param(uint8_t mode)
 *******************************************************************************
 * @brief       根据传入参数设置PPG工作模式（带参数版本）
 * @details     通过IPC发送命令给CM33-NS，控制PPG传感器工作模式：
 *              - mode=0 (IDLE): 关闭PPG
 *              - mode=1 (HR Measurement): 设置为心率模式
 *              - mode=2 (SpO2 Measurement): 设置为血氧模式
 * @param[in]   mode  健康监测模式 (0=IDLE, 1=HR, 2=SPO2)
 * @note        此函数通过IPC发送命令给CM33-NS，由CM33-NS控制实际的PPG传感器
 *              PPG传感器已从CM55移植到CM33-NS上
 *******************************************************************************/
void set_ppg_mode_by_health_monitor_with_param(uint8_t mode)
{
    /* 参数校验：只接受 0-2 的有效模式 */
    if (mode > 2) {
        LOG_WARNING("[PPG] Invalid mode %d, using OFF(0)\r\n", mode);
        mode = 0;
    }

#if ENABLE_CORE_DATA_EXCHANGE_cm55
    /* 通过IPC发送PPG控制命令给CM33-NS */
    LOG_INFO("[PPG] Send IPC cmd: mode=%d\r\n", mode);
    
    cy_rslt_t result = core_data_exchange_cm55_send_ppg_control((uint8_t)mode);
    
    if (result == CY_RSLT_SUCCESS) {
        LOG_INFO("[PPG] IPC cmd sent OK: mode=%d\r\n", mode);
        
        /* 更新本地模式状态（用于UI显示） */
        switch(mode) {
            case 0:
                current_ppg_mode = PPG_MODE_OFF;
                break;
            case 1:
                current_ppg_mode = PPG_MODE_HR;
                break;
            case 2:
                current_ppg_mode = PPG_MODE_SPO2;
                break;
        }
    } else {
        LOG_ERROR("[PPG] ERROR: IPC cmd failed: mode=%d, ret=%lu\r\n", mode, result);
    }
#else
    /* IPC 功能已关闭，仅更新本地模式状态 */
    LOG_INFO("[PPG] IPC disabled, local mode update only: mode=%d\r\n", mode);
    
    switch(mode) {
        case 0:
            current_ppg_mode = PPG_MODE_OFF;
            break;
        case 1:
            current_ppg_mode = PPG_MODE_HR;
            break;
        case 2:
            current_ppg_mode = PPG_MODE_SPO2;
            break;
    }
#endif /* ENABLE_CORE_DATA_EXCHANGE_cm55 */
}



void vFlashWriteTask(void *pvParameters) {
    TickType_t xLastWakeTime = xTaskGetTickCount();  // 用于 vTaskDelayUntil

    while (1) {
        // 精确延时 100ms（避免累积误差）
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(100));

        // 检查 factory_rest 标志位
        if (factory_rest == true) {
            // 1. 可选：加互斥锁（如果 Flash 操作需要独占访问）
            // static SemaphoreHandle_t xFlashMutex = NULL;
            // if (xFlashMutex == NULL) {
            //     xFlashMutex = xSemaphoreCreateMutex();
            // }
            // xSemaphoreTake(xFlashMutex, portMAX_DELAY);

            // 2. 执行 Flash 写入（假设的 Flash 驱动函数）
            bool wifi_factory_reset_result = wifi_factory_reset_clear_wifi_data();

            printf("wifi_factory_reset_clear_wifi_data... Done\n");
            factory_rest = false;
            if(wifi_factory_reset_result){
                printf("[WIFI] Factory reset success\r\n");
                NVIC_SystemReset();
            }
            // 3. 可选：释放互斥锁
            // xSemaphoreGive(xFlashMutex);

            // 4. 可选：打印日志（调试用）
            // printf("Flash written at 0x%08X, data=0x%08X\r\n", FLASH_DATA_ADDRESS, flash_data_to_write);
        }
        // else: 什么都不做
    }
}


/*******************************************************************************
 * @fn          int main(void)
 *******************************************************************************
 * @brief       CM55核心主函数入口
 * @details     智能手表系统初始化流程：
 *              1. 系统基础初始化
 *                 - cybsp_init() : BSP初始化
 *                 - __enable_irq() : 使能全局中断
 *                 - setup_tickless_idle_timer() : 配置低功耗定时器
 *                 - init_retarget_io() : 初始化调试串口
 *              2. 按键驱动初始化
 *                 - init_button_driver() : GPIO中断与按键任务
 *              3. I2C外设初始化
 *                 - init_i2c_controller() : 触摸屏/电量计/充电管理I2C总线
 *              4. BQ27426电量计初始化
 *                 - init_bq27426_battery() : 电池管理任务
 *              5. BQ25175/BQ25188充电管理初始化
 *                 - init_bq25175_charger() : BQ25175充电状态监控任务
 *                 - init_bq25188_charger() : BQ25188充电状态监控任务
 *              6. AT指令系统初始化
 *                 - init_at_command_system() : AT指令处理任务
 *              7. 调试任务创建
 *                 - create_debug_tasks() : 心跳任务等
 *              8. I2C Finder任务创建
 *                 - Create_I2C_Finder_Task() : I2C设备地址查找任务
 *              9. 智能手表应用初始化
 *                 - smartwatch_app_init() : LVGL/显示/触摸任务
 *              10. 启动FreeRTOS调度器
 *                 - vTaskStartScheduler() : 永不返回
 * @return      int (正常情况下永不返回)
 * @note        任何初始化失败都会调用 handle_error() 进入死循环
 *              BQ27426、BQ25175和AT系统失败不会阻止系统启动
 * @see         smartwatch_app.h, button.h, bq27426.h, bq25175.h, at_core.h
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

/*******************************************************************************
 * @brief FreeRTOS stack overflow hook
 ******************************************************************************/
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    portDISABLE_INTERRUPTS();

    /* 使用 static buffer，避免在 hook 中再消耗栈 */
    static char msg[64];
    snprintf(msg, sizeof(msg),
             "[STACK_OVERFLOW] Task: %s\r\n", pcTaskName);
    printf("%s", msg);

    /* 挂起，等待调试器 attach */
    for (;;)
    {
        __NOP();
    }
}

int main(void)
{
    cy_rslt_t result;
    uint32_t reset_reason=0;
    /* ========== 1. System basic initialization ========== */
    result = cybsp_init();
    if (CY_RSLT_SUCCESS != result)
    {
        handle_error();
    }
    __enable_irq();
    setup_tickless_idle_timer();
    init_retarget_io();
    log_control_init(); // Initialize log level control
    log_set_level(MAIN_LOG_LEVEL); // 日志级别在 main.h 中配置

    /* Step 2: 统一初始化 Flash Manager（在 WiFi 和 RTC 恢复前）
     * 避免 WiFi 和健康数据模块重复初始化 Flash
     */
    uint32_t flash_mgr_init_start = get_timestamp_ms();
    printf("[MAIN] Initializing flash manager... start_tick=%lu\r\n", flash_mgr_init_start);
    result = flash_manager_init();
    if (CY_RSLT_SUCCESS != result)
    {
        LOG_WARNING("[MAIN] Flash manager init failed: 0x%08lX\r\n", result);
    }
    else
    {
        uint32_t flash_mgr_init_end = get_timestamp_ms();
        printf("[MAIN] Flash manager initialized, cost=%lu ms\r\n", flash_mgr_init_end - flash_mgr_init_start);
    }

    /* 在 clock 初始化前恢复 RTC，避免被重置为默认值 */
    uint32_t rtc_restore_start = get_timestamp_ms();
    printf("[MAIN] Restoring RTC from Flash... start_tick=%lu\r\n", rtc_restore_start);
    rtc_backup_load_from_flash();
    uint32_t rtc_restore_end = get_timestamp_ms();
    printf("[MAIN] RTC restore done, cost=%lu ms\r\n", rtc_restore_end - rtc_restore_start);

    /* RTC initialization - handled by clock module */
    clock_cm55_init();

    /* Setup CLIB support library (depends on RTC ready) */
    setup_clib_support();

    boot_reason_init();
    
    /* Step 2.5: 初始化用户数据存储（验证 Flash 分区）
     * 必须在 WiFi 和健康数据操作前完成
     */
#if ENABLE_USER_DATA_STORAGE
    uint32_t uds_init_start = get_timestamp_ms();
    printf("[MAIN] Initializing user data storage... start_tick=%lu\r\n", uds_init_start);
    result = user_data_init();
    if (CY_RSLT_SUCCESS != result)
    {
        LOG_WARNING("[MAIN] User data storage init failed: 0x%08lX\r\n", (unsigned long)result);
    }
    else
    {
        uint32_t uds_init_end = get_timestamp_ms();
        printf("[MAIN] User data storage initialized, cost=%lu ms\r\n", uds_init_end - uds_init_start);
    }
#endif /* ENABLE_USER_DATA_STORAGE */

    /* Step 3: 初始化 SRAM 管理器 */
#if ENABLE_SRAM_DATA_STORAGE
    LOG_INFO("[MAIN] Initializing SRAM manager...\r\n");
    result = sram_manager_init();
    if (CY_RSLT_SUCCESS != result)
    {
        LOG_WARNING("[MAIN] SRAM manager init failed: 0x%08lX\r\n", (unsigned long)result);
    }
    else
    {
        LOG_INFO("[MAIN] SRAM manager initialized\r\n");
    }
#endif /* ENABLE_SRAM_DATA_STORAGE */

    /* Step 3.5: 从 Flash 加载健康历史数据到 SRAM */
#if ENABLE_USER_DATA_STORAGE && ENABLE_SRAM_DATA_STORAGE
    uint32_t hd_load_start = get_timestamp_ms();
    printf("[MAIN] Loading health history data from Flash to SRAM... start_tick=%lu\r\n", hd_load_start);
    result = health_data_load_from_flash_to_sram();
    if (CY_RSLT_SUCCESS != result)
    {
        LOG_WARNING("[MAIN] Health data load failed: 0x%08lX\r\n", (unsigned long)result);
    }
    else
    {
        uint32_t hd_load_end = get_timestamp_ms();
        printf("[MAIN] Health data loaded successfully, cost=%lu ms\r\n", hd_load_end - hd_load_start);
    }
#else
    LOG_INFO("[MAIN] Health data loading skipped\r\n");
#endif
    
    /* 创建 Wi-Fi 初始化任务：cy_wcm_init 必须在 RTOS 任务中运行 */
#if ENABLE_WIFI
    xTaskCreate(wifi_bootstrap_task, "wifi_bootstrap", configMINIMAL_STACK_SIZE * 6, NULL, tskIDLE_PRIORITY + 3, NULL);
#endif

#if ENABLE_BLUETOOTH
    /* 创建蓝牙初始化任务：wiced_bt_stack_init 必须在 RTOS 任务中运行 */
    xTaskCreate(bluetooth_bootstrap_task, "bt_bootstrap", configMINIMAL_STACK_SIZE * 8, NULL, tskIDLE_PRIORITY + 3, NULL);
#endif
    /* Initialize RRAM shared storage for CM33-CM55 communication */
#if ENABLE_RRAM_SHARED_STORAGE_cm55
    result = rram_shared_cm55_init();
    if (CY_RSLT_SUCCESS != result)
    {
        LOG_ERROR("[CM55] ERROR: RRAM init failed: 0x%08lX\r\n", result);
        handle_error();
    }
    LOG_INFO("[CM55] RRAM shared storage initialized successfully\r\n");
#endif

    /* ========== 2. Detect boot reason and handle Hibernate wakeup ========== */
    


    print_healthwatch_info();
    //print_version_log(0);// Print Version History
    //printf("\r\n");
    LOG_INFO("\r\n========================================\r\n");
    LOG_INFO("\r\nCM55 Smartwatch Application Starting\r\n");
    LOG_INFO("\r\n========================================\r\n");
    //cy_log_init(CY_LOG_MAX,NULL, NULL);
    /* default for all logging to WARNING */
    //cy_log_init(CY_LOG_WARNING, NULL, NULL);

    /* default for OTA logging to NOTICE */
    //cy_ota_set_log_level(CY_LOG_NOTICE);


#if ENABLE_BUTTON_HIBERNATE_TEST
    configure_gpio_btn();
#endif
    /* ========== 2. Button driver initialization ========== */
    result = init_button_driver();
    if (CY_RSLT_SUCCESS != result)
    {
        handle_error();
    }

    /* ========== 3. I2C peripheral initialization ========== */
    /* Initialize TP I2C controller (touch screen, battery gauge, charger, etc.) and PPG I2C controller (heart rate sensor) */
    result = init_i2c_controller();
    if (CY_RSLT_SUCCESS != result)
    {
        handle_error();
    }

    /* ========== 4. BQ27426 battery management initialization ========== */
    result = init_bq27426_battery();
    /* BQ27426 failure does not prevent system startup */



    /* ========== 5.1 BQ25188 charger management initialization ========== */
#if ENABLE_BQ25188_CHARGER
    result = init_bq25188_charger();
    /* BQ25188 failure does not prevent system startup */
#endif

    /* ========== 6. AT command system initialization ========== */
#if ENABLE_AT_COMMAND_SYSTEM
    result = init_at_command_system();
    /* AT system failure does not prevent system startup */
#endif

    /* ========== 7. Create debug tasks ========== */
    create_debug_tasks();

    /* ========== 7.5 Create memory monitor task ========== */
#if ENABLE_MEM_MONITOR_CM55
    /* 内存监控任务 - 定期打印堆和任务栈使用情况 */
    xTaskCreate(mem_monitor_task, 
                "MemMonitor", 
                1024, 
                NULL, 
                tskIDLE_PRIORITY + 1, 
                NULL);
#endif /* ENABLE_MEM_MONITOR_CM55 */

    /* ========== 8. PPG sensor initialization ========== */
#if ENABLE_PPG_SENSOR
        /* Use original scheme */
        result = ppg_init();
        if (CY_RSLT_SUCCESS != result)
        {
            LOG_ERROR("[MAIN-ERROR] PPG sensor initialization failed: 0x%08lX\r\n", result);
            /* PPG initialization failure does not prevent system startup */
        }
        else
        {
            LOG_INFO("[MAIN] PPG sensor initialized successfully\r\n");
            LOG_DEBUG("[MAIN-DEBUG] About to call ppg_start_task\r\n");

            // Start PPG data acquisition task - commented out auto-start, now controlled by button
            #if 0  // Disable auto-start, changed to button control
            result = ppg_start_task();
            if (CY_RSLT_SUCCESS != result)
            {
                LOG_ERROR("[MAIN-ERROR] PPG task start failed: 0x%08lX\r\n", result);
            }
            else
            {
                LOG_INFO("[MAIN] PPG task started successfully\r\n");
                LOG_DEBUG("[MAIN-DEBUG] PPG task started call completed successfully\r\n");
            }
            #endif
        }
#endif

    /* ========== 9. Create I2C scan task ========== */

    /* ========== 10. Create I2C Finder task ========== */
    Create_I2C_Finder_Task();

    /* ========== 12. LSM6DS3TR six-axis sensor initialization ========== */
#if ENABLE_LSM6DS3TR_SENSOR_CM55
    result = init_lsm6ds3tr_sensor();
    if (CY_RSLT_SUCCESS != result)
    {
        LOG_WARNING("[MAIN] WARNING: LSM6DS3TR sensor initialization failed: 0x%08lX\r\n", result);
        /* LSM6DS3TR initialization failure does not prevent system startup */
    }
    else
    {
        LOG_INFO("[MAIN] LSM6DS3TR six-axis sensor initialized successfully\r\n");
    }
#endif
    
	/* Check boot reason and respond, by breeze*/
	if (g_boot_from_hibernate_plus)
	{
		g_boot_from_hibernate_plus = false;  //breeze
	
		bq25188_enable_charge(true);  
		Cy_SysLib_DelayUs(1000000U);
		//vTaskDelay(pdMS_TO_TICKS(1000));  /* 1 second delay */
		//if ((bq25188_is_charging() == false) && (long_press_sw1 == false))
		bq25188_update_status();
		bq25188_charge_status_t chg_status = bq25188_get_charge_status();
		printf("--------------bq25188_charge_status: %d\n", chg_status);
		printf("long_press_sw1: %d\n", long_press_sw1);
		
		
		bq25188_update_status();

		printf("----------------bq25188_charge_status: %d\n", chg_status);
		bool chg_sta = bq25188_is_charging();
		printf("bq25188_is_charging: %d\n", chg_sta);

		
		//if ((chg_status != BQ25188_STATUS_CHARGING) && (long_press_sw1 == false))
		if ((chg_sta == false) && (long_press_sw1 == false))
		{
			printf("***************************breeze: FAKE wakeup, go back to hibernate\n");
		//#if ENABLE_HIBERNATE_SHUTDOWN
			//power_enter_hibernate_mode();
		//#else
			//power_enter_hibernate_mode();
			//Cy_SysPm_SetHibernateWakeupSource(CY_SYSPM_HIBERNATE_PIN1_LOW);
			//Cy_SysPm_SystemEnterHibernate();
		//#endif
		    /* 解锁 WDT 寄存器 */
		    Cy_WDT_Unlock();
		    /* 禁用 WDT */
		    Cy_WDT_Disable();
		    /* 锁定 WDT 配置 */
		    Cy_WDT_Lock();
		    
			 /* 等待 UART 发送完成并进入休眠 */
		    while (!Cy_SCB_UART_IsTxComplete(CYBSP_DEBUG_UART_HW));
		    Cy_SCB_UART_DeInit(CYBSP_DEBUG_UART_HW);
		    hibernate_preparation();
		    Cy_SysPm_SetHibernateWakeupSource(CY_SYSPM_HIBERNATE_PIN1_LOW);
		    Cy_SysPm_SystemEnterHibernate();
    
		    /* 不应该执行到这里 */
		    for (;;)
		    {
		        __WFI();
		    }
		}
		
	}
	else
	{
		printf("***************************breeze: NOT boot from hibernate\n");
	}    
	
#if ENABLE_MOTOR_VIBRATOR
    /* Initialize motor vibrator and startup vibration */
    result = init_motor_vibrator();
    if (CY_RSLT_SUCCESS != result)
    {
        LOG_ERROR("[MAIN] Motor init fail:%d\r\n", result);
        /* 非致命错误，继续启动 */
    }
#endif

#if ENABLE_SMARTWATCH_APP
    /* Health history 数据已在早期初始化时从 Flash 加载到 SRAM */

    /* ========== 13. Smartwatch application initialization ========== */
    LOG_INFO("\r\n[MAIN] Initializing smartwatch application...\r\n");
    result = smartwatch_app_init();
    if (CY_RSLT_SUCCESS != result)
    {
        process_error(result, "Smartwatch app initialization failed. STOP.");
    }
#endif
    /* ========== 14. SRAM 测试任务创建 ========== */
// #if ENABLE_SRAM_DATA_STORAGE
//     /* SRAM 管理器已在 Step 3 初始化，这里只创建测试任务 */
//     create_sram_test_task();
// #endif

    /* ========== 15. IPC 任务初始化 ========== */
#if ENABLE_IPC_HANDSHAKE_cm55
    uint32_t ipc_hs_start = get_timestamp_ms();
    printf("\r\n[MAIN] Initializing IPC handshake with CM33... start_tick=%lu\r\n", ipc_hs_start);

    result = ipc_handshake_cm55_init();
    if (result != CY_RSLT_SUCCESS) {
        LOG_ERROR("[MAIN] ERROR: IPC init failed: 0x%08lX\r\n", (unsigned long)result);
        /* Continue anyway - IPC is not critical for boot */
    }

    /* Delay a bit to ensure CM33 is ready */
    Cy_SysLib_Delay(300);

    uint32_t ipc_hs_end = get_timestamp_ms();
    printf("[MAIN] IPC handshake init cost=%lu ms\r\n", ipc_hs_end - ipc_hs_start);

    /* Send handshake request to CM33 */
    result = ipc_handshake_cm55_send_request();
    if (result != CY_RSLT_SUCCESS) {
        LOG_ERROR("[MAIN] ERROR: IPC handshake request failed: 0x%08lX\r\n", (unsigned long)result);
        /* Continue anyway */
    }


#endif /* ENABLE_IPC_HANDSHAKE_cm55 */

/* ========== 15.6 核心数据交换模块初始化 ========== */
/* 新版简化版，基于 ipc_task 心跳测试 */
#if ENABLE_CORE_DATA_EXCHANGE_cm55
    uint32_t cde_start = get_timestamp_ms();
    printf("\r\n[MAIN] Initializing core data exchange (CM55)... start_tick=%lu\r\n", cde_start);

    result = core_data_exchange_cm55_init();
    if (result != CY_RSLT_SUCCESS) {
        LOG_ERROR("[MAIN] ERROR: core_data_exchange_cm55_init failed: 0x%08lX\r\n",
            (unsigned long)result);
    /* 非致命错误，继续运行 */
    } else {
        uint32_t cde_end = get_timestamp_ms();
        printf("[MAIN] Core data exchange (CM55) initialized, cost=%lu ms\r\n", cde_end - cde_start);
        /* 注意：初始功耗状态将在 core_data_exchange 任务中发送（调度器启动后）*/
    }
#else
    LOG_INFO("\r\n[MAIN] Core data exchange (CM55) disabled\r\n");
#endif /* ENABLE_CORE_DATA_EXCHANGE_cm55 */


	/* Wi-Fi flash task */
    // 创建 Flash 写入任务
    xTaskCreate(
        vFlashWriteTask,                  // 任务函数
        "FlashWriteTask",                 // 任务名
        FLASH_WRITE_TASK_STACK_SIZE,      // 堆栈大小
        NULL,                             // 参数（无）
        FLASH_WRITE_TASK_PRIORITY,        // 优先级
        NULL                              // 任务句柄（可选）
    );




    /* ========== 16. Start FreeRTOS scheduler ========== */
    uint32_t scheduler_start_tick = get_timestamp_ms();
    printf("[MAIN] Starting FreeRTOS scheduler... start_tick=%lu, elapsed_since_boot=%lu ms\r\n", scheduler_start_tick, scheduler_start_tick);
    //printf("========================================\r\n\r\n");
    vTaskStartScheduler();

    /* Should not reach here */
    for (;;)
    {
        __WFI();
    }
}

#if ENABLE_BUTTON_DRIVER

/*******************************************************************************
 * @fn          void button_event_handler(uint8_t btn_id, btn_event_t event)
 *******************************************************************************
 * @brief       按键事件回调函数
 * @details     处理来自button模块的按键事件，并根据按键ID和事件类型调用
 *              相应的处理函数。SW1事件用于PPG模式切换，SW2事件交由power模块处理。
 * @param[in]   btn_id  按键ID (BTN_SW1 或 BTN_SW2)
 * @param[in]   event   事件类型 (BTN_EVENT_SHORT_PRESS, BTN_EVENT_LONG_PRESS)
 * @return      无
 * @note        此函数由button模块在检测到按键事件时调用
 * @see         button_register_callback(), power_handle_button_event(), switch_ppg_mode()
 * @since       v1.0.0
 * @author      Assistant
 * @date        2025-10-10
 * @copyright   SPDX-License-Identifier: Apache-2.0
 *******************************************************************************/
 extern volatile bool sw2_long_press_confirmed;
static void button_event_handler(uint8_t btn_id, btn_event_t event)
{
    if (btn_id == BTN_SW1) {
        // SW1 event used for PPG mode switching
        if (event == BTN_EVENT_SHORT_PRESS) {// Short press
            // Check current state, if in low power, deep sleep or hibernate state, switch to high performance mode first
            if (active_state == LOW_POWER_STATE || active_state == DEEP_SLEEP_STATE || active_state == ULTRA_LOW_POWER_STATE) {
                BaseType_t xHigherPriorityTaskWoken = pdFALSE;

                LOG_INFO("[BUTTON] SW1: Wake from low power state (%d) to HIGH_PERFORMANCE_STATE\r\n", active_state);
                active_state = HIGH_PERFORMANCE_STATE;  // Set to high performance mode

                // Notify state manager task to perform mode switching
                if (rtos_app_state_manager_task_handle != NULL) {
                    xTaskNotifyFromISR(rtos_app_state_manager_task_handle, RESET_VALUE,
                            eNoAction, &xHigherPriorityTaskWoken);
                }

                // Ensure some delay after wake-up to let state switching complete
                vTaskDelay(pdMS_TO_TICKS(50));  // Short delay, wait for state transition
            }
#if defined(POWER_MODE_HP_SCREEN_OFF)
            /* HP_SCREEN_OFF 模式：检查是否仅屏幕关闭，如果是则先亮屏 */
            else if (active_state == HIGH_PERFORMANCE_STATE) {
                extern volatile bool screen_off_only;
                if (screen_off_only) {
                    /* 屏幕已关闭，按键唤醒亮屏 */
                    LOG_INFO("[BTN_WAKEUP] SW1: Screen OFF -> ON\r\n");
                    screen_off_only = false;
                    
                    /* 重置30秒定时器 */
                    extern TimerHandle_t input_inactivity_timer;
                    if (input_inactivity_timer != NULL) {
                        xTimerReset(input_inactivity_timer, RESET_VALUE);
                    }
                    
                    /* 通知状态管理任务亮屏 */
                    if (rtos_app_state_manager_task_handle != NULL) {
                        xTaskNotify(rtos_app_state_manager_task_handle, RESET_VALUE, eNoAction);
                    }
                    
                    // 亮屏后不执行后续PPG停止操作，仅亮屏
                    return;
                }
            }
#endif /* POWER_MODE_HP_SCREEN_OFF */

            // In HIGH_PERFORMANCE_STATE, if PPG is running (heart rate or SpO2 mode), pressing button 1 will stop PPG
            if (active_state == HIGH_PERFORMANCE_STATE) {
                set_ppg_mode_by_health_monitor_with_param(0);
                //printf("[BUTTON] SW1: PPG task stopped in HIGH_PERFORMANCE_STATE\r\n");
            }

            //printf("[BUTTON] SW1 SHORT press - PPG Mode Switch\r\n");
            //switch_ppg_mode();
            HandlePhyButtonPress(EXTERNAL_PHY_BUTTON_1);
        }
        else if (event == BTN_EVENT_LONG_PRESS) {// Long press
            //printf("[BUTTON] SW1 LONG press - PPG Mode Switch\r\n");
            //switch_ppg_mode();  // Long press also switches mode
        }
    }
    else if (btn_id == BTN_SW2) {
        #if 0
        // SW2 event handled by power module (hibernate/wake)
        power_handle_button_event(btn_id, event);
        #else
        // SW2 event used for PPG mode switching (alternative)
        if (event == BTN_EVENT_SHORT_PRESS) {
            // Check current state, if in low power, deep sleep or hibernate state, switch to high performance mode first
            if (active_state == LOW_POWER_STATE || active_state == DEEP_SLEEP_STATE || active_state == ULTRA_LOW_POWER_STATE) {
                BaseType_t xHigherPriorityTaskWoken = pdFALSE;

                LOG_INFO("[BUTTON] SW2: Wake from low power state (%d) to HIGH_PERFORMANCE_STATE\r\n", active_state);
                active_state = HIGH_PERFORMANCE_STATE;  // Set to high performance mode

                // Notify state manager task to perform mode switching
                if (rtos_app_state_manager_task_handle != NULL) {
                    xTaskNotifyFromISR(rtos_app_state_manager_task_handle, RESET_VALUE,
                            eNoAction, &xHigherPriorityTaskWoken);
                }

                // Ensure some delay after wake-up to let state switching complete
                vTaskDelay(pdMS_TO_TICKS(50));  // Short delay, wait for state transition
            }
#if defined(POWER_MODE_HP_SCREEN_OFF)
            /* HP_SCREEN_OFF 模式：检查是否仅屏幕关闭，如果是则先亮屏 */
            else if (active_state == HIGH_PERFORMANCE_STATE) {
                extern volatile bool screen_off_only;
                if (screen_off_only) {
                    /* 屏幕已关闭，按键唤醒亮屏 */
                    LOG_INFO("[BTN_WAKEUP] SW2: Screen OFF -> ON\r\n");
                    screen_off_only = false;
                    
                    /* 重置30秒定时器 */
                    extern TimerHandle_t input_inactivity_timer;
                    if (input_inactivity_timer != NULL) {
                        xTimerReset(input_inactivity_timer, RESET_VALUE);
                    }
                    
                    /* 通知状态管理任务亮屏 */
                    if (rtos_app_state_manager_task_handle != NULL) {
                        xTaskNotify(rtos_app_state_manager_task_handle, RESET_VALUE, eNoAction);
                    }
                    
                    // 亮屏后不执行后续PPG停止操作，仅亮屏
                    return;
                }
            }
#endif /* POWER_MODE_HP_SCREEN_OFF */

            // In HIGH_PERFORMANCE_STATE, if PPG is running (heart rate or SpO2 mode), pressing button 2 will stop PPG
            if (active_state == HIGH_PERFORMANCE_STATE) {
                set_ppg_mode_by_health_monitor_with_param(0);
                //printf("[BUTTON] SW2: PPG task stopped in HIGH_PERFORMANCE_STATE\r\n");
            }

            //printf("[BUTTON] SW2 SHORT press - PPG Mode Switch\r\n");
            //switch_ppg_mode();
            HandlePhyButtonPress(EXTERNAL_PHY_BUTTON_2);
        }
        else if (event == BTN_EVENT_LONG_PRESS) {
            LOG_INFO("                                  [BUTTON] SW2 LONG press released\r\n");
            //switch_ppg_mode();  // Long press also switches mode
            HandleSosPhyButtonRelease();
        }
        #endif

    }
    if (sw2_long_press_confirmed )
    {
        LOG_INFO("                         ~~~~~[BUTTON] SW2 LONG press Confirmed\r\n");
        sw2_long_press_confirmed = false;
        HandleSosPhyButtonPress();
    }
}

#endif

#if ENABLE_PPG_SENSOR
#if 1// May not be needed, test by disabling
/* PPG I2C interrupt callback function */
void ppg_i2c_interrupt_callback(void)
{
    Cy_SCB_I2C_Interrupt(PPG_I2C_CONTROLLER_HW, &ppg_i2c_context);
}
#endif
#endif

#if ENABLE_LSM6DS3TR_SENSOR_CM55
/*******************************************************************************
 * @fn          cy_rslt_t init_lsm6ds3tr_sensor(void)
 *******************************************************************************
 * @brief       初始化LSM6DS3TR六轴传感器
 * @details     完成以下初始化步骤：
 *              1. 初始化mmc5603nj磁力传感器（与LSM6DS3TR共享I2C总线）
 *              2. 调用lsm6ds3tr_c_hia_init()初始化LSM6DS3TR传感器
 *              3. 验证初始化结果
 *              4. 创建LSM6DS3TR数据读取任务
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - 其他值 : 失败错误码
 * @note        仅在 ENABLE_LSM6DS3TR_SENSOR_CM55=1 时执行
 * @see         lsm6ds3tr_c_hia_init(), lsm6ds3tr_task()
 * @since       v1.1.1
 * @author      liangxiaohu
 * @date        2025-11-10
 *******************************************************************************/
static cy_rslt_t init_lsm6ds3tr_sensor(void)
{
    BaseType_t task_result;

    //printf("[MAIN] Initializing LSM6DS3TR-C six-axis sensor and MMC5603NJ magnetometer...\r\n");

// #if ENABLE_MMC5603NJ_SENSOR
//     /* Initialize mmc5603nj magnetometer (uses same I2C context) */
//     if (!mmc5603nj_init(&disp_sensor_i2c_context)) {
//         printf("[MAIN] WARNING: MMC5603NJ magnetometer initialization failed\r\n");
//         /* MMC5603NJ initialization failure does not prevent LSM6DS3TR initialization */
//     } else {
//         printf("[MAIN] MMC5603NJ magnetometer initialized successfully\r\n");
//     }
// #endif

    /* Initialize LSM6DS3TR sensor */
    lsm6ds3tr_c_hia_init();

    /* Create LSM6DS3TR data reading task */
    task_result = xTaskCreate(
        lsm6ds3tr_task,
        "LSM6DS3TR",
        LSM6DS3TR_TASK_STACK_SIZE,
        NULL,
        LSM6DS3TR_TASK_PRIORITY,
        &lsm6ds3tr_task_handle
    );

    if (pdPASS != task_result)
    {
        LOG_ERROR("[MAIN] ERROR: Failed to create LSM6DS3TR task\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

        LOG_INFO("[MAIN] LSM6DS3TR six-axis sensor initialized successfully\r\n");
    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          void lsm6ds3tr_task(void *pvParameters)
 *******************************************************************************
 * @brief       LSM6DS3TR数据读取任务
 * @details     FreeRTOS任务函数，定期读取LSM6DS3TR传感器和MMC5603NJ磁力计数据并输出
 *              通过串口打印加速度计、陀螺仪、温度、磁力计和步数数据
 * @param[in]   pvParameters  FreeRTOS任务参数 (未使用)
 * @return      无 (任务永不退出)
 * @note        任务周期性读取传感器数据，频率由读取函数决定
 * @see         lsm6ds3tr_c_hia_read_raw(), lsm6ds3tr_c_hia_data_ready(), lsm6ds3tr_step_counter_enable()
 * @since       v1.1.1
 * @author      liangxiaohu
 * @date        2025-11-10
 *******************************************************************************/
static void lsm6ds3tr_task(void *pvParameters)
{
    (void)pvParameters;
    static bool step_counter_initialized = false;

    //printf("[LSM] Task started - Reading sensor data every 200ms\r\n");

    #if ENABLE_LSM6DS3TR_READ_DATA
    int16_t acc[3] = {0};   /* Accelerometer data [x, y, z] */
    //int16_t gyro[3] = {0};  /* Gyroscope data [x, y, z] */
    //int16_t temp = 0;       /* Temperature data */
    uint16_t steps = 0;     /* Step count */
    #endif

    /* Task main loop */
    for (;;)
    {
    #if ENABLE_LSM6DS3TR_READ_DATA
        #if ENABLE_LSM6DS3TR_READ_STEP// Step counting temporarily disabled
        /* Initialize step counter (only on first run) */
        if (!step_counter_initialized) {
            LOG_INFO("[LSM] Initializing step counter functionality...\r\n");

            /* Configure step counter parameters */
            int32_t step_ret = lsm6ds3tr_configure_step_counter(
                0x1E,  // threshold (ths_min): 峰值检测阈值 = 30，写入 CONFIG_PEDO_THS_MIN
                0x1E,  // min_threshold: 无独立寄存器，与 threshold 同值作为辅助校验
                0x06,  // min_step (deb_step): 恢复 ST 出厂默认值 6
                0x0D   // latency (deb_time): 恢复 ST 出厂默认值 13 (1040ms)
            );

            if (step_ret == 0) {
                /* Enable step counter */
                step_ret = lsm6ds3tr_step_counter_enable();
                if (step_ret == 0) {
                    LOG_INFO("[LSM] Step counter enabled successfully\r\n");
                    step_counter_initialized = true;
                } else {
                    LOG_ERROR("[LSM] ERROR: Failed to enable step counter (error: %ld)\r\n", step_ret);
                }
            } else {
                LOG_ERROR("[LSM] ERROR: Failed to configure step counter (error: %ld)\r\n", step_ret);
            }
        }
        //#if 1// Step counting temporarily disabled
        /* Read and output step count */
        int32_t step_ret = lsm6ds3tr_read_step_counter(&steps);
        if (step_ret == 0) {
            LOG_INFO("[LSM] Step Count: %u\r\n", steps);
        } else {
            LOG_ERROR("[LSM] ERROR: Failed to read step counter (error: %ld)\r\n", step_ret);
        }
        //ndif
        #endif

        /* Check if PPG task requested ACC data (Producer-Consumer mode) */
        uint32_t requested_samples = 0;
        if (lsm6ds3tr_acc_request_pending(&requested_samples)) {
            /* PPG task needs data - collect specified samples as fast as possible */
            LOG_INFO("[LSM] Collecting %lu samples for PPG...\r\n", requested_samples);
            
            int16_t *acc_buffer = lsm6ds3tr_get_acc_buffer();
            uint32_t samples_collected = 0;
            uint32_t timeout_ms = requested_samples * 40; /* ~38ms per sample at 26Hz with margin */
            TickType_t start_tick = xTaskGetTickCount();
            
            while (samples_collected < requested_samples) {
                /* Wait for data ready interrupt */
                if (lsm6ds3tr_c_hia_wait_data_ready(30)) {  /* Wait up to 30ms per sample */
                    uint8_t result = lsm6ds3tr_c_hia_read_raw(acc);
                    if (result & 1) {  /* Accelerometer data ready */
                        acc_buffer[samples_collected*3 + 0] = acc[0];  // X
                        acc_buffer[samples_collected*3 + 1] = acc[1];  // Y
                        acc_buffer[samples_collected*3 + 2] = acc[2];  // Z
                        samples_collected++;
                    }
                }
                
                /* Check timeout */
                if ((xTaskGetTickCount() - start_tick) >= pdMS_TO_TICKS(timeout_ms)) {
                    LOG_WARNING("[LSM] ACC collection timeout, got %lu/%lu samples\r\n", 
                           samples_collected, requested_samples);
                    break;
                }
                
                /* Yield to prevent blocking */
                taskYIELD();
            }
            
            /* Notify PPG task that data is ready */
            lsm6ds3tr_acc_data_ready(samples_collected);
            LOG_INFO("[LSM] Sent %lu samples to PPG\r\n", samples_collected);
        }
        else {
            /* Normal mode: Event-driven data reading */
            if (lsm6ds3tr_c_hia_wait_data_ready(100)) {  /* Wait up to 100ms for data */
                /* Interrupt received, read accelerometer data */
                uint8_t result = lsm6ds3tr_c_hia_read_raw(acc);
                if (result & 1) {  /* Accelerometer data ready */
                    LOG_INFO("Acc: X=%d, Y=%d, Z=%d\r\n", acc[0], acc[1], acc[2]);
                }
            } else {
                /* Timeout - no interrupt received within 100ms */
                //printf("[LSM]WARN:dataTimeout\r\n");
            }
        }

    #endif

// #if ENABLE_MMC5603NJ_SENSOR
//         /* Read MMC5603NJ magnetometer data */
//         mmc5603nj_raw_data_t mag_raw = mmc5603nj_getRawMag();
//         if (mag_raw.x != -9999 && mag_raw.y != -9999 && mag_raw.z != -9999) {
//             printf("[MMC5603NJ] Mag [raw]: X=%ld, Y=%ld, Z=%ld\r\n",
//                    mag_raw.x, mag_raw.y, mag_raw.z);
//         }
// #endif

        /* 
         * In event-driven mode, lsm6ds3tr_c_hia_wait_data_ready() already blocks until interrupt.
         * No additional delay needed - the task naturally waits for the next data ready event.
         * At 26Hz ODR, we expect a new sample every ~38ms.
         */
    }
}
#endif /* ENABLE_LSM6DS3TR_SENSOR_CM55 */

#if ENABLE_MOTOR_VIBRATOR
/*******************************************************************************
 * @fn          cy_rslt_t init_motor_vibrator(void)
 *******************************************************************************
 * @brief       初始化电机震动模块
 * @details     初始化GPIO并启动开机震动（500ms自动停止）
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 成功
 *              - 其他值 : 失败
 * @note        仅在 ENABLE_MOTOR_VIBRATOR=1 时编译
 * @see         motor_vibrator.h
 ******************************************************************************/
static cy_rslt_t init_motor_vibrator(void)
{
    motor_vibrator_result_t result;

    result = motor_vibrator_init();
    if (MOTOR_VIBRATOR_SUCCESS != result)
    {
        LOG_ERROR("[MOTOR] Init fail:%d\r\n", result);
        return CY_RSLT_TYPE_ERROR;
    }

    LOG_INFO("[MOTOR] OK, vibe 500ms\r\n");

    result = motor_vibrator_start_with_auto_stop();
    if (MOTOR_VIBRATOR_SUCCESS != result)
    {
        LOG_ERROR("[MOTOR] Start fail:%d\r\n", result);
        return CY_RSLT_TYPE_ERROR;
    }

    return CY_RSLT_SUCCESS;
}
#endif

/* Display and sensor I2C interrupt callback function */
void disp_sensor_i2c_interrupt_callback(void)
{
    Cy_SCB_I2C_Interrupt(CYBSP_I2C_CONTROLLER_HW, &disp_sensor_i2c_context);
}

/* [] END OF FILE */
