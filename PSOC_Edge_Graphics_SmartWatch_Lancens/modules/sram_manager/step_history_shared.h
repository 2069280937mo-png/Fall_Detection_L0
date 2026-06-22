/*******************************************************************************
 * @file        step_history_shared.h
 * @brief       步数历史数据 SRAM 共享结构（CM55 独占管理）
 * @author      liangxiaohu
 * @version     3.0.0
 * @date        2026-04-29
 *
 * @details     v3.0.0: 重构为 7 天×24 小时完整小时明细
 *              - SRAM 存储 168 条小时明细（带 UTC 时间戳）
 *              - 取消 daily_summary 归档，改为线性滑动窗口
 *              - 上报直接遍历全部有效条目，支持 7 天历史
 *              SRAM 区域从 1KB 扩展到 2KB
 *              
 *              CM33-NS 只负责：传感器数据采集，写入 SRAM 实时区
 *              CM55 负责：历史数据管理、Flash 读写、UI 显示
 *              
 * @note        该头文件被 CM55 包含，结构体必须保持同步
 *              使用 __attribute__((packed)) 确保结构体布局一致
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#ifndef STEP_HISTORY_SHARED_H_
#define STEP_HISTORY_SHARED_H_

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "sram_layout.h"

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * Macros
 ******************************************************************************/

/* 魔术字 */
#define STEP_HISTORY_MAGIC_VALID    0x5354U  /**< "ST" = Step History valid marker */
#define STEP_HISTORY_VERSION        0x0300   /**< 版本 3.0 - 7天小时明细 */

/* 时间常量 */
#define STEP_HISTORY_HOURS_PER_DAY  24
#define STEP_HISTORY_MAX_ENTRIES    168      /* 7天 * 24小时 */
#define STEP_HISTORY_SUMMARY_DAYS   7

/* 无效数据标记 */
#define STEP_COUNT_INVALID          0xFFFFFFFFU  /**< 无效步数标记 */
#define HOURLY_STEP_INVALID         0xFFFFU      /**< 单小时无效步数标记 */

/* 条目 flags 位定义 */
#define STEP_FLAG_VALID             0x01  /**< bit0: 数据有效 */
#define STEP_FLAG_DIRTY             0x02  /**< bit1: 步数有变化，需要重新上报 */

/*******************************************************************************
 * Data Structures
 ******************************************************************************/

/**
 * @brief SRAM 单小时步数条目
 * 
 * 带 UTC 时间戳的小时明细，可直接用于上报
 * 大小: 12 bytes (packed)
 */
typedef struct __attribute__((packed)) {
    uint32_t start_time_sec; /**< 该小时起始时间戳(秒级 UTC) */
    uint16_t steps;          /**< 该小时步数 */
    uint16_t distance_m;     /**< 该小时距离(米) */
    uint16_t calories;       /**< 该小时卡路里(千卡，整数) */
    uint8_t  flags;          /**< bit0: valid(1=有效), bit1~7: 保留 */
    uint8_t  reserved;       /**< 保留对齐 */
} sram_hourly_step_entry_t;

/**
 * @brief 步数历史数据共享区头部
 * 
 * 大小: 8 bytes
 */
typedef struct __attribute__((packed)) {
    uint16_t magic;              /**< 魔术字 0x5354 */
    uint16_t version;            /**< 数据格式版本 */
    uint16_t entry_count;        /**< 有效小时条目数(0-168) */
    uint8_t  current_hour;       /**< 当前小时 0-23 */
    uint8_t  reserved;           /**< 保留 */
} hourly_step_header_t;

/**
 * @brief 完整的步数历史数据共享结构
 * 
 * 这是实际存储在 SRAM 中的数据结构
 * 总大小: 8 + 168*12 + 24 = 2048 bytes
 */
typedef struct __attribute__((packed)) {
    hourly_step_header_t       header;                       /**< 头部 (8字节) */
    sram_hourly_step_entry_t   entries[STEP_HISTORY_MAX_ENTRIES]; /**< 168条小时明细 (2016字节) */
    uint8_t                    reserved[24];                 /**< 保留扩展，填充至2KB */
} step_history_sram_t;

/*******************************************************************************
 * Static Assertions
 ******************************************************************************/

#if defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L)
    #define STEP_HISTORY_STATIC_ASSERT(condition, msg) _Static_assert(condition, msg)
#else
    #define STEP_HISTORY_STATIC_ASSERT(condition, msg) /* 不支持静态断言 */
#endif

STEP_HISTORY_STATIC_ASSERT(sizeof(sram_hourly_step_entry_t) == 12, "sram_hourly_step_entry_t must be 12 bytes");
STEP_HISTORY_STATIC_ASSERT(sizeof(hourly_step_header_t) == 8, "hourly_step_header_t must be 8 bytes");
STEP_HISTORY_STATIC_ASSERT(sizeof(step_history_sram_t) == 2048, "step_history_sram_t must be 2048 bytes");
STEP_HISTORY_STATIC_ASSERT(sizeof(step_history_sram_t) <= SRAM_SIZE_STEP_HISTORY, "step_history_sram_t too large");

/*******************************************************************************
 * Inline Functions
 ******************************************************************************/

/**
 * @brief 验证步数历史数据有效性
 */
static inline bool step_history_is_valid(const step_history_sram_t *history)
{
    if (history == NULL) {
        return false;
    }
    if (history->header.magic != STEP_HISTORY_MAGIC_VALID) {
        return false;
    }
    if (history->header.version != STEP_HISTORY_VERSION) {
        return false;
    }
    if (history->header.entry_count > STEP_HISTORY_MAX_ENTRIES) {
        return false;
    }
    return true;
}

/**
 * @brief 判断单小时条目是否有效
 */
static inline bool hourly_step_entry_is_valid(const sram_hourly_step_entry_t *entry)
{
    if (entry == NULL) {
        return false;
    }
    if ((entry->flags & 0x01) == 0) {
        return false;
    }
    if (entry->steps == HOURLY_STEP_INVALID) {
        return false;
    }
    if (entry->start_time_sec == 0) {
        return false;
    }
    return true;
}

/**
 * @brief 初始化空的单小时条目
 */
static inline void hourly_step_entry_init_empty(sram_hourly_step_entry_t *entry)
{
    if (entry == NULL) {
        return;
    }
    entry->start_time_sec = 0;
    entry->steps = HOURLY_STEP_INVALID;
    entry->distance_m = 0;
    entry->calories = 0;
    entry->flags = 0;
    entry->reserved = 0;
}

/**
 * @brief 获取 SRAM 步数历史数据区指针
 */
static inline step_history_sram_t* step_history_get_sram_ptr(void)
{
    return (step_history_sram_t *)SRAM_GET_ADDR(SRAM_OFFSET_STEP_HISTORY);
}

#ifdef __cplusplus
}
#endif

#endif /* STEP_HISTORY_SHARED_H_ */
