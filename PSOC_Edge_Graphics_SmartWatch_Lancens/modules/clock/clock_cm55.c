/*******************************************************************************
 * @file        clock_cm55.c
 * @brief       CM55时钟模块实现，包含RTC功能和UI时间更新
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-01-20
 *
 * @details     此模块为CM55提供RTC功能和LVGL UI时间更新任务
 * @note        专用于CM55核心
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-20   liangxiaohu     1.0.0     初始创建
 *  2026-03-13   liangxiaohu     1.1.0     分离为CM55专用版本
 * @endverbatim
 ******************************************************************************/

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "clock_cm55.h"
#include "cybsp.h"
#include "cycfg.h"
#include "ui.h"
#include "app_logger.h"
#include "app_state_manager.h"
#include "string.h"
#include "time.h"
#include "main.h"  /* 用于 ENABLE_WATCHDOG_DEBUG_CM55 宏 */
#include "hia_time.h"
#include "utc_time_shared.h"
#include "sram_layout.h"


/*******************************************************************************
* Macros
*******************************************************************************/
#define RTC_ACCESS_RETRY             (500U)
#define RTC_RETRY_DELAY_MSEC         (5U)
#define RESET_VALUE                  (0U)
#define CLOCK_TASK_DELAY_MS          (1000U)

/* Maximum value of seconds and minutes */
#define MAX_SEC_OR_MIN          (60U)

/* Maximum value of hours definition */
#define MAX_HOURS_24H           (23U)

/* Month per year definition */
#define MONTHS_PER_YEAR         (12U)

/* Days per week definition */
#define DAYS_PER_WEEK           (7U)

/* Days in month */
#define DAYS_IN_JANUARY         (31U)
#define DAYS_IN_FEBRUARY        (28U)
#define DAYS_IN_MARCH           (31U)
#define DAYS_IN_APRIL           (30U)
#define DAYS_IN_MAY             (31U)
#define DAYS_IN_JUNE            (30U)
#define DAYS_IN_JULY            (31U)
#define DAYS_IN_AUGUST          (31U)
#define DAYS_IN_SEPTEMBER       (30U)
#define DAYS_IN_OCTOBER         (31U)
#define DAYS_IN_NOVEMBER        (30U)
#define DAYS_IN_DECEMBER        (31U)

/* Structure tm stores years since 1900 */
#define TM_YEAR_BASE            (1900U)

#define RTC_CENTURY             (2000U)

/* Macro to validate seconds parameter */
#define IS_SEC_VALID(sec) ((sec) <= MAX_SEC_OR_MIN)

/* Macro to validate minutes parameters */
#define IS_MIN_VALID(min) ((min) <= MAX_SEC_OR_MIN)

/* Macro to validate hour parameter */
#define IS_HOUR_VALID(hour) ((hour) <= MAX_HOURS_24H)

/* Macro to validate month parameter */
#define IS_MONTH_VALID(month) (((month) > 0U) && ((month) <= MONTHS_PER_YEAR))

/* Macro to validate the year value */
#define IS_YEAR_VALID(year) ((year) > 0U)

/* Checks whether the year passed through the parameter is leap or not */
#define IS_LEAP_YEAR(year) \
(((0U == (year % 4UL)) && (0U != (year % 100UL))) || (0U == (year % 400UL)))


/*******************************************************************************
* Global Variables
*******************************************************************************/
TaskHandle_t clock_cm55_task_handle = NULL;
static bool clock_cm55_initialized = false;


/*******************************************************************************
* Function Definitions
*******************************************************************************/

/*******************************************************************************
 * @fn          bool clock_cm55_validate_date_time(int sec, int min, int hour, int mday, int month, int year)
 ******************************************************************************/
bool clock_cm55_validate_date_time(int sec, int min, int hour, int mday,
                                    int month, int year)
{
    static const uint8_t days_in_month_table[MONTHS_PER_YEAR] =
    {
        DAYS_IN_JANUARY, DAYS_IN_FEBRUARY, DAYS_IN_MARCH, DAYS_IN_APRIL,
        DAYS_IN_MAY, DAYS_IN_JUNE, DAYS_IN_JULY, DAYS_IN_AUGUST,
        DAYS_IN_SEPTEMBER, DAYS_IN_OCTOBER, DAYS_IN_NOVEMBER, DAYS_IN_DECEMBER,
    };

    uint8_t days_in_month;
    bool rslt = IS_SEC_VALID(sec) & IS_MIN_VALID(min) &
                IS_HOUR_VALID(hour) & IS_MONTH_VALID(month) &
                IS_YEAR_VALID(year);

    if (rslt)
    {
        days_in_month = days_in_month_table[month - 1];
        if (IS_LEAP_YEAR(year) && (month == 2))
        {
            days_in_month++;
        }
        rslt &= (mday > 0U) && (mday <= days_in_month);
    }
    return rslt;
}


