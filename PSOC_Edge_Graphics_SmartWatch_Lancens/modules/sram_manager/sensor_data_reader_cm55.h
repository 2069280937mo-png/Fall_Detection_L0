/*******************************************************************************
 * @file        sensor_data_reader_cm55.h
 * @brief       CM55 端传感器数据读取模块头文件
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-03-12
 *
 * @details     该模块运行在 CM55 上，负责从 SRAM 共享区读取
 *              PPG 和 G-sensor 数据，供 UI 显示使用
 * @note        使用双缓冲机制确保读取到完整一致的数据
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-03-12  liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#ifndef SENSOR_DATA_READER_CM55_H_
#define SENSOR_DATA_READER_CM55_H_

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
 * @fn          cy_rslt_t sensor_data_reader_init(void)
 *******************************************************************************
 * @brief       初始化传感器数据读取模块
 * @details     初始化 SRAM 共享区访问，验证数据格式
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - CY_RSLT_TYPE_ERROR : 初始化失败（数据格式不兼容等）
 * @note        需要在系统初始化阶段调用，只需调用一次
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
cy_rslt_t sensor_data_reader_init(void);

/*******************************************************************************
 * @fn          void sensor_data_reader_deinit(void)
 *******************************************************************************
 * @brief       去初始化传感器数据读取模块
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
void sensor_data_reader_deinit(void);

/*******************************************************************************
 * @fn          bool sensor_data_reader_is_initialized(void)
 *******************************************************************************
 * @brief       检查读取模块是否已初始化
 * @return      bool true=已初始化, false=未初始化
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
bool sensor_data_reader_is_initialized(void);

/*******************************************************************************
 * @fn          bool sensor_data_is_available(void)
 *******************************************************************************
 * @brief       检查传感器数据是否可用
 * @details     检查 SRAM 共享区是否有有效的传感器数据
 * @return      bool true=数据可用, false=数据不可用
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
bool sensor_data_is_available(void);

/*******************************************************************************
 * @fn          bool sensor_data_get_ppg(ppg_sensor_data_t *ppg_data)
 *******************************************************************************
 * @brief       获取 PPG 传感器数据
 * @details     从 SRAM 共享区读取最新的 PPG 数据
 * @param[out]  ppg_data  指向 PPG 数据结构的指针，用于存储读取的数据
 * @return      bool true=读取成功, false=读取失败（数据无效）
 * @note        读取的是 active_buffer 中的数据，确保完整性
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
bool sensor_data_get_ppg(ppg_sensor_data_t *ppg_data);

/*******************************************************************************
 * @fn          bool sensor_data_get_gsensor(gsensor_data_t *gsensor_data)
 *******************************************************************************
 * @brief       获取 G-sensor 加速度数据
 * @details     从 SRAM 共享区读取最新的加速度数据
 * @param[out]  gsensor_data  指向 G-sensor 数据结构的指针
 * @return      bool true=读取成功, false=读取失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
bool sensor_data_get_gsensor(gsensor_data_t *gsensor_data);

/*******************************************************************************
 * @fn          bool sensor_data_get_status(sensor_status_flags_t *status)
 *******************************************************************************
 * @brief       获取传感器状态标志
 * @param[out]  status  指向状态结构的指针
 * @return      bool true=读取成功, false=读取失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
bool sensor_data_get_status(sensor_status_flags_t *status);

/*******************************************************************************
 * @fn          bool sensor_data_get_all(sensor_data_buffer_t *buffer)
 *******************************************************************************
 * @brief       获取完整的传感器数据包
 * @details     一次性读取完整的传感器数据结构
 * @param[out]  buffer  指向数据缓冲区的指针
 * @return      bool true=读取成功, false=读取失败
 * @note        如果需要原子性读取所有数据，使用此函数
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
bool sensor_data_get_all(sensor_data_buffer_t *buffer);

/*******************************************************************************
 * @fn          uint8_t sensor_data_get_ppg_mode(void)
 *******************************************************************************
 * @brief       获取 PPG 当前工作模式
 * @return      uint8_t 0=idle, 1=HR测量, 2=SpO2测量
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
uint8_t sensor_data_get_ppg_mode(void);

/*******************************************************************************
 * @fn          bool sensor_data_is_ppg_running(void)
 *******************************************************************************
 * @brief       检查 PPG 是否正在运行
 * @return      bool true=运行中, false=已停止
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
bool sensor_data_is_ppg_running(void);

/*******************************************************************************
 * @fn          bool sensor_data_get_steps(step_counter_data_t *step_data)
 *******************************************************************************
 * @brief       获取步数计数器数据
 * @details     从 SRAM 共享区读取最新的步数数据
 * @param[out]  step_data  指向步数数据结构的指针，用于存储读取的数据
 * @return      bool true=读取成功, false=读取失败（数据无效）
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-04-07
 ******************************************************************************/
bool sensor_data_get_steps(step_counter_data_t *step_data);

/*******************************************************************************
 * @fn          uint32_t sensor_data_get_step_count(void)
 *******************************************************************************
 * @brief       获取当前步数
 * @details     直接返回步数值，失败时返回 0
 * @return      uint32_t 当前步数，0=无效或失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-04-07
 ******************************************************************************/
uint32_t sensor_data_get_step_count(void);

/*******************************************************************************
 * @fn          uint32_t sensor_data_get_read_count(void)
 *******************************************************************************
 * @brief       获取数据读取计数
 * @return      uint32_t 读取次数
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
uint32_t sensor_data_get_read_count(void);

/*******************************************************************************
 * @fn          uint32_t sensor_data_get_last_sequence(void)
 *******************************************************************************
 * @brief       获取最后一次读取的数据序列号
 * @return      uint32_t 序列号
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 ******************************************************************************/
uint32_t sensor_data_get_last_sequence(void);

/*******************************************************************************
 * @fn          void sensor_data_set_ppg_manual_discard_request(uint8_t mode)
 *******************************************************************************
 * @brief       设置 PPG 手动测量丢弃请求标志
 * @details     CM55 在测量失败时写入，CM33-NS 在停止测量时读取
 * @param[in]   mode  0=清除, 1=丢弃 HR, 2=丢弃 SpO2
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-05-12
 ******************************************************************************/
void sensor_data_set_ppg_manual_discard_request(uint8_t mode);

#ifdef __cplusplus
}
#endif

#endif /* SENSOR_DATA_READER_CM55_H_ */
