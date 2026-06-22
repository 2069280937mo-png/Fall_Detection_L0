/*******************************************************************************
* File Name        : main.c
*
* Description      : This source file contains the main routine for non-secure
*                    application running on CM33 CPU.
*
* Related Document : See README.md
*
********************************************************************************
* Copyright 2024-2025, Cypress Semiconductor Corporation (an Infineon company) or
* an affiliate of Cypress Semiconductor Corporation.  All rights reserved.
*
* This software, including source code, documentation and related
* materials ("Software") is owned by Cypress Semiconductor Corporation
* or one of its affiliates ("Cypress") and is protected by and subject to
* worldwide patent protection (United States and foreign),
* United States copyright laws and international treaty provisions.
* Therefore, you may use this Software only as provided in the license
* agreement accompanying the software package from which you
* obtained this Software ("EULA").
* If no EULA applies, Cypress hereby grants you a personal, non-exclusive,
* non-transferable license to copy, modify, and compile the Software
* source code solely for use in connection with Cypress's
* integrated circuit products.  Any reproduction, modification, translation,
* compilation, or representation of this Software except as specified
* above is prohibited without the express written permission of Cypress.
*
* Disclaimer: THIS SOFTWARE IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND,
* EXPRESS OR IMPLIED, INCLUDING, BUT NOT LIMITED TO, NONINFRINGEMENT, IMPLIED
* WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE. Cypress
* reserves the right to make changes to the Software without notice. Cypress
* does not assume any liability arising out of the application or use of the
* Software or any product or circuit described in the Software. Cypress does
* not authorize its products for use in any products where a malfunction or
* failure of the Cypress product may reasonably be expected to result in
* significant property damage, injury or death ("High Risk Product"). By
* including Cypress's product in a High Risk Product, the manufacturer
* of such system or application assumes all risk of such use and in doing
* so agrees to indemnify Cypress against all liability.
*******************************************************************************/

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "cybsp.h"
#include "cy_pdl.h"
#include "cy_time.h"
#include "retarget_io_init.h"
#include "cyabs_rtos.h"
#include "cyabs_rtos_impl.h"
#include "main.h"
// #include "wifi.h"
// #include "cy_log.h"
// #include "cy_ota_api.h"
#include <FreeRTOS.h>
#include <task.h>
#include <stdio.h>
// #include "mqtt_task.h"
#include "cycfg_peripherals.h"
// #include "wiced_bt_stack.h"
// #include "wiced_bt_dev.h"
// #include "wiced_bt_ble.h"
// #include "cybsp_bt_config.h"
// #include "cycfg_bt_settings.h"
// #include "mtb_kvstore.h"
// #include "app_bt_event_handler.h"
// #include "app_bt_gatt_handler.h"
// #include "app_bt_utils.h"
// #include "app_bt_bonding.h"
// #include "bt.h"
#include "hia_log.h"
#include "heap_usage_cm33ns.h"

/* Flash manager for external flash operations */
#include "flash_manager.h"

/* Health data flash storage */
#include "health_data_flash_cm33ns.h"

/* Clock/RTC module for time functions */
#include "clock_cm33ns.h"

/* PPG HRD Algorithm Test */
#include "ppg_alg_test_hrd.h"
#include "ppg_config.h"
#if ENABLE_WATCHDOG_cm33ns
#include "watchdog.h"
#include "watchdog_app_cm33ns.h"
#endif
#if ENABLE_IPC_WATCHDOG_cm33ns
#include "ipc_watchdog.h"
#endif
#if ENABLE_I2C_PERIPHERALS_cm33ns
#include "i2c_controller_cm33ns.h"
#endif
#if ENABLE_LSM6DS3TR_SENSOR_cm33ns
#include "lsm6ds3tr_app_cm33ns.h"
#endif
#if ENABLE_LOG_CONTROL_INIT_cm33ns
#include "log_control_cm33ns.h"
#endif
#if ENABLE_I2C_FINDER_TASK_cm33ns
#include "i2c_finder_cm33ns.h"
#include "i2c_finder_app_cm33ns.h"
#endif

/* PPG sensor module header */
#if ENABLE_PPG_SENSOR_cm33ns
#include "ppg_app_cm33ns.h"
#endif

