/*******************************************************************************
 * @file        health_data_flash_types.h
 * @brief       健康数据Flash存储类型定义头文件
 * @author      liangxiaohu
 * @version     2.0.0
 * @date        2026-04-21
 *
 * @details     定义计步、心率、血氧历史数据在Flash中的存储结构
 *              用于CM33-NS写入和CM55读取
 *              v2.0.0: 重构分区，新增单次采集和自动监测独立存储结构
 * @note        该头文件被CM33-NS和CM55同时包含，结构体必须保持同步
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#ifndef HEALTH_DATA_FLASH_TYPES_H_
#define HEALTH_DATA_FLASH_TYPES_H_

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * 时间戳来源枚举
 ******************************************************************************/
typedef enum {
    TS_SOURCE_UNKNOWN = 0,      /**< 未知来源（旧数据或完全无效） */
    TS_SOURCE_RTC_FALLBACK = 1, /**< RTC本地时间经时区修正后推算的UTC */
    TS_SOURCE_SRAM_UTC = 2,     /**< SRAM中CM55维护的UTC时间 */
} ts_source_t;

/*******************************************************************************
 * 版本定义
 ******************************************************************************/
#define HEALTH_DATA_VERSION         0x0204      /* 版本 2.4 - 新增 ts_source */
#define HEALTH_DATA_VERSION_0203    0x0203      /* 旧版本兼容标记(v2.3) */
#define HEALTH_DATA_VERSION_0202    0x0202      /* 旧版本兼容标记(v2.2) */
#define HEALTH_DATA_VERSION_0201    0x0201      /* 旧版本兼容标记(v2.1) */
#define HEALTH_DATA_VERSION_0200    0x0200      /* 旧版本兼容标记(v2.0) */

/*******************************************************************************
 * 计步数据（v3.0 - 7天小时明细，环形缓冲区）
 ******************************************************************************/
#define STEPS_HOURLY_ENTRIES        168         /* 7天 * 24小时 */
#define STEPS_HISTORY_DAYS          7           /* 兼容旧代码 */
#define STEPS_FLASH_MAGIC           0x53544550U  /* "STEP" */

typedef struct __attribute__((packed)) {
    uint16_t year;
    uint8_t  month;
    uint8_t  day;
    uint8_t  hour;
    uint8_t  minute;
} datetime_compact_t;

/**
 * @brief Flash 单小时步数条目（紧凑定点数格式）
 * @note  distance_km_10x: 距离(公里) × 10，如 8.2km → 82
 *        calories_10x: 卡路里 × 10，如 320.5 → 3205
 *        WiFi 上报时转换为 float
 */
typedef struct __attribute__((packed)) {
    uint32_t start_time_sec;   /**< 该小时起始时间戳(秒级 UTC) */
    uint16_t steps;            /**< 该小时步数 */
    uint16_t distance_km_10x;  /**< 距离(公里) × 10（支持1位小数） */
    uint16_t calories_10x;     /**< 卡路里 × 10（支持1位小数） */
    uint8_t  flags;            /**< bit0: valid(1=有效), bit1: dirty(1=需上报) */
    uint8_t  reserved;         /**< 保留 */
} flash_hourly_step_entry_t;   /* 12 bytes */

/* 旧日汇总条目（兼容用，deprecated） */
typedef struct __attribute__((packed)) {
    datetime_compact_t date;
    uint32_t           step_count;
    uint16_t           distance_m;
    uint16_t           calories;
    uint8_t            reserved[4];
} daily_steps_entry_t;

typedef struct __attribute__((packed)) {
    uint32_t                    magic;           /**< 0x53544550 "STEP" */
    uint16_t                    version;         /**< 0x0203 */
    uint16_t                    entry_count;     /**< 有效条数(0-168) */
    uint16_t                    current_idx;     /**< 下一个写入位置(0-167) */
    uint8_t                     reserved[2];     /**< 对齐 */
    flash_hourly_step_entry_t   entries[STEPS_HOURLY_ENTRIES]; /**< 7天×24小时 */
    uint32_t                    checksum;        /**< 校验和 */
    uint8_t                     reserved2[32];   /**< 扩展预留 */
} steps_flash_data_t;

/*******************************************************************************
 * 单次采集历史数据（新）
 * 用途：用户手动测量的心率/血氧，供历史菜单显示
 * 存储：合并到一个64KB Flash扇区
 ******************************************************************************/
#define SINGLE_HR_MAX_ENTRIES       30          /* 单次心率最多30条 */
#define SINGLE_SPO2_MAX_ENTRIES     30          /* 单次血氧最多30条 */
#define SINGLE_HISTORY_MAGIC        0x5347484CU /* "SGHL" = SinGle History */

