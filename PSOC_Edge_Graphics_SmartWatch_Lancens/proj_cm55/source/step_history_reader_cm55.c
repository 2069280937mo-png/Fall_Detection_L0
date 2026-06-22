/*******************************************************************************
 * @file        step_history_reader_cm55.c
 * @brief       CM55 步数历史数据读取模块实现 v3.0
 * @author      liangxiaohu
 * @version     3.0.0
 * @date        2026-04-29
 *
 * @details     v3.0.0: 重构为 7 天×24 小时完整小时明细
 *              - SRAM 存 168 条小时明细（带 UTC 时间戳）
 *              - 取消 daily_summary 和按天归档
 *              - Flash 改为环形缓冲区，与 HR/SpO2 对齐
 *              - 上报遍历全部 168 条有效数据
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#include "main.h"
#include "step_history_reader_cm55.h"
#include "sram_manager.h"
#include "user_data_storage.h"
#include "user_data_layout.h"
#include "health_data_flash_types.h"
#include "sensor_data_reader_cm55.h"
#include "utc_time_shared.h"

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <cmsis_compiler.h>
#include "cy_rtc.h"

#include "FreeRTOS.h"
#include "task.h"
#include "log_control.h"

/*******************************************************************************
 * Macros
 ******************************************************************************/

/*******************************************************************************
 * Local Variables
 ******************************************************************************/

/* SRAM 步数历史区指针 (CM55 独占管理) */
static step_history_sram_t *step_history_sram = NULL;

/* 本地缓存 */
static steps_flash_data_t flash_cache = {0};
static bool flash_cache_valid = false;

/* Flash 读写缓冲区（放到 SOCMEM_RAM，避免占用栈） */
static steps_flash_data_t s_flash_step_data CY_SECTION(".cy_socmem_data");

/* 当前日期/时间缓存 */
static struct {
    uint16_t year;
    uint8_t  month;
    uint8_t  day;
    uint8_t  hour;
} current_datetime = {0};

/* 今日步数缓存 */
static uint32_t today_steps = 0;

/* 上次读取的实时步数，用于增量累加 */
static uint32_t last_realtime_steps = 0;

/* 上次更新 tick */
static uint32_t last_update_tick = 0;

/*******************************************************************************
 * Static Function Prototypes
 ******************************************************************************/

static void step_history_get_rtc_datetime(uint16_t *year, uint8_t *month, uint8_t *day, uint8_t *hour);
static uint32_t calc_checksum(const void *data, size_t size);
static bool verify_flash_data(const steps_flash_data_t *data);
static uint32_t datetime_to_timestamp(uint16_t year, uint8_t month, uint8_t day);
static uint32_t get_hour_start_timestamp(uint16_t year, uint8_t month, uint8_t day, uint8_t hour);
static void step_history_slide_window_if_needed(void);
static void step_history_init_empty(void);

/*******************************************************************************
 * Function Definitions
 ******************************************************************************/

/*******************************************************************************
 * @fn          static void step_history_get_rtc_datetime(...)
 ******************************************************************************/
static void step_history_get_rtc_datetime(uint16_t *year, uint8_t *month, uint8_t *day, uint8_t *hour)
{
    cy_stc_rtc_config_t rtc_time;
    Cy_RTC_GetDateAndTime(&rtc_time);
    *year = (uint16_t)(rtc_time.year + 2000U);
    *month = (uint8_t)rtc_time.month;
    *day = (uint8_t)rtc_time.date;
    *hour = (uint8_t)rtc_time.hour;
}

/*******************************************************************************
 * @fn          static uint32_t calc_checksum(...)
 ******************************************************************************/
static uint32_t calc_checksum(const void *data, size_t size)
{
    const uint8_t *bytes = (const uint8_t *)data;
    uint32_t checksum = 0;
    for (size_t i = 0; i < size; i++) {
        checksum += bytes[i];
    }
    return checksum;
}

/*******************************************************************************
 * @fn          static bool verify_flash_data(...)
 ******************************************************************************/
static bool verify_flash_data(const steps_flash_data_t *data)
{
    if (data == NULL) {
        return false;
    }
    if (data->magic != STEPS_FLASH_MAGIC) {
        LOG_INFO("[STEP_READER] Flash magic mismatch: 0x%08lX != 0x%08lX\r\n",
               (unsigned long)data->magic, (unsigned long)STEPS_FLASH_MAGIC);
        return false;
    }
    if (data->version != HEALTH_DATA_VERSION) {
        LOG_INFO("[STEP_READER] Flash version mismatch: 0x%04X != 0x%04X\r\n",
               data->version, HEALTH_DATA_VERSION);
        return false;
    }
    if (data->entry_count > STEPS_HOURLY_ENTRIES) {
        LOG_INFO("[STEP_READER] Flash entry_count invalid: %u\r\n", (unsigned)data->entry_count);
        return false;
    }

    uint32_t calc_sum = calc_checksum(data, sizeof(steps_flash_data_t) - sizeof(data->checksum) - sizeof(data->reserved2));
    if (calc_sum != data->checksum) {
        LOG_INFO("[STEP_READER] Flash checksum mismatch: calc=0x%08lX, stored=0x%08lX\r\n",
               (unsigned long)calc_sum, (unsigned long)data->checksum);
        return false;
    }
    return true;
}

