/*******************************************************************************
 * @file        health_data_flash_cm33ns.h
 * @brief       CM33-NS 健康数据 Flash 存储模块头文件 v2.0
 * @author      liangxiaohu
 * @version     2.0.0
 * @date        2026-04-21
 *
 * @details     v2.0.0: 重构为单次采集 + 自动监测双通道数据流
 *              - 单次采集：用户手动测量，保存到SRAM单次区（各30条）
 *              - 自动监测：后台定时测量，保存到SRAM自动区（5040条心率+336条血氧）
 *              - Flash写入由CM55在hibernate时统一处理
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#ifndef HEALTH_DATA_FLASH_CM33NS_H_
#define HEALTH_DATA_FLASH_CM33NS_H_

#include "cy_result.h"
#include "../../modules/user_data_storage/health_data_flash_types.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * Function Prototypes
 ******************************************************************************/

/**
 * @brief 获取当前 UTC 时间戳，并返回时间来源
 * @param out_source 输出时间来源
 * @return 当前 UTC 时间戳（秒）
 */
uint32_t get_current_utc_sec_with_source(ts_source_t *out_source);

/**
 * @brief 初始化健康数据模块
 * @return cy_rslt_t
 */
cy_rslt_t health_data_flash_init(void);

/**
 * @brief 设置当前测量模式（手动或自动）
 * @param is_auto true=自动监测模式, false=手动测量模式
 * @note 在自动/手动测量开始前调用
 */
void health_data_flash_set_auto_mode(bool is_auto);

/**
 * @brief 开始新的手动测量会话
 * @note 在手动心率/血氧测量开始前调用，确保上次测量数据被归档
 */
void health_data_start_new_measurement(void);

/**
 * @brief 添加心率样本到当前会话
 * @param hr_value 心率值
 * @return cy_rslt_t
 * @note 根据当前模式（手动/自动）累积到对应会话
 */
cy_rslt_t health_data_flash_add_hr(uint8_t hr_value);

/**
 * @brief 添加血氧样本到当前会话
 * @param spo2_value 血氧值
 * @return cy_rslt_t
 */
cy_rslt_t health_data_flash_add_spo2(uint8_t spo2_value);

/**
 * @brief 丢弃当前手动测量会话，不保存到SRAM
 * @note 在测量失败（超时/touch lost）时调用，清除已累积的会话数据
 */
void health_data_flash_discard_session(void);

/**
 * @brief 提交手动测量会话，保存汇总到SRAM单次区
 * @return cy_rslt_t
 * @note 在手动心率/血氧测量结束时调用
 */
cy_rslt_t health_data_flash_commit_manual_session(void);

/**
 * @brief 提交自动心率监测会话，保存汇总到SRAM自动区
 * @return cy_rslt_t
 * @note 在自动心率测量结束时调用
 */
cy_rslt_t health_data_flash_commit_auto_hr(void);

/**
 * @brief 提交自动血氧监测会话，保存到SRAM自动区
 * @return cy_rslt_t
 * @note 在自动血氧测量结束时调用
 */
#if ENABLE_AUTO_SPO2_cm55
cy_rslt_t health_data_flash_commit_auto_spo2(void);

/**
 * @brief 直接保存自动血氧值到SRAM自动区，绕过spo2_session
 * @param spo2_value 血氧值
 * @return cy_rslt_t
 * @note 用于自动SPO2测量成功时直接保存最终平均值，避免双重平均
 */
cy_rslt_t health_data_flash_save_auto_spo2_direct(uint8_t spo2_value);
#endif

/**
 * @brief 直接保存自动心率值到SRAM自动区，由调用方传入时间戳（自动获取 mutex）
 * @param avg_hr 平均心率值
 * @param min_hr 最小心率值
 * @param max_hr 最大心率值
 * @param utc_sec UTC 时间戳
 * @param ts_source 时间来源
 * @return cy_rslt_t
 * @note 用于 HR_AUTO 背景量测，绕过 hr_session 累加器
 */
cy_rslt_t health_data_flash_save_auto_hr_with_ts(uint8_t avg_hr, uint8_t min_hr, uint8_t max_hr,
                                                  uint32_t utc_sec, ts_source_t ts_source);

/**
 * @brief 紧急保存（兼容旧接口，CM55负责实际写入）
 * @return cy_rslt_t 总是返回成功
 */
cy_rslt_t health_data_flash_emergency_save(void);

/**
 * @brief 检查是否有未保存的数据（兼容旧接口）
 * @return true=有未保存数据
 */
bool health_data_flash_is_dirty(void);

/**
 * @brief 从Flash加载所有历史数据到SRAM
 * @note 开机时由CM33-NS调用，CM55后续也可直接读取SRAM
 */
void health_data_load_to_sram(void);

/**
 * @brief 打印健康数据存储模块状态（调试用）
 */
void health_data_flash_print_status(void);

/**
 * @brief 获取单次采集心率缓存条目数（调试用）
 */
uint16_t health_data_flash_get_manual_hr_count(void);

/**
 * @brief 获取单次采集血氧缓存条目数（调试用）
 */
uint16_t health_data_flash_get_manual_spo2_count(void);

/**
 * @brief 获取自动监测心率缓存条目数（调试用）
 */
uint16_t health_data_flash_get_auto_hr_count(void);

/**
 * @brief 获取自动监测血氧缓存条目数（调试用）
 */
uint16_t health_data_flash_get_auto_spo2_count(void);

#ifdef __cplusplus
}
#endif

#endif /* HEALTH_DATA_FLASH_CM33NS_H_ */