typedef struct __attribute__((packed)) {
    uint32_t           utc_sec;
    uint8_t            avg_hr;
    uint8_t            min_hr;
    uint8_t            max_hr;
    uint8_t            ts_source;   /**< ts_source_t 值 */
} single_hr_entry_t;  /* 8 bytes */

typedef struct __attribute__((packed)) {
    uint32_t           utc_sec;
    uint8_t            spo2_value;
    uint8_t            avg_hr;
    uint8_t            ts_source;   /**< ts_source_t 值 */
    uint8_t            reserved;
} single_spo2_entry_t;  /* 8 bytes */

typedef struct __attribute__((packed)) {
    uint32_t            magic;
    uint16_t            version;
    uint16_t            hr_entry_count;
    uint16_t            hr_current_idx;
    uint16_t            spo2_entry_count;
    uint16_t            spo2_current_idx;
    uint8_t             reserved[4];
    single_hr_entry_t   hr_entries[SINGLE_HR_MAX_ENTRIES];
    single_spo2_entry_t spo2_entries[SINGLE_SPO2_MAX_ENTRIES];
    uint32_t            checksum;
} single_history_flash_data_t;

/*******************************************************************************
 * 自动监测历史数据（新）
 * 用途：后台自动定时采集的心率/血氧，供APP同步和趋势分析
 * 心率：2分钟一条，7天 = 5040条
 * 血氧：30分钟一条，7天 = 336条
 ******************************************************************************/
#define AUTO_HR_MAX_ENTRIES         5040        /* 7天 * 24小时 * 30条/小时 */
#define AUTO_SPO2_MAX_ENTRIES       336         /* 7天 * 48条/天 */
#define AUTO_HR_MAGIC               0x41554852U /* "AUHR" = AUto HR */
#define AUTO_SPO2_MAGIC             0x41555350U /* "AUSP" = AUto SPo2 */

typedef struct __attribute__((packed)) {
    uint32_t           utc_sec;
    uint8_t            avg_hr;
    uint8_t            min_hr;
    uint8_t            max_hr;
    uint8_t            ts_source;   /**< ts_source_t 值 */
} auto_hr_entry_t;  /* 8 bytes */

typedef struct __attribute__((packed)) {
    uint32_t           utc_sec;
    uint8_t            spo2_value;
    uint8_t            ts_source;   /**< ts_source_t 值 */
} auto_spo2_entry_t;  /* 6 bytes */

typedef struct __attribute__((packed)) {
    uint32_t            magic;
    uint16_t            version;
    uint16_t            entry_count;
    uint16_t            current_idx;
    uint8_t             reserved[2];
    auto_hr_entry_t     entries[AUTO_HR_MAX_ENTRIES];
    uint32_t            checksum;
} auto_hr_flash_data_t;

typedef struct __attribute__((packed)) {
    uint32_t            magic;
    uint16_t            version;
    uint16_t            entry_count;
    uint16_t            current_idx;
    uint8_t             reserved[2];
    auto_spo2_entry_t   entries[AUTO_SPO2_MAX_ENTRIES];
    uint32_t            checksum;
} auto_spo2_flash_data_t;

/*******************************************************************************
 * 旧结构保留（兼容用，deprecated）
 * 注意：这些结构不再用于新分区，仅保留以免编译报错
 ******************************************************************************/
#define HR_ENTRIES_PER_DAY_OLD          24
#define HR_HISTORY_MAX_ENTRIES_OLD      168
#define SPO2_ENTRIES_PER_DAY_OLD        48
#define SPO2_HISTORY_MAX_ENTRIES_OLD    336
#define HR_FLASH_MAGIC_OLD              0x48524C53U  /* "HRLS" */
#define SPO2_FLASH_MAGIC_OLD            0x53504F32U  /* "SPO2" */

typedef struct __attribute__((packed)) {
    uint32_t           utc_sec;
    uint8_t            avg_hr;
    uint8_t            min_hr;
    uint8_t            max_hr;
    uint8_t            resting_hr;
} hourly_hr_entry_t;

typedef struct __attribute__((packed)) {
    uint32_t            magic;
    uint16_t            version;
    uint16_t            entry_count;
    uint8_t             current_idx;
    uint8_t             reserved1[3];
    hourly_hr_entry_t   entries[HR_HISTORY_MAX_ENTRIES_OLD];
    uint32_t            checksum;
} hr_history_flash_data_t;

typedef struct __attribute__((packed)) {
    uint32_t           utc_sec;
    uint8_t            spo2_value;
    uint8_t            reserved;
} spo2_record_t;