/* SRAM sensor data writer header */
#if ENABLE_PPG_SENSOR_cm33ns || ENABLE_LSM6DS3TR_SENSOR_cm33ns
#include "sensor_data_writer_cm33ns.h"
#endif
#if ENABLE_RRAM_SHARED_STORAGE_cm33ns
/* RRAM shared storage module header - for CM33 and CM55 dual-core communication */
#include "rram_shared.h"
#endif
/* IPC communication module header */
#include "ipc_communication_cm33ns.h"

/* Motor vibrator module header */
#if ENABLE_MOTOR_VIBRATOR_cm33ns
#include "motor_vibrator_app_cm33ns.h"
#endif

/* Core data exchange module header - new simplified version (based on ipc_task heartbeat test) */
#if ENABLE_CORE_DATA_EXCHANGE_cm33ns
#include "core_data_exchange_cm33ns.h"
#endif

/* UART clock sync module header */
#if ENABLE_UART_CLOCK_SYNC_cm33ns
#include "uart_clock_sync_cm33ns.h"
#endif

#if ENABLE_HIBERNATE_SHUTDOWN
#include "hibernate_shutdown_cm33ns.h"
#endif

/* Clock monitor task header */
#if ENABLE_CLOCK_MONITOR_cm33ns
#include "clock_monitor_cm33ns.h"
#endif



//#if ENABLE_IPC_HANDSHAKE_cm33ns
//#endif
/*===========带宽测试==================*/
//void iperf_console_init(void);
//#include "wifi_config.h"
 /*===========带宽测试==================*/

/*******************************************************************************
* Macros
*******************************************************************************/
/* The timeout value in microseconds used to wait for the CM55 core to be
 * booted.
 * Use value 0U for infinite wait till the core is booted successfully.
 */
//#define CM55_BOOT_WAIT_TIME_USEC            (10U)
#define CM55_BOOT_WAIT_TIME_USEC            (1000000U)  /* 1 second wait for CM55 boot */
/* App boot address for CM55 project */
#define CM55_APP_BOOT_ADDR          (CYMEM_CM33_0_m55_nvm_START + \
                                        CYBSP_MCUBOOT_HEADER_SIZE)



// #define ENABLE_BLOCKING_FUNCTION          (0u)

/* Place FreeRTOS heap in Shared SOC Memory (256KB region) to avoid SRAM overflow */
// uint8_t ucHeap[configTOTAL_HEAP_SIZE] __attribute__((section(".cy_shared_socmem")));


/* Enabling or disabling a MCWDT requires a wait time of upto 2 CLK_LF cycles
 * to come into effect. This wait time value will depend on the actual CLK_LF
 * frequency set by the BSP */
#define LPTIMER_0_WAIT_TIME_USEC            (62U)

/* Define the LPTimer interrupt priority number. '1' implies highest priority */
#define APP_LPTIMER_INTERRUPT_PRIORITY      (1U)

/*******************************************************************************
 * Global Variables
 ******************************************************************************/
/* LPTimer HAL object */
static mtb_hal_lptimer_t lptimer_obj;

/* RTC HAL object */
static mtb_hal_rtc_t rtc_obj;
/*******************************************************************************
* Function Name: lptimer_interrupt_handler
********************************************************************************
* Summary:
* Interrupt handler function for LPTimer instance.
*******************************************************************************/
/******************************************************************************
 Macros
*******************************************************************************/
static void lptimer_interrupt_handler(void)
{
    mtb_hal_lptimer_process_interrupt(&lptimer_obj);
}
/*******************************************************************************
* Function Prototypes
*******************************************************************************/
//extern void app_kv_store_init(void);

/* Simple error handler - can be replaced with proper implementation */
// static void handle_app_error_local(void)
// {
//     /* Disable all interrupts */
//     __disable_irq();
//     /* Hang forever */
//     while(1);
// }

