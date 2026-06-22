/*******************************************************************************
 * @file        history_data_shared.h
 * @brief       历史健康数据 SRAM 共享结构（CM33-CM55 双核共用）
 * @author      liangxiaohu
 * @version     2.0.0
 * @date        2026-04-21
 *
 * @details     v2.0.0: 重构为单次采集区 + 自动监测区
 *              - 单次采集区：1KB @ 0x0100，心率30条 + 血氧30条
 *              - 自动监测区：64KB @ 0x1000，心率5040条 + 血氧336条
 * @note        该头文件被 CM33-NS 和 CM55 同时包含，结构体必须保持同步
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#ifndef HISTORY_DATA_SHARED_H_
#define HISTORY_DATA_SHARED_H_

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "sram_layout.h"
#include "../../modules/user_data_storage/health_data_flash_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * 单次采集历史数据区（1KB @ 0x0100）
 ******************************************************************************/

#define HISTORY_DATA_SRAM_OFFSET        0x0100UL
#define HISTORY_DATA_SRAM_SIZE          1024UL

#define HISTORY_DATA_MAGIC_VALID        0x4844UL    /**< "HD" = History Data */
#define HISTORY_DATA_VERSION            0x0202      /**< 版本 2.2 - 新增 ts_source */

#define HISTORY_SRAM_HR_ENTRIES         30          /**< 单次心率最多30条 */
#define HISTORY_SRAM_SPO2_ENTRIES       30          /**< 单次血氧最多30条 */

/**
 * @brief SRAM 单次心率历史条目
 * 大小: 8 bytes (packed)
 * @note v2.1: 将 year/month/day/hour/minute (6B) 替换为 utc_sec (4B)
 * @note v2.2: 新增 ts_source 字段 (1B)
 */
typedef struct __attribute__((packed)) {
    uint32_t utc_sec;       /**< UTC epoch 秒 */
    uint8_t  avg_hr;
    uint8_t  min_hr;
    uint8_t  max_hr;
    uint8_t  ts_source;     /**< ts_source_t 值 */
} sram_hr_entry_t;

/**
 * @brief SRAM 单次血氧历史条目
 * 大小: 8 bytes (packed)
 * @note v2.1: 将 year/month/day/hour/minute (6B) 替换为 utc_sec (4B)
 * @note v2.2: 新增 ts_source 字段 (1B)
 */
typedef struct __attribute__((packed)) {
    uint32_t utc_sec;       /**< UTC epoch 秒 */
    uint8_t  spo2_value;
    uint8_t  ts_source;     /**< ts_source_t 值 */
    uint8_t  reserved[2];
} sram_spo2_entry_t;

/**
 * @brief 单次采集历史数据头部
 * 大小: 8 bytes
 */
typedef struct __attribute__((packed)) {
    uint16_t magic;
    uint16_t version;
    uint8_t  hr_entry_count;
    uint8_t  spo2_entry_count;
    uint8_t  reserved[2];
} history_data_header_t;

/**
 * @brief 单次采集历史数据共享结构（1KB）
 * 总大小: 8 + 30*8 + 30*8 = 8 + 240 + 240 = 488 bytes (v2.2)
 */
typedef struct __attribute__((packed)) {
    history_data_header_t header;
    sram_hr_entry_t       hr_entries[HISTORY_SRAM_HR_ENTRIES];
    sram_spo2_entry_t     spo2_entries[HISTORY_SRAM_SPO2_ENTRIES];
    uint8_t               reserved[536];
} history_shared_memory_t;

/*******************************************************************************
 * 自动监测数据区（64KB @ 0x1000）
 ******************************************************************************/

#define AUTO_MONITOR_SRAM_OFFSET        0x1000UL
#define AUTO_MONITOR_SRAM_SIZE          (64 * 1024UL)

#define AUTO_MONITOR_MAGIC_VALID        0x414DUL    /**< "AM" = Auto Monitor */
#define AUTO_MONITOR_VERSION            0x0202      /**< 版本 2.2 - 新增 ts_source */

/**
 * @brief 自动监测数据区头部
 * 大小: 16 bytes
 */
typedef struct __attribute__((packed)) {
    uint16_t magic;
    uint16_t version;
    uint16_t hr_entry_count;
    uint16_t hr_current_idx;
    uint16_t spo2_entry_count;
    uint16_t spo2_current_idx;
    uint8_t  reserved[4];
} auto_monitor_header_t;

/**
 * @brief 自动监测数据共享结构（64KB）
 * 总大小: 16 + 5040*9 + 336*6 = 16 + 45360 + 2016 = 47392 bytes (v2.2)
 * 预留约 17.5KB 扩展空间
 */
typedef struct __attribute__((packed)) {
    auto_monitor_header_t header;
    auto_hr_entry_t       hr_entries[AUTO_HR_MAX_ENTRIES];
    auto_spo2_entry_t     spo2_entries[AUTO_SPO2_MAX_ENTRIES];
    uint8_t               reserved[18144];
} auto_monitor_shared_memory_t;

/*******************************************************************************
 * 静态断言
 ******************************************************************************/

#define STATIC_ASSERT(condition, msg) _Static_assert(condition, msg)

