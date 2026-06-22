/*******************************************************************************
 * @file        log_control.h
 * @brief       通用日志控制系统头文件
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2025-09-28
 *
 * @details     该头文件定义了通用日志控制系统接口
 *              包括日志级别控制、输出过滤等功能的函数声明
 * @note        依赖标准C库头文件
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-09-28    liangxiaohu     1.0.0     初始创建，遵循 HIA 企业级规范
 * @endverbatim
 ******************************************************************************/

#ifndef LOG_CONTROL_H_
#define LOG_CONTROL_H_

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdarg.h>


#if defined(__cplusplus)
extern "C" {
#endif

/**
 * @brief 日志级别枚举，用于指定日志输出级别
 */
typedef enum
{
    LOG_LEVEL_OFF = 0,      /**< 关闭所有日志输出 */
    LOG_LEVEL_ERROR,        /**< 只显示错误 */
    LOG_LEVEL_WARNING,      /**< 显示警告和错误 */
    LOG_LEVEL_INFO,         /**< 显示信息、警告和错误 */
    LOG_LEVEL_DEBUG,        /**< 显示所有日志 */
    LOG_LEVEL_MAX           /**< 日志级别最大值 */
} log_level_t;

/**
 * @brief 初始化LOG控制系统
 *
 * @details 初始化通用日志控制系统，设置默认日志级别和状态
 * @return 无返回值
 * @note   必须在使用日志功能前调用此函数
 * @see    log_control_deinit
 * @since  v1.0.0
 * @author liangxiaohu
 * @date   2025-09-28
 */
void log_control_init(void);

/**
 * @brief 设置LOG级别
 *
 * @details 设置当前日志输出级别，低于设定级别的日志将被过滤
 * @param[in] level 要设置的日志级别
 * @return 无返回值
 * @note   该函数是线程安全的
 * @see    log_get_level
 * @since  v1.0.0
 * @author liangxiaohu
 * @date   2025-09-28
 */
void log_set_level(log_level_t level);

/**
 * @brief 获取当前LOG级别
 *
 * @details 获取当前设置的日志输出级别
 * @return 当前日志级别
 * @note   该函数是线程安全的
 * @see    log_set_level
 * @since  v1.0.0
 * @author liangxiaohu
 * @date   2025-09-28
 */
log_level_t log_get_level(void);

/**
 * @brief 检查是否应该输出LOG
 *
 * @details 根据当前日志级别和指定级别判断是否应该输出日志
 * @param[in] level 要检查的日志级别
 * @return true=应该输出, false=不应该输出
 * @note   该函数是线程安全的
 * @since  v1.0.0
 * @author liangxiaohu
 * @date   2025-09-28
 */
bool log_should_print(log_level_t level);

/**
 * @brief 临时禁用LOG
 *
 * @details 临时禁用日志输出一段时间，或永久禁用（duration_ms=0）
 * @param[in] duration_ms 禁用持续时间(毫秒), 0表示永久禁用
 * @return 无返回值
 * @note   该函数是线程安全的
 * @see    log_enable_immediately
 * @since  v1.0.0
 * @author liangxiaohu
 * @date   2025-09-28
 */
void log_disable_temporarily(uint32_t duration_ms);

/**
 * @brief 立即恢复LOG输出
 *
 * @details 立即恢复被临时禁用的日志输出
 * @return 无返回值
 * @note   该函数是线程安全的
 * @see    log_disable_temporarily
 * @since  v1.0.0
 * @author liangxiaohu
 * @date   2025-09-28
 */
void log_enable_immediately(void);

/**
 * @brief 获取LOG级别名称
 *
 * @details 获取指定日志级别的名称字符串
 * @param[in] level 日志级别
 * @return 日志级别名称字符串
 * @note   返回的字符串不应被修改
 * @since  v1.0.0
 * @author liangxiaohu
 * @date   2025-09-28
 */
const char* log_get_level_name(log_level_t level);

/**
 * @brief 打印LOG控制系统状态
 *
 * @details 打印当前日志控制系统的状态信息，用于调试
 * @return 无返回值
 * @note   该函数是线程安全的
 * @since  v1.0.0
 * @author liangxiaohu
 * @date   2025-09-28
 */
void log_print_status(void);

/**
 * @brief 获取LOG统计信息
 *
 * @details 获取日志系统的统计信息，包括被抑制和总输出数量
 * @param[out] suppressed_count 输出被抑制的日志数量
 * @param[out] total_count 输出总日志数量
 * @return 无返回值
 * @note   该函数是线程安全的
 * @since  v1.0.0
 * @author liangxiaohu
 * @date   2025-09-28
 */
void log_get_statistics(uint32_t* suppressed_count, uint32_t* total_count);

/**
 * @brief 设置IPC静默模式
 *
 * @details 设置IPC通信时是否静默其他日志输出
 * @param[in] enable true=IPC通信时静默其他LOG, false=正常输出
 * @return 无返回值
 * @note   该函数是线程安全的
 * @since  v1.0.0
 * @author liangxiaohu
 * @date   2025-09-28
 */
void log_set_ipc_silent(bool enable);

/**
 * @brief 检查是否应该输出IPC相关LOG（不受IPC静默影响）
 *
 * @details 检查是否应该输出IPC相关的日志，不受IPC静默模式影响
 * @param[in] level 要检查的日志级别
 * @return true=应该输出, false=不应该输出
 * @note   该函数是线程安全的
 * @since  v1.0.0
 * @author liangxiaohu
 * @date   2025-09-28
 */
bool log_should_print_ipc(log_level_t level);

/**
 * @brief 安全的printf替换宏
 */
#define SAFE_PRINTF(...) do { \
    if (log_should_print(LOG_LEVEL_INFO)) { \
        printf(__VA_ARGS__); \
    } \
} while(0)

