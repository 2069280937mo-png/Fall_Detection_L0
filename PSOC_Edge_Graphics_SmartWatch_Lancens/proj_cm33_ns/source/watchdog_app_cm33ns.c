/*******************************************************************************
 * @file        watchdog_app_cm33ns.c
 * @brief       看门狗应用层实现 (CM33-NS 专用版)
 * @author      liangxiaohu
 * @version     1.0.1
 * @date        2026-02-16
 *
 * @details     该文件实现看门狗应用层功能，包括喂狗任务创建等
 *              从 main.c 分离出来以保持主文件简洁
 * @note        依赖 watchdog.h 提供的底层接口
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         修改日志
 * @verbatim
 *  日期          作者          版本      描述
 * ------------- --------------- --------- -------------------------------------
 *  2026-02-16  liangxiaohu     1.0.0     初始创建，从 main.c 分离
 *  2026-02-16  liangxiaohu     1.0.1     添加看门狗复位测试功能
 * @endverbatim
 ******************************************************************************/

/*******************************************************************************
 * Header Files
 *******************************************************************************/
#include <stdio.h>
#include <FreeRTOS.h>
#include <task.h>
#include "watchdog_app_cm33ns.h"
#include "watchdog.h"
#include "main.h"
#include "log_control_cm33ns.h"

//#if ENABLE_WATCHDOG_cm33ns
#if 1

/*******************************************************************************
 * Macros
 *******************************************************************************/
/* 喂狗任务优先级 */
#ifndef WATCHDOG_FEED_TASK_PRIORITY
#define WATCHDOG_FEED_TASK_PRIORITY     (tskIDLE_PRIORITY + 5)
#endif

/* 喂狗任务堆栈大小 (字数) */
#ifndef WATCHDOG_FEED_TASK_STACK_SIZE
#define WATCHDOG_FEED_TASK_STACK_SIZE   (configMINIMAL_STACK_SIZE * 4)
#endif

/* 喂狗间隔时间 (毫秒) */
#define WATCHDOG_FEED_INTERVAL_MS       (3000u)

/*******************************************************************************
 * 看门狗复位测试配置
 *******************************************************************************/
/* 看门狗复位测试开关：设置为 1 启用测试，设置为 0 禁用测试
 * 启用后，系统将在 WATCHDOG_TEST_DELAY_SECONDS 秒后停止喂狗，触发看门狗复位
 * 用于验证看门狗功能是否正常工作
 * 宏定义来源：main.h 中的 ENABLE_WATCHDOG_RESET_TEST
 */

/* 注意：在 CPU Active 模式下，WDT 需要 3 次匹配才会触发复位
 * 因此测试延时时间应该设置为：WDT 超时时间 × 3 + 余量
 * 例如：WDT 超时 4 秒，则需要至少 12 秒 + 余量才会复位
 */

/* 测试延时时间 (秒)，之后停止喂狗触发复位 */
#define WATCHDOG_TEST_DELAY_SECONDS     (20u)

/* 计算测试延时的 Tick 数 */
#define WATCHDOG_TEST_DELAY_TICKS       pdMS_TO_TICKS((WATCHDOG_TEST_DELAY_SECONDS) * 1000u)

/*******************************************************************************
 * Global Variables
 *******************************************************************************/
/* 喂狗任务句柄 */
TaskHandle_t watchdog_feed_task_handle = NULL;

/*******************************************************************************
 * Function Prototypes
 *******************************************************************************/
static void watchdog_feed_task(void *pvParameters);

/*******************************************************************************
 * Function Definitions
 *******************************************************************************/

/**
 * @fn          cy_rslt_t watchdog_app_init(void)
 *******************************************************************************
 * @brief       初始化看门狗应用
 * @details     完成以下初始化步骤：
 *              1. 调用 wdt_init() 初始化看门狗硬件
 *              2. 创建看门狗喂狗任务
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - 其他值 : 失败错误码
 * @note        仅在 ENABLE_WATCHDOG_cm33ns=1 时执行
 * @see         wdt_init(), watchdog_feed_task()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-16
 *******************************************************************************/