/*******************************************************************************
 * @fn          int clock_cm55_get_day_of_week(int day, int month, int year)
 ******************************************************************************/
int clock_cm55_get_day_of_week(int day, int month, int year)
{
    int ret;
    int k = 0;
    int j = 0;
    if (month < CY_RTC_MARCH)
    {
        month += CY_RTC_MONTHS_PER_YEAR;
        year--;
    }
    k = (year % 100);
    j = (year / 100);
    ret = (day + (13 * (month + 1) / 5) + k + (k / 4) + (j / 4) + (5 * j)) % DAYS_PER_WEEK;
    ret = ((ret + 6) % DAYS_PER_WEEK);
    return ret;
}


/*******************************************************************************
 * @fn          int clock_cm55_get_week_of_month(int day, int month, int year)
 ******************************************************************************/
int clock_cm55_get_week_of_month(int day, int month, int year)
{
    int count = 0, day_of_week = 0, weekend_day = 0;
    day_of_week = clock_cm55_get_day_of_week(1, month, year);
    weekend_day = 7 - day_of_week;
    while (day > weekend_day)
    {
        count++;
        weekend_day += 7;
    }
    return count;
}


/*******************************************************************************
 * @fn          void clock_cm55_init(void)
 ******************************************************************************/
void clock_cm55_init(void)
{
    BaseType_t task_return    = RESET_VALUE;
    cy_en_rtc_status_t result = CY_RTC_SUCCESS;
    uint32_t rtc_access_retry = RTC_ACCESS_RETRY;
    cy_stc_rtc_config_t current_time;

    if (clock_cm55_initialized)
    {
        printf("[CLOCK_CM55] Already initialized\r\n");
        return;
    }

    /* First, try to read current time from RTC to check if it's already valid */
    Cy_RTC_GetDateAndTime(&current_time);

    /* Check if the time is invalid (reset time or known default values) */
    bool is_invalid =
        /* Hardware reset value: 2000-01-01 00:00:00 */
        (current_time.year == 0 && current_time.month == CY_RTC_JANUARY &&
         current_time.date == 1 && current_time.hour == 0 &&
         current_time.min == 0 && current_time.sec == 0)
        ||
        /* Legacy default: 2024-01-01 12:00:00 */
        (current_time.year == 24 && current_time.month == CY_RTC_JANUARY &&
         current_time.date == 1 && current_time.hour == 12 &&
         current_time.min == 0 && current_time.sec == 0)
        ||
        /* Current default config: 2026-01-01 12:00:00 */
        (current_time.year == 26 && current_time.month == CY_RTC_JANUARY &&
         current_time.date == 1 && current_time.hour == 12 &&
         current_time.min == 0 && current_time.sec == 0);

    if (is_invalid)
    {
        printf("[CLOCK_CM55] Invalid RTC time detected, setting to config time\r\n");
        rtc_access_retry = RTC_ACCESS_RETRY;
        do
        {
            result = Cy_RTC_Init(&CYBSP_RTC_config);
            rtc_access_retry--;
            Cy_SysLib_Delay(RTC_RETRY_DELAY_MSEC);
        } while ((CY_RTC_SUCCESS != result) && rtc_access_retry);
    }
    else
    {
        printf("[CLOCK_CM55] RTC has valid time: 20%02d-%02d-%02d %02d:%02d:%02d\r\n",
               current_time.year, current_time.month, current_time.date,
               current_time.hour, current_time.min, current_time.sec);
        result = CY_RTC_SUCCESS;
    }

    if (CY_RTC_SUCCESS != result)
    {
        process_error(result, "RTC_CM55 initialization failed.");
        return;
    }

    task_return = xTaskCreate(clock_cm55_task, CLOCK_CM55_TASK_NAME,
                              CLOCK_CM55_TASK_STACK_SIZE, NULL,
                              CLOCK_CM55_TASK_PRIORITY,
                              &clock_cm55_task_handle);

    if (pdPASS != task_return)
    {
        process_error(CY_RTOS_GENERAL_ERROR, "clock_cm55_task creation failed.");
        return;
    }

    clock_cm55_initialized = true;
    printf("[CLOCK_CM55] Initialized successfully\r\n");
}