/**
 * @brief 错误级别LOG
 */
#define LOG_ERROR(...) do { \
    if (log_should_print(LOG_LEVEL_ERROR)) { \
        printf("[ERROR] "); \
        printf(__VA_ARGS__); \
    } \
} while(0)

/**
 * @brief 警告级别LOG
 */
#define LOG_WARNING(...) do { \
    if (log_should_print(LOG_LEVEL_WARNING)) { \
        printf("[WARN] "); \
        printf(__VA_ARGS__); \
    } \
} while(0)

/**
 * @brief 信息级别LOG
 */
#define LOG_INFO(...) do { \
    if (log_should_print(LOG_LEVEL_INFO)) { \
        printf("[INFO] "); \
        printf(__VA_ARGS__); \
    } \
} while(0)

/**
 * @brief 调试级别LOG
 */
#define LOG_DEBUG(...) do { \
    if (log_should_print(LOG_LEVEL_DEBUG)) { \
        printf("[DEBUG] "); \
        printf(__VA_ARGS__); \
    } \
} while(0)

/**
 * @brief IPC错误级别LOG
 */
#define IPC_LOG_ERROR(...) do { \
    if (log_should_print_ipc(LOG_LEVEL_ERROR)) { \
        printf("[IPC_ERROR] "); \
        printf(__VA_ARGS__); \
    } \
} while(0)

/**
 * @brief IPC警告级别LOG
 */
#define IPC_LOG_WARNING(...) do { \
    if (log_should_print_ipc(LOG_LEVEL_WARNING)) { \
        printf("[IPC_WARN] "); \
        printf(__VA_ARGS__); \
    } \
} while(0)

/**
 * @brief IPC信息级别LOG
 */
#define IPC_LOG_INFO(...) do { \
    if (log_should_print_ipc(LOG_LEVEL_INFO)) { \
        printf("[IPC_INFO] "); \
        printf(__VA_ARGS__); \
    } \
} while(0)

/**
 * @brief IPC调试级别LOG
 */
#define IPC_LOG_DEBUG(...) do { \
    if (log_should_print_ipc(LOG_LEVEL_DEBUG)) { \
        printf("[IPC_DEBUG] "); \
        printf(__VA_ARGS__); \
    } \
} while(0)

#if defined(__cplusplus)
}
#endif

#endif /* LOG_CONTROL_H_ */

/* [] END OF FILE */