static void setup_tickless_idle_timer(void)
{
    /* Interrupt configuration structure for LPTimer */
    cy_stc_sysint_t lptimer_intr_cfg =
    {
        .intrSrc = CYBSP_CM33_LPTIMER_0_IRQ,
        .intrPriority = APP_LPTIMER_INTERRUPT_PRIORITY
    };

    /* Initialize the LPTimer interrupt and specify the interrupt handler. */
    cy_en_sysint_status_t interrupt_init_status =
         Cy_SysInt_Init(&lptimer_intr_cfg,
         lptimer_interrupt_handler);

    /* LPTimer interrupt initialization failed. Stop program execution. */
    if(CY_SYSINT_SUCCESS != interrupt_init_status)
    {
        handle_error();
    }

    /* Enable NVIC interrupt. */
    NVIC_EnableIRQ(lptimer_intr_cfg.intrSrc);

    /* Initialize the MCWDT block */
    cy_en_mcwdt_status_t mcwdt_init_status =
         Cy_MCWDT_Init(CYBSP_CM33_LPTIMER_0_HW,
                       &CYBSP_CM33_LPTIMER_0_config);

    /* MCWDT initialization failed. Stop program execution. */
    if(CY_MCWDT_SUCCESS != mcwdt_init_status)
    {
        handle_error();
    }

    /* Enable MCWDT instance */
    Cy_MCWDT_Enable(CYBSP_CM33_LPTIMER_0_HW,
                    CY_MCWDT_CTR_Msk,
                    LPTIMER_0_WAIT_TIME_USEC);

    /* Setup LPTimer using the HAL object and desired configuration as defined
     * in the device configurator. */
    cy_rslt_t result = mtb_hal_lptimer_setup(&lptimer_obj,
                                             &CYBSP_CM33_LPTIMER_0_hal_config);

    /* LPTimer setup failed. Stop program execution. */
    if(CY_RSLT_SUCCESS != result)
    {
        handle_error();
    }

    /* Pass the LPTimer object to abstraction RTOS library that implements
     * tickless idle mode
     */
    cyabs_rtos_set_lptimer(&lptimer_obj);
}



/* 注意：UART时钟同步相关代码已移至 uart_clock_sync_cm33ns.c */

// static void wifi_bootstrap_task(void* arg)
// {
//     (void)arg;
//     /* 等待系统稳定 */
//     //vTaskDelay(pdMS_TO_TICKS(500));
//     HIA_LOG_INFO("wifi_bootstrap_task start\n");
//     wifi_init();
//     vTaskDelete(NULL);
//     HIA_LOG_INFO("wifi_bootstrap_task end\n");
// }

// static void bluetooth_bootstrap_task(void* arg)
// {
//     (void)arg;
//     /* 等待系统稳定 */
//     // vTaskDelay(pdMS_TO_TICKS(2000));
//     bt_init();
//     vTaskDelete(NULL);
// }

/**
 * @brief Memory monitor task - periodically print heap and task stack usage
 */
