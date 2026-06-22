/*******************************************************************************
 * @file        include/step_history_reader_cm55.h
 * @brief       CM55 步数历史数据读取模块头文件
 * @author      liangxiaohu
 * @version     2.0.0
 * @date        2026-04-23
 *
 * @details     【v2.0.0】重构为按小时存储：
 *              1. 从 SRAM 实时数据区读取当前步数 (CM33-NS 写入)
 *              2. 维护 SRAM 历史区 (当天24小时明细 + 前6天汇总)
 *              3. 开机时从 Flash 加载历史数据
 *              4. 关机时保存历史数据到 Flash
 *              
 *              CM33-NS 只负责：传感器数据采集，写入 SRAM 实时区
 *              CM55 负责：历史数据管理、Flash 读写、UI 显示
 *              
 * @note        不需要与 CM33-NS 同步，CM55 独立管理历史区
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#ifndef STEP_HISTORY_READER_CM55_H_
#define STEP_HISTORY_READER_CM55_H_

#include "cy_result.h"
#include "step_history_shared.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * Macros
 ******************************************************************************/

/* 数据导出结构（供 WiFi 上报使用） */
typedef struct {
    uint32_t start_time_sec; /**< 该小时起始时间戳(秒级 UTC) */
    uint16_t steps;          /**< 步数 */
    uint16_t distance_km_10x;/**< 距离(公里) × 10 */
    uint16_t calories_10x;   /**< 卡路里 × 10 */
    uint8_t  hour;           /**< 小时 0-23 */
} step_history_report_entry_t;

/* 日汇总导出结构（供 UI/蓝牙使用） */
typedef struct {
    uint16_t year;
    uint8_t  month;
    uint8_t  day;
    uint32_t step_count;
    uint16_t distance_m;
    uint16_t calories;
} step_history_daily_export_t;

/*******************************************************************************
 * Function Prototypes
 ******************************************************************************/

/*******************************************************************************
 * @fn          cy_rslt_t step_history_reader_init(void)
 *******************************************************************************
 * @brief       初始化步数历史读取模块
 * @details     清空本地缓存，准备加载数据
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 * @note        在系统启动时调用
 * @since       v2.0.0
 ******************************************************************************/
cy_rslt_t step_history_reader_init(void);

/*******************************************************************************
 * @fn          cy_rslt_t step_history_load_from_flash(void)
 *******************************************************************************
 * @brief       从 Flash 加载步数历史数据到 SRAM
 * @details     1. 从 Flash 读取步数历史数据
 *              2. 验证数据有效性（魔术字、校验和）
 *              3. 转换为 SRAM 格式并写入 SRAM 历史区
 *              4. 如果 Flash 无有效数据，初始化 SRAM 为空
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 加载成功
 *              - CY_RSLT_TYPE_ERROR : 加载失败
 * @note        在开机初始化时调用，由 CM55 执行
 * @since       v2.0.0
 ******************************************************************************/
cy_rslt_t step_history_load_from_flash(void);

/*******************************************************************************
 * @fn          cy_rslt_t step_history_get_hourly_entries(sram_hourly_step_entry_t *buffer,
 *                                                          uint8_t *count)
 *******************************************************************************
 * @brief       获取当天小时步数条目
 * @param[out]  buffer  存储小时条目的缓冲区（至少24个元素）
 * @param[in,out] count 输入：缓冲区最大容量；输出：实际返回条目数
 * @return      cy_rslt_t
 * @note        返回的数据按小时顺序（索引0=00:00，索引23=23:00）
 * @since       v2.0.0
 ******************************************************************************/
cy_rslt_t step_history_get_hourly_entries(sram_hourly_step_entry_t *buffer, uint8_t *count);

/*******************************************************************************
 * @fn          uint32_t step_history_get_today_steps(void)
 *******************************************************************************
 * @brief       获取今日总步数
 * @details     累加当天24小时的步数
 * @return      uint32_t 今日步数，0表示无数据
 * @since       v2.0.0
 ******************************************************************************/
uint32_t step_history_get_today_steps(void);

