/*******************************************************************************
 * @file        health_data_reader_cm55.c
 * @brief       CM55 健康数据读取模块 v2.0
 * @author      liangxiaohu
 * @version     2.0.0
 * @date        2026-04-21
 *
 * @details     v2.0.0: 支持新的分区结构
 *              - 单次采集：从SRAM单次区快速读取（供历史菜单）
 *              - 自动监测：从Flash自动监测区读取（供APP同步）
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#include "main.h"
#include "health_data_reader_cm55.h"
#include "user_data_storage.h"
#include "user_data_layout.h"
#include "health_data_flash_types.h"
#include "history_data_shared.h"
#include "sram_manager.h"
#include "step_history_reader_cm55.h"
#include "utc_time_shared.h"
#include "string.h"
#include "stdio.h"
#include <time.h>
#include "cy_rtc.h"
#include "log_control.h"

#define DWT_CTRL_REG    (*(volatile uint32_t *)0xE0001000)
#define DWT_CYCCNT_REG  (*(volatile uint32_t *)0xE0001004)
#define DCB_DEMCR_REG   (*(volatile uint32_t *)0xE000EDFC)
#define DWT_CYCCNTENA   (1UL << 0)
#define DCB_TRCENA      (1UL << 24)

#include "dwt_timestamp.h"

/* 时区偏移恢复相关常量 */
#define TZ_OFFSET_MIN_SEC               (-50400)   /* -14 hours */
#define TZ_OFFSET_MAX_SEC               ( 50400)   /* +14 hours */
#define DEFAULT_TIMEZONE_OFFSET_SEC     (-18000)   /* EST (UTC-5), no DST fallback */

static steps_flash_data_t steps_cache = {0};
static auto_hr_flash_data_t hr_cache = {0};
#if ENABLE_AUTO_SPO2_cm55
static auto_spo2_flash_data_t spo2_cache = {0};
#endif
static single_history_flash_data_t single_cache = {0};

static bool steps_cache_valid = false;
static bool hr_cache_valid = false;
#if ENABLE_AUTO_SPO2_cm55
static bool spo2_cache_valid = false;
#endif
static bool single_cache_valid = false;

/*******************************************************************************
 * 基础初始化
 ******************************************************************************/

