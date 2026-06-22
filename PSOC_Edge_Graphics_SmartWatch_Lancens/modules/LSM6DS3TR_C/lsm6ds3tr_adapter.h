/*******************************************************************************
 * @file        lsm6ds3tr_adapter.h
 * @brief       LSM6DS3TR传感器驱动适配器头文件
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-01-11
 *
 * @details     该文件提供LSM6DS3TR传感器驱动适配器的函数声明，包括I2C通信接口和
 *              针对加速度计、陀螺仪和计步器功能的传感器特定函数。
 * @note        该适配器层简化了与主应用程序的集成。
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         修改日志
 * @verbatim
 *  日期          作者          版本      描述
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-11  liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#ifndef LSM6DS3TR_ADAPTER_H
#define LSM6DS3TR_ADAPTER_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* I2C通信接口函数 */
uint32_t Sensor_I2C_Read(uint8_t i2c_addr, uint8_t reg,
                    uint8_t *bufp, uint16_t size, uint16_t timeoutMs);

uint32_t Sensor_I2C_Write(uint8_t i2c_addr, uint8_t reg,
                    const uint8_t *bufp, uint16_t size, uint16_t timeoutMs);

/* LSM6DS3TR-C驱动接口函数 - 实现在lsm6ds3tr/examples/lsm6ds3tr_c_hia.c中 */
void lsm6ds3tr_c_hia_init(void);
uint8_t lsm6ds3tr_c_hia_read_raw(int16_t *acc);
bool lsm6ds3tr_c_hia_data_ready(void);
bool lsm6ds3tr_c_hia_wait_data_ready(uint32_t timeout_ms);  /* Event-driven: block wait for data ready */
void* lsm6ds3tr_c_hia_get_sem(void);  /* Debug: get semaphore pointer */

/* LSM6DS3TR计步功能接口函数 - 实现在lsm6ds3tr_step_counter.c中 */
int32_t lsm6ds3tr_step_counter_enable(void);
int32_t lsm6ds3tr_step_counter_disable(void);
int32_t lsm6ds3tr_step_counter_reset(void);
int32_t lsm6ds3tr_read_step_counter(uint16_t *steps);
int32_t lsm6ds3tr_configure_step_counter(uint8_t threshold,
                                        uint8_t min_threshold,
                                        uint8_t min_step,
                                        uint8_t latency);

/* LSM6DS3TR睡眠功能接口函数 */
int32_t lsm6ds3tr_sleep(void);

/*============================================================================
 * LSM6DS3TR 环形缓冲区接口 (用于PPG任务获取加速度数据)
 * 
 * 设计说明：
 * - LSM6DS3TR持续采集加速度数据(26Hz)，用于计步和跌倒检测
 * - 数据自动存入环形缓冲区
 * - PPG需要数据时，直接读取缓冲区中的最新样本，无需通知LSM6DS3TR
 *===========================================================================*/

/*******************************************************************************
 * @fn          void lsm6ds3tr_acc_buffer_write(int16_t *acc_data)
 *******************************************************************************
 * @brief       向环形缓冲区写入一个加速度样本（LSM6DS3TR任务调用）
 * @param[in]   acc_data  加速度数据 [X, Y, Z]
 * @note        此函数由LSM6DS3TR任务在数据就绪时调用
 *******************************************************************************/
void lsm6ds3tr_acc_buffer_write(int16_t *acc_data);

/*******************************************************************************
 * @fn          int32_t lsm6ds3tr_acc_buffer_read_latest(int16_t *acc_data, uint32_t num_samples)
 *******************************************************************************
 * @brief       读取环形缓冲区中最新的N个加速度样本（PPG任务调用）
 * @details     LSM6DS3TR持续采集数据到环形缓冲区，PPG需要数据时直接读取
 *              最新的num_samples个样本，不需要通知LSM6DS3TR。
 * @param[out]  acc_data      加速度数据缓冲区 (大小 >= num_samples * 3)
 * @param[in]   num_samples   需要读取的样本数（建议HR: 25, SpO2: 26）
 * @return      int32_t       实际读取的样本数
 * @note        - 如果缓冲区中样本数不足，返回实际可提供的样本数
 *              - 数据按时间顺序排列（旧→新）
 *              - 此函数不会阻塞LSM6DS3TR的采集
 *******************************************************************************/
int32_t lsm6ds3tr_acc_buffer_read_latest(int16_t *acc_data, uint32_t num_samples);

/*******************************************************************************
 * @fn          uint32_t lsm6ds3tr_acc_buffer_get_count(void)
 *******************************************************************************
 * @brief       获取环形缓冲区中当前的样本总数
 * @return      uint32_t 缓冲区中的样本数
 *******************************************************************************/
uint32_t lsm6ds3tr_acc_buffer_get_count(void);

/*******************************************************************************
 * @fn          void lsm6ds3tr_acc_buffer_clear(void)
 *******************************************************************************
 * @brief       清空环形缓冲区
 * @note        在需要重新开始采集时调用（如PPG测量开始）
 *******************************************************************************/
void lsm6ds3tr_acc_buffer_clear(void);

#ifdef __cplusplus
}
#endif

#endif // LSM6DS3TR_ADAPTER_H