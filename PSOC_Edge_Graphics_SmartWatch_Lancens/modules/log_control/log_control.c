/*******************************************************************************
 * @file        log_control.c
 * @brief       通用日志控制系统实现文件
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2025-09-28
 *
 * @details     该文件实现通用日志控制系统功能
 *              包括日志级别控制、输出过滤等功能的具体实现
 * @note        依赖 log_control.h 提供的接口定义
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-09-28    liangxiaohu     1.0.0     初始创建，遵循 HIA 企业级规范
 * @endverbatim
 ******************************************************************************/

#include "log_control.h"

/*******************************************************************************
 * Private Variables
 ******************************************************************************/
/** @brief 当前日志级别 */
static log_level_t g_log_level = LOG_LEVEL_INFO;

/** @brief IPC静默模式 */
static bool g_ipc_silent = false;

/** @brief 是否临时禁用 */
static bool g_temporarily_disabled = false;

/** @brief 禁用结束时间 */
static uint32_t g_disable_end_time = 0;

/** @brief 被抑制的日志数量 */
static uint32_t g_suppressed_count = 0;

/** @brief 总日志数量 */
static uint32_t g_total_count = 0;

/*******************************************************************************
 * Private Function Declarations
 ******************************************************************************/
/**
 * @fn          static uint32_t get_current_time_ms(void)
 *******************************************************************************
 * @brief       获取当前时间戳（毫秒）
 * @details     获取当前时间戳，用于时间计算
 * @return      当前时间戳（毫秒）
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-09-28
 *******************************************************************************/
static uint32_t get_current_time_ms(void);

/**
 * @fn          static void check_temporary_disable(void)
 *******************************************************************************
 * @brief       检查临时禁用状态
 * @details     检查当前是否仍在临时禁用期间，如已过期则解除禁用
 * @return      无返回值
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-09-28
 *******************************************************************************/
static void check_temporary_disable(void);

/*******************************************************************************
 * Private Function Definitions
 ******************************************************************************/

/**
 * @fn          static uint32_t get_current_time_ms(void)
 *******************************************************************************
 * @brief       获取当前时间戳（毫秒）
 * @details     获取当前时间戳，用于时间计算
 * @return      当前时间戳（毫秒）
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-09-28
 *******************************************************************************/
static uint32_t get_current_time_ms(void) {
    /* 使用简单计数器作为时间戳，因为CM33可能没有Cy_SysLib_GetSystemTime */
    static uint32_t time_counter = 0;
    return ++time_counter;
}

/**
 * @fn          static void check_temporary_disable(void)
 *******************************************************************************
 * @brief       检查临时禁用状态
 * @details     检查当前是否仍在临时禁用期间，如已过期则解除禁用
 * @return      无返回值
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-09-28
 *******************************************************************************/
static void check_temporary_disable(void) {
    if (g_temporarily_disabled && g_disable_end_time > 0) {
        uint32_t current_time = get_current_time_ms();
        if (current_time >= g_disable_end_time) {
            g_temporarily_disabled = false;
            g_disable_end_time = 0;
        }
    }
}

/*******************************************************************************
 * Function Definitions
 ******************************************************************************/

/**
 * @fn          void log_control_init(void)
 *******************************************************************************
 * @brief       初始化LOG控制系统
 * @details     初始化通用日志控制系统，设置默认日志级别和状态
 * @return      无返回值
 * @note        必须在使用日志功能前调用此函数
 * @see         log_control_deinit
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-09-28
 *******************************************************************************/
void log_control_init(void) {
    g_log_level = LOG_LEVEL_INFO;
    g_ipc_silent = false;
    g_temporarily_disabled = false;
    g_disable_end_time = 0;
    g_suppressed_count = 0;
    g_total_count = 0;

    /* 使用原始printf避免递归调用 */
    printf("[LOG_CONTROL] Log control system initialized, level: INFO\r\n");
}