cy_rslt_t health_data_reader_init(void)
{
    LOG_INFO("[HEALTH_READER] v2.0 init...\r\n");
    memset(&steps_cache, 0, sizeof(steps_cache));
    memset(&hr_cache, 0, sizeof(hr_cache));
#if ENABLE_AUTO_SPO2_cm55
    memset(&spo2_cache, 0, sizeof(spo2_cache));
#endif
    memset(&single_cache, 0, sizeof(single_cache));
    steps_cache_valid = false;
    hr_cache_valid = false;
#if ENABLE_AUTO_SPO2_cm55
    spo2_cache_valid = false;
#endif
    single_cache_valid = false;
    
    cy_rslt_t result = step_history_reader_init();
    if (result != CY_RSLT_SUCCESS) {
        LOG_WARNING("[HEALTH_READER] Step history reader init failed\r\n");
    }
    LOG_INFO("[HEALTH_READER] init OK\r\n");
    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * 计步数据（不变）
 ******************************************************************************/

cy_rslt_t health_data_reload_steps(void)
{
    cy_rslt_t result = user_data_read(
        USER_DATA_OFFSET_CM33NS_STEPS,
        (uint8_t*)&steps_cache,
        sizeof(steps_flash_data_t)
    );
    if (result == CY_RSLT_SUCCESS && steps_data_is_valid(&steps_cache)) {
        steps_cache_valid = true;
        return CY_RSLT_SUCCESS;
    }
    steps_cache_valid = false;
    return CY_RSLT_TYPE_ERROR;
}

cy_rslt_t health_data_get_steps(daily_steps_entry_t *buffer, uint8_t *count)
{
    if (buffer == NULL || count == NULL) return CY_RSLT_TYPE_ERROR;
    if (!steps_cache_valid && health_data_reload_steps() != CY_RSLT_SUCCESS) {
        return CY_RSLT_TYPE_ERROR;
    }
    uint8_t requested = *count;
    if (requested > STEPS_HISTORY_DAYS) requested = STEPS_HISTORY_DAYS;
    uint8_t actual = 0;

    /* 获取当前日期，计算今天0点时间戳（本地时间） */
    cy_stc_rtc_config_t rtc_time;
    Cy_RTC_GetDateAndTime(&rtc_time);
    uint16_t year = (uint16_t)(rtc_time.year + 2000U);
    uint8_t month = (uint8_t)rtc_time.month;
    uint8_t day = (uint8_t)rtc_time.date;

    struct tm timeinfo = {0};
    timeinfo.tm_year = year - 1900;
    timeinfo.tm_mon = month - 1;
    timeinfo.tm_mday = day;
    timeinfo.tm_hour = 0;
    timeinfo.tm_min = 0;
    timeinfo.tm_sec = 0;
    uint32_t today_local_ts = (uint32_t)rtc_to_epoch(&timeinfo);

    /* 计算时区偏移，将本地日期转换为 UTC 范围 */
    int16_t tz_offset = 0;
    sram_utc_time_t *utc = (sram_utc_time_t *)SRAM_GET_ADDR(SRAM_OFFSET_UTC_TIME);
    if (utc_time_is_valid(utc)) {
        tz_offset = utc_time_get_timezone_offset(utc);
    }

    /* 从环形缓冲区按日期分组汇总 */
    for (int d = 0; d < requested && d < 7; d++) {
        uint32_t target_local_ts = today_local_ts - (uint32_t)d * 86400U;
        uint32_t target_start_utc = target_local_ts - (uint32_t)tz_offset;
        uint32_t target_end_utc = target_start_utc + 86400U;
        uint32_t day_steps = 0;
        uint16_t day_dist = 0;
        uint16_t day_cal = 0;
        bool has_data = false;

        for (int i = 0; i < STEPS_HOURLY_ENTRIES; i++) {
            uint32_t ts = steps_cache.entries[i].start_time_sec;
            if (ts >= target_start_utc && ts < target_end_utc) {
                day_steps += steps_cache.entries[i].steps;
                day_dist += (uint16_t)(steps_cache.entries[i].distance_km_10x * 100U / 10U);
                day_cal += (uint16_t)(steps_cache.entries[i].calories_10x / 10U);
                has_data = true;
            }
        }

        if (has_data) {
            /* 从时间戳推导日期 */
            time_t t = (time_t)target_local_ts;
            struct tm tm_buf;
            struct tm *tm_info = gmtime_r(&t, &tm_buf);
            if (tm_info != NULL) {
                buffer[actual].date.year = (uint16_t)(tm_info->tm_year + 1900);
                buffer[actual].date.month = (uint8_t)(tm_info->tm_mon + 1);
                buffer[actual].date.day = (uint8_t)tm_info->tm_mday;
            } else {
                buffer[actual].date.year = year;
                buffer[actual].date.month = month;
                buffer[actual].date.day = day;
            }
            buffer[actual].date.hour = 0;
            buffer[actual].date.minute = 0;
            buffer[actual].step_count = day_steps;
            buffer[actual].distance_m = day_dist;
            buffer[actual].calories = day_cal;
            actual++;
        }
    }
    *count = actual;
    return CY_RSLT_SUCCESS;
}

uint32_t health_data_get_today_steps(void)
{
    if (!steps_cache_valid && health_data_reload_steps() != CY_RSLT_SUCCESS) return 0;

    /* 获取当前日期 */
    cy_stc_rtc_config_t rtc_time;
    Cy_RTC_GetDateAndTime(&rtc_time);
    uint16_t year = (uint16_t)(rtc_time.year + 2000U);
    uint8_t month = (uint8_t)rtc_time.month;
    uint8_t day = (uint8_t)rtc_time.date;

    struct tm timeinfo = {0};
    timeinfo.tm_year = year - 1900;
    timeinfo.tm_mon = month - 1;
    timeinfo.tm_mday = day;
    timeinfo.tm_hour = 0;
    timeinfo.tm_min = 0;
    timeinfo.tm_sec = 0;
    uint32_t today_local_ts = (uint32_t)rtc_to_epoch(&timeinfo);

    /* 计算时区偏移，将本地日期转换为 UTC 范围 */
    int16_t tz_offset = 0;
    sram_utc_time_t *utc = (sram_utc_time_t *)SRAM_GET_ADDR(SRAM_OFFSET_UTC_TIME);
    if (utc_time_is_valid(utc)) {
        tz_offset = utc_time_get_timezone_offset(utc);
    }
    uint32_t day_start_utc = today_local_ts - (uint32_t)tz_offset;
    uint32_t day_end_utc = day_start_utc + 86400U;

    /* 遍历环形缓冲区，累加今天所有条目 */
    uint32_t total = 0;
    for (int i = 0; i < STEPS_HOURLY_ENTRIES; i++) {
        uint32_t ts = steps_cache.entries[i].start_time_sec;
        if (ts >= day_start_utc && ts < day_end_utc) {
            total += steps_cache.entries[i].steps;
        }
    }
    return total;
}

/*******************************************************************************
 * 自动监测心率（从Flash读取，新分区）
 ******************************************************************************/

cy_rslt_t health_data_reload_hr(void)
{
    cy_rslt_t result = user_data_read(
        USER_DATA_OFFSET_AUTO_HR,
        (uint8_t*)&hr_cache,
        sizeof(auto_hr_flash_data_t)
    );
    if (result == CY_RSLT_SUCCESS && auto_hr_data_is_valid(&hr_cache)) {
        hr_cache_valid = true;
        LOG_INFO("[HEALTH_READER] Auto HR reloaded: %d entries\r\n", hr_cache.entry_count);
        return CY_RSLT_SUCCESS;
    }
    hr_cache_valid = false;
    return CY_RSLT_TYPE_ERROR;
}

cy_rslt_t health_data_get_hr(hourly_hr_entry_t *buffer, uint8_t *count)
{
    if (buffer == NULL || count == NULL) return CY_RSLT_TYPE_ERROR;
    if (!hr_cache_valid && health_data_reload_hr() != CY_RSLT_SUCCESS) {
        return CY_RSLT_TYPE_ERROR;
    }
    uint8_t requested = *count;
    uint8_t actual = 0;
    int16_t idx = (hr_cache.current_idx - 1 + AUTO_HR_MAX_ENTRIES) % AUTO_HR_MAX_ENTRIES;
    for (uint16_t i = 0; i < hr_cache.entry_count && actual < requested; i++) {
        if (hr_cache.entries[idx].utc_sec > 0) {
            /* auto_hr_entry_t 和 hourly_hr_entry_t 结构兼容，直接字段复制 */
            buffer[actual].utc_sec = hr_cache.entries[idx].utc_sec;
            buffer[actual].avg_hr = hr_cache.entries[idx].avg_hr;
            buffer[actual].min_hr = hr_cache.entries[idx].min_hr;
            buffer[actual].max_hr = hr_cache.entries[idx].max_hr;
            buffer[actual].resting_hr = 0;
            actual++;
        }
        idx = (idx - 1 + AUTO_HR_MAX_ENTRIES) % AUTO_HR_MAX_ENTRIES;
    }
    *count = actual;
    return CY_RSLT_SUCCESS;
}

uint16_t health_data_get_hr_count(void)
{
    if (!hr_cache_valid && health_data_reload_hr() != CY_RSLT_SUCCESS) return 0;
    return hr_cache.entry_count;
}

/*******************************************************************************
 * 自动监测血氧（从Flash读取，新分区）
 ******************************************************************************/
#if ENABLE_AUTO_SPO2_cm55
cy_rslt_t health_data_reload_spo2(void)
{
    cy_rslt_t result = user_data_read(
        USER_DATA_OFFSET_AUTO_SPO2,
        (uint8_t*)&spo2_cache,
        sizeof(auto_spo2_flash_data_t)
    );
    if (result == CY_RSLT_SUCCESS && auto_spo2_data_is_valid(&spo2_cache)) {
        spo2_cache_valid = true;
        LOG_INFO("[HEALTH_READER] Auto SpO2 reloaded: %d entries\r\n", spo2_cache.entry_count);
        return CY_RSLT_SUCCESS;
    }
    spo2_cache_valid = false;
    return CY_RSLT_TYPE_ERROR;
}

cy_rslt_t health_data_get_spo2(spo2_record_t *buffer, uint8_t *count)
{
    if (buffer == NULL || count == NULL) return CY_RSLT_TYPE_ERROR;
    if (!spo2_cache_valid && health_data_reload_spo2() != CY_RSLT_SUCCESS) {
        return CY_RSLT_TYPE_ERROR;
    }
    uint8_t requested = *count;
    uint8_t actual = 0;
    int16_t idx = (spo2_cache.current_idx - 1 + AUTO_SPO2_MAX_ENTRIES) % AUTO_SPO2_MAX_ENTRIES;
    for (uint16_t i = 0; i < spo2_cache.entry_count && actual < requested; i++) {
        if (spo2_cache.entries[idx].utc_sec > 0) {
            buffer[actual].utc_sec = spo2_cache.entries[idx].utc_sec;
            buffer[actual].spo2_value = spo2_cache.entries[idx].spo2_value;
            actual++;
        }
        idx = (idx - 1 + AUTO_SPO2_MAX_ENTRIES) % AUTO_SPO2_MAX_ENTRIES;
    }
    *count = actual;
    return CY_RSLT_SUCCESS;
}

uint16_t health_data_get_spo2_count(void)
{
    if (!spo2_cache_valid && health_data_reload_spo2() != CY_RSLT_SUCCESS) return 0;
    return spo2_cache.entry_count;
}
#endif

/*******************************************************************************
 * 单次采集 - SRAM 快速读取（供历史菜单）
 ******************************************************************************/

cy_rslt_t health_data_get_hr_from_sram(sram_hr_entry_t *buffer, uint8_t *count)
{
    if (buffer == NULL || count == NULL) return CY_RSLT_TYPE_ERROR;
    history_shared_memory_t *sram = (history_shared_memory_t *)sram_manager_get_history_data_addr();
    if (!history_data_is_valid(sram)) {
        LOG_ERROR("[HEALTH_READER] SRAM single history invalid\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
    uint8_t requested = *count;
    if (requested > HISTORY_SRAM_HR_ENTRIES) requested = HISTORY_SRAM_HR_ENTRIES;
    uint8_t actual = 0;
    uint8_t entry_count = sram->header.hr_entry_count;
    for (int i = entry_count - 1; i >= 0 && actual < requested; i--) {
        buffer[actual] = sram->hr_entries[i];
        actual++;
    }
    *count = actual;
    return CY_RSLT_SUCCESS;
}

cy_rslt_t health_data_get_spo2_from_sram(sram_spo2_entry_t *buffer, uint8_t *count)
{
    if (buffer == NULL || count == NULL) return CY_RSLT_TYPE_ERROR;
    history_shared_memory_t *sram = (history_shared_memory_t *)sram_manager_get_history_data_addr();
    if (!history_data_is_valid(sram)) {
        LOG_ERROR("[HEALTH_READER] SRAM single history invalid\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
    uint8_t requested = *count;
    if (requested > HISTORY_SRAM_SPO2_ENTRIES) requested = HISTORY_SRAM_SPO2_ENTRIES;
    uint8_t actual = 0;
    uint8_t entry_count = sram->header.spo2_entry_count;
    for (int i = entry_count - 1; i >= 0 && actual < requested; i--) {
        buffer[actual] = sram->spo2_entries[i];
        actual++;
    }
    *count = actual;
    return CY_RSLT_SUCCESS;
}

uint8_t health_data_get_hr_count_from_sram(void)
{
    history_shared_memory_t *sram = (history_shared_memory_t *)sram_manager_get_history_data_addr();
    if (!history_data_is_valid(sram)) return 0;
    return sram->header.hr_entry_count;
}

uint8_t health_data_get_spo2_count_from_sram(void)
{
    history_shared_memory_t *sram = (history_shared_memory_t *)sram_manager_get_history_data_addr();
    if (!history_data_is_valid(sram)) return 0;
    return sram->header.spo2_entry_count;
}

/* ============================================================================
 * 上报专用合并读取（单次区 + 自动监测区），数据存于静态缓冲区
 * ============================================================================ */
static sram_hr_entry_t s_hr_merge_buffer[AUTO_HR_MAX_ENTRIES + HISTORY_SRAM_HR_ENTRIES];
static sram_spo2_entry_t s_spo2_merge_buffer[AUTO_SPO2_MAX_ENTRIES + HISTORY_SRAM_SPO2_ENTRIES];

cy_rslt_t health_data_get_report_hr_from_sram(sram_hr_entry_t *buffer, uint8_t *count)
{
    if (buffer == NULL || count == NULL) return CY_RSLT_TYPE_ERROR;

    uint16_t merged_count = 0;

    /* 1. 读取自动监测区（newest first） */
    auto_monitor_shared_memory_t *auto_sram = (auto_monitor_shared_memory_t *)sram_manager_get_auto_monitor_addr();
    uint16_t auto_count = 0;
    if (auto_monitor_data_is_valid(auto_sram)) {
        auto_count = auto_sram->header.hr_entry_count;
        if (auto_count > AUTO_HR_MAX_ENTRIES) auto_count = AUTO_HR_MAX_ENTRIES;
    }

    /* 2. 读取单次区（newest first） */
    history_shared_memory_t *single_sram = (history_shared_memory_t *)sram_manager_get_history_data_addr();
    uint8_t single_count = 0;
    if (history_data_is_valid(single_sram)) {
        single_count = single_sram->header.hr_entry_count;
        if (single_count > HISTORY_SRAM_HR_ENTRIES) single_count = HISTORY_SRAM_HR_ENTRIES;
    }

    /* 3. 双指针合并到静态缓冲区：两个源都是 newest first（utc_sec 降序） */
    uint16_t auto_idx = 0;
    uint8_t single_idx = 0;

    while (auto_idx < auto_count && single_idx < single_count) {
        uint16_t auto_ring_idx = (auto_sram->header.hr_current_idx - 1 - auto_idx + AUTO_HR_MAX_ENTRIES) % AUTO_HR_MAX_ENTRIES;
        uint32_t auto_ts = auto_sram->hr_entries[auto_ring_idx].utc_sec;
        uint32_t single_ts = single_sram->hr_entries[single_count - 1 - single_idx].utc_sec;

        if (auto_ts >= single_ts) {
            s_hr_merge_buffer[merged_count].utc_sec   = auto_sram->hr_entries[auto_ring_idx].utc_sec;
            s_hr_merge_buffer[merged_count].avg_hr    = auto_sram->hr_entries[auto_ring_idx].avg_hr;
            s_hr_merge_buffer[merged_count].min_hr    = auto_sram->hr_entries[auto_ring_idx].min_hr;
            s_hr_merge_buffer[merged_count].max_hr    = auto_sram->hr_entries[auto_ring_idx].max_hr;
            s_hr_merge_buffer[merged_count].ts_source = auto_sram->hr_entries[auto_ring_idx].ts_source;
            auto_idx++;
        } else {
            s_hr_merge_buffer[merged_count] = single_sram->hr_entries[single_count - 1 - single_idx];
            single_idx++;
        }
        merged_count++;
    }

    while (auto_idx < auto_count) {
        uint16_t auto_ring_idx = (auto_sram->header.hr_current_idx - 1 - auto_idx + AUTO_HR_MAX_ENTRIES) % AUTO_HR_MAX_ENTRIES;
        s_hr_merge_buffer[merged_count].utc_sec   = auto_sram->hr_entries[auto_ring_idx].utc_sec;
        s_hr_merge_buffer[merged_count].avg_hr    = auto_sram->hr_entries[auto_ring_idx].avg_hr;
        s_hr_merge_buffer[merged_count].min_hr    = auto_sram->hr_entries[auto_ring_idx].min_hr;
        s_hr_merge_buffer[merged_count].max_hr    = auto_sram->hr_entries[auto_ring_idx].max_hr;
        s_hr_merge_buffer[merged_count].ts_source = auto_sram->hr_entries[auto_ring_idx].ts_source;
        auto_idx++;
        merged_count++;
    }

    while (single_idx < single_count) {
        s_hr_merge_buffer[merged_count] = single_sram->hr_entries[single_count - 1 - single_idx];
        single_idx++;
        merged_count++;
    }

    /* 4. 拷贝到调用方 buffer（受限于调用方传入的 *count） */
    uint8_t requested = *count;
    if (requested > merged_count) requested = (uint8_t)merged_count;
    for (uint8_t i = 0; i < requested; i++) {
        buffer[i] = s_hr_merge_buffer[i];
    }
    *count = requested;

    printf("[HEALTH_READER] Report HR merged: total=%u(auto=%u+single=%u), returned=%u, newest_ts=%lu, oldest_ts=%lu\r\n",
           (unsigned)merged_count, (unsigned)auto_count, (unsigned)single_count, (unsigned)requested,
           (unsigned long)(merged_count > 0 ? s_hr_merge_buffer[0].utc_sec : 0),
           (unsigned long)(merged_count > 0 ? s_hr_merge_buffer[merged_count - 1].utc_sec : 0));
    return CY_RSLT_SUCCESS;
}

cy_rslt_t health_data_get_report_spo2_from_sram(sram_spo2_entry_t *buffer, uint8_t *count)
{
    if (buffer == NULL || count == NULL) return CY_RSLT_TYPE_ERROR;

    uint16_t merged_count = 0;

    /* 1. 读取自动监测区（newest first） */
    auto_monitor_shared_memory_t *auto_sram = (auto_monitor_shared_memory_t *)sram_manager_get_auto_monitor_addr();
    uint16_t auto_count = 0;
    if (auto_monitor_data_is_valid(auto_sram)) {
        auto_count = auto_sram->header.spo2_entry_count;
        if (auto_count > AUTO_SPO2_MAX_ENTRIES) auto_count = AUTO_SPO2_MAX_ENTRIES;
    }

    /* 2. 读取单次区（newest first） */
    history_shared_memory_t *single_sram = (history_shared_memory_t *)sram_manager_get_history_data_addr();
    uint8_t single_count = 0;
    if (history_data_is_valid(single_sram)) {
        single_count = single_sram->header.spo2_entry_count;
        if (single_count > HISTORY_SRAM_SPO2_ENTRIES) single_count = HISTORY_SRAM_SPO2_ENTRIES;
    }

    /* 3. 双指针合并到静态缓冲区：两个源都是 newest first（utc_sec 降序） */
    uint16_t auto_idx = 0;
    uint8_t single_idx = 0;

    while (auto_idx < auto_count && single_idx < single_count) {
        uint16_t auto_ring_idx = (auto_sram->header.spo2_current_idx - 1 - auto_idx + AUTO_SPO2_MAX_ENTRIES) % AUTO_SPO2_MAX_ENTRIES;
        uint32_t auto_ts = auto_sram->spo2_entries[auto_ring_idx].utc_sec;
        uint32_t single_ts = single_sram->spo2_entries[single_count - 1 - single_idx].utc_sec;

        if (auto_ts >= single_ts) {
            s_spo2_merge_buffer[merged_count].utc_sec = auto_sram->spo2_entries[auto_ring_idx].utc_sec;
            s_spo2_merge_buffer[merged_count].spo2_value = auto_sram->spo2_entries[auto_ring_idx].spo2_value;
            s_spo2_merge_buffer[merged_count].ts_source = auto_sram->spo2_entries[auto_ring_idx].ts_source;
            s_spo2_merge_buffer[merged_count].reserved[0] = 0;
            s_spo2_merge_buffer[merged_count].reserved[1] = 0;
            auto_idx++;
        } else {
            s_spo2_merge_buffer[merged_count] = single_sram->spo2_entries[single_count - 1 - single_idx];
            single_idx++;
        }
        merged_count++;
    }

    while (auto_idx < auto_count) {
        uint16_t auto_ring_idx = (auto_sram->header.spo2_current_idx - 1 - auto_idx + AUTO_SPO2_MAX_ENTRIES) % AUTO_SPO2_MAX_ENTRIES;
        s_spo2_merge_buffer[merged_count].utc_sec = auto_sram->spo2_entries[auto_ring_idx].utc_sec;
        s_spo2_merge_buffer[merged_count].spo2_value = auto_sram->spo2_entries[auto_ring_idx].spo2_value;
        s_spo2_merge_buffer[merged_count].ts_source = auto_sram->spo2_entries[auto_ring_idx].ts_source;
        s_spo2_merge_buffer[merged_count].reserved[0] = 0;
        s_spo2_merge_buffer[merged_count].reserved[1] = 0;
        auto_idx++;
        merged_count++;
    }

    while (single_idx < single_count) {
        s_spo2_merge_buffer[merged_count] = single_sram->spo2_entries[single_count - 1 - single_idx];
        single_idx++;
        merged_count++;
    }

    /* 4. 拷贝到调用方 buffer（受限于调用方传入的 *count） */
    uint8_t requested = *count;
    if (requested > merged_count) requested = (uint8_t)merged_count;
    for (uint8_t i = 0; i < requested; i++) {
        buffer[i] = s_spo2_merge_buffer[i];
    }
    *count = requested;

    printf("[HEALTH_READER] Report SpO2 merged: total=%u(auto=%u+single=%u), returned=%u, newest_ts=%lu, oldest_ts=%lu\r\n",
           (unsigned)merged_count, (unsigned)auto_count, (unsigned)single_count, (unsigned)requested,
           (unsigned long)(merged_count > 0 ? s_spo2_merge_buffer[0].utc_sec : 0),
           (unsigned long)(merged_count > 0 ? s_spo2_merge_buffer[merged_count - 1].utc_sec : 0));
    return CY_RSLT_SUCCESS;
}

void health_data_invalidate_cache(void)
{
    steps_cache_valid = false;
    hr_cache_valid = false;
#if ENABLE_AUTO_SPO2_cm55
    spo2_cache_valid = false;
#endif
    single_cache_valid = false;
}

/*******************************************************************************
 * RTC 备份恢复
 ******************************************************************************/

static bool rtc_is_default_value(const cy_stc_rtc_config_t *rtc)
{
    return (rtc->year == 26 && rtc->month == 1 && rtc->date == 1);
}

static void tz_offset_restore_from_flash(void)
{
    int16_t tz_offset = 0;
    bool need_write_back = false;
    
    cy_rslt_t result = user_data_read(
        USER_DATA_OFFSET_CM55_RTC_BACKUP + 0x40,
        (uint8_t *)&tz_offset,
        sizeof(tz_offset)
    );
    
    if (result != CY_RSLT_SUCCESS) {
        printf("[HEALTH_READER] TZ offset read from Flash failed: 0x%08lX, using fallback %d\r\n",
                 (unsigned long)result, (int)DEFAULT_TIMEZONE_OFFSET_SEC);
        tz_offset = DEFAULT_TIMEZONE_OFFSET_SEC;
        need_write_back = true;
    } else if (tz_offset < TZ_OFFSET_MIN_SEC || tz_offset > TZ_OFFSET_MAX_SEC) {
        printf("[HEALTH_READER] TZ offset %d out of range, using fallback %d\r\n",
                 (int)tz_offset, (int)DEFAULT_TIMEZONE_OFFSET_SEC);
        tz_offset = DEFAULT_TIMEZONE_OFFSET_SEC;
        need_write_back = true;
    } else if (tz_offset == 0) {
        printf("[HEALTH_READER] TZ offset in Flash is 0, using fallback %d\r\n", (int)DEFAULT_TIMEZONE_OFFSET_SEC);
        tz_offset = DEFAULT_TIMEZONE_OFFSET_SEC;
        need_write_back = true;
    } else {
        printf("[HEALTH_READER] TZ offset from Flash: %d sec\r\n", (int)tz_offset);
    }
    
    sram_utc_time_t *utc = (sram_utc_time_t *)SRAM_GET_ADDR(SRAM_OFFSET_UTC_TIME);
    if (utc != NULL) {
        utc->magic = UTC_TIME_MAGIC_VALID;
        utc->timezone_offset_sec = tz_offset;
        printf("[HEALTH_READER] TZ offset set to SRAM: magic=0x%04X tz=%d sec\r\n",
               (unsigned)UTC_TIME_MAGIC_VALID, (int)tz_offset);
    }
    
    /* 若 Flash 中原本无有效备份，将默认值写回 Flash，下次开机无需 fallback */
    if (need_write_back) {
        cy_rslt_t write_result = user_data_write(
            USER_DATA_OFFSET_CM55_RTC_BACKUP + 0x40,
            (uint8_t *)&tz_offset,
            sizeof(tz_offset)
        );
        if (write_result != CY_RSLT_SUCCESS) {
            printf("[HEALTH_READER] TZ offset write back to Flash failed: 0x%08lX\r\n",
                     (unsigned long)write_result);
        } else {
            printf("[HEALTH_READER] TZ offset write back to Flash OK: %d sec\r\n", (int)tz_offset);
        }
    }
}

void rtc_backup_load_from_flash(void)
{
    cy_stc_rtc_config_t rtc_now;
    cy_stc_rtc_config_t rtc_backup;
    Cy_RTC_GetDateAndTime(&rtc_now);
    printf("[HEALTH_READER] rtc_backup_load_from_flash: RTC year=%d month=%d date=%d %02d:%02d:%02d\r\n",
           (int)rtc_now.year, (int)rtc_now.month, (int)rtc_now.date,
           (int)rtc_now.hour, (int)rtc_now.min, (int)rtc_now.sec);
    if (!rtc_is_default_value(&rtc_now)) {
        /* RTC 有效，无需从 Flash 恢复 RTC 时间；
         * 但时区偏移仍需恢复（hibernate 后 SRAM 会丢失） */
        printf("[HEALTH_READER] RTC valid, skip RTC restore, proceed to tz_offset_restore\r\n");
        tz_offset_restore_from_flash();
        return;
    }
    
    printf("[HEALTH_READER] RTC is default, restoring from Flash...\r\n");
    cy_rslt_t result = user_data_read(
        USER_DATA_OFFSET_CM55_RTC_BACKUP,
        (uint8_t *)&rtc_backup,
        sizeof(cy_stc_rtc_config_t)
    );
    if (result != CY_RSLT_SUCCESS) {
        printf("[HEALTH_READER] RTC backup read failed: 0x%08lX\r\n", (unsigned long)result);
        tz_offset_restore_from_flash();
        return;
    }
    if (rtc_backup.year < 25 || rtc_backup.year > 35) {
        printf("[HEALTH_READER] RTC backup year %d out of range, skip\r\n", (int)rtc_backup.year);
        tz_offset_restore_from_flash();
        return;
    }
    
    Cy_RTC_SetDateAndTime(&rtc_backup);
    printf("[HEALTH_READER] RTC restored from Flash: 20%02d-%02d-%02d %02d:%02d:%02d\r\n",
           (int)rtc_backup.year, (int)rtc_backup.month, (int)rtc_backup.date,
           (int)rtc_backup.hour, (int)rtc_backup.min, (int)rtc_backup.sec);
    
    /* RTC 恢复后，同步恢复时区偏移 */
    tz_offset_restore_from_flash();
}

/*******************************************************************************
 * 从 Flash 加载所有历史数据到 SRAM（开机时调用）
 ******************************************************************************/

cy_rslt_t health_data_load_from_flash_to_sram(void)
{
    uint32_t start_tick = get_timestamp_ms();
    LOG_INFO("[HEALTH_READER] Loading all history from Flash to SRAM v2.0...\r\n");
    
    /* ===== 1. 初始化 SRAM 单次采集区 ===== */
    history_shared_memory_t *single_sram = (history_shared_memory_t *)sram_manager_get_history_data_addr();
    if (single_sram != NULL) {
        memset(single_sram, 0, sizeof(history_shared_memory_t));
        single_sram->header.magic = HISTORY_DATA_MAGIC_VALID;
        single_sram->header.version = HISTORY_DATA_VERSION;
    }
    
    /* 加载单次采集数据 */
    cy_rslt_t result = user_data_read(
        USER_DATA_OFFSET_SINGLE_HISTORY,
        (uint8_t*)&single_cache,
        sizeof(single_history_flash_data_t)
    );
    if (result == CY_RSLT_SUCCESS && single_history_data_is_valid(&single_cache)) {
        single_cache_valid = true;
        uint8_t copy_hr = 0;
        uint8_t copy_spo2 = 0;
        bool is_old_version = (single_cache.version < HEALTH_DATA_VERSION);
        
        int16_t start_idx = single_cache.hr_current_idx - single_cache.hr_entry_count;
        if (start_idx < 0) start_idx += SINGLE_HR_MAX_ENTRIES;
        for (int i = 0; i < single_cache.hr_entry_count && copy_hr < HISTORY_SRAM_HR_ENTRIES; i++) {
            int16_t idx = (start_idx + i) % SINGLE_HR_MAX_ENTRIES;
            if (single_cache.hr_entries[idx].utc_sec > 0) {
                single_hr_to_sram(&single_cache.hr_entries[idx], &single_sram->hr_entries[copy_hr]);
                /* 旧版本数据（v2.3及以下）没有ts_source字段，显式标记为UNKNOWN */
                if (is_old_version) {
                    single_sram->hr_entries[copy_hr].ts_source = TS_SOURCE_UNKNOWN;
                    printf("[HEALTH_READER] single_hr[%d] old_ver fallback: ts_source=UNKNOWN\r\n", copy_hr);
                }
                copy_hr++;
            }
        }
        single_sram->header.hr_entry_count = copy_hr;
        
        start_idx = single_cache.spo2_current_idx - single_cache.spo2_entry_count;
        if (start_idx < 0) start_idx += SINGLE_SPO2_MAX_ENTRIES;
        for (int i = 0; i < single_cache.spo2_entry_count && copy_spo2 < HISTORY_SRAM_SPO2_ENTRIES; i++) {
            int16_t idx = (start_idx + i) % SINGLE_SPO2_MAX_ENTRIES;
            if (single_cache.spo2_entries[idx].utc_sec > 0) {
                single_spo2_to_sram(&single_cache.spo2_entries[idx], &single_sram->spo2_entries[copy_spo2]);
                /* 旧版本数据（v2.3及以下）没有ts_source字段，显式标记为UNKNOWN */
                if (is_old_version) {
                    single_sram->spo2_entries[copy_spo2].ts_source = TS_SOURCE_UNKNOWN;
                    printf("[HEALTH_READER] single_spo2[%d] old_ver fallback: ts_source=UNKNOWN\r\n", copy_spo2);
                }
                copy_spo2++;
            }
        }
        single_sram->header.spo2_entry_count = copy_spo2;
        
        LOG_INFO("[HEALTH_READER] Single: HR=%d, SpO2=%d loaded to SRAM (ver=0x%04X)\r\n", copy_hr, copy_spo2, single_cache.version);
#if ENABLE_HEALTH_DATA_DETAIL_LOG
        for (uint8_t i = 0; i < copy_hr; i++) {
            printf("[HEALTH_READER] Loaded Single HR[%u]: utc=%lu avg=%u min=%u max=%u ts=%u\r\n",
                     i, (unsigned long)single_sram->hr_entries[i].utc_sec,
                     (unsigned)single_sram->hr_entries[i].avg_hr,
                     (unsigned)single_sram->hr_entries[i].min_hr,
                     (unsigned)single_sram->hr_entries[i].max_hr,
                     (unsigned)single_sram->hr_entries[i].ts_source);
        }
        for (uint8_t i = 0; i < copy_spo2; i++) {
            printf("[HEALTH_READER] Loaded Single SpO2[%u]: utc=%lu value=%u ts=%u\r\n",
                     i, (unsigned long)single_sram->spo2_entries[i].utc_sec,
                     (unsigned)single_sram->spo2_entries[i].spo2_value,
                     (unsigned)single_sram->spo2_entries[i].ts_source);
        }
#endif
    } else {
        LOG_INFO("[HEALTH_READER] No valid single history\r\n");
    }
    __DMB();
    
    /* ===== 2. 初始化 SRAM 自动监测区 ===== */
    auto_monitor_shared_memory_t *auto_sram = (auto_monitor_shared_memory_t *)sram_manager_get_auto_monitor_addr();
    if (auto_sram != NULL) {
        memset(auto_sram, 0, sizeof(auto_monitor_shared_memory_t));
        auto_sram->header.magic = AUTO_MONITOR_MAGIC_VALID;
        auto_sram->header.version = AUTO_MONITOR_VERSION;
    }
    
    /* 加载自动监测心率 */
    result = user_data_read(
        USER_DATA_OFFSET_AUTO_HR,
        (uint8_t*)&hr_cache,
        sizeof(auto_hr_flash_data_t)
    );
    if (result == CY_RSLT_SUCCESS && auto_hr_data_is_valid(&hr_cache)) {
        hr_cache_valid = true;
        uint16_t copy_count = 0;
        int16_t start_idx = hr_cache.current_idx - hr_cache.entry_count;
        if (start_idx < 0) start_idx += AUTO_HR_MAX_ENTRIES;
        bool is_old_version = (hr_cache.version < HEALTH_DATA_VERSION);
        for (int i = 0; i < hr_cache.entry_count && copy_count < AUTO_HR_MAX_ENTRIES; i++) {
            int16_t idx = (start_idx + i) % AUTO_HR_MAX_ENTRIES;
            if (hr_cache.entries[idx].utc_sec > 0) {
                auto_sram->hr_entries[copy_count] = hr_cache.entries[idx];
                /* 旧版本数据（v2.3及以下）没有ts_source字段，显式标记为UNKNOWN */
                if (is_old_version) {
                    auto_sram->hr_entries[copy_count].ts_source = TS_SOURCE_UNKNOWN;
                    printf("[HEALTH_READER] auto_hr[%d] old_ver fallback: ts_source=UNKNOWN\r\n", copy_count);
                }
                copy_count++;
            }
        }
        auto_sram->header.hr_entry_count = copy_count;
        auto_sram->header.hr_current_idx = copy_count;
        LOG_INFO("[HEALTH_READER] Auto HR: %d entries loaded to SRAM, current_idx=%d (ver=0x%04X)\r\n", copy_count, copy_count, hr_cache.version);
#if ENABLE_HEALTH_DATA_DETAIL_LOG
        for (uint16_t i = 0; i < copy_count; i++) {
            printf("[HEALTH_READER] Loaded Auto HR[%u]: utc=%lu avg=%u min=%u max=%u ts=%u\r\n",
                     i, (unsigned long)auto_sram->hr_entries[i].utc_sec,
                     (unsigned)auto_sram->hr_entries[i].avg_hr,
                     (unsigned)auto_sram->hr_entries[i].min_hr,
                     (unsigned)auto_sram->hr_entries[i].max_hr,
                     (unsigned)auto_sram->hr_entries[i].ts_source);
        }
#endif
    } else {
        LOG_INFO("[HEALTH_READER] No valid auto HR\r\n");
    }
    __DMB();
    
#if ENABLE_AUTO_SPO2_cm55
    /* 加载自动监测血氧 */
    result = user_data_read(
        USER_DATA_OFFSET_AUTO_SPO2,
        (uint8_t*)&spo2_cache,
        sizeof(auto_spo2_flash_data_t)
    );
    if (result == CY_RSLT_SUCCESS && auto_spo2_data_is_valid(&spo2_cache)) {
        spo2_cache_valid = true;
        uint16_t copy_count = 0;
        int16_t start_idx = spo2_cache.current_idx - spo2_cache.entry_count;
        if (start_idx < 0) start_idx += AUTO_SPO2_MAX_ENTRIES;
        bool is_old_version = (spo2_cache.version < HEALTH_DATA_VERSION);
        for (int i = 0; i < spo2_cache.entry_count && copy_count < AUTO_SPO2_MAX_ENTRIES; i++) {
            int16_t idx = (start_idx + i) % AUTO_SPO2_MAX_ENTRIES;
            if (spo2_cache.entries[idx].utc_sec > 0) {
                auto_sram->spo2_entries[copy_count] = spo2_cache.entries[idx];
                /* 旧版本数据（v2.3及以下）没有ts_source字段，显式标记为UNKNOWN */
                if (is_old_version) {
                    auto_sram->spo2_entries[copy_count].ts_source = TS_SOURCE_UNKNOWN;
                    printf("[HEALTH_READER] auto_spo2[%d] old_ver fallback: ts_source=UNKNOWN\r\n", copy_count);
                }
                copy_count++;
            }
        }
        auto_sram->header.spo2_entry_count = copy_count;
        auto_sram->header.spo2_current_idx = copy_count;
        LOG_INFO("[HEALTH_READER] Auto SpO2: %d entries loaded to SRAM, current_idx=%d (ver=0x%04X)\r\n", copy_count, copy_count, spo2_cache.version);
#if ENABLE_HEALTH_DATA_DETAIL_LOG
        for (uint16_t i = 0; i < copy_count; i++) {
            printf("[HEALTH_READER] Loaded Auto SpO2[%u]: utc=%lu value=%u ts=%u\r\n",
                     i, (unsigned long)auto_sram->spo2_entries[i].utc_sec,
                     (unsigned)auto_sram->spo2_entries[i].spo2_value,
                     (unsigned)auto_sram->spo2_entries[i].ts_source);
        }
#endif
    } else {
        LOG_INFO("[HEALTH_READER] No valid auto SpO2\r\n");
    }
    __DMB();
#endif
    
    /* ===== 3. 加载步数 ===== */
    cy_rslt_t step_result = step_history_load_from_flash();
    if (step_result == CY_RSLT_SUCCESS) {
        LOG_INFO("[HEALTH_READER] Steps loaded OK\r\n");
    }
    
    uint32_t end_tick = get_timestamp_ms();
    LOG_INFO("[HEALTH_READER] Load complete in %lu ms\r\n", end_tick - start_tick);
    return CY_RSLT_SUCCESS;
}