/*******************************************************************************
 * @fn          static uint32_t datetime_to_timestamp(...)
 ******************************************************************************/
static uint32_t datetime_to_timestamp(uint16_t year, uint8_t month, uint8_t day)
{
    struct tm timeinfo = {0};
    timeinfo.tm_year = year - 1900;
    timeinfo.tm_mon = month - 1;
    timeinfo.tm_mday = day;
    timeinfo.tm_hour = 0;
    timeinfo.tm_min = 0;
    timeinfo.tm_sec = 0;
    return (uint32_t)rtc_to_epoch(&timeinfo);
}

/*******************************************************************************
 * @fn          static uint32_t get_hour_start_timestamp(...)
 ******************************************************************************/
static uint32_t get_hour_start_timestamp(uint16_t year, uint8_t month, uint8_t day, uint8_t hour)
{
    return datetime_to_timestamp(year, month, day) + (uint32_t)hour * 3600U;
}

/*******************************************************************************
 * @fn          static uint32_t get_current_utc_hour_start(void)
 * @brief       获取当前 UTC 小时起始时间戳
 * @details     优先从 SRAM UTC 区 + RTC 本地时间推算，未初始化时回退到本地时间
 ******************************************************************************/
static uint32_t get_current_utc_hour_start(void)
{
    sram_utc_time_t *utc = (sram_utc_time_t *)SRAM_GET_ADDR(SRAM_OFFSET_UTC_TIME);
    if (utc_time_is_valid(utc)) {
        int16_t tz_offset = utc_time_get_timezone_offset(utc);
        cy_stc_rtc_config_t rtc;
        Cy_RTC_GetDateAndTime(&rtc);
        uint32_t local_midnight = datetime_to_timestamp(
            (uint16_t)(rtc.year + 2000U), rtc.month, rtc.date);
        uint32_t local_sec = (uint32_t)rtc.hour * 3600U
                           + (uint32_t)rtc.min * 60U
                           + rtc.sec;
        uint32_t utc_sec = (local_midnight - (uint32_t)tz_offset) + local_sec;
        return (utc_sec / 3600U) * 3600U;
    }
    /* Fallback: 未联网/无 UTC 区，用本地小时起始（tz_offset=0 时等价） */
    return get_hour_start_timestamp(current_datetime.year,
                                    current_datetime.month,
                                    current_datetime.day,
                                    current_datetime.hour);
}

/*******************************************************************************
 * @fn          static void get_local_day_range_utc(...)
 * @brief       将本地日期转换为对应的 UTC 时间范围
 * @param[in]   year, month, day   本地日期
 * @param[out]  start_utc, end_utc 该本地日期 00:00~24:00 对应的 UTC 秒数
 ******************************************************************************/
static void get_local_day_range_utc(uint16_t year, uint8_t month, uint8_t day,
                                     uint32_t *start_utc, uint32_t *end_utc)
{
    sram_utc_time_t *utc = (sram_utc_time_t *)SRAM_GET_ADDR(SRAM_OFFSET_UTC_TIME);
    uint32_t local_midnight = datetime_to_timestamp(year, month, day);
    if (utc_time_is_valid(utc)) {
        int16_t tz_offset = utc_time_get_timezone_offset(utc);
        *start_utc = local_midnight - (uint32_t)tz_offset;
    } else {
        *start_utc = local_midnight;  /* tz_offset=0，本地时间即 UTC */
    }
    *end_utc = *start_utc + 86400U;
}

/*******************************************************************************
 * @fn          static void step_history_init_empty(void)
 ******************************************************************************/
static void step_history_init_empty(void)
{
    if (step_history_sram == NULL) {
        return;
    }
    memset(step_history_sram, 0, sizeof(step_history_sram_t));
    step_history_sram->header.magic = STEP_HISTORY_MAGIC_VALID;
    step_history_sram->header.version = STEP_HISTORY_VERSION;
    step_history_sram->header.entry_count = 0;
    step_history_sram->header.current_hour = 0;
    for (int i = 0; i < STEP_HISTORY_MAX_ENTRIES; i++) {
        hourly_step_entry_init_empty(&step_history_sram->entries[i]);
    }
    today_steps = 0;
    last_realtime_steps = 0;
}

/*******************************************************************************
 * @fn          static void step_history_slide_window_if_needed(void)
 * @brief       当 entry_count 满 168 时，丢弃最旧的 24 条（一整天）
 ******************************************************************************/