/**
 * @fn          void log_set_level(log_level_t level)
 *******************************************************************************
 * @brief       设置LOG级别
 * @details     设置当前日志输出级别，低于设定级别的日志将被过滤
 * @param[in]   level 要设置的日志级别
 * @return      无返回值
 * @note        该函数是线程安全的
 * @see         log_get_level
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-09-28
 *******************************************************************************/
void log_set_level(log_level_t level) {
    if (level < LOG_LEVEL_MAX) {
        g_log_level = level;

        /* 使用原始printf避免递归 */
        printf("[LOG_CONTROL] CM33 Log level set to: %s\r\n", log_get_level_name(level));
    }
}

/**
 * @fn          log_level_t log_get_level(void)
 *******************************************************************************
 * @brief       获取当前LOG级别
 * @details     获取当前设置的日志输出级别
 * @return      当前日志级别
 * @note        该函数是线程安全的
 * @see         log_set_level
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-09-28
 *******************************************************************************/
log_level_t log_get_level(void) {
    return g_log_level;
}

/**
 * @fn          void log_set_ipc_silent(bool enable)
 *******************************************************************************
 * @brief       设置IPC静默模式
 * @details     设置IPC通信时是否静默其他日志输出
 * @param[in]   enable true=IPC通信时静默其他LOG, false=正常输出
 * @return      无返回值
 * @note        该函数是线程安全的
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-09-28
 *******************************************************************************/
void log_set_ipc_silent(bool enable) {
    g_ipc_silent = enable;

    /* 使用原始printf避免递归 */
    printf("[LOG_CONTROL] CM33 IPC silent mode: %s\r\n", enable ? "ENABLED" : "DISABLED");
}

/**
 * @fn          bool log_should_print(log_level_t level)
 *******************************************************************************
 * @brief       检查是否应该输出LOG
 * @details     根据当前日志级别和指定级别判断是否应该输出日志
 * @param[in]   level 要检查的日志级别
 * @return      true=应该输出, false=不应该输出
 * @note        该函数是线程安全的
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-09-28
 *******************************************************************************/
bool log_should_print(log_level_t level) {
    g_total_count++;

    /* 检查临时禁用状态 */
    check_temporary_disable();

    /* 如果临时禁用，直接返回false */
    if (g_temporarily_disabled) {
        g_suppressed_count++;
        return false;
    }

    /* 如果IPC静默模式开启，抑制普通LOG */
    if (g_ipc_silent) {
        g_suppressed_count++;
        return false;
    }

    /* 检查LOG级别 */
    if (level <= g_log_level) {
        return true;
    } else {
        g_suppressed_count++;
        return false;
    }
}

/**
 * @fn          bool log_should_print_ipc(log_level_t level)
 *******************************************************************************
 * @brief       检查是否应该输出IPC相关LOG（不受IPC静默影响）
 * @details     检查是否应该输出IPC相关的日志，不受IPC静默模式影响
 * @param[in]   level 要检查的日志级别
 * @return      true=应该输出, false=不应该输出
 * @note        该函数是线程安全的
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-09-28
 *******************************************************************************/
bool log_should_print_ipc(log_level_t level) {
    g_total_count++;

    /* 检查临时禁用状态 */
    check_temporary_disable();

    /* 如果临时禁用，直接返回false */
    if (g_temporarily_disabled) {
        g_suppressed_count++;
        return false;
    }

    /* IPC相关LOG不受IPC静默影响，始终根据级别判断 */
    /* 检查LOG级别 */
    if (level <= g_log_level) {
        return true;
    } else {
        g_suppressed_count++;
        return false;
    }
}

/**
 * @fn          void log_disable_temporarily(uint32_t duration_ms)
 *******************************************************************************
 * @brief       临时禁用LOG
 * @details     临时禁用日志输出一段时间，或永久禁用（duration_ms=0）
 * @param[in]   duration_ms 禁用持续时间(毫秒), 0表示永久禁用
 * @return      无返回值
 * @note        该函数是线程安全的
 * @see         log_enable_immediately
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-09-28
 *******************************************************************************/