cy_rslt_t watchdog_app_init(void)
{
    BaseType_t task_result;

    LOG_INFO_CM33NS("[CM33-NS] Initializing Watchdog Timer...\r\n");

    /* 初始化看门狗硬件 */
    wdt_init();

    /* 创建看门狗喂狗任务 */
    task_result = xTaskCreate(
        watchdog_feed_task,
        "watchdog_feed",
        WATCHDOG_FEED_TASK_STACK_SIZE,
        NULL,
        WATCHDOG_FEED_TASK_PRIORITY,
        &watchdog_feed_task_handle
    );

    if (pdPASS != task_result)
    {
        LOG_ERROR_CM33NS("[CM33-NS] ERROR: Failed to create watchdog feed task\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    LOG_INFO_CM33NS("[CM33-NS] Watchdog Timer initialized successfully (Timeout: %dms, Feed interval: %dms)\r\n",
           WDT_TOTAL_RESET_MS, WATCHDOG_FEED_INTERVAL_MS);
    return CY_RSLT_SUCCESS;
}

/**
 * @fn          TaskHandle_t watchdog_app_get_task_handle(void)
 *******************************************************************************
 * @brief       获取看门狗喂狗任务句柄
 * @return      任务句柄，如果任务未创建则返回 NULL
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-16
 *******************************************************************************/
TaskHandle_t watchdog_app_get_task_handle(void)
{
    return watchdog_feed_task_handle;
}

void watchdog_app_deinit(void)
{
    if (watchdog_feed_task_handle != NULL)
    {
        vTaskDelete(watchdog_feed_task_handle);
        watchdog_feed_task_handle = NULL;
    }
}

/**
 * @fn          static void watchdog_feed_task(void *pvParameters)
 *******************************************************************************
 * @brief       看门狗喂狗任务
 * @details     FreeRTOS 任务函数，定期喂狗防止系统复位
 *              如果启用了测试模式 (ENABLE_WATCHDOG_RESET_TEST=1)，则在指定时间后停止喂狗
 * @param[in]   pvParameters  FreeRTOS 任务参数 (未使用)
 * @return      无 (任务永不退出)
 * @note        仅在 ENABLE_WATCHDOG_cm33ns=1 时运行
 *              每 3000ms 喂狗一次（超时时间为 3 秒，留有余量）
 *              测试模式下，20 秒后停止喂狗，触发看门狗复位
 * @see         wdt_feed()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-16
 *******************************************************************************/
static void watchdog_feed_task(void *pvParameters)
{
    (void)pvParameters;

    LOG_INFO_CM33NS("[CM33-NS] Watchdog feed task started\r\n");

#if ENABLE_WATCHDOG_RESET_TEST
    /* 测试模式：延时指定时间后停止喂狗，触发看门狗复位 */
    LOG_INFO_CM33NS("[CM33-NS] [TEST MODE] Watchdog reset test enabled!\r\n");
    LOG_INFO_CM33NS("[CM33-NS] [TEST MODE] System will reset after %d seconds without feeding...\r\n", 
           WATCHDOG_TEST_DELAY_SECONDS);
    LOG_INFO_CM33NS("[CM33-NS] [TEST MODE] NOTE: In CPU Active mode, WDT requires 3 matches to reset!\r\n");
    LOG_INFO_CM33NS("[CM33-NS] [TEST MODE] Expected reset time: ~%d seconds after stopping feed\r\n",
           (WDT_TOTAL_RESET_MS / 1000) + 2);
    
    /* 等待测试延时时间 */
    vTaskDelay(WATCHDOG_TEST_DELAY_TICKS);
    
    /* 测试时间到，停止喂狗，等待看门狗复位 */
    LOG_INFO_CM33NS("[CM33-NS] [TEST MODE] Test delay expired, stopping watchdog feed...\r\n");
    LOG_INFO_CM33NS("[CM33-NS] [TEST MODE] System should reset in about %d ms (3 matches)!\r\n", 
           WDT_TOTAL_RESET_MS);
    
    /* 无限循环，不再喂狗，等待看门狗复位 */
    uint32_t wait_seconds = 0;
    for(;;)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
        wait_seconds++;
        LOG_INFO_CM33NS("[CM33-NS] [TEST MODE] No feed for %lu sec, expecting reset in ~%d sec\r\n", 
               wait_seconds, (WDT_TOTAL_RESET_MS / 1000) + 2 - wait_seconds);
    }
#else
    /* 正常模式：定期喂狗 */
    for(;;)
    {
        /* 喂狗 */
        wdt_feed();
        /* 延时 3000ms（超时时间为 3 秒，留有余量） */
        vTaskDelay(pdMS_TO_TICKS(WATCHDOG_FEED_INTERVAL_MS));
    }
#endif
}

#endif /* ENABLE_WATCHDOG_cm33ns */

/* [] END OF FILE */