/*******************************************************************************
 * @fn          void step_history_update_realtime_steps(uint32_t steps)
 *******************************************************************************
 * @brief       更新实时步数到历史区
 * @details     将实时步数同步到 SRAM 历史区的当前小时条目
 *              自动处理小时切换和日期变化
 * @param[in]   steps  当前实时步数
 * @note        由 step_history_task_handler() 调用
 * @since       v2.0.0
 ******************************************************************************/
void step_history_update_realtime_steps(uint32_t steps);

/*******************************************************************************
 * @fn          void step_history_task_handler(void)
 *******************************************************************************
 * @brief       步数历史轮询处理函数
 * @details     定期从 SRAM 实时区读取步数并更新历史区
 *              应在 CM55 主循环中调用，每秒执行一次更新
 * @since       v2.0.0
 ******************************************************************************/
void step_history_task_handler(void);

/*******************************************************************************
 * @fn          uint32_t step_history_get_steps_by_day(uint8_t day_offset)
 *******************************************************************************
 * @brief       获取指定天数前的步数
 * @param[in]   day_offset  天数偏移（0=今天，1=昨天，2=前天...）
 * @return      uint32_t 指定日期的步数，0表示无数据或无效偏移
 * @note        最大支持 day_offset=6（7天历史）
 * @since       v2.0.0
 ******************************************************************************/
uint32_t step_history_get_steps_by_day(uint8_t day_offset);

/*******************************************************************************
 * @fn          int step_history_get_daily_summary(step_history_daily_export_t *buffer,
 *                                                   int max_days)
 *******************************************************************************
 * @brief       获取日汇总数据（供历史菜单显示）
 * @param[out]  buffer    存储导出数据的缓冲区
 * @param[in]   max_days  最大获取天数（建议7天）
 * @return      int 实际获取的条目数
 * @note        返回的数据按时间倒序（最新在前）
 * @since       v2.0.0
 ******************************************************************************/
int step_history_get_daily_summary(step_history_daily_export_t *buffer, int max_days);

/*******************************************************************************
 * @fn          int step_history_get_report_data(step_history_report_entry_t *buffer,
 *                                                int max_entries,
 *                                                uint32_t after_time_sec)
 *******************************************************************************
 * @brief       获取可上报的步数数据（供 WiFi 使用）
 * @details     按小时导出，过滤已上报数据（after_time_sec 之后的数据）
 * @param[out]  buffer         存储导出数据的缓冲区
 * @param[in]   max_entries    最大获取条数
 * @param[in]   after_time_sec 只返回时间戳大于此值的条目（0=返回所有）
 * @return      int 实际获取的条目数，0表示无数据，-1表示错误
 * @note        返回的数据按时间正序（从早到晚）
 * @since       v2.0.0
 ******************************************************************************/
int step_history_get_report_data(step_history_report_entry_t *buffer, int max_entries,
                                  uint32_t after_time_sec);

/*******************************************************************************
 * @fn          uint8_t* step_history_reader_get_sram_addr(void)
 *******************************************************************************
 * @brief       获取 SRAM 步数历史区地址
 * @return      uint8_t* SRAM 地址指针
 * @since       v2.0.0
 ******************************************************************************/
uint8_t* step_history_reader_get_sram_addr(void);

/*******************************************************************************
 * @fn          void step_history_print_status(void)
 *******************************************************************************
 * @brief       打印步数历史状态（调试用）
 * @note        仅用于调试
 * @since       v2.0.0
 ******************************************************************************/
void step_history_print_status(void);

/*******************************************************************************
 * @fn          cy_rslt_t step_history_save_to_flash(void)
 *******************************************************************************
 * @brief       将 SRAM 步数历史数据保存到 Flash
 * @details     1. 从 SRAM 读取步数历史数据
 *              2. 转换为 Flash 存储格式
 *              3. 计算校验和
 *              4. 写入 Flash
 * @return      cy_rslt_t
 * @note        关机前调用此函数确保数据不丢失
 * @since       v2.0.0
 ******************************************************************************/
cy_rslt_t step_history_save_to_flash(void);

#ifdef __cplusplus
}
#endif

#endif /* STEP_HISTORY_READER_CM55_H_ */
