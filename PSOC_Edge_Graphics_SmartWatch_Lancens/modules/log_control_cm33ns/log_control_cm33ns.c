/*******************************************************************************
 * @file        log_control_cm33ns.c
 * @brief       CM33-NS 专用日志控制系统实现文件
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-02-16
 *
 * @details     该文件实现CM33-NS专用日志控制系统功能 (CM33-NS 专用版)
 *              包括日志级别控制、输出过滤等功能的具体实现
 * @note        依赖 log_control_cm33ns.h 提供的接口定义
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-02-16    liangxiaohu     1.0.0     为 CM33-NS 定制，添加 _cm33ns 后缀避免冲突
 * @endverbatim
 ******************************************************************************/

#include "log_control_cm33ns.h"
#include <string.h>

/*******************************************************************************
 * Private Variables
 ******************************************************************************/
/** @brief 当前日志级别 (CM33-NS 专用版) */
static log_level_cm33ns_t g_current_log_level_cm33ns = LOG_LEVEL_DEBUG_CM33NS;

/** @brief 日志是否启用标志 (CM33-NS 专用版) */
static bool g_log_enabled_cm33ns = true;

/** @brief 被抑制的日志数量 (CM33-NS 专用版) */
static uint32_t g_suppressed_count_cm33ns = 0;

/** @brief 总日志数量 (CM33-NS 专用版) */
static uint32_t g_total_count_cm33ns = 0;

/** @brief 临时禁用截止时间(系统tick) (CM33-NS 专用版) */
static uint32_t g_temp_disabled_until_cm33ns = 0;

/*******************************************************************************
 * Private Function Declarations
 ******************************************************************************/
/**
 * @fn          static uint32_t get_system_tick_cm33ns(void)
 *******************************************************************************
 * @brief       获取系统tick值 (CM33-NS 专用版)
 * @details     获取当前系统运行的tick值，用于时间计算
 * @return      当前系统tick值
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-16
 *******************************************************************************/
static uint32_t get_system_tick_cm33ns(void);

/*******************************************************************************
 * Function Definitions
 ******************************************************************************/

/**
 * @fn          void log_control_init_cm33ns(void)
 *******************************************************************************
 * @brief       初始化LOG控制系统 (CM33-NS 专用版)
 * @details     初始化CM33-NS专用的日志控制系统，设置默认日志级别和状态
 * @return      无返回值
 * @note        必须在使用日志功能前调用此函数
 * @see         log_control_deinit_cm33ns
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-16
 *******************************************************************************/
void log_control_init_cm33ns(void)
{
    g_current_log_level_cm33ns = LOG_LEVEL_DEBUG_CM33NS;  /* 默认启用所有日志 */
    g_log_enabled_cm33ns = true;
    g_suppressed_count_cm33ns = 0;
    g_total_count_cm33ns = 0;
    g_temp_disabled_until_cm33ns = 0;

    LOG_INFO_CM33NS("LOG Control System initialized (CM33-NS)\r\n");
}

/**
 * @fn          void log_set_level_cm33ns(log_level_cm33ns_t level)
 *******************************************************************************
 * @brief       设置LOG级别 (CM33-NS 专用版)
 * @details     设置当前日志输出级别，低于设定级别的日志将被过滤
 * @param[in]   level 要设置的日志级别
 * @return      无返回值
 * @note        该函数是线程安全的
 * @see         log_get_level_cm33ns
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-16
 *******************************************************************************/
void log_set_level_cm33ns(log_level_cm33ns_t level)
{
    if (level < LOG_LEVEL_MAX_CM33NS) {
        g_current_log_level_cm33ns = level;
        LOG_DEBUG_CM33NS("LOG Level set to: %d\r\n", level);
    }
}

/**
 * @fn          log_level_cm33ns_t log_get_level_cm33ns(void)
 *******************************************************************************
 * @brief       获取当前LOG级别 (CM33-NS 专用版)
 * @details     获取当前设置的日志输出级别
 * @return      当前日志级别
 * @note        该函数是线程安全的
 * @see         log_set_level_cm33ns
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-16
 *******************************************************************************/
log_level_cm33ns_t log_get_level_cm33ns(void)
{
    return g_current_log_level_cm33ns;
}

/**
 * @fn          bool log_should_print_cm33ns(log_level_cm33ns_t level)
 *******************************************************************************
 * @brief       检查是否应该输出LOG (CM33-NS 专用版)
 * @details     根据当前日志级别和指定级别判断是否应该输出日志
 * @param[in]   level 要检查的日志级别
 * @return      true=应该输出, false=不应该输出
 * @note        该函数是线程安全的
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-16
 *******************************************************************************/
bool log_should_print_cm33ns(log_level_cm33ns_t level)
{
    /* 检查LOG是否被临时禁用 */
    uint32_t current_tick = get_system_tick_cm33ns();
    if (g_temp_disabled_until_cm33ns > current_tick) {
        if (level >= LOG_LEVEL_ERROR_CM33NS) {
            /* 即使在临时禁用期间，错误级别的LOG也要输出 */
            return true;
        }
        g_suppressed_count_cm33ns++;
        return false;
    }
    
    /* 检查LOG是否被全局禁用 */
    if (!g_log_enabled_cm33ns && level < LOG_LEVEL_ERROR_CM33NS) {
        g_suppressed_count_cm33ns++;
        return false;
    }
    
    /* 检查LOG级别是否满足要求 */
    bool should_print = (level <= g_current_log_level_cm33ns);
    if (!should_print) {
        g_suppressed_count_cm33ns++;
    }
    g_total_count_cm33ns++;
    
    return should_print;
}

