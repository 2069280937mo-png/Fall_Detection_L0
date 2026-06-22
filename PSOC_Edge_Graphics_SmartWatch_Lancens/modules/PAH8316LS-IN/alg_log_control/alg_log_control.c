/*******************************************************************************
 * @file        alg_log_control.c
 * @brief       PPG 算法专用日志控制系统实现文件
 * @author      Gemini-3-Flash-Preview
 * @version     1.0.0
 * @date        2026-03-18
 ******************************************************************************/

#include "alg_log_control.h"
#include "ppg_config.h"

/* 默认日志级别由 ppg_config.h 中的 PPG_ALG_LOG_LEVEL 宏决定 */
#ifndef PPG_ALG_LOG_LEVEL
#define PPG_ALG_LOG_LEVEL ALG_LOG_LEVEL_RESULT
#endif

static alg_log_level_t g_current_alg_log_level = (alg_log_level_t)PPG_ALG_LOG_LEVEL;

void alg_log_set_level(alg_log_level_t level)
{
    if (level < ALG_LOG_LEVEL_MAX) {
        g_current_alg_log_level = level;
    }
}

alg_log_level_t alg_log_get_level(void)
{
    return g_current_alg_log_level;
}

bool alg_log_should_print(alg_log_level_t level)
{
    return (level <= g_current_alg_log_level);
}