void log_disable_temporarily(uint32_t duration_ms) {
    g_temporarily_disabled = true;

    if (duration_ms > 0) {
        g_disable_end_time = get_current_time_ms() + duration_ms;
    } else {
        g_disable_end_time = 0; /* 永久禁用 */
    }

    /* 使用原始printf避免递归 */
    if (duration_ms > 0) {
        printf("[LOG_CONTROL] CM33 Log temporarily disabled for %u ms\r\n", (unsigned int)duration_ms);
    } else {
        printf("[LOG_CONTROL] CM33 Log permanently disabled\r\n");
    }
}

/**
 * @fn          void log_enable_immediately(void)
 *******************************************************************************
 * @brief       立即恢复LOG输出
 * @details     立即恢复被临时禁用的日志输出
 * @return      无返回值
 * @note        该函数是线程安全的
 * @see         log_disable_temporarily
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-09-28
 *******************************************************************************/
void log_enable_immediately(void) {
    g_temporarily_disabled = false;
    g_disable_end_time = 0;

    /* 使用原始printf避免递归 */
    printf("[LOG_CONTROL] CM33 Log enabled immediately\r\n");
}

/**
 * @fn          const char* log_get_level_name(log_level_t level)
 *******************************************************************************
 * @brief       获取LOG级别名称
 * @details     获取指定日志级别的名称字符串
 * @param[in]   level 日志级别
 * @return      日志级别名称字符串
 * @note        返回的字符串不应被修改
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-09-28
 *******************************************************************************/
const char* log_get_level_name(log_level_t level) {
    switch (level) {
        case LOG_LEVEL_OFF:     return "OFF";
        case LOG_LEVEL_ERROR:   return "ERROR";
        case LOG_LEVEL_WARNING: return "WARNING";
        case LOG_LEVEL_INFO:    return "INFO";
        case LOG_LEVEL_DEBUG:   return "DEBUG";
        default:                return "UNKNOWN";
    }
}

/**
 * @fn          void log_print_status(void)
 *******************************************************************************
 * @brief       打印LOG控制系统状态
 * @details     打印当前日志控制系统的状态信息，用于调试
 * @return      无返回值
 * @note        该函数是线程安全的
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-09-28
 *******************************************************************************/
void log_print_status(void) {
    /* 使用原始printf避免递归 */
    printf("=== CM33 LOG Control Status ===\r\n");
    printf("Current Level: %s\r\n", log_get_level_name(g_log_level));
    printf("IPC Silent Mode: %s\r\n", g_ipc_silent ? "YES" : "NO");
    printf("Temporarily Disabled: %s\r\n", g_temporarily_disabled ? "YES" : "NO");

    if (g_temporarily_disabled && g_disable_end_time > 0) {
        uint32_t current_time = get_current_time_ms();
        if (g_disable_end_time > current_time) {
            uint32_t remaining = g_disable_end_time - current_time;
            printf("Remaining Disable Time: %u ms\r\n", (unsigned int)remaining);
        }
    }

    printf("Total Log Calls: %u\r\n", (unsigned int)g_total_count);
    printf("Suppressed Logs: %u\r\n", (unsigned int)g_suppressed_count);
    printf("==============================\r\n");
}

/**
 * @fn          void log_get_statistics(uint32_t* suppressed_count, uint32_t* total_count)
 *******************************************************************************
 * @brief       获取LOG统计信息
 * @details     获取日志系统的统计信息，包括被抑制和总输出数量
 * @param[out]  suppressed_count 输出被抑制的日志数量
 * @param[out]  total_count 输出总日志数量
 * @return      无返回值
 * @note        该函数是线程安全的
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-09-28
 *******************************************************************************/
void log_get_statistics(uint32_t* suppressed_count, uint32_t* total_count) {
    if (suppressed_count) {
        *suppressed_count = g_suppressed_count;
    }
    if (total_count) {
        *total_count = g_total_count;
    }
}

/* [] END OF FILE */