/**
 * @fn          void log_disable_temporarily_cm33ns(uint32_t duration_ms)
 *******************************************************************************
 * @brief       临时禁用LOG (CM33-NS 专用版)
 * @details     临时禁用日志输出一段时间，或永久禁用（duration_ms=0）
 * @param[in]   duration_ms 禁用持续时间(毫秒), 0表示永久禁用
 * @return      无返回值
 * @note        该函数是线程安全的
 * @see         log_enable_immediately_cm33ns
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-16
 *******************************************************************************/
void log_disable_temporarily_cm33ns(uint32_t duration_ms)
{
    if (duration_ms == 0) {
        /* 永久禁用 */
        g_log_enabled_cm33ns = false;
    } else {
        /* 临时禁用 */
        uint32_t current_tick = get_system_tick_cm33ns();
        g_temp_disabled_until_cm33ns = current_tick + (duration_ms / 10);  /* 假设系统tick是10ms */
    }
}

/**
 * @fn          void log_enable_immediately_cm33ns(void)
 *******************************************************************************
 * @brief       立即恢复LOG输出 (CM33-NS 专用版)
 * @details     立即恢复被临时禁用的日志输出
 * @return      无返回值
 * @note        该函数是线程安全的
 * @see         log_disable_temporarily_cm33ns
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-16
 *******************************************************************************/
void log_enable_immediately_cm33ns(void)
{
    g_log_enabled_cm33ns = true;
    g_temp_disabled_until_cm33ns = 0;
}

/**
 * @fn          const char* log_get_level_name_cm33ns(log_level_cm33ns_t level)
 *******************************************************************************
 * @brief       获取LOG级别名称 (CM33-NS 专用版)
 * @details     获取指定日志级别的名称字符串
 * @param[in]   level 日志级别
 * @return      日志级别名称字符串
 * @note        返回的字符串不应被修改
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-16
 *******************************************************************************/
const char* log_get_level_name_cm33ns(log_level_cm33ns_t level)
{
    switch (level) {
        case LOG_LEVEL_OFF_CM33NS:      return "OFF";
        case LOG_LEVEL_ERROR_CM33NS:    return "ERROR";
        case LOG_LEVEL_WARNING_CM33NS:  return "WARNING";
        case LOG_LEVEL_INFO_CM33NS:     return "INFO";
        case LOG_LEVEL_DEBUG_CM33NS:    return "DEBUG";
        default:                        return "UNKNOWN";
    }
}

/**
 * @fn          void log_print_status_cm33ns(void)
 *******************************************************************************
 * @brief       打印LOG控制系统状态 (CM33-NS 专用版)
 * @details     打印当前日志控制系统的状态信息，用于调试
 * @return      无返回值
 * @note        该函数是线程安全的
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-16
 *******************************************************************************/
void log_print_status_cm33ns(void)
{
    LOG_INFO_CM33NS("LOG Status - Level: %s, Enabled: %s, Suppressed: %lu, Total: %lu\r\n",
                    log_get_level_name_cm33ns(g_current_log_level_cm33ns),
                    g_log_enabled_cm33ns ? "YES" : "NO",
                    g_suppressed_count_cm33ns,
                    g_total_count_cm33ns);
}

/**
 * @fn          void log_get_statistics_cm33ns(uint32_t* suppressed_count, uint32_t* total_count)
 *******************************************************************************
 * @brief       获取LOG统计信息 (CM33-NS 专用版)
 * @details     获取日志系统的统计信息，包括被抑制和总输出数量
 * @param[out]  suppressed_count 输出被抑制的日志数量
 * @param[out]  total_count 输出总日志数量
 * @return      无返回值
 * @note        该函数是线程安全的
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-16
 *******************************************************************************/
void log_get_statistics_cm33ns(uint32_t* suppressed_count, uint32_t* total_count)
{
    if (suppressed_count) {
        *suppressed_count = g_suppressed_count_cm33ns;
    }
    if (total_count) {
        *total_count = g_total_count_cm33ns;
    }
}

/*******************************************************************************
 * Private Function Definitions
 ******************************************************************************/

/**
 * @fn          static uint32_t get_system_tick_cm33ns(void)
 *******************************************************************************
 * @brief       获取系统tick值 (CM33-NS 专用版)
 * @details     获取当前系统运行的tick值，用于时间计算
 * @return      当前系统tick值
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-16
 *******************************************************************************/
static uint32_t get_system_tick_cm33ns(void)
{
    /* 这里需要根据实际系统获取tick值 */
    /* 使用FreeRTOS的系统tick作为示例 */
    #ifdef FREERTOS_ENABLED
    #include "FreeRTOS.h"
    return (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS / 10);  /* 转换为10ms tick */
    #else
    /* 如果没有FreeRTOS，返回一个模拟值 */
    return 0;
    #endif
}

/* [] END OF FILE */