/*******************************************************************************
 * @fn          void clock_cm55_task(void *arg)
 ******************************************************************************/
void clock_cm55_task(void *arg)
{
    CY_UNUSED_PARAMETER(arg);
    static cy_stc_rtc_config_t date_time;
#if ENABLE_WATCHDOG_DEBUG_CM55
    static uint32_t run_seconds = 0;
#endif
    
    /* Wait for UI init to complete */
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

    for(;;)
    {
        memset(&date_time, RESET_VALUE, sizeof(date_time));
        Cy_RTC_GetDateAndTime(&date_time);

        /* 每秒更新 SRAM UTC 共享区，供 CM33 侧获取准确时间戳 */
        long long current_ms = hia_get_current_time_ms();
        sram_utc_time_t *utc = (sram_utc_time_t *)SRAM_GET_ADDR(SRAM_OFFSET_UTC_TIME);
        if (utc != NULL) {
            if (current_ms > 0) {
                /* NTP 时间有效，直接写入 */
                int16_t tz_offset = utc_time_get_timezone_offset(utc);
                utc_time_set(utc, (uint32_t)(current_ms / 1000LL), tz_offset);
            } else if (utc_time_tz_offset_is_valid(utc)) {
                /* NTP 未同步，但时区偏移已知：用 RTC 本地时间推算 UTC */
                struct tm timeinfo = {0};
                timeinfo.tm_sec  = date_time.sec;
                timeinfo.tm_min  = date_time.min;
                timeinfo.tm_hour = date_time.hour;
                timeinfo.tm_mday = date_time.date;
                timeinfo.tm_mon  = date_time.month - 1;
                timeinfo.tm_year = date_time.year + 100;
                time_t local_epoch = rtc_to_epoch(&timeinfo);
                int16_t tz_offset = utc->timezone_offset_sec;
                if (local_epoch > 0) {
                    time_t estimated_utc = local_epoch - tz_offset;
                    utc_time_set(utc, (uint32_t)estimated_utc, tz_offset);
                }
            }
            /* 若 magic 也无效（SRAM 完全清零），则无法推算，等待 NTP 同步 */
        }

#if ENABLE_WATCHDOG_DEBUG_CM55
        run_seconds++;
        printf("[WATCHDOG_TEST] System running: %lu seconds, WDT CNT: %lu\r\n", 
               run_seconds, Cy_WDT_GetCount());
#endif
        if (pdTRUE == xSemaphoreTake(lvgl_mutex, portMAX_DELAY))
        {
            ui_time_cb(date_time);
            xSemaphoreGive(lvgl_mutex);
        }
#if defined(MTB_DISPLAY_CO5300) || defined(W4P3INCH_DISP)
        /* 挂起/恢复由 app_state_manager.c 集中管理：
         * - DEEP_SLEEP_STATE / ULTRA_LOW_POWER_STATE / HIBERNATE_STATE 中显式 vTaskSuspend
         * - HIGH_PERFORMANCE_STATE 中显式 vTaskResume
         * 此处不再自挂起，避免与状态机产生竞争时序
         */
        vTaskDelay(pdMS_TO_TICKS(CLOCK_TASK_DELAY_MS));
#endif
    }
}


/*******************************************************************************
 * @fn          bool clock_cm55_is_initialized(void)
 ******************************************************************************/
bool clock_cm55_is_initialized(void)
{
    return clock_cm55_initialized;
}


/*******************************************************************************
 * @fn          cy_rslt_t clock_cm55_get_time(cy_stc_rtc_config_t *time)
 ******************************************************************************/
cy_rslt_t clock_cm55_get_time(cy_stc_rtc_config_t *time)
{
    if (!clock_cm55_initialized)
    {
        return CY_RSLT_TYPE_ERROR;
    }
    Cy_RTC_GetDateAndTime(time);
    return CY_RSLT_SUCCESS;
}


