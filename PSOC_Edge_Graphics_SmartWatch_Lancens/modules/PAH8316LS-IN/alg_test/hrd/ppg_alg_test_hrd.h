/**
 * @file        ppg_alg_test_hrd.h
 * @brief       PPG HRD算法测试模块头文件
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-03-16
 *
 * @details     提供统一的HRD算法测试接口，支持多版本库切换
 *              支持的版本：
 *              - V307009_11: hard float, 适用于 CM55
 *              - V307009_12: softfp, 适用于 CM33NS (当前默认)
 *
 * @note        切换版本时只需修改 ppg_config.h 中的 PPG_ALG_HRD_CURRENT_VERSION
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-03-16    liangxiaohu     1.0.0     初始创建 - 统一HRD测试接口
 * @endverbatim
 */

#ifndef PPG_ALG_TEST_HRD_H
#define PPG_ALG_TEST_HRD_H

#include <stdint.h>
#include <stdbool.h>
#include "cy_result.h"

#if defined(__cplusplus)
extern "C" {
#endif

/*******************************************************************************
 * 宏定义 - 支持的HRD算法版本
 ******************************************************************************/

#define PPG_ALG_HRD_VERSION_307009_11    11  /**< hard float, 适用于 CM55 */
#define PPG_ALG_HRD_VERSION_307009_12    12  /**< softfp, 适用于 CM33NS (当前默认) */

/* 默认使用 V307009_12 (softfp, CM33NS兼容) */
#ifndef PPG_ALG_HRD_CURRENT_VERSION
#define PPG_ALG_HRD_CURRENT_VERSION    PPG_ALG_HRD_VERSION_307009_12
#endif

/*******************************************************************************
 * 函数原型
 ******************************************************************************/

/**
 * @fn          cy_rslt_t ppg_alg_test_hrd_init(void)
 *******************************************************************************
 * @brief       初始化HRD算法测试
 * @details     分配算法所需内存，初始化HRD算法库
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - 其他值 : 初始化失败
 * @note        必须在调用 ppg_alg_test_hrd_run 之前调用
 ******************************************************************************/
cy_rslt_t ppg_alg_test_hrd_init(void);

/**
 * @fn          cy_rslt_t ppg_alg_test_hrd_run(void)
 *******************************************************************************
 * @brief       运行HRD算法测试
 * @details     使用预定义的测试数据运行HRD算法验证
 *              输出心率值和信号质量等级到串口
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 测试完成
 *              - 其他值 : 测试失败
 * @note        此函数会阻塞直到测试完成，测试数据量较大时请耐心等待
 ******************************************************************************/
cy_rslt_t ppg_alg_test_hrd_run(void);

/**
 * @fn          cy_rslt_t ppg_alg_test_hrd_deinit(void)
 *******************************************************************************
 * @brief       反初始化HRD算法测试
 * @details     释放算法占用的内存资源
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 反初始化成功
 *              - 其他值 : 反初始化失败
 ******************************************************************************/
cy_rslt_t ppg_alg_test_hrd_deinit(void);

/**
 * @fn          int32_t ppg_alg_test_hrd_get_version(void)
 *******************************************************************************
 * @brief       获取当前HRD算法库版本
 * @details     返回算法库的版本号
 * @return      int32_t 版本号
 ******************************************************************************/
int32_t ppg_alg_test_hrd_get_version(void);

/**
 * @fn          uint32_t ppg_alg_test_hrd_get_mem_size(void)
 *******************************************************************************
 * @brief       获取HRD算法库所需内存大小
 * @details     返回算法库运行所需的内存大小（字节）
 * @return      uint32_t 内存大小（字节）
 ******************************************************************************/
uint32_t ppg_alg_test_hrd_get_mem_size(void);

/**
 * @fn          bool ppg_alg_test_hrd_is_initialized(void)
 *******************************************************************************
 * @brief       检查HRD算法测试是否已初始化
 * @details     返回算法库的初始化状态
 * @return      bool
 *              - true : 已初始化
 *              - false : 未初始化
 ******************************************************************************/
bool ppg_alg_test_hrd_is_initialized(void);

/**
 * @fn          const char* ppg_alg_test_hrd_get_version_string(void)
 *******************************************************************************
 * @brief       获取当前使用的库版本字符串
 * @details     返回可读的版本信息字符串，用于调试输出
 * @return      const char* 版本字符串
 ******************************************************************************/
const char* ppg_alg_test_hrd_get_version_string(void);

#if defined(__cplusplus)
}
#endif

#endif /* PPG_ALG_TEST_HRD_H */
