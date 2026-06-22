/*******************************************************************************
 * @file        alg_log_control.h
 * @brief       PPG 算法专用日志控制系统头文件
 * @author      Gemini-3-Flash-Preview
 * @version     1.0.0
 * @date        2026-03-18
 *
 * @details     该头文件定义了 PPG 算法专用的日志控制接口，用于分离系统日志和算法调试日志。
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#ifndef ALG_LOG_CONTROL_H_
#define ALG_LOG_CONTROL_H_

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * @brief 算法日志级别枚举
 */
typedef enum
{
    ALG_LOG_LEVEL_OFF = 0,      /**< 关闭所有算法日志 */
    ALG_LOG_LEVEL_RESULT,       /**< 仅输出最终算法结果 (HR, SPO2) */
    ALG_LOG_LEVEL_DEBUG,        /**< 输出算法流程调试信息 */
    ALG_LOG_LEVEL_INTERNAL,     /**< 输出算法内部中间变量和原始数据 (极其刷屏) */
    ALG_LOG_LEVEL_MAX
} alg_log_level_t;

/**
 * @brief 设置算法日志级别
 */
void alg_log_set_level(alg_log_level_t level);

/**
 * @brief 获取当前算法日志级别
 */
alg_log_level_t alg_log_get_level(void);

/**
 * @brief 检查是否应该输出算法日志
 */
bool alg_log_should_print(alg_log_level_t level);

/**
 * @brief 算法结果日志宏 (建议默认开启)
 */
#define ALG_LOG_RESULT(fmt, ...) do { \
    if (alg_log_should_print(ALG_LOG_LEVEL_RESULT)) { \
        printf("[ALG-RES] " fmt, ##__VA_ARGS__); \
    } \
} while(0)

/**
 * @brief 算法调试日志宏
 */
#define ALG_LOG_DEBUG(fmt, ...) do { \
    if (alg_log_should_print(ALG_LOG_LEVEL_DEBUG)) { \
        printf("[ALG-DBG] " fmt, ##__VA_ARGS__); \
    } \
} while(0)

/**
 * @brief 算法内部细节日志宏 (慎用，刷屏专用)
 */
#define ALG_LOG_INTERNAL(fmt, ...) do { \
    if (alg_log_should_print(ALG_LOG_LEVEL_INTERNAL)) { \
        printf("[ALG-INT] " fmt, ##__VA_ARGS__); \
    } \
} while(0)

#if defined(__cplusplus)
}
#endif

#endif /* ALG_LOG_CONTROL_H_ */