typedef struct __attribute__((packed)) {
    uint32_t            magic;
    uint16_t            version;
    uint16_t            entry_count;
    uint16_t            current_idx;
    uint8_t             reserved1[2];
    spo2_record_t       entries[SPO2_HISTORY_MAX_ENTRIES_OLD];
    uint32_t            checksum;
} spo2_history_flash_data_t;

/*******************************************************************************
 * 静态断言
 ******************************************************************************/
#if defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L)
    #define HEALTH_STATIC_ASSERT(condition, msg) _Static_assert(condition, msg)
#else
    #define HEALTH_STATIC_ASSERT(condition, msg)
#endif

HEALTH_STATIC_ASSERT(sizeof(datetime_compact_t) == 6, "datetime_compact_t must be 6 bytes");
HEALTH_STATIC_ASSERT(sizeof(flash_hourly_step_entry_t) == 12, "flash_hourly_step_entry_t must be 12 bytes");
HEALTH_STATIC_ASSERT(sizeof(single_hr_entry_t) == 8, "single_hr_entry_t must be 8 bytes");
HEALTH_STATIC_ASSERT(sizeof(single_spo2_entry_t) == 8, "single_spo2_entry_t must be 8 bytes");
HEALTH_STATIC_ASSERT(sizeof(single_history_flash_data_t) <= 1024, "single_history_flash_data_t must fit in 1KB");
HEALTH_STATIC_ASSERT(sizeof(auto_hr_entry_t) == 8, "auto_hr_entry_t must be 8 bytes");
HEALTH_STATIC_ASSERT(sizeof(auto_spo2_entry_t) == 6, "auto_spo2_entry_t must be 6 bytes");
HEALTH_STATIC_ASSERT(sizeof(auto_hr_flash_data_t) <= 65536, "auto_hr_flash_data_t must fit in 64KB sector");
HEALTH_STATIC_ASSERT(sizeof(auto_spo2_flash_data_t) <= 65536, "auto_spo2_flash_data_t must fit in 64KB sector");

/*******************************************************************************
 * 辅助函数
 ******************************************************************************/

static inline uint32_t health_data_calc_checksum(const void *data, size_t size)
{
    const uint8_t *bytes = (const uint8_t *)data;
    uint32_t checksum = 0;
    for (size_t i = 0; i < size; i++) {
        checksum += bytes[i];
    }
    return checksum;
}

static inline bool steps_data_is_valid(const steps_flash_data_t *data)
{
    if (data == NULL) return false;
    if (data->magic != STEPS_FLASH_MAGIC) return false;
    /* 步数结构在 v2.1 做了破坏性变更，只接受新版本 */
    if (data->version != HEALTH_DATA_VERSION) return false;
    if (data->entry_count > STEPS_HOURLY_ENTRIES) return false;
    return true;
}

static inline bool single_history_data_is_valid(const single_history_flash_data_t *data)
{
    if (data == NULL) return false;
    if (data->magic != SINGLE_HISTORY_MAGIC) return false;
    if (data->version < HEALTH_DATA_VERSION_0200 || data->version > HEALTH_DATA_VERSION) return false;
    return true;
}

static inline bool auto_hr_data_is_valid(const auto_hr_flash_data_t *data)
{
    if (data == NULL) return false;
    if (data->magic != AUTO_HR_MAGIC) return false;
    if (data->version < HEALTH_DATA_VERSION_0200 || data->version > HEALTH_DATA_VERSION) return false;
    return true;
}

static inline bool auto_spo2_data_is_valid(const auto_spo2_flash_data_t *data)
{
    if (data == NULL) return false;
    if (data->magic != AUTO_SPO2_MAGIC) return false;
    if (data->version < HEALTH_DATA_VERSION_0200 || data->version > HEALTH_DATA_VERSION) return false;
    return true;
}

/* 旧结构兼容性校验函数 */
static inline bool hr_history_data_is_valid(const hr_history_flash_data_t *data)
{
    if (data == NULL) return false;
    if (data->magic != HR_FLASH_MAGIC_OLD) return false;
    if (data->version != HEALTH_DATA_VERSION && data->version != HEALTH_DATA_VERSION_0200) return false;
    return true;
}

static inline bool spo2_history_data_is_valid(const spo2_history_flash_data_t *data)
{
    if (data == NULL) return false;
    if (data->magic != SPO2_FLASH_MAGIC_OLD) return false;
    if (data->version != HEALTH_DATA_VERSION && data->version != HEALTH_DATA_VERSION_0200) return false;
    return true;
}

#ifdef __cplusplus
}
#endif

#endif /* HEALTH_DATA_FLASH_TYPES_H_ */
