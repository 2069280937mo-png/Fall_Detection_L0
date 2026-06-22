/*******************************************************************************
 * @file        sensor_data_writer_cm33ns.h
 * @brief       CM33-NS 端传感器数据写入模块头文件
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-03-12
 *
 * @details     该模块运行在 CM33-NS 上，负责将 PPG 和 G-sensor 数据
 *              写入 SRAM 共享区，供 CM55 读取显示
 * @note        使用双缓冲机制确保数据一致性
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-03-12  liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#ifndef SENSOR_DATA_WRITER_CM33NS_H_
#define SENSOR_DATA_WRITER_CM33NS_H_

#include "cy_result.h"
#include "sensor_data_shared.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * Function Prototypes
 ******************************************************************************/

/*******************************************************************************
 * @fn          cy_rslt_t sensor_data_writer_init(void)
 *******************************************************************************
 * @brief       初始化传感器数据写入模块
 * @details     初始化 SRAM 共享区，设置初始数据状态
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - CY_RSLT_TYPE_ERROR : 初始化失败
 * @note        需要在系统初始化阶段调用，只需调用一次
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
cy_rslt_t sensor_data_writer_init(void);

/*******************************************************************************
 * @fn          void sensor_data_writer_deinit(void)
 *******************************************************************************
 * @brief       去初始化传感器数据写入模块
 * @details     停止数据写入，清理资源
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
void sensor_data_writer_deinit(void);

/*******************************************************************************
 * @fn          bool sensor_data_writer_is_initialized(void)
 *******************************************************************************
 * @brief       检查写入模块是否已初始化
 * @return      bool true=已初始化, false=未初始化
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
bool sensor_data_writer_is_initialized(void);

/*******************************************************************************
 * @fn          void sensor_data_update_ppg(uint8_t hr, uint8_t spo2, uint8_t quality)
 *******************************************************************************
 * @brief       更新 PPG 传感器数据
 * @details     将最新的 PPG 测量数据写入 SRAM 共享区
 *              自动切换双缓冲区，确保数据一致性
 * @param[in]   hr        心率值 (BPM)
 * @param[in]   spo2      血氧值 (%)
 * @param[in]   quality   信号质量 (0-100)
 * @note        该函数可以在中断或任务上下文中调用
 *              执行时间约 1-2 微秒（@100MHz）
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
void sensor_data_update_ppg(uint8_t hr, uint8_t spo2, uint8_t quality);

/*******************************************************************************
 * @fn          void sensor_data_update_gsensor(int16_t acc_x, int16_t acc_y, int16_t acc_z)
 *******************************************************************************
 * @brief       更新 G-sensor 加速度数据
 * @details     将最新的加速度数据写入 SRAM 共享区
 * @param[in]   acc_x     X轴加速度
 * @param[in]   acc_y     Y轴加速度
 * @param[in]   acc_z     Z轴加速度
 * @note        该函数可以在中断或任务上下文中调用
 *              执行时间约 1 微秒（@100MHz）
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
void sensor_data_update_gsensor(int16_t acc_x, int16_t acc_y, int16_t acc_z);

/*******************************************************************************
 * @fn          void sensor_data_update_ppg_raw(const ppg_sensor_data_t *ppg_data)
 *******************************************************************************
 * @brief       直接更新完整的 PPG 数据结构
 * @details     将完整的 PPG 数据结构写入 SRAM 共享区
 * @param[in]   ppg_data  指向 PPG 数据结构的指针
 * @note        适用于需要一次性更新多个字段的场景
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
void sensor_data_update_ppg_raw(const ppg_sensor_data_t *ppg_data);

/*******************************************************************************
 * @fn          void sensor_data_update_gsensor_raw(const gsensor_data_t *gsensor_data)
 *******************************************************************************
 * @brief       直接更新完整的 G-sensor 数据结构
 * @details     将完整的 G-sensor 数据结构写入 SRAM 共享区
 * @param[in]   gsensor_data  指向 G-sensor 数据结构的指针
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
void sensor_data_update_gsensor_raw(const gsensor_data_t *gsensor_data);

/*******************************************************************************
 * @fn          void sensor_data_set_ppg_mode(uint8_t mode)
 *******************************************************************************
 * @brief       设置 PPG 工作模式
 * @details     更新 PPG 模式状态到 SRAM 共享区
 * @param[in]   mode  0=idle, 1=HR测量, 2=SpO2测量
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
void sensor_data_set_ppg_mode(uint8_t mode);

/*******************************************************************************
 * @fn          void sensor_data_set_ppg_running(bool running)
 *******************************************************************************
 * @brief       设置 PPG 运行状态
 * @details     更新 PPG 运行状态到 SRAM 共享区
 * @param[in]   running  true=运行中, false=已停止
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
void sensor_data_set_ppg_running(bool running);

/*******************************************************************************
 * @fn          uint32_t sensor_data_get_write_count(void)
 *******************************************************************************
 * @brief       获取数据写入计数
 * @details     返回自初始化以来的数据写入次数
 * @return      uint32_t 写入计数
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
uint32_t sensor_data_get_write_count(void);

/*******************************************************************************
 * @fn          void sensor_data_update_steps(uint32_t step_count)
 *******************************************************************************
 * @brief       更新步数数据
 * @details     将当前步数写入 SRAM 共享区
 * @param[in]   step_count  当前步数
 * @note        该函数可以在中断或任务上下文中调用
 *              执行时间约 1 微秒（@100MHz）
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-04-07
 ******************************************************************************/
void sensor_data_update_steps(uint32_t step_count);

/*******************************************************************************
 * @fn          void sensor_data_update_steps_full(uint32_t step_count, uint32_t target, uint16_t distance, uint16_t calories)
 *******************************************************************************
 * @brief       更新完整步数数据
 * @details     将完整的步数数据（步数、目标、距离、卡路里）写入 SRAM 共享区
 * @param[in]   step_count  当前步数
 * @param[in]   target      步数目标 (0=无目标)
 * @param[in]   distance    距离 (米)
 * @param[in]   calories    卡路里 (千卡)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-04-07
 ******************************************************************************/
void sensor_data_update_steps_full(uint32_t step_count, uint32_t target, uint16_t distance, uint16_t calories);

/*******************************************************************************
 * @fn          uint8_t sensor_data_get_ppg_manual_discard_request(void)
 *******************************************************************************
 * @brief       获取 PPG 手动测量丢弃请求标志
 * @return      uint8_t 0=无请求, 1=丢弃 HR, 2=丢弃 SpO2
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-05-12
 ******************************************************************************/
uint8_t sensor_data_get_ppg_manual_discard_request(void);

/*******************************************************************************
 * @fn          void sensor_data_set_ppg_manual_discard_request(uint8_t mode)
 *******************************************************************************
 * @brief       设置 PPG 手动测量丢弃请求标志
 * @param[in]   mode  0=清除, 1=丢弃 HR, 2=丢弃 SpO2
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-05-12
 ******************************************************************************/
void sensor_data_set_ppg_manual_discard_request(uint8_t mode);

#ifdef __cplusplus
}
#endif

#endif /* SENSOR_DATA_WRITER_CM33NS_H_ */
