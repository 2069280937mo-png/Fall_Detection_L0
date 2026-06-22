/*******************************************************************************
 * @file        clock_cm33ns.c
 * @brief       CM33-NS时钟模块实现，包含RTC功能
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-01-20
 *
 * @details     此模块提供CM33-NS核心的RTC功能，为心率历史数据等提供时间戳
 * @note        专用于CM33-NS核心，简化版本，无UI更新任务
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-20   liangxiaohu     1.0.0     初始创建
 *  2026-03-13   liangxiaohu     1.1.0     分离为CM33-NS专用版本
 * @endverbatim
 ******************************************************************************/

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "clock_cm33ns.h"
#include "cybsp.h"
#include "string.h"
#include "stdio.h"


/*******************************************************************************
* Macros
*******************************************************************************/
#define RTC_ACCESS_RETRY             (500U)
#define RTC_RETRY_DELAY_MSEC         (5U)
#define RESET_VALUE                  (0U)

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
static bool clock_cm33ns_initialized = false;


/*******************************************************************************
* Function Definitions
*******************************************************************************/

/*******************************************************************************
 * @fn          bool clock_cm33ns_validate_date_time(int sec, int min, int hour, int mday, int month, int year)
 *******************************************************************************
 * @brief       验证日期和时间值
 *******************************************************************************/
bool clock_cm33ns_validate_date_time(int sec, int min, int hour, int mday,
                                    int month, int year)
{
    static const uint8_t days_in_month_table[MONTHS_PER_YEAR] =
    {
        DAYS_IN_JANUARY,
        DAYS_IN_FEBRUARY,
        DAYS_IN_MARCH,
        DAYS_IN_APRIL,
        DAYS_IN_MAY,
        DAYS_IN_JUNE,
        DAYS_IN_JULY,
        DAYS_IN_AUGUST,
        DAYS_IN_SEPTEMBER,
        DAYS_IN_OCTOBER,
        DAYS_IN_NOVEMBER,
        DAYS_IN_DECEMBER,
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
 * @fn          void clock_cm33ns_init(void)
 *******************************************************************************
 * @brief       初始化CM33-NS时钟模块（RTC）
 *******************************************************************************/
void clock_cm33ns_init(void)
{
    cy_en_rtc_status_t result = CY_RTC_SUCCESS;
    uint32_t rtc_access_retry = RTC_ACCESS_RETRY;
    cy_stc_rtc_config_t current_time;

    if (clock_cm33ns_initialized)
    {
        printf("[CLOCK_CM33NS] Already initialized\r\n");
        return;
    }

    /* First, try to read current time from RTC to check if it's already valid */
    Cy_RTC_GetDateAndTime(&current_time);
    
    /* Check if the time is the reset time (2000-01-01 00:00:00) - indicates fresh power-on */
    if (current_time.year == 0 && current_time.month == CY_RTC_JANUARY &&
        current_time.date == 1 && current_time.hour == 0 &&
        current_time.min == 0 && current_time.sec == 0)
    {
        printf("[CLOCK_CM33NS] RTC has reset time, setting to config time\r\n");

        /* Initialize RTC with default time since current time is default */
        rtc_access_retry = RTC_ACCESS_RETRY;
        do
        {
            result = Cy_RTC_Init(&CYBSP_RTC_config);
            rtc_access_retry--;
            Cy_SysLib_Delay(RTC_RETRY_DELAY_MSEC);
        } while ((CY_RTC_SUCCESS != result) && rtc_access_retry);
    }
    /* Check if the time is the default config time (2024-01-01 12:00:00) */
    else if (current_time.year == 24 && current_time.month == CY_RTC_JANUARY &&
             current_time.date == 1 && current_time.hour == 12 &&
             current_time.min == 0 && current_time.sec == 0)
    {
        printf("[CLOCK_CM33NS] RTC has default time, initializing with config\r\n");

        /* Initialize RTC with default time since current time is default */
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
        printf("[CLOCK_CM33NS] RTC has valid time: 20%02d-%02d-%02d %02d:%02d:%02d\r\n",
               current_time.year, current_time.month, current_time.date,
               current_time.hour, current_time.min, current_time.sec);

        /* RTC is already initialized with valid time, no need to re-init */
        result = CY_RTC_SUCCESS;
    }

    if (CY_RTC_SUCCESS != result)
    {
        printf("[CLOCK_CM33NS] ERROR: RTC initialization failed\r\n");
        return;
    }

    clock_cm33ns_initialized = true;
    printf("[CLOCK_CM33NS] Initialized successfully\r\n");
}


/*******************************************************************************
 * @fn          bool clock_cm33ns_is_initialized(void)
 ******************************************************************************/
bool clock_cm33ns_is_initialized(void)
{
    return clock_cm33ns_initialized;
}


/*******************************************************************************
 * @fn          cy_rslt_t clock_cm33ns_get_time(cy_stc_rtc_config_t *time)
 ******************************************************************************/
cy_rslt_t clock_cm33ns_get_time(cy_stc_rtc_config_t *time)
{
    if (!clock_cm33ns_initialized)
    {
        return CY_RSLT_TYPE_ERROR;
    }

    Cy_RTC_GetDateAndTime(time);
    return CY_RSLT_SUCCESS;
}


/*******************************************************************************
 * @fn          cy_rslt_t clock_cm33ns_set_time(cy_stc_rtc_config_t *time)
 ******************************************************************************/
cy_rslt_t clock_cm33ns_set_time(cy_stc_rtc_config_t *time)
{
    if (!clock_cm33ns_initialized)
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
 * @fn          cy_rslt_t clock_cm33ns_set_time_from_components(int sec, int min, int hour, int mday, int month, int year)
 ******************************************************************************/
cy_rslt_t clock_cm33ns_set_time_from_components(int sec, int min, int hour, int mday, int month, int year)
{
    if (!clock_cm33ns_initialized)
    {
        return CY_RSLT_TYPE_ERROR;
    }

    // Validate the input parameters
    if (!clock_cm33ns_validate_date_time(sec, min, hour, mday, month, year))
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
    
    // Calculate day of week
    int k = year % 100;
    int j = year / 100;
    int month_calc = month;
    int year_calc = year;
    if (month < 3)
    {
        month_calc += 12;
        year_calc--;
        k = year_calc % 100;
        j = year_calc / 100;
    }
    int day_of_week = ((mday + (13 * (month_calc + 1) / 5) + k + (k / 4) + (j / 4) + (5 * j)) % DAYS_PER_WEEK);
    day_of_week = ((day_of_week + 6) % DAYS_PER_WEEK) + 1;  // Convert to 1-7 format

    time_config.dayOfWeek = (uint8_t)day_of_week;

    cy_en_rtc_status_t result = Cy_RTC_SetDateAndTime(&time_config);

    if (result != CY_RTC_SUCCESS)
    {
        return CY_RSLT_TYPE_ERROR;
    }

    return CY_RSLT_SUCCESS;
}

/* [] END OF FILE */