/*******************************************************************************
 * @fn          cy_rslt_t clock_cm55_set_time(cy_stc_rtc_config_t *time)
 ******************************************************************************/
cy_rslt_t clock_cm55_set_time(cy_stc_rtc_config_t *time)
{
    if (!clock_cm55_initialized)
    {
        return CY_RSLT_TYPE_ERROR;
    }
    
    cy_en_rtc_status_t result = Cy_RTC_SetDateAndTime(time);
    if (result != CY_RTC_SUCCESS)
    {
        return CY_RSLT_TYPE_ERROR;
    }
    return CY_RSLT_SUCCESS;
}


/*******************************************************************************
 * @fn          cy_rslt_t clock_cm55_set_time_from_components(int sec, int min, int hour, int mday, int month, int year)
 ******************************************************************************/
cy_rslt_t clock_cm55_set_time_from_components(int sec, int min, int hour, int mday, int month, int year)
{
    if (!clock_cm55_initialized)
    {
        return CY_RSLT_TYPE_ERROR;
    }

    if (!clock_cm55_validate_date_time(sec, min, hour, mday, month, year))
    {
        return CY_RSLT_TYPE_ERROR;
    }

    cy_stc_rtc_config_t time_config;
    time_config.sec = (uint8_t)sec;
    time_config.min = (uint8_t)min;
    time_config.hour = (uint8_t)hour;
    time_config.amPm = CY_RTC_AM;
    time_config.hrFormat = CY_RTC_24_HOURS;
    time_config.date = (uint8_t)mday;
    time_config.month = (uint8_t)month;
    time_config.year = (uint8_t)(year - 2000);
    int calculated_day_of_week = clock_cm55_get_day_of_week(mday, month, year) + 1;
    if (calculated_day_of_week > 7) calculated_day_of_week = 1;
    time_config.dayOfWeek = (uint8_t)calculated_day_of_week;

    cy_en_rtc_status_t result = Cy_RTC_SetDateAndTime(&time_config);
    if (result != CY_RTC_SUCCESS)
    {
        return CY_RSLT_TYPE_ERROR;
    }
    return CY_RSLT_SUCCESS;
}


/*******************************************************************************
 * @fn          cy_rslt_t clock_cm55_print_current_time(char* buffer, size_t buffer_size)
 ******************************************************************************/
cy_rslt_t clock_cm55_print_current_time(char* buffer, size_t buffer_size)
{
    if (!clock_cm55_initialized || buffer == NULL)
    {
        return CY_RSLT_TYPE_ERROR;
    }

    cy_stc_rtc_config_t curr_date_time;
    struct tm date_time;
    uint32_t year;

    Cy_RTC_GetDateAndTime(&curr_date_time);
    year = RTC_CENTURY + curr_date_time.year;

    static const uint16_t CUMULATIVE_DAYS[] =
        { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };

    date_time.tm_sec = (int32_t)curr_date_time.sec;
    date_time.tm_min = (int32_t)curr_date_time.min;
    date_time.tm_hour = (int32_t)curr_date_time.hour;
    date_time.tm_mday = (int32_t)curr_date_time.date;
    date_time.tm_mon  = (int32_t)(curr_date_time.month - 1u);
    date_time.tm_year = (int32_t)(year - TM_YEAR_BASE);
    date_time.tm_wday = (int32_t)(curr_date_time.dayOfWeek - 1u);
    date_time.tm_yday = (int32_t)CUMULATIVE_DAYS[date_time.tm_mon] + (int32_t)curr_date_time.date - 1 +
                        (((int32_t)(curr_date_time.month) >= 3 &&
                         (int32_t)(Cy_RTC_IsLeapYear((uint32_t)year) ? 1u : 0u)) ? 1 : 0);
    date_time.tm_isdst = -1;

    if (strftime(buffer, buffer_size, "%c", &date_time) == 0)
    {
        return CY_RSLT_TYPE_ERROR;
    }
    return CY_RSLT_SUCCESS;
}


/*******************************************************************************
 * @fn          cy_rslt_t clock_cm55_sync_with_wifi(void)
 ******************************************************************************/
cy_rslt_t clock_cm55_sync_with_wifi(void)
{
    // TODO: Implement WiFi time synchronization
    // 可通过IPC从CM33-NS获取网络时间后同步到RTC
    return CY_RSLT_SUCCESS;
}

/* [] END OF FILE */
