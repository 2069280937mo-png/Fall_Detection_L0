/**
 * @file        ppg.h
 * @brief       PPG（光电容积脉搏波）传感器模块主头文件
 * @author      liangxiaohu
 * @version     1.0.1
 * @date        2025-11-08
 *
 * @details     提供PPG传感器（心率传感器）的初始化和数据采集接口
 *              支持PAH8151 HRD V307009心率检测算法 (hrd_alg/目录)
 * @note        该模块使用PAH831X传感器及PPG I2C总线与传感器通信
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-11-04    liangxiaohu     1.0.0     初始创建
 *  2025-11-08    liangxiaohu     1.0.1     集成PAH8151 HRD V307009算法库
 * @endverbatim
 */

#ifndef PPG_H
#define PPG_H

#include "cy_result.h"
#include "pah831x_drv.h"
#include "ppg_config.h"

#if defined(__cplusplus)
extern "C" {
#endif

/*******************************************************************************
 * 宏定义
 ******************************************************************************/

/* PPG传感器默认I2C地址 */
#define PPG_SENSOR_DEFAULT_ADDR     (PAH831X_DEFAULT_ADDR)   /* PAH831X传感器的I2C地址 */

/* PPG任务配置 */
#ifndef PPG_TASK_PRIORITY
#define PPG_TASK_PRIORITY           (PAH831X_TASK_PRIORITY)
#endif
#ifndef PPG_TASK_STACK_SIZE
#define PPG_TASK_STACK_SIZE         (PAH831X_TASK_STACK_SIZE)
#endif

/*******************************************************************************
 * 函数原型
 ******************************************************************************/

/**
 * @fn          cy_rslt_t ppg_init(void)
 *******************************************************************************
 * @brief       PPG传感器模块初始化
 * @details     初始化PPG传感器模块，包括I2C通信和传感器配置
 *              同时初始化PAH8151 HRD V307009心率检测算法库 (hrd_alg/)
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - 其他值 : 初始化失败
 * @note        必须在I2C控制器初始化后调用
 * @see         ppg_deinit(), ppg_start_task()
 ******************************************************************************/
cy_rslt_t ppg_init(void);

/**
 * @fn          cy_rslt_t ppg_deinit(void)
 *******************************************************************************
 * @brief       PPG传感器模块反初始化
 * @details     释放PPG传感器模块占用的资源，包括PAH8151 HRD V307009算法库资源
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 反初始化成功
 *              - 其他值 : 反初始化失败
 * @see         ppg_init()
 ******************************************************************************/
cy_rslt_t ppg_deinit(void);

/**
 * @fn          cy_rslt_t ppg_start_task(void)
 *******************************************************************************
 * @brief       启动PPG数据采集任务
 * @details     创建并启动PPG数据采集任务，该任务会周期性读取PPG传感器数据
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 任务启动成功
 *              - 其他值 : 任务启动失败
 * @note        该任务优先级为 PPG_TASK_PRIORITY
 * @see         PPG_TASK_PRIORITY, PPG_TASK_STACK_SIZE
 ******************************************************************************/
cy_rslt_t ppg_start_task(void);

/**
 * @fn          cy_rslt_t ppg_read_raw_data(uint32_t *red_data, uint32_t *ir_data)
 *******************************************************************************
 * @brief       读取PPG原始数据
 * @details     从PPG传感器读取红光和红外光的原始数据
 * @param[out]  red_data    红光通道数据
 * @param[out]  ir_data     红外光通道数据
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 读取成功
 *              - 其他值 : 读取失败
 * @note        此函数可由其他任务调用获取PPG数据
 ******************************************************************************/
cy_rslt_t ppg_read_raw_data(uint32_t *red_data, uint32_t *ir_data);

/**
 * @fn          cy_rslt_t ppg_calculate_heart_rate(uint32_t *heart_rate)
 *******************************************************************************
 * @brief       计算心率
 * @details     基于PPG原始数据和MEMS数据计算心率值
 *              使用PAH8151 HRD V307009算法库 (hrd_alg/ 目录)
 * @param[out]  heart_rate  计算出的心率值（BPM）
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 计算成功
 *              - 其他值 : 计算失败
 ******************************************************************************/
cy_rslt_t ppg_calculate_heart_rate(uint32_t *heart_rate);

/**
 * @fn          cy_rslt_t ppg_get_status_info(char *info_str, uint32_t max_len)
 *******************************************************************************
 * @brief       获取PPG传感器状态信息
 * @details     获取PAH831X传感器的状态信息字符串
 * @param[out]  info_str    状态信息字符串输出缓冲区
 * @param[in]   max_len     输出缓冲区最大长度
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 获取成功
 *              - 其他值 : 获取失败
 ******************************************************************************/
cy_rslt_t ppg_get_status_info(char *info_str, uint32_t max_len);

/**
 * @fn          cy_rslt_t ppg_register_test(void)
 *******************************************************************************
 * @brief       PPG传感器寄存器读写测试
 * @details     测试PPG传感器寄存器的读写功能
 *              使用pah831x_comm.h中的接口实现burst read verification功能
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 测试成功
 *              - 其他值 : 测试失败
 ******************************************************************************/
cy_rslt_t ppg_register_test(void);

/**
 * @fn          void ppg_run_hrd_test(void)
 *******************************************************************************
 * @brief       运行PAH8151 HRD V307009算法测试
 * @details     执行类似test_library_HRD_v30x009的测试，使用预定义数据验证算法库
 *              来自 hrd_alg/ 目录中的测试数据
 * @return      无
 ******************************************************************************/
void ppg_run_hrd_test(void);

#if defined(__cplusplus)
}
#endif

#endif /* PPG_H */