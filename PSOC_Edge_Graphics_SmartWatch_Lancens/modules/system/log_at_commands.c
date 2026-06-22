/*******************************************************************************
 * @file        log_at_commands.c
 * @brief       日志控制AT指令实现
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-02-04
 *
 * @details     实现日志控制相关的AT指令处理，包括：
 *              - 设置日志级别
 *              - 查询当前日志级别
 *              - 显示日志状态信息
 *
 * @note        需要包含日志控制系统头文件
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-02-04    liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#include "log_at_commands.h"
#include "at_core.h"
#include "log_control.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

/*******************************************************************************
 * 本地宏定义
 ******************************************************************************/

#define LOG_LEVEL_STR_OFF     "OFF"
#define LOG_LEVEL_STR_ERROR   "ERROR"
#define LOG_LEVEL_STR_WARNING "WARNING"
#define LOG_LEVEL_STR_INFO    "INFO"
#define LOG_LEVEL_STR_DEBUG   "DEBUG"

/*******************************************************************************
 * 本地函数声明
 ******************************************************************************/

static int at_cmd_log_level_handler(at_cmd_type_t type, char* params);

/*******************************************************************************
 * @fn          static log_level_t log_level_from_string(const char* level_str)
 *******************************************************************************
 * @brief       将字符串转换为日志级别
 * @details     将字符串形式的日志级别转换为对应的枚举值
 * @param[in]   level_str 日志级别字符串
 * @return      log_level_t 对应的日志级别枚举值
 * @note        不区分大小写，支持简写形式
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static log_level_t log_level_from_string(const char* level_str)
{
    if (!level_str) {
        return LOG_LEVEL_INFO;  // 默认返回INFO级别
    }

    // 转换为小写进行比较
    char lower_str[16];
    int len = strlen(level_str) < sizeof(lower_str) ? strlen(level_str) : sizeof(lower_str) - 1;
    for (int i = 0; i < len; i++) {
        lower_str[i] = (char)tolower((unsigned char)level_str[i]);
    }
    lower_str[len] = '\0';

    if (strcmp(lower_str, "off") == 0 || strcmp(lower_str, "0") == 0) {
        return LOG_LEVEL_OFF;
    } else if (strcmp(lower_str, "error") == 0 || strcmp(lower_str, "err") == 0 || strcmp(lower_str, "1") == 0) {
        return LOG_LEVEL_ERROR;
    } else if (strcmp(lower_str, "warning") == 0 || strcmp(lower_str, "warn") == 0 || strcmp(lower_str, "2") == 0) {
        return LOG_LEVEL_WARNING;
    } else if (strcmp(lower_str, "info") == 0 || strcmp(lower_str, "3") == 0) {
        return LOG_LEVEL_INFO;
    } else if (strcmp(lower_str, "debug") == 0 || strcmp(lower_str, "dbg") == 0 || strcmp(lower_str, "4") == 0) {
        return LOG_LEVEL_DEBUG;
    }

    return LOG_LEVEL_INFO;  // 默认返回INFO级别
}

/*******************************************************************************
 * @fn          static const char* log_level_to_string(log_level_t level)
 *******************************************************************************
 * @brief       将日志级别转换为字符串
 * @details     将枚举形式的日志级别转换为对应的字符串表示
 * @param[in]   level 日志级别枚举值
 * @return      const char* 对应的日志级别字符串
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static const char* log_level_to_string(log_level_t level)
{
    switch (level) {
        case LOG_LEVEL_OFF:
            return LOG_LEVEL_STR_OFF;
        case LOG_LEVEL_ERROR:
            return LOG_LEVEL_STR_ERROR;
        case LOG_LEVEL_WARNING:
            return LOG_LEVEL_STR_WARNING;
        case LOG_LEVEL_INFO:
            return LOG_LEVEL_STR_INFO;
        case LOG_LEVEL_DEBUG:
            return LOG_LEVEL_STR_DEBUG;
        default:
            return "UNKNOWN";
    }
}

/*******************************************************************************
 * @fn          at_cmd_log_level_handler
 *******************************************************************************
 * @brief       AT+LOG_LEVEL指令处理
 * @details     设置或查询日志级别
 *              - AT+LOG_LEVEL? 查询当前日志级别
 *              - AT+LOG_LEVEL=<level> 设置日志级别
 *              - AT+LOG_LEVEL=? 显示支持的日志级别
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT_ERROR_OK 成功, 其他值表示错误
 * @note        支持字符串和数字两种形式的参数
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_log_level_handler(at_cmd_type_t type, char* params)
{
    switch (type) {
        case AT_CMD_TYPE_SET:
        {
            if (!params || strlen(params) == 0) {
                return AT_ERROR_INVALID_PARAMETER;
            }

            log_level_t new_level = log_level_from_string(params);

            if (new_level >= LOG_LEVEL_MAX) {
                printf("+LOG_LEVEL: ERROR - Invalid log level '%s'\r\n", params);
                printf("  Valid levels: OFF(0), ERROR(1), WARNING(2), INFO(3), DEBUG(4)\r\n");
                return AT_ERROR_INVALID_PARAMETER;
            }

            // 设置新的日志级别
            log_set_level(new_level);

            printf("+LOG_LEVEL: Log level set to %s (%d)\r\n", log_level_to_string(new_level), new_level);
            printf("  Level %d = %s\r\n", LOG_LEVEL_OFF, LOG_LEVEL_STR_OFF);
            printf("  Level %d = %s\r\n", LOG_LEVEL_ERROR, LOG_LEVEL_STR_ERROR);
            printf("  Level %d = %s\r\n", LOG_LEVEL_WARNING, LOG_LEVEL_STR_WARNING);
            printf("  Level %d = %s\r\n", LOG_LEVEL_INFO, LOG_LEVEL_STR_INFO);
            printf("  Level %d = %s\r\n", LOG_LEVEL_DEBUG, LOG_LEVEL_STR_DEBUG);

            // 重置输入非活动定时器，防止系统进入休眠
            at_reset_input_inactivity_timer();

            printf("OK\r\n");
            return AT_ERROR_OK;
        }

        case AT_CMD_TYPE_QUERY:
        {
            log_level_t current_level = log_get_level();
            printf("+LOG_LEVEL: Current log level is %s (%d)\r\n", log_level_to_string(current_level), current_level);
            printf("  Level %d = %s\r\n", LOG_LEVEL_OFF, LOG_LEVEL_STR_OFF);
            printf("  Level %d = %s\r\n", LOG_LEVEL_ERROR, LOG_LEVEL_STR_ERROR);
            printf("  Level %d = %s\r\n", LOG_LEVEL_WARNING, LOG_LEVEL_STR_WARNING);
            printf("  Level %d = %s\r\n", LOG_LEVEL_INFO, LOG_LEVEL_STR_INFO);
            printf("  Level %d = %s\r\n", LOG_LEVEL_DEBUG, LOG_LEVEL_STR_DEBUG);
            printf("OK\r\n");

            // 重置输入非活动定时器，防止系统进入休眠
            at_reset_input_inactivity_timer();

            return AT_ERROR_OK;
        }

        case AT_CMD_TYPE_TEST:
        {
            printf("+LOG_LEVEL: Set/Query log level\r\n");
            printf("  Supported levels:\r\n");
            printf("    OFF (0)     - Disable all logs\r\n");
            printf("    ERROR (1)   - Error level only\r\n");
            printf("    WARNING (2) - Warning and error levels\r\n");
            printf("    INFO (3)    - Info, warning and error levels (default)\r\n");
            printf("    DEBUG (4)   - All levels including debug\r\n");
            printf("  Usage examples:\r\n");
            printf("    AT+LOG_LEVEL?      - Query current level\r\n");
            printf("    AT+LOG_LEVEL=DEBUG - Set to debug level\r\n");
            printf("    AT+LOG_LEVEL=3     - Set to debug level (numeric)\r\n");
            printf("OK\r\n");

            // 重置输入非活动定时器，防止系统进入休眠
            at_reset_input_inactivity_timer();

            return AT_ERROR_OK;
        }

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }
}

/*******************************************************************************
 * 指令表定义
 ******************************************************************************/

static const at_command_t log_commands[] = {
    {"LOG_LEVEL", at_cmd_log_level_handler, "Set/Query log level (OFF/ERROR/WARNING/INFO/DEBUG)"},
};

/*******************************************************************************
 * 公共函数实现
 ******************************************************************************/

/*******************************************************************************
 * @fn          log_at_commands_register
 *******************************************************************************
 * @brief       注册日志控制AT指令
 * @details     将日志控制AT指令注册到AT核心框架
 * @return      bool true: 注册成功, false: 注册失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool log_at_commands_register(void)
{
    int count = sizeof(log_commands) / sizeof(log_commands[0]);

    if (at_core_register_commands(log_commands, count)) {
        printf("[Log AT] Registered %d log control AT commands\r\n", count);
        return true;
    }

    printf("[Log AT] Failed to register log control AT commands\r\n");
    return false;
}