static void mem_monitor_task(void *pvParameters)
{
    (void)pvParameters;
    /* Wait for system to fully start */
    vTaskDelay(pdMS_TO_TICKS(10000)); 
    for (;;)
    {
        print_heap_usage("Periodic System Health Check");
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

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
    cy_rslt_t result = CY_RSLT_SUCCESS;

    result = cybsp_init();

    /* Board initialization failed. Stop program execution */
    if (CY_RSLT_SUCCESS != result)
    {
        /* Disable all interrupts. */
        __disable_irq();
        

        CY_ASSERT(0);

        /* Infinite loop */
        while(true);
    }

    /* Initialize retarget-io for UART output */
    init_retarget_io();
    setup_tickless_idle_timer();
    /* Initialize cm33ns log control system */
#if ENABLE_LOG_CONTROL_INIT_cm33ns
    log_control_init_cm33ns();
    log_set_level_cm33ns(MAIN_LOG_LEVEL_CM33NS); // 日志级别在 main.h 中配置
#endif

    /* 初始化健康数据模块（仅初始化变量，不操作Flash）
     * Flash 读取/保存已移至 CM55 处理
     * CM33-NS 只负责运行时累积数据并写入 SRAM
     */
    LOG_INFO_CM33NS("Initializing health data module...\r\n");
    result = health_data_flash_init();
    if (CY_RSLT_SUCCESS != result)
    {
        LOG_WARNING_CM33NS("Health data init failed: 0x%08lX\r\n", result);
    }
    else
    {
        LOG_INFO_CM33NS("Health data module initialized\r\n");
    }

#if ENABLE_MOTOR_VIBRATOR_cm33ns
    /* Initialize motor vibrator module */
    result = motor_vibrator_app_init();
    if (CY_RSLT_SUCCESS != result)
    {
        LOG_WARNING_CM33NS("Motor init fail:%d\r\n", result);
        /* Non-fatal error, continue boot */
    }
#endif /* ENABLE_MOTOR_VIBRATOR_cm33ns */

    /* Initialize RRAM shared storage for CM33-CM55 communication */
#if ENABLE_RRAM_SHARED_STORAGE_cm33ns
    result = rram_shared_cm33_init();
    if (CY_RSLT_SUCCESS != result)
    {
        LOG_ERROR_CM33NS("RRAM shared storage init failed: 0x%08lX\r\n", result);
        CY_ASSERT(0);
    }
        LOG_INFO_CM33NS("RRAM shared storage initialized successfully\r\n");
#endif

    /* ========== 15. IPC task initialization ========== */
#if ENABLE_IPC_HANDSHAKE_cm33ns
    LOG_INFO_CM33NS("Initializing IPC handshake with CM55...\r\n");
    result = ipc_handshake_cm33ns_init();
    if (result != CY_RSLT_SUCCESS)
    {
        LOG_ERROR_CM33NS("IPC init failed: 0x%08lX\r\n", result);
        /* Continue anyway - IPC is not critical for boot */
    }
    LOG_INFO_CM33NS("Waiting for CM55 handshake (interrupt mode)...\r\n");
#endif
/* ========== Core data exchange module initialization ========== */
/* New simplified version, based on ipc_task heartbeat test */
#if ENABLE_CORE_DATA_EXCHANGE_cm33ns
    LOG_INFO_CM33NS("Initializing core data exchange...\r\n");

    result = core_data_exchange_cm33ns_init();
if (result != CY_RSLT_SUCCESS) {
    LOG_ERROR_CM33NS("core_data_exchange_cm33ns_init failed: 0x%08lX\r\n", result);
    /* 非致命错误，继续运行 */
} else {
    LOG_INFO_CM33NS("Core data exchange initialized\r\n");

#if ENABLE_IPC_WATCHDOG_cm33ns
    /* 检测是否为 Hibernate 唤醒，如果是则暂停看门狗一段时间 */
    if (Cy_SysLib_GetResetReason() & CY_SYSLIB_RESET_HIB_WAKEUP) {
        LOG_INFO_CM33NS("Hibernate wakeup detected, pause IPC watchdog for 3s\r\n");
        ipc_wdog_pause();
        /* 创建一次性延时任务，3秒后恢复看门狗 */
        TimerHandle_t hib_timer = xTimerCreate(
            "HIB_WDOG", 
            pdMS_TO_TICKS(3000), 
            pdFALSE,  /* 单次触发 */
            NULL,
            (TimerCallbackFunction_t)ipc_wdog_resume
        );
        if (hib_timer != NULL) {
            xTimerStart(hib_timer, 0);
        }
    }
#endif

#if ENABLE_UART_CLOCK_SYNC_cm33ns
    /* Initialize UART clock sync module - fix CM33 UART garbled output issue */
    result = uart_clock_sync_cm33ns_init();
    if (result != CY_RSLT_SUCCESS) {
        LOG_ERROR_CM33NS("Failed to init UART clock sync\r\n");
    } else {
        LOG_INFO_CM33NS("UART clock sync initialized\r\n");
    }
#endif /* ENABLE_UART_CLOCK_SYNC_cm33ns */

#if ENABLE_HIBERNATE_SHUTDOWN
    result = hibernate_shutdown_cm33ns_init();
    if (result != CY_RSLT_SUCCESS) {
        LOG_ERROR_CM33NS("Failed to init hibernate shutdown\r\n");
    } else {
        LOG_INFO_CM33NS("Hibernate shutdown initialized\r\n");
    }
#endif /* ENABLE_HIBERNATE_SHUTDOWN */
    
    /* No longer actively request, CM55 will actively send current power state after startup */
}
#else
    LOG_INFO_CM33NS("Core data exchange disabled\r\n");
#endif /* ENABLE_CORE_DATA_EXCHANGE_cm33ns */

#if ENABLE_WATCHDOG_cm33ns
    /* Check the reason for device restart using watchdog module */
    if(wdt_is_reset_reason())
    {
        LOG_WARNING_CM33NS("System restarted due to Watchdog Timer reset\r\n");
        /* It's WDT reset event - blink LED twice */
    }
    else
    {
        LOG_INFO_CM33NS("System started normally (Reset reason: 0x%08X)\r\n", (unsigned int)Cy_SysLib_GetResetReason());
    }
    /* Clear reset cause register */
    //wdt_clear_reset_reason(); // Try not clearing first, clean up later if needed
#else
    /* Clears the reset cause register */
    //Cy_SysLib_ClearResetReason(); // Try not clearing first, clean up later if needed
#endif

#if ENABLE_I2C_PERIPHERALS_cm33ns
    /* Initialize I2C controller (including PPG I2C) */
    result = init_i2c_controller();
    if (CY_RSLT_SUCCESS != result)
    {
        LOG_ERROR_CM33NS("I2C controller initialization failed: 0x%08lX\r\n", result);
    }
    else
    {
        LOG_INFO_CM33NS("I2C controller initialized successfully\r\n");
    }
#endif

    /* Initialize RTC clock for time functions */
    LOG_INFO_CM33NS("Initializing RTC clock...\r\n");
    clock_cm33ns_init();
    LOG_INFO_CM33NS("RTC clock initialized\r\n");

#if ENABLE_PPG_SENSOR_cm33ns
    /* Initialize PPG sensor module */
    LOG_INFO_CM33NS("Initializing PPG sensor module...\r\n");
    result = ppg_app_init();
    if (CY_RSLT_SUCCESS != result)
    {
        LOG_WARNING_CM33NS("PPG sensor initialization failed: 0x%08lX\r\n", result);
        /* PPG initialization failure does not prevent system startup */
    }
    else
    {
        LOG_INFO_CM33NS("PPG sensor module initialized successfully\r\n");
    }
#endif

/* PPG HRD Algorithm Library Test (V307009_12 softfp for CM33NS) */
#if ENABLE_PPG_HRD_TEST_cm33ns
    LOG_INFO_CM33NS("=================================================\r\n");
    LOG_INFO_CM33NS("PPG HRD Algorithm Test Starting...\r\n");
    LOG_INFO_CM33NS("Version: %s\r\n", ppg_alg_test_hrd_get_version_string());
    LOG_INFO_CM33NS("=================================================\r\n");
    
    /* Initialize test */
    result = ppg_alg_test_hrd_init();
    if (CY_RSLT_SUCCESS != result)
    {
        LOG_ERROR_CM33NS("PPG HRD test init failed: 0x%08lX\r\n", result);
    }
    else
    {
        LOG_INFO_CM33NS("PPG HRD test initialized, memory size: %lu bytes\r\n", 
               ppg_alg_test_hrd_get_mem_size());
        
        /* Run test */
        LOG_INFO_CM33NS("Running HRD algorithm test...\r\n");
        result = ppg_alg_test_hrd_run();
        if (CY_RSLT_SUCCESS != result)
        {
            LOG_ERROR_CM33NS("PPG HRD test run failed: 0x%08lX\r\n", result);
        }
        else
        {
            LOG_INFO_CM33NS("PPG HRD test completed successfully!\r\n");
        }
        
        /* Deinit */
        ppg_alg_test_hrd_deinit();
        LOG_INFO_CM33NS("PPG HRD test deinitialized\r\n");
    }
    LOG_INFO_CM33NS("=================================================\r\n");
#endif /* PPG_TASK_MODE_HRD_TEST */
    /* Start CM55: Start CM55 before starting scheduler to ensure both cores run */
#if ENABLE_CM55_BOOT_cm33ns
    Cy_SysEnableCM55(MXCM55, CM55_APP_BOOT_ADDR, CM55_BOOT_WAIT_TIME_USEC); 
#endif
    //cy_log_init(CY_LOG_MAX,NULL, NULL);
    /* default for all logging to WARNING */
    //cy_log_init(CY_LOG_WARNING, NULL, NULL);

    /* default for OTA logging to NOTICE */
    //cy_ota_set_log_level(CY_LOG_NOTICE);

#if ENABLE_LSM6DS3TR_SENSOR_cm33ns
    /* Initialize LSM6DS3TR 6-axis sensor application layer */
    result = lsm6ds3tr_app_init();
    if (CY_RSLT_SUCCESS != result)
    {
        LOG_WARNING_CM33NS("LSM6DS3TR sensor initialization failed: 0x%08lX\r\n", result);
        /* LSM6DS3TR initialization failure does not prevent system startup */
    }
    else
    {
        LOG_INFO_CM33NS("LSM6DS3TR six-axis sensor initialized successfully\r\n");
    }
#endif

#if ENABLE_PPG_SENSOR_cm33ns || ENABLE_LSM6DS3TR_SENSOR_cm33ns
    /* Initialize sensor data writer for CM55 */
    LOG_INFO_CM33NS("Initializing sensor data writer for CM55...\r\n");
    result = sensor_data_writer_init();
    if (CY_RSLT_SUCCESS != result)
    {
        LOG_WARNING_CM33NS("Sensor data writer initialization failed: 0x%08lX\r\n", result);
    }
    else
    {
        LOG_INFO_CM33NS("Sensor data writer initialized successfully\r\n");
    }
#endif
    
#if ENABLE_I2C_FINDER_TASK_cm33ns
    /* Create I2C Finder task */
    Create_I2C_Finder_Task();
#endif

    /* 创建 Wi-Fi 初始化任务：cy_wcm_init 必须在 RTOS 任务中运行 */
// #if ENABLE_WIFI_cm33ns
//     xTaskCreate(wifi_bootstrap_task, "wifi_bootstrap", configMINIMAL_STACK_SIZE * 6, NULL, tskIDLE_PRIORITY + 3, NULL);
// #endif

// #if ENABLE_BLUETOOTH_cm33ns
//     /* 创建蓝牙初始化任务：wiced_bt_stack_init 必须在 RTOS 任务中运行 */
//     xTaskCreate(bluetooth_bootstrap_task, "bt_bootstrap", configMINIMAL_STACK_SIZE * 8, NULL, tskIDLE_PRIORITY + 3, NULL);
// #endif
    /* 启动调度器：这是必须的，否则任务不会运行，Wi-Fi 初始化也会死锁 */

#if ENABLE_WATCHDOG_cm33ns
    /* Initialize watchdog application */
    watchdog_app_init();
#endif

#if ENABLE_CLOCK_MONITOR_cm33ns
    /* Start clock monitor task - for diagnosing clock issues */
    LOG_INFO_CM33NS("Starting clock monitor task...\r\n");
    result = clock_monitor_init();
    if (result != CY_RSLT_SUCCESS) {
        LOG_WARNING_CM33NS("Clock monitor init failed\r\n");
    }
#endif /* ENABLE_CLOCK_MONITOR_cm33ns */


    /* Create memory monitor task */
    #if ENABLE_MEM_MONITOR_cm33ns
    xTaskCreate(mem_monitor_task, "MemMonitor", 1024, NULL, tskIDLE_PRIORITY + 1, NULL);
    #endif

    vTaskStartScheduler();
    /* After scheduler starts, the following code will not execute */

    /* Print HealthWatch version information */
    //print_healthwatch_info();


//     /* Enable CM55. */
//     /* CM55_APP_BOOT_ADDR must be updated if CM55 memory layout is changed.
//     NOTE: CM55_APP_BOOT_ADDR  =  (CYMEM_CM33_0_m55_nvm_START + CYBSP_MCUBOOT_HEADER_SIZE)
//     here, CYMEM_CM33_0_m55_nvm_START = 0x60580000u
//           CYBSP_MCUBOOT_HEADER_SIZE =
//     */
//     //printf("[CM33-NS] Enabling CM55 core at 0x%08lX...\r\n", (uint32_t)CM55_APP_BOOT_ADDR);

// Cy_SysLib_Delay(500U);

//     /* 🔥 Critical fix: Stop using UART immediately after starting CM55 to avoid conflict */
//     Cy_SysEnableCM55(MXCM55, CM55_APP_BOOT_ADDR, CM55_BOOT_WAIT_TIME_USEC);
//  Cy_SysLib_Delay(500U);
//     /* ⚠️ From this point, CM55 has started and may use UART, CM33 should not print */
//     /* Brief delay for CM55 to complete startup, but don't print any info */
// #if 0
//     Cy_SysLib_Delay(300);
// #endif
//     /* Print HealthWatch version information */
//     //print_healthwatch_info();

//     /* Enable global interrupts */
//     __enable_irq();
// #if 0//Disabled deep sleep to prevent log freeze
//     /* Configure the DeepSleep mode for System SRAM (SOCMEM) PPU */
//     Cy_SysPm_SetSOCMEMDeepSleepMode(CY_SYSPM_MODE_DEEPSLEEP);
	
//     Cy_SysLib_Delay(5000);
	
// #endif

//     for (;;)
//     {
// #if 0//Disabled deep sleep to prevent log freeze
//         /* Sets CM33 CPU to DeepSleep mode */
//         Cy_SysPm_CpuEnterDeepSleep(CY_SYSPM_WAIT_FOR_INTERRUPT);
// #endif
// #if 0
//         /* Add delay to prevent empty loop from occupying CPU */
//         Cy_SysLib_Delay(1000);  /* 1 second delay */
// #endif
//     }
}


/* [] END OF FILE */