static void step_history_slide_window_if_needed(void)
{
    if (step_history_sram == NULL) {
        return;
    }
    if (step_history_sram->header.entry_count < STEP_HISTORY_MAX_ENTRIES) {
        return;
    }

    /* 满了，丢弃最早的 24 条（一整天） */
    int keep = STEP_HISTORY_MAX_ENTRIES - STEP_HISTORY_HOURS_PER_DAY; /* 144 */
    memmove(&step_history_sram->entries[0],
            &step_history_sram->entries[STEP_HISTORY_HOURS_PER_DAY],
            keep * sizeof(sram_hourly_step_entry_t));

    /* 清空腾出来的 24 个位置 */
    for (int i = keep; i < STEP_HISTORY_MAX_ENTRIES; i++) {
        hourly_step_entry_init_empty(&step_history_sram->entries[i]);
    }

    step_history_sram->header.entry_count = keep;

    LOG_INFO("[STEP_READER] Slide window: dropped oldest 24 entries, keep=%d\r\n", keep);
}

/*******************************************************************************
 * @fn          cy_rslt_t step_history_reader_init(void)
 ******************************************************************************/
cy_rslt_t step_history_reader_init(void)
{
    LOG_INFO("[STEP_READER] Initializing v3.0 (7-day hourly)...\r\n");

    /* 清空本地缓存 */
    memset(&flash_cache, 0, sizeof(flash_cache));
    flash_cache_valid = false;
    today_steps = 0;
    last_realtime_steps = 0;
    last_update_tick = 0;
    memset(&current_datetime, 0, sizeof(current_datetime));

    /* 获取 SRAM 步数历史区指针 */
    step_history_sram = step_history_get_sram_ptr();
    if (step_history_sram == NULL) {
        LOG_ERROR("[STEP_READER] ERROR: Failed to get SRAM pointer\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    LOG_INFO("[STEP_READER] Init OK, history SRAM: 0x%08lX, size=%lu\r\n",
           (unsigned long)step_history_sram, (unsigned long)sizeof(step_history_sram_t));

    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          uint32_t step_history_get_realtime_steps(void)
 ******************************************************************************/
uint32_t step_history_get_realtime_steps(void)
{
    return sensor_data_get_step_count();
}

/*******************************************************************************
 * @fn          static void step_history_check_datetime_change(void)
 ******************************************************************************/
static void step_history_check_datetime_change(void)
{
    uint16_t rtc_year;
    uint8_t rtc_month, rtc_day, rtc_hour;
    step_history_get_rtc_datetime(&rtc_year, &rtc_month, &rtc_day, &rtc_hour);

    /* 拦截 RTC 默认值 */
    if (rtc_year == 2026 && rtc_month == 1 && rtc_day == 1) {
        LOG_WARNING("[STEP_READER] RTC default date detected, clearing step history\r\n");
        step_history_init_empty();
        current_datetime.year = rtc_year;
        current_datetime.month = rtc_month;
        current_datetime.day = rtc_day;
        current_datetime.hour = rtc_hour;
        __DMB();
        return;
    }

    if (step_history_sram->header.entry_count == 0) {
        /* 首次初始化 */
        step_history_init_empty();
        current_datetime.year = rtc_year;
        current_datetime.month = rtc_month;
        current_datetime.day = rtc_day;
        current_datetime.hour = rtc_hour;
        return;
    }

    /* 检测 RTC 倒退 */
    uint32_t rtc_days = (uint32_t)rtc_year * 360U + (uint32_t)rtc_month * 30U + rtc_day;
    uint32_t curr_days = (uint32_t)current_datetime.year * 360U +
                         (uint32_t)current_datetime.month * 30U + current_datetime.day;

    if (rtc_days < curr_days) {
        LOG_WARNING("[STEP_READER] RTC date earlier than current, clearing step history\r\n");
        step_history_init_empty();
        current_datetime.year = rtc_year;
        current_datetime.month = rtc_month;
        current_datetime.day = rtc_day;
        current_datetime.hour = rtc_hour;
        __DMB();
        return;
    }

    /* 更新本地日期缓存（供 today_steps 等显示函数使用） */
    if (rtc_year != current_datetime.year || rtc_month != current_datetime.month ||
        rtc_day != current_datetime.day || rtc_hour != current_datetime.hour) {
        LOG_INFO("[STEP_READER] Date/Time update: %04d-%02d-%02d %02d:00\r\n",
               rtc_year, rtc_month, rtc_day, rtc_hour);
        current_datetime.year = rtc_year;
        current_datetime.month = rtc_month;
        current_datetime.day = rtc_day;
        current_datetime.hour = rtc_hour;
    }
    __DMB();
}

/*******************************************************************************
 * @fn          void step_history_update_realtime_steps(uint32_t steps)
 ******************************************************************************/
void step_history_update_realtime_steps(uint32_t steps)
{
    if (step_history_sram == NULL) {
        return;
    }

    /* 检查 SRAM 是否有效 */
    if (!step_history_is_valid(step_history_sram)) {
        LOG_WARNING("[STEP_READER] WARNING: SRAM invalid, reinitializing\r\n");
        step_history_init_empty();
        step_history_get_rtc_datetime(&current_datetime.year, &current_datetime.month,
                                       &current_datetime.day, &current_datetime.hour);
        last_realtime_steps = steps;
    }

    /* 检查 RTC 异常，更新本地日期缓存 */
    step_history_check_datetime_change();

    /* 使用 UTC 小时起始作为时间戳 */
    uint32_t current_hour_ts = get_current_utc_hour_start();

    /* 确定当前操作的 entry */
    sram_hourly_step_entry_t *hour_entry = NULL;
    bool is_new_hour = false;

    if (step_history_sram->header.entry_count == 0) {
        /* 第一条数据 */
        hour_entry = &step_history_sram->entries[0];
        hour_entry->start_time_sec = current_hour_ts;
        hour_entry->steps = 0;
        hour_entry->distance_m = 0;
        hour_entry->calories = 0;
        hour_entry->flags = 0x01;
        step_history_sram->header.entry_count = 1;
        is_new_hour = true;
    } else {
        /* 检查最后一个 entry 是否属于当前小时 */
        int last_idx = step_history_sram->header.entry_count - 1;
        sram_hourly_step_entry_t *last_entry = &step_history_sram->entries[last_idx];

        if (last_entry->start_time_sec == current_hour_ts) {
            /* 同一小时，继续累加 */
            hour_entry = last_entry;
        } else {
            /* 新的小时（或跨天），需要新增 entry */
            step_history_slide_window_if_needed();

            int new_idx = step_history_sram->header.entry_count;
            hour_entry = &step_history_sram->entries[new_idx];
            hour_entry->start_time_sec = current_hour_ts;
            hour_entry->steps = 0;
            hour_entry->distance_m = 0;
            hour_entry->calories = 0;
            hour_entry->flags = 0x01;
            step_history_sram->header.entry_count++;
            is_new_hour = true;
        }
    }

    /* 增量累加 */
    if (steps >= last_realtime_steps) {
        uint32_t delta = steps - last_realtime_steps;
        if (delta > 0) {
            hour_entry->steps += (uint16_t)delta;
            hour_entry->flags |= STEP_FLAG_DIRTY;
            last_realtime_steps = steps;
        }
    } else {
        /* 实时步数回退（传感器重置），只更新 baseline */
        LOG_INFO("[STEP_READER] Realtime steps rolled back: %lu -> %lu\r\n",
               (unsigned long)last_realtime_steps, (unsigned long)steps);
        last_realtime_steps = steps;
    }

    /* 重新计算当前小时的 distance 和 calories */
    uint32_t hsteps = hour_entry->steps;
    hour_entry->distance_m = (uint16_t)((hsteps * 7) / 10);
    hour_entry->calories = (uint16_t)((hsteps * 4) / 100);

    /* 更新今日总步数缓存（按本地日期对应的 UTC 范围过滤） */
    today_steps = 0;
    uint32_t day_start_utc, day_end_utc;
    get_local_day_range_utc(current_datetime.year, current_datetime.month,
                            current_datetime.day, &day_start_utc, &day_end_utc);
    for (int i = 0; i < step_history_sram->header.entry_count; i++) {
        sram_hourly_step_entry_t *e = &step_history_sram->entries[i];
        if (hourly_step_entry_is_valid(e)) {
            if (e->start_time_sec >= day_start_utc && e->start_time_sec < day_end_utc) {
                today_steps += e->steps;
            }
        }
    }

    __DMB();

    LOG_INFO("[STEP_READER] Updated hour[%02d] ts=%lu: steps=%u, dist=%u, cal=%u, today=%lu (new=%d)\r\n",
           current_datetime.hour, (unsigned long)current_hour_ts,
           hour_entry->steps, hour_entry->distance_m,
           hour_entry->calories, (unsigned long)today_steps, is_new_hour ? 1 : 0);
}

/*******************************************************************************
 * @fn          void step_history_task_handler(void)
 ******************************************************************************/
void step_history_task_handler(void)
{
    static uint32_t s_last_tick = 0;
    uint32_t current_tick = xTaskGetTickCount();

    /* 每秒更新一次 */
    if ((current_tick - s_last_tick) >= pdMS_TO_TICKS(1000)) {
        s_last_tick = current_tick;

        uint32_t realtime_steps = step_history_get_realtime_steps();
        step_history_update_realtime_steps(realtime_steps);
    }
}



/*******************************************************************************
 * @fn          cy_rslt_t step_history_load_from_flash(void)
 ******************************************************************************/
cy_rslt_t step_history_load_from_flash(void)
{
    cy_rslt_t result;
    memset(&s_flash_step_data, 0, sizeof(s_flash_step_data));

    LOG_INFO("[STEP_READER] Loading step history from Flash (v3.0 ring buffer)...\r\n");

    /* 获取 SRAM 指针 */
    if (step_history_sram == NULL) {
        step_history_sram = step_history_get_sram_ptr();
        if (step_history_sram == NULL) {
            LOG_ERROR("[STEP_READER] ERROR: SRAM not available\r\n");
            return CY_RSLT_TYPE_ERROR;
        }
    }

    /* 从 Flash 读取数据 */
    result = user_data_read(
        USER_DATA_OFFSET_CM33NS_STEPS,
        (uint8_t *)&s_flash_step_data,
        sizeof(steps_flash_data_t)
    );

    if (result != CY_RSLT_SUCCESS) {
        LOG_INFO("[STEP_READER] Flash read failed: %d, initializing empty\r\n", result);
        goto init_empty;
    }

    /* 验证数据有效性 */
    if (!verify_flash_data(&s_flash_step_data)) {
        LOG_INFO("[STEP_READER] Flash data invalid, initializing empty\r\n");
        goto init_empty;
    }

    LOG_INFO("[STEP_READER] Flash data VALID, entries: %u, current_idx: %u\r\n",
           (unsigned)s_flash_step_data.entry_count, (unsigned)s_flash_step_data.current_idx);

    /* 保存到本地缓存 */
    memcpy(&flash_cache, &s_flash_step_data, sizeof(flash_cache));
    flash_cache_valid = true;

    /* 初始化 SRAM 区域 */
    step_history_init_empty();

    /* 将 Flash 环形缓冲区数据按时间正序恢复到 SRAM */
    uint16_t flash_count = s_flash_step_data.entry_count;
    if (flash_count > STEPS_HOURLY_ENTRIES) {
        flash_count = STEPS_HOURLY_ENTRIES;
    }

    uint16_t sram_idx = 0;
    if (flash_count > 0) {
        if (flash_count < STEPS_HOURLY_ENTRIES) {
            /* 未满，直接顺序拷贝 */
            for (int i = 0; i < flash_count && sram_idx < STEP_HISTORY_MAX_ENTRIES; i++) {
                flash_hourly_step_entry_t *f = &s_flash_step_data.entries[i];
                if (f->start_time_sec == 0) continue;
                sram_hourly_step_entry_t *s = &step_history_sram->entries[sram_idx];
                s->start_time_sec = f->start_time_sec;
                s->steps = f->steps;
                s->distance_m = (uint16_t)(((uint32_t)f->distance_km_10x * 100U) / 10U);
                s->calories = (uint16_t)(((uint32_t)f->calories_10x) / 10U);
                s->flags = f->flags;
                sram_idx++;
            }
        } else {
            /* 已满，current_idx 指向最旧的数据 */
            uint16_t idx = s_flash_step_data.current_idx;
            for (int i = 0; i < STEPS_HOURLY_ENTRIES && sram_idx < STEP_HISTORY_MAX_ENTRIES; i++) {
                flash_hourly_step_entry_t *f = &s_flash_step_data.entries[idx];
                if (f->start_time_sec > 0) {
                    sram_hourly_step_entry_t *s = &step_history_sram->entries[sram_idx];
                    s->start_time_sec = f->start_time_sec;
                    s->steps = f->steps;
                    s->distance_m = (uint16_t)(((uint32_t)f->distance_km_10x * 100U) / 10U);
                    s->calories = (uint16_t)(((uint32_t)f->calories_10x) / 10U);
                    s->flags = f->flags;
                    sram_idx++;
                }
                idx = (idx + 1) % STEPS_HOURLY_ENTRIES;
            }
        }
    }

    step_history_sram->header.entry_count = sram_idx;

    /* 获取当前 RTC 时间 */
    step_history_get_rtc_datetime(&current_datetime.year, &current_datetime.month,
                                   &current_datetime.day, &current_datetime.hour);

    /* 重新计算今日总步数 */
    today_steps = 0;
    uint32_t today_ts = datetime_to_timestamp(current_datetime.year,
                                               current_datetime.month,
                                               current_datetime.day);
    for (int i = 0; i < step_history_sram->header.entry_count; i++) {
        sram_hourly_step_entry_t *e = &step_history_sram->entries[i];
        if (hourly_step_entry_is_valid(e)) {
            if (e->start_time_sec >= today_ts && e->start_time_sec < (today_ts + 86400U)) {
                today_steps += e->steps;
            }
        }
    }
    last_realtime_steps = today_steps;

    __DMB();

    LOG_INFO("[STEP_READER] Loaded %u entries from Flash to SRAM\r\n", (unsigned)sram_idx);
#if ENABLE_HEALTH_DATA_DETAIL_LOG
    for (int i = 0; i < step_history_sram->header.entry_count; i++) {
        sram_hourly_step_entry_t *e = &step_history_sram->entries[i];
        if (hourly_step_entry_is_valid(e)) {
            printf("[STEP_READER] Load[%03d]: ts=%lu steps=%u dist_m=%u cal=%u\r\n",
                     i, (unsigned long)e->start_time_sec,
                     (unsigned)e->steps,
                     (unsigned)e->distance_m,
                     (unsigned)e->calories);
        }
    }
#endif
    return CY_RSLT_SUCCESS;

init_empty:
    step_history_init_empty();
    step_history_get_rtc_datetime(&current_datetime.year, &current_datetime.month,
                                   &current_datetime.day, &current_datetime.hour);
    today_steps = 0;
    last_realtime_steps = 0;

    __DMB();

    LOG_INFO("[STEP_READER] Initialized empty step history in SRAM\r\n");
    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          cy_rslt_t step_history_save_to_flash(void)
 ******************************************************************************/
cy_rslt_t step_history_save_to_flash(void)
{
    cy_rslt_t result;
    memset(&s_flash_step_data, 0, sizeof(s_flash_step_data));

    LOG_INFO("\r\n[STEP_READER] ===== Saving step history to Flash (v3.0) =====\r\n");

    if (step_history_sram == NULL) {
        LOG_ERROR("[STEP_READER] ERROR: SRAM not available\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    /* 保存前先从实时区拉取最新步数 */
    uint32_t realtime_steps = step_history_get_realtime_steps();
    step_history_update_realtime_steps(realtime_steps);

    /* 验证 SRAM 数据有效性 */
    if (!step_history_is_valid(step_history_sram)) {
        LOG_WARNING("[STEP_READER] WARNING: SRAM data invalid\r\n");
        if (!flash_cache_valid) {
            LOG_ERROR("[STEP_READER] ERROR: No valid data to save\r\n");
            return CY_RSLT_TYPE_ERROR;
        }
        memcpy(&s_flash_step_data, &flash_cache, sizeof(s_flash_step_data));
        LOG_INFO("[STEP_READER] Using cached data\r\n");
    } else {
        /* 以缓存为基准，或初始化新结构 */
        if (flash_cache_valid) {
            memcpy(&s_flash_step_data, &flash_cache, sizeof(s_flash_step_data));
        } else {
            s_flash_step_data.magic = STEPS_FLASH_MAGIC;
            s_flash_step_data.version = HEALTH_DATA_VERSION;
            s_flash_step_data.current_idx = 0;
            s_flash_step_data.entry_count = 0;
        }

        /* 将 SRAM 条目同步到 Flash 环形缓冲区 */
        for (int i = 0; i < step_history_sram->header.entry_count; i++) {
            sram_hourly_step_entry_t *sram_entry = &step_history_sram->entries[i];
            if (!hourly_step_entry_is_valid(sram_entry)) {
                continue;
            }

            uint32_t ts = sram_entry->start_time_sec;
            int found_idx = -1;

            /* 在 Flash 中查找同时间戳条目 */
            for (int j = 0; j < STEPS_HOURLY_ENTRIES; j++) {
                if (s_flash_step_data.entries[j].start_time_sec == ts) {
                    found_idx = j;
                    break;
                }
            }

            flash_hourly_step_entry_t *flash_entry;
            if (found_idx >= 0) {
                /* 覆盖更新 */
                flash_entry = &s_flash_step_data.entries[found_idx];
            } else {
                /* 追加到 current_idx */
                uint16_t idx = s_flash_step_data.current_idx;
                flash_entry = &s_flash_step_data.entries[idx];
                s_flash_step_data.current_idx = (idx + 1) % STEPS_HOURLY_ENTRIES;
                if (s_flash_step_data.entry_count < STEPS_HOURLY_ENTRIES) {
                    s_flash_step_data.entry_count++;
                }
            }

            flash_entry->start_time_sec = ts;
            flash_entry->steps = sram_entry->steps;
            flash_entry->distance_km_10x = (uint16_t)(sram_entry->distance_m / 100);
            flash_entry->calories_10x = (uint16_t)(sram_entry->calories * 10);
            flash_entry->flags = sram_entry->flags;
            flash_entry->reserved = 0;
        }

        LOG_INFO("[STEP_READER] Synced %d SRAM entries to Flash ring buffer\r\n",
               step_history_sram->header.entry_count);

#if ENABLE_HEALTH_DATA_DETAIL_LOG
        for (int i = 0; i < STEPS_HOURLY_ENTRIES; i++) {
            flash_hourly_step_entry_t *e = &s_flash_step_data.entries[i];
            if (e->start_time_sec > 0) {
                printf("[STEP_READER] Flash[%03d]: ts=%lu steps=%u cal_10x=%u dist_km_10x=%u\r\n",
                     i, (unsigned long)e->start_time_sec,
                     (unsigned)e->steps,
                     (unsigned)e->calories_10x,
                     (unsigned)e->distance_km_10x);
            }
        }
#endif

        /* 计算校验和 */
        s_flash_step_data.checksum = calc_checksum(&s_flash_step_data,
            sizeof(s_flash_step_data) - sizeof(s_flash_step_data.checksum) - sizeof(s_flash_step_data.reserved2));

        /* 更新本地缓存 */
        memcpy(&flash_cache, &s_flash_step_data, sizeof(flash_cache));
        flash_cache_valid = true;
    }

    /* 写入 Flash */
    LOG_INFO("[STEP_READER] Writing to Flash offset 0x%04X, size=%d bytes...\r\n",
           USER_DATA_OFFSET_CM33NS_STEPS, (int)sizeof(steps_flash_data_t));

    result = user_data_write(
        USER_DATA_OFFSET_CM33NS_STEPS,
        (uint8_t *)&s_flash_step_data,
        sizeof(steps_flash_data_t)
    );

    if (result == CY_RSLT_SUCCESS) {
        LOG_INFO("[STEP_READER] Step history saved to Flash OK\r\n");
    } else {
        LOG_ERROR("[STEP_READER] ERROR: Failed to save to Flash: %d\r\n", result);
    }

    LOG_INFO("[STEP_READER] ===== Save complete =====\r\n\r\n");
    return result;
}

/*******************************************************************************
 * @fn          cy_rslt_t step_history_get_hourly_entries(...)
 ******************************************************************************/
cy_rslt_t step_history_get_hourly_entries(sram_hourly_step_entry_t *buffer, uint8_t *count)
{
    if (buffer == NULL || count == NULL) {
        return CY_RSLT_TYPE_ERROR;
    }
    if (step_history_sram == NULL) {
        *count = 0;
        return CY_RSLT_TYPE_ERROR;
    }
    if (!step_history_is_valid(step_history_sram)) {
        *count = 0;
        return CY_RSLT_TYPE_ERROR;
    }

    uint8_t requested = *count;
    if (requested > step_history_sram->header.entry_count) {
        requested = step_history_sram->header.entry_count;
    }

    /* 返回最近 N 条（时间正序） */
    int start = step_history_sram->header.entry_count - requested;
    if (start < 0) start = 0;

    uint8_t actual = 0;
    for (int i = start; i < step_history_sram->header.entry_count; i++) {
        buffer[actual] = step_history_sram->entries[i];
        actual++;
    }
    *count = actual;
    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          uint32_t step_history_get_today_steps(void)
 ******************************************************************************/
uint32_t step_history_get_today_steps(void)
{
    if (step_history_sram == NULL) {
        return 0;
    }
    if (!step_history_is_valid(step_history_sram)) {
        return 0;
    }

    uint32_t total = 0;
    uint32_t day_start_utc, day_end_utc;
    get_local_day_range_utc(current_datetime.year, current_datetime.month,
                            current_datetime.day, &day_start_utc, &day_end_utc);
    for (int i = 0; i < step_history_sram->header.entry_count; i++) {
        sram_hourly_step_entry_t *e = &step_history_sram->entries[i];
        if (hourly_step_entry_is_valid(e)) {
            if (e->start_time_sec >= day_start_utc && e->start_time_sec < day_end_utc) {
                total += e->steps;
            }
        }
    }
    return total;
}

/*******************************************************************************
 * @fn          uint32_t step_history_get_steps_by_day(uint8_t day_offset)
 ******************************************************************************/
uint32_t step_history_get_steps_by_day(uint8_t day_offset)
{
    if (day_offset >= STEP_HISTORY_SUMMARY_DAYS) {
        return 0;
    }
    if (step_history_sram == NULL) {
        return 0;
    }
    if (!step_history_is_valid(step_history_sram)) {
        return 0;
    }

    uint32_t target_local_ts = datetime_to_timestamp(current_datetime.year,
                                                      current_datetime.month,
                                                      current_datetime.day)
                               - (uint32_t)day_offset * 86400U;
    uint32_t target_start_utc, target_end_utc;
    sram_utc_time_t *utc = (sram_utc_time_t *)SRAM_GET_ADDR(SRAM_OFFSET_UTC_TIME);
    if (utc_time_is_valid(utc)) {
        int16_t tz_offset = utc_time_get_timezone_offset(utc);
        target_start_utc = target_local_ts - (uint32_t)tz_offset;
    } else {
        target_start_utc = target_local_ts;
    }
    target_end_utc = target_start_utc + 86400U;

    uint32_t total = 0;
    for (int i = 0; i < step_history_sram->header.entry_count; i++) {
        sram_hourly_step_entry_t *e = &step_history_sram->entries[i];
        if (hourly_step_entry_is_valid(e)) {
            if (e->start_time_sec >= target_start_utc && e->start_time_sec < target_end_utc) {
                total += e->steps;
            }
        }
    }
    return total;
}

/*******************************************************************************
 * @fn          int step_history_get_daily_summary(...)
 ******************************************************************************/
int step_history_get_daily_summary(step_history_daily_export_t *buffer, int max_days)
{
    if (buffer == NULL || max_days <= 0) {
        return -1;
    }
    if (step_history_sram == NULL) {
        return 0;
    }
    if (!step_history_is_valid(step_history_sram)) {
        return 0;
    }

    /* 只返回当天的汇总（按需求 UI 不显示前 6 天历史） */
    if (max_days > 0) {
        buffer[0].year = current_datetime.year;
        buffer[0].month = current_datetime.month;
        buffer[0].day = current_datetime.day;
        buffer[0].step_count = step_history_get_today_steps();
        buffer[0].distance_m = 0;
        buffer[0].calories = 0;

        uint32_t day_start_utc, day_end_utc;
        get_local_day_range_utc(current_datetime.year, current_datetime.month,
                                current_datetime.day, &day_start_utc, &day_end_utc);
        for (int i = 0; i < step_history_sram->header.entry_count; i++) {
            sram_hourly_step_entry_t *e = &step_history_sram->entries[i];
            if (hourly_step_entry_is_valid(e) &&
                e->start_time_sec >= day_start_utc &&
                e->start_time_sec < day_end_utc) {
                buffer[0].distance_m += e->distance_m;
                buffer[0].calories += e->calories;
            }
        }
        return 1;
    }
    return 0;
}

/*******************************************************************************
 * @fn          int step_history_get_report_data(...)
 ******************************************************************************/
int step_history_get_report_data(step_history_report_entry_t *buffer, int max_entries,
                                  uint32_t after_time_sec)
{
    (void)after_time_sec;  /* 不再使用，改用 dirty bit 检测变化 */

    if (buffer == NULL || max_entries <= 0) {
        return -1;
    }
    if (step_history_sram == NULL) {
        return 0;
    }
    if (!step_history_is_valid(step_history_sram)) {
        return 0;
    }

    int count = 0;

    /* 遍历 SRAM 中所有有效条目，只上报有变化（dirty）的数据 */
    for (int i = 0; i < step_history_sram->header.entry_count && count < max_entries; i++) {
        sram_hourly_step_entry_t *entry = &step_history_sram->entries[i];
        if (!hourly_step_entry_is_valid(entry)) {
            continue;
        }

        /* 方案 B：只上报步数有变化的条目 */
        if ((entry->flags & STEP_FLAG_DIRTY) == 0) {
            continue;
        }

        buffer[count].start_time_sec = entry->start_time_sec;
        buffer[count].steps = entry->steps;
        buffer[count].distance_km_10x = (uint16_t)(entry->distance_m / 100);
        buffer[count].calories_10x = (uint16_t)(entry->calories * 10);
        buffer[count].hour = (uint8_t)((entry->start_time_sec % 86400U) / 3600U);
        count++;

        /* CM55 侧清除 dirty 标记（total 模式幂等，无需等 WiFi 确认） */
        entry->flags &= ~STEP_FLAG_DIRTY;
    }

    return count;
}

/*******************************************************************************
 * @fn          uint8_t* step_history_reader_get_sram_addr(void)
 ******************************************************************************/
uint8_t* step_history_reader_get_sram_addr(void)
{
    return sram_manager_get_step_history_addr();
}

/*******************************************************************************
 * @fn          void step_history_print_status(void)
 ******************************************************************************/
void step_history_print_status(void)
{
    if (step_history_sram == NULL) {
        LOG_INFO("[STEP_READER] SRAM not available\r\n");
        return;
    }

    LOG_INFO("========== Step History (CM55 7-Day Hourly View) ==========\r\n");

    if (!step_history_is_valid(step_history_sram)) {
        LOG_INFO("SRAM data invalid (magic=0x%04X)\r\n",
               (unsigned)step_history_sram->header.magic);
        LOG_INFO("====================================================\r\n");
        return;
    }

    LOG_INFO("Magic: 0x%04X, Version: 0x%04X\r\n",
           step_history_sram->header.magic,
           step_history_sram->header.version);
    LOG_INFO("Current hour: %d, Entry count: %d\r\n",
           step_history_sram->header.current_hour,
           step_history_sram->header.entry_count);

    LOG_INFO("--- Hourly Entries (last 48h or all if <48) ---\r\n");
    int print_start = step_history_sram->header.entry_count - 48;
    if (print_start < 0) print_start = 0;
    for (int i = print_start; i < step_history_sram->header.entry_count; i++) {
        sram_hourly_step_entry_t *entry = &step_history_sram->entries[i];
        if (hourly_step_entry_is_valid(entry)) {
            LOG_INFO("[%03d] ts=%lu steps=%u, dist=%u, cal=%u\r\n",
                   i, (unsigned long)entry->start_time_sec,
                   entry->steps, entry->distance_m, entry->calories);
        }
    }

    LOG_INFO("Today total steps: %lu\r\n", (unsigned long)step_history_get_today_steps());
    LOG_INFO("====================================================\r\n");
}
