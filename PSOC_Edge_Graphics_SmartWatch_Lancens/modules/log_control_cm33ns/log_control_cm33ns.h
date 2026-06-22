/*******************************************************************************
 * @file        log_control_cm33ns.h
 * @brief       CM33-NS 专用日志控制系统头文件
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-02-16
 *
 * @details     该头文件定义了CM33-NS专用日志控制系统接口 (CM33-NS 专用版)
 *              包括日志级别控制、输出过滤等功能的函数声明
 * @note        依赖标准C库头文件
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-02-16    liangxiaohu     1.0.0     为 CM33-NS 定制，添加 _cm33ns 后缀避免冲突
 * @endverbatim
 ******************************************************************************/

#ifndef LOG_CONTROL_CM33NS_H_
#define LOG_CONTROL_CM33NS_H_

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdarg.h>


#if defined(__cplusplus)
extern "C" {
#endif

/**
 * @brief 日志级别枚举，用于指定日志输出级别 (CM33-NS 专用版)
 */
typedef enum
{
    LOG_LEVEL_OFF_CM33NS = 0,      /**< 关闭所有日志输出 */
    LOG_LEVEL_ERROR_CM33NS,        /**< 只显示错误 */
    LOG_LEVEL_WARNING_CM33NS,      /**< 显示警告和错误 */
    LOG_LEVEL_INFO_CM33NS,         /**< 显示信息、警告和错误 */
    LOG_LEVEL_DEBUG_CM33NS,        /**< 显示所有日志 */
    LOG_LEVEL_MAX_CM33NS           /**< 日志级别最大值 */
} log_level_cm33ns_t;

/**
 * @brief 初始化LOG控制系统 (CM33-NS 专用版)
 *
 * @details 初始化CM33-NS专用的日志控制系统，设置默认日志级别和状态
 * @return 无返回值
 * @note   必须在使用日志功能前调用此函数
 * @see    log_control_deinit_cm33ns
 * @since  v1.0.0
 * @author liangxiaohu
 * @date   2026-02-16
 */
void log_control_init_cm33ns(void);

/**
 * @brief 设置LOG级别 (CM33-NS 专用版)
 *
 * @details 设置当前日志输出级别，低于设定级别的日志将被过滤
 * @param[in] level 要设置的日志级别
 * @return 无返回值
 * @note   该函数是线程安全的
 * @see    log_get_level_cm33ns
 * @since  v1.0.0
 * @author liangxiaohu
 * @date   2026-02-16
 */
void log_set_level_cm33ns(log_level_cm33ns_t level);

/**
 * @brief 获取当前LOG级别 (CM33-NS 专用版)
 *
 * @details 获取当前设置的日志输出级别
 * @return 当前日志级别
 * @note   该函数是线程安全的
 * @see    log_set_level_cm33ns
 * @since  v1.0.0
 * @author liangxiaohu
 * @date   2026-02-16
 */
log_level_cm33ns_t log_get_level_cm33ns(void);

/**
 * @brief 检查是否应该输出LOG (CM33-NS 专用版)
 *
 * @details 根据当前日志级别和指定级别判断是否应该输出日志
 * @param[in] level 要检查的日志级别
 * @return true=应该输出, false=不应该输出
 * @note   该函数是线程安全的
 * @since  v1.0.0
 * @author liangxiaohu
 * @date   2026-02-16
 */
bool log_should_print_cm33ns(log_level_cm33ns_t level);

/**
 * @brief 临时禁用LOG (CM33-NS 专用版)
 *
 * @details 临时禁用日志输出一段时间，或永久禁用（duration_ms=0）
 * @param[in] duration_ms 禁用持续时间(毫秒), 0表示永久禁用
 * @return 无返回值
 * @note   该函数是线程安全的
 * @see    log_enable_immediately_cm33ns
 * @since  v1.0.0
 * @author liangxiaohu
 * @date   2026-02-16
 */
void log_disable_temporarily_cm33ns(uint32_t duration_ms);

/**
 * @brief 立即恢复LOG输出 (CM33-NS 专用版)
 *
 * @details 立即恢复被临时禁用的日志输出
 * @return 无返回值
 * @note   该函数是线程安全的
 * @see    log_disable_temporarily_cm33ns
 * @since  v1.0.0
 * @author liangxiaohu
 * @date   2026-02-16
 */
void log_enable_immediately_cm33ns(void);

/**
 * @brief 获取LOG级别名称 (CM33-NS 专用版)
 *
 * @details 获取指定日志级别的名称字符串
 * @param[in] level 日志级别
 * @return 日志级别名称字符串
 * @note   返回的字符串不应被修改
 * @since  v1.0.0
 * @author liangxiaohu
 * @date   2026-02-16
 */
const char* log_get_level_name_cm33ns(log_level_cm33ns_t level);

/**
 * @brief 安全的printf替换宏 (CM33-NS 专用版)
 */
#define SAFE_PRINTF_CM33NS(...) do { \
    if (log_should_print_cm33ns(LOG_LEVEL_INFO_CM33NS)) { \
        printf(__VA_ARGS__); \
    } \
} while(0)

/**
 * @brief 错误级别LOG (CM33-NS 专用版)
 */
#define LOG_ERROR_CM33NS(...) do { \
    if (log_should_print_cm33ns(LOG_LEVEL_ERROR_CM33NS)) { \
        printf("[ERROR_CM33NS] "); \
        printf(__VA_ARGS__); \
    } \
} while(0)

/**
 * @brief 警告级别LOG (CM33-NS 专用版)
 */
#define LOG_WARNING_CM33NS(...) do { \
    if (log_should_print_cm33ns(LOG_LEVEL_WARNING_CM33NS)) { \
        printf("[WARN_CM33NS] "); \
        printf(__VA_ARGS__); \
    } \
} while(0)

/**
 * @brief 信息级别LOG (CM33-NS 专用版)
 */
#define LOG_INFO_CM33NS(...) do { \
    if (log_should_print_cm33ns(LOG_LEVEL_INFO_CM33NS)) { \
        printf("[INFO_CM33NS] "); \
        printf(__VA_ARGS__); \
    } \
} while(0)

/**
 * @brief 调试级别LOG (CM33-NS 专用版)
 */
#define LOG_DEBUG_CM33NS(...) do { \
    if (log_should_print_cm33ns(LOG_LEVEL_DEBUG_CM33NS)) { \
        printf("[DEBUG_CM33NS] "); \
        printf(__VA_ARGS__); \
    } \
} while(0)

/**
 * @brief 打印LOG控制系统状态 (CM33-NS 专用版)
 *
 * @details 打印当前日志控制系统的状态信息，用于调试
 * @return 无返回值
 * @note   该函数是线程安全的
 * @since  v1.0.0
 * @author liangxiaohu
 * @date   2026-02-16
 */
void log_print_status_cm33ns(void);

/**
 * @brief 获取LOG统计信息 (CM33-NS 专用版)
 *
 * @details 获取日志系统的统计信息，包括被抑制和总输出数量
 * @param[out] suppressed_count 输出被抑制的日志数量
 * @param[out] total_count 输出总日志数量
 * @return 无返回值
 * @note   该函数是线程安全的
 * @since  v1.0.0
 * @author liangxiaohu
 * @date   2026-02-16
 */
void log_get_statistics_cm33ns(uint32_t* suppressed_count, uint32_t* total_count);

#if defined(__cplusplus)
}
#endif

#endif /* LOG_CONTROL_CM33NS_H_ */

/* [] END OF FILE */