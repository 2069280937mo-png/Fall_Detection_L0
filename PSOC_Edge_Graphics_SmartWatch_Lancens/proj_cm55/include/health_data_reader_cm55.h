/*******************************************************************************
 * @file        health_data_reader_cm55.h
 * @brief       CM55 健康数据读取模块头文件
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-04-08
 *
 * @details     该模块运行在 CM55 上，负责从 Flash 读取健康历史数据
 *              包括计步、心率、血氧数据，供 UI 显示使用
 * @note        CM55 只读，CM33-NS 负责写入
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#ifndef HEALTH_DATA_READER_CM55_H_
#define HEALTH_DATA_READER_CM55_H_

#include "cy_result.h"
#include "health_data_flash_types.h"
#include "history_data_shared.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * Function Prototypes
 ******************************************************************************/

/**
 * @brief 初始化健康数据读取模块
 * @return cy_rslt_t
 */
cy_rslt_t health_data_reader_init(void);

/**
 * @brief 从 SRAM 获取心率历史数据（快速，无需 Flash 读取）
 * @param[out] buffer 存储心率数据的缓冲区
 * @param[in,out] count 输入：请求条数，输出：实际条数
 * @return cy_rslt_t
 * @note 这是推荐的历史数据读取方式，无需等待 Flash 操作
 */
cy_rslt_t health_data_get_hr_from_sram(sram_hr_entry_t *buffer, uint8_t *count);

/**
 * @brief 从 SRAM 获取血氧历史数据（快速，无需 Flash 读取）
 * @param[out] buffer 存储血氧数据的缓冲区
 * @param[in,out] count 输入：请求条数，输出：实际条数
 * @return cy_rslt_t
 * @note 这是推荐的历史数据读取方式，无需等待 Flash 操作
 */
cy_rslt_t health_data_get_spo2_from_sram(sram_spo2_entry_t *buffer, uint8_t *count);

/**
 * @brief 从 SRAM 获取心率历史条目数量
 * @return uint8_t 条目数量
 */
uint8_t health_data_get_hr_count_from_sram(void);

/**
 * @brief 从 SRAM 获取血氧历史条目数量
 * @return uint8_t 条目数量
 */
uint8_t health_data_get_spo2_count_from_sram(void);

/**
 * @brief 获取合并后的上报心率数据（单次区 + 自动监测区）
 * @param[out] buffer 存储心率数据的缓冲区
 * @param[in,out] count 输入：请求条数，输出：实际条数
 * @return cy_rslt_t
 * @note 返回的数据按时间降序排列（newest first），供 MQTT 上报使用
 *       内部先合并到静态缓冲区，再拷贝到调用方 buffer（最多 *count 条）
 */
cy_rslt_t health_data_get_report_hr_from_sram(sram_hr_entry_t *buffer, uint8_t *count);

/**
 * @brief 获取合并后的上报血氧数据（单次区 + 自动监测区）
 * @param[out] buffer 存储血氧数据的缓冲区
 * @param[in,out] count 输入：请求条数，输出：实际条数
 * @return cy_rslt_t
 * @note 返回的数据按时间降序排列（newest first），供 MQTT 上报使用
 *       内部先合并到静态缓冲区，再拷贝到调用方 buffer（最多 *count 条）
 */
cy_rslt_t health_data_get_report_spo2_from_sram(sram_spo2_entry_t *buffer, uint8_t *count);

/**
 * @brief 重新加载计步数据（从 Flash 读取）
 * @return cy_rslt_t
 */
cy_rslt_t health_data_reload_steps(void);

/**
 * @brief 重新加载心率历史数据（从 Flash 读取）
 * @return cy_rslt_t
 */
cy_rslt_t health_data_reload_hr(void);

#if ENABLE_AUTO_SPO2_cm55
/**
 * @brief 重新加载血氧历史数据（从 Flash 读取）
 * @return cy_rslt_t
 */
cy_rslt_t health_data_reload_spo2(void);

/**
 * @brief 获取计步历史数据
 * @param[out] buffer 存储计步数据的缓冲区（至少7条）
 * @param[in,out] count 输入：请求条数，输出：实际条数
 * @return cy_rslt_t
 */
cy_rslt_t health_data_get_steps(daily_steps_entry_t *buffer, uint8_t *count);

/**
 * @brief 获取心率历史数据
 * @param[out] buffer 存储心率数据的缓冲区
 * @param[in,out] count 输入：请求条数，输出：实际条数
 * @return cy_rslt_t
 */
cy_rslt_t health_data_get_hr(hourly_hr_entry_t *buffer, uint8_t *count);

/**
 * @brief 获取血氧历史数据
 * @param[out] buffer 存储血氧数据的缓冲区
 * @param[in,out] count 输入：请求条数，输出：实际条数
 * @return cy_rslt_t
 */
cy_rslt_t health_data_get_spo2(spo2_record_t *buffer, uint8_t *count);

/**
 * @brief 获取今日步数
 * @return uint32_t 今日步数，0表示失败
 */
uint32_t health_data_get_today_steps(void);

/**
 * @brief 获取心率历史条目数量
 * @return uint16_t 条目数量
 */
uint16_t health_data_get_hr_count(void);

/**
 * @brief 获取血氧历史条目数量
 * @return uint16_t 条目数量
 */
uint16_t health_data_get_spo2_count(void);
#endif

/**
 * @brief 使缓存失效（下次读取时重新从 Flash 加载）
 */
void health_data_invalidate_cache(void);

/**
 * @brief 从 Flash 恢复 RTC 时间（开机时调用）
 * @note 应在 clock_cm55_init() 之前调用，避免 RTC 被重置为默认值
 */
void rtc_backup_load_from_flash(void);

/**
 * @brief 从 Flash 加载健康历史数据到 SRAM
 * @return cy_rslt_t
 * @note CM55 开机时从 Flash 读取 HR/SpO2 历史数据到 SRAM
 *       这样 UI 可以直接从 SRAM 快速读取，无需访问 Flash
 */
cy_rslt_t health_data_load_from_flash_to_sram(void);

#ifdef __cplusplus
}
#endif

#endif /* HEALTH_DATA_READER_CM55_H_ */
