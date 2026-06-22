/*******************************************************************************
 * @file        utc_time_shared.h
 * @brief       SRAM 共享 UTC 时间区域（CM33-CM55 双核共用）
 * @author      auto
 * @version     1.0.0
 * @date        2026-04-23
 *
 * @details     CM55 WiFi 侧将网络同步后的 UTC 时间写入 SRAM，
 *              CM33 侧读取用于心率/血氧等数据的时间戳。
 * @note        该头文件被 CM33-NS 和 CM55 同时包含，必须保持同步
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#ifndef UTC_TIME_SHARED_H_
#define UTC_TIME_SHARED_H_

#include <stdint.h>
#include <time.h>
#include "sram_layout.h"

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * UTC 时间共享区域定义
 ******************************************************************************/

#define SRAM_OFFSET_UTC_TIME        (0x0D00UL)
#define SRAM_SIZE_UTC_TIME          (8UL)

#define UTC_TIME_MAGIC_VALID        0x5554UL    /**< "UT" = UTC Time */

/**
 * @brief UTC 时间共享结构
 * 大小: 8 bytes (packed)
 */
typedef struct __attribute__((packed)) {
    uint16_t magic;              /**< 0x5554 */
    int16_t  timezone_offset_sec; /**< 时区偏移秒，如中国 UTC+8 = +28800 */
    uint32_t utc_sec;            /**< UTC epoch 秒（CM55 写入） */
} sram_utc_time_t;

/*******************************************************************************
 * Inline Functions
 ******************************************************************************/

static inline bool utc_time_is_valid(const sram_utc_time_t *utc)
{
    if (utc == NULL) return false;
    if (utc->magic != UTC_TIME_MAGIC_VALID) return false;
    if (utc->utc_sec == 0) return false;
    return true;
}

static inline void utc_time_set(sram_utc_time_t *utc, uint32_t sec, int16_t tz_offset_sec)
{
    if (utc == NULL) return;
    utc->magic = UTC_TIME_MAGIC_VALID;
    utc->utc_sec = sec;
    utc->timezone_offset_sec = tz_offset_sec;
}

static inline int16_t utc_time_get_timezone_offset(const sram_utc_time_t *utc)
{
    if (utc == NULL) return 0;
    if (utc->magic != UTC_TIME_MAGIC_VALID) return 0;
    return utc->timezone_offset_sec;
}

/**
 * @brief 检查时区偏移是否有效（仅检查 magic，不检查 utc_sec）
 * @details hibernate 唤醒后 utc_sec 可能被清零，但 timezone_offset_sec 可能仍保留
 */
static inline bool utc_time_tz_offset_is_valid(const sram_utc_time_t *utc)
{
    if (utc == NULL) return false;
    if (utc->magic != UTC_TIME_MAGIC_VALID) return false;
    return true;
}

static inline uint32_t utc_time_get_sec(const sram_utc_time_t *utc)
{
    if (utc == NULL) return 0;
    if (utc->magic != UTC_TIME_MAGIC_VALID) return 0;
    return utc->utc_sec;
}

/**
 * @brief 将 struct tm (UTC) 转换为 epoch 秒数，替代 mktime()
 * @details 不依赖环境变量或本地时区设置，纯计算实现。
 *          支持 1970-2099 年，正确处理闰年。
 *          若输入非法，返回 0。
 */
static inline time_t rtc_to_epoch(const struct tm *tm)
{
    if (tm == NULL) return (time_t)0;

    int year   = tm->tm_year + 1900;
    int month  = tm->tm_mon;   /* 0-11 */
    int day    = tm->tm_mday;  /* 1-31 */
    int hour   = tm->tm_hour;
    int minute = tm->tm_min;
    int second = tm->tm_sec;

    /* 基础范围校验 */
    if (year < 1970 || year > 2099 || month < 0 || month > 11 ||
        day < 1 || day > 31 || hour < 0 || hour > 23 ||
        minute < 0 || minute > 59 || second < 0 || second > 60) {
        return (time_t)0;
    }

    /* 每月天数校验（含闰年 2 月） */
    static const uint8_t month_days[12] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    int mdays = month_days[month];
    if (month == 1) { /* February */
        if (((year % 4 == 0) && (year % 100 != 0)) || (year % 400 == 0)) {
            mdays = 29;
        }
    }
    if (day > mdays) {
        return (time_t)0;
    }

    static const uint16_t days_before_month[12] = {
        0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334
    };

    int years_since_1970 = year - 1970;
    int y = year - 1;
    int leap_years = (y / 4 - y / 100 + y / 400)
                   - (1969 / 4 - 1969 / 100 + 1969 / 400);

    int64_t days = (int64_t)years_since_1970 * 365LL + (int64_t)leap_years
                 + (int64_t)days_before_month[month]
                 + (int64_t)(day - 1);

    if (month > 1) {
        if (((year % 4 == 0) && (year % 100 != 0)) || (year % 400 == 0)) {
            days++;
        }
    }

    int64_t seconds = days * 86400LL
                    + (int64_t)hour   * 3600LL
                    + (int64_t)minute * 60LL
                    + (int64_t)second;

    return (time_t)seconds;
}

/*******************************************************************************
 * 静态断言
 ******************************************************************************/

#if defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L)
_Static_assert(sizeof(sram_utc_time_t) == 8, "sram_utc_time_t must be 8 bytes");
_Static_assert((SRAM_OFFSET_UTC_TIME + SRAM_SIZE_UTC_TIME) <= SRAM_OFFSET_AUTO_MONITOR,
               "UTC time region must fit before auto monitor region");
#endif

#ifdef __cplusplus
}
#endif

#endif /* UTC_TIME_SHARED_H_ */