STATIC_ASSERT(sizeof(sram_hr_entry_t) == 8, "sram_hr_entry_t size mismatch");
STATIC_ASSERT(sizeof(sram_spo2_entry_t) == 8, "sram_spo2_entry_t size mismatch");
STATIC_ASSERT(sizeof(history_data_header_t) == 8, "history_data_header_t size mismatch");
STATIC_ASSERT(sizeof(history_shared_memory_t) <= HISTORY_DATA_SRAM_SIZE, "history_shared_memory_t too large");
STATIC_ASSERT(sizeof(auto_monitor_header_t) == 16, "auto_monitor_header_t size mismatch");
STATIC_ASSERT(sizeof(auto_monitor_shared_memory_t) <= AUTO_MONITOR_SRAM_SIZE, "auto_monitor_shared_memory_t too large");

/*******************************************************************************
 * Inline Functions - 单次采集区
 ******************************************************************************/

static inline bool history_data_is_valid(const history_shared_memory_t *history)
{
    if (history == NULL) return false;
    if (history->header.magic != HISTORY_DATA_MAGIC_VALID) return false;
    if (history->header.version != HISTORY_DATA_VERSION) return false;
    if (history->header.hr_entry_count > HISTORY_SRAM_HR_ENTRIES) return false;
    if (history->header.spo2_entry_count > HISTORY_SRAM_SPO2_ENTRIES) return false;
    return true;
}

static inline void single_hr_to_sram(const single_hr_entry_t *src, sram_hr_entry_t *dst)
{
    if (src == NULL || dst == NULL) return;
    dst->utc_sec = src->utc_sec;
    dst->avg_hr = src->avg_hr;
    dst->min_hr = src->min_hr;
    dst->max_hr = src->max_hr;
    dst->ts_source = src->ts_source;
}

static inline void single_spo2_to_sram(const single_spo2_entry_t *src, sram_spo2_entry_t *dst)
{
    if (src == NULL || dst == NULL) return;
    dst->utc_sec = src->utc_sec;
    dst->spo2_value = src->spo2_value;
    dst->ts_source = src->ts_source;
    dst->reserved[0] = 0;
    dst->reserved[1] = 0;
}

static inline void sram_to_single_hr(const sram_hr_entry_t *src, single_hr_entry_t *dst)
{
    if (src == NULL || dst == NULL) return;
    dst->utc_sec = src->utc_sec;
    dst->avg_hr = src->avg_hr;
    dst->min_hr = src->min_hr;
    dst->max_hr = src->max_hr;
    dst->ts_source = src->ts_source;
}

static inline void sram_to_single_spo2(const sram_spo2_entry_t *src, single_spo2_entry_t *dst)
{
    if (src == NULL || dst == NULL) return;
    dst->utc_sec = src->utc_sec;
    dst->spo2_value = src->spo2_value;
    dst->avg_hr = 0;
    dst->ts_source = src->ts_source;
    dst->reserved = 0;
}

/*******************************************************************************
 * Inline Functions - 自动监测区
 ******************************************************************************/

static inline bool auto_monitor_data_is_valid(const auto_monitor_shared_memory_t *data)
{
    if (data == NULL) return false;
    if (data->header.magic != AUTO_MONITOR_MAGIC_VALID) return false;
    if (data->header.version != AUTO_MONITOR_VERSION) return false;
    if (data->header.hr_entry_count > AUTO_HR_MAX_ENTRIES) return false;
    if (data->header.spo2_entry_count > AUTO_SPO2_MAX_ENTRIES) return false;
    return true;
}

static inline void auto_hr_to_sram(const auto_hr_entry_t *src, sram_hr_entry_t *dst)
{
    if (src == NULL || dst == NULL) return;
    dst->utc_sec = src->utc_sec;
    dst->avg_hr = src->avg_hr;
    dst->min_hr = src->min_hr;
    dst->max_hr = src->max_hr;
    dst->ts_source = src->ts_source;
}

/*******************************************************************************
 * 旧兼容性转换函数（deprecated，逐步淘汰）
 ******************************************************************************/

static inline void hr_flash_to_sram(const hourly_hr_entry_t *flash_entry, sram_hr_entry_t *sram_entry)
{
    if (flash_entry == NULL || sram_entry == NULL) return;
    sram_entry->utc_sec = flash_entry->utc_sec;
    sram_entry->avg_hr = flash_entry->avg_hr;
    sram_entry->min_hr = flash_entry->min_hr;
    sram_entry->max_hr = flash_entry->max_hr;
    sram_entry->ts_source = TS_SOURCE_UNKNOWN;
}

static inline void spo2_flash_to_sram(const spo2_record_t *flash_entry, sram_spo2_entry_t *sram_entry)
{
    if (flash_entry == NULL || sram_entry == NULL) return;
    sram_entry->utc_sec = flash_entry->utc_sec;
    sram_entry->spo2_value = flash_entry->spo2_value;
    sram_entry->ts_source = TS_SOURCE_UNKNOWN;
    sram_entry->reserved[0] = 0;
    sram_entry->reserved[1] = 0;
}

#ifdef __cplusplus
}
#endif

#endif /* HISTORY_DATA_SHARED_H_ */
