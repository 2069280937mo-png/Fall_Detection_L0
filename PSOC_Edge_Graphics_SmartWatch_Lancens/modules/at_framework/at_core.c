/*******************************************************************************
 * @file        at_core.c
 * @brief       AT指令核心框架实现
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2025-10-07
 *
 * @details     实现AT指令系统的核心功能：
 *              - 指令解析引擎
 *              - 指令注册管理
 *              - 响应格式化输出
 *              - 字符串工具函数
 *
 * @note        本文件不包含平台相关的UART实现
 *              UART相关函数在 at_platform.c 中实现
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-10-07    liangxiaohu     1.0.0     从example移植并规范化，移除IPC依赖
 * @endverbatim
 ******************************************************************************/

#include "at_core.h"
#include "at_input_control.h"
#include <stdarg.h>
#include <ctype.h>

/*******************************************************************************
 * 本地变量
 ******************************************************************************/

at_mode_t g_at_mode = AT_MODE_NORMAL;                  /* 当前AT模式 */
static at_command_t g_at_commands[AT_MAX_REGISTERED_COMMANDS]; /* 注册的AT指令列表 */
static int g_at_command_count = 0;                     /* 已注册的AT指令数量 */

/*******************************************************************************
 * 本地函数声明
 ******************************************************************************/

static void at_process_line(const char* line);
static at_command_t* at_find_command(const char* cmd_name);

/* 平台相关函数（需在at_platform.c实现） */
extern int at_uart_send(const uint8_t* data, int length);

/*******************************************************************************
 * @fn          bool at_core_init(void)
 *******************************************************************************
 * @brief       初始化AT指令核心框架
 * @details     重置所有全局状态：
 *              - 设置为正常模式
 *              - 清空已注册的指令列表
 * @return      bool
 *              - true  : 初始化成功
 *              - false : 初始化失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool at_core_init(void)
{
    g_at_mode = AT_MODE_NORMAL;
    g_at_command_count = 0;
    memset(g_at_commands, 0, sizeof(g_at_commands));

    return true;
}

/*******************************************************************************
 * @fn          int at_core_process(const char* input)
 *******************************************************************************
 * @brief       处理AT指令字符串
 * @details     完整的AT指令处理流程：
 *              1. 复制输入字符串（避免修改原串）
 *              2. 移除换行符\r\n
 *              3. 调用 at_process_line 解析执行
 * @param[in]   input  AT指令字符串
 * @return      int
 *              - AT_ERROR_OK              : 成功
 *              - AT_ERROR_INVALID_PARAMETER : 参数错误
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int at_core_process(const char* input)
{
    if (!input || strlen(input) == 0) {
        return AT_ERROR_INVALID_PARAMETER;
    }

    /* 复制输入字符串，避免修改原字符串 */
    char line[AT_CMD_MAX_LENGTH];
    strncpy(line, input, sizeof(line) - 1);
    line[sizeof(line) - 1] = '\0';

    /* 移除换行符 */
    char* pos = strchr(line, '\r');
    if (pos) *pos = '\0';
    pos = strchr(line, '\n');
    if (pos) *pos = '\0';

    /* 处理命令行 */
    at_process_line(line);

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          bool at_core_register_commands(const at_command_t* commands, int count)
 *******************************************************************************
 * @brief       注册AT指令组
 * @details     将一组AT指令添加到全局指令表中
 *              支持多次调用，累加注册
 * @param[in]   commands  AT指令数组指针
 * @param[in]   count     指令数量
 * @return      bool
 *              - true  : 注册成功
 *              - false : 注册失败（参数错误或超出最大数量）
 * @note        最大可注册 AT_MAX_REGISTERED_COMMANDS 个指令
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool at_core_register_commands(const at_command_t* commands, int count)
{
    if (!commands || count <= 0) {
        return false;
    }

    /* 检查是否超出最大注册数量 */
    if (g_at_command_count + count > AT_MAX_REGISTERED_COMMANDS) {
        return false;
    }

    /* 复制指令到全局数组 */
    for (int i = 0; i < count; i++) {
        g_at_commands[g_at_command_count++] = commands[i];
    }

    return true;
}

/*******************************************************************************
 * @fn          bool at_parse_command(const char* input, at_parse_result_t* result)
 *******************************************************************************
 * @brief       解析AT指令字符串
 * @details     解析AT指令格式并提取以下信息：
 *              - 指令类型（执行/设置/查询/测试）
 *              - 指令名称
 *              - 参数字符串
 *
 *              支持的格式：
 *              - AT              → 执行指令
 *              - AT+CMD          → 执行指令
 *              - AT+CMD=value    → 设置指令
 *              - AT+CMD?         → 查询指令
 *              - AT+CMD=?        → 测试指令
 * @param[in]   input   输入字符串
 * @param[out]  result  解析结果结构体
 * @return      bool
 *              - true  : 解析成功
 *              - false : 解析失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool at_parse_command(const char* input, at_parse_result_t* result)
{
    if (!input || !result) {
        return false;
    }

    /* 初始化结果 */
    memset(result, 0, sizeof(at_parse_result_t));
    result->valid = false;

    /* 去除首尾空格 */
    char line[AT_CMD_MAX_LENGTH];
    strncpy(line, input, sizeof(line) - 1);
    line[sizeof(line) - 1] = '\0';
    char* trimmed = at_str_trim(line);

    /* 检查是否以AT开头 */
    if (strncmp(trimmed, "AT", 2) != 0) {
        return false;
    }

    /* 特殊处理单独的"AT"指令 */
    if (strlen(trimmed) == 2) {
        strcpy(result->command, "AT");
        result->type = AT_CMD_TYPE_EXECUTE;
        result->valid = true;
        return true;
    }

    /* 检查是否是AT+格式 */
    if (strncmp(trimmed, "AT+", 3) != 0) {
        return false;
    }

    char* cmd_start = trimmed + 3;  /* 跳过"AT+" */
    char* cmd_end = cmd_start;

    /* 查找指令结束位置 */
    while (*cmd_end && *cmd_end != '=' && *cmd_end != '?') {
        cmd_end++;
    }

    /* 提取指令名称 */
    int cmd_len = cmd_end - cmd_start;
    if (cmd_len >= sizeof(result->command)) {
        return false;
    }

    strncpy(result->command, cmd_start, cmd_len);
    result->command[cmd_len] = '\0';

    /* 确定指令类型和参数 */
    if (*cmd_end == '\0') {
        /* AT+CMD 格式 */
        result->type = AT_CMD_TYPE_EXECUTE;
    } else if (*cmd_end == '?') {
        /* AT+CMD? 格式 */
        result->type = AT_CMD_TYPE_QUERY;
    } else if (*cmd_end == '=') {
        cmd_end++; /* 跳过'=' */
        if (*cmd_end == '?') {
            /* AT+CMD=? 格式 */
            result->type = AT_CMD_TYPE_TEST;
        } else {
            /* AT+CMD=param 格式 */
            result->type = AT_CMD_TYPE_SET;
            strncpy(result->params, cmd_end, sizeof(result->params) - 1);
            result->params[sizeof(result->params) - 1] = '\0';
        }
    }

    result->valid = true;
    return true;
}

/*******************************************************************************
 * @fn          void at_response_send(const char* format, ...)
 *******************************************************************************
 * @brief       发送格式化AT响应
 * @details     支持printf风格的格式化输出
 *              最终通过 at_uart_send() 发送到UART
 * @param[in]   format  格式化字符串
 * @param[in]   ...     可变参数
 * @return      无
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void at_response_send(const char* format, ...)
{
    char buffer[AT_RESPONSE_MAX_LENGTH];
    va_list args;

    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    /* 通过UART发送响应 */
    at_uart_send((const uint8_t*)buffer, strlen(buffer));
}

void at_response_ok(void)
{
    at_response_send("OK\r\n");
}

void at_response_error(void)
{
    at_response_send("ERROR\r\n");
}

void at_response_cme_error(int error_code)
{
    at_response_send("+CME ERROR: %d\r\n", error_code);
}

/*******************************************************************************
 * @fn          void at_set_mode(at_mode_t mode)
 *******************************************************************************
 * @brief       设置AT工作模式
 * @details     切换正常模式和产测模式
 *              进入产测模式时会显示ASCII艺术字提示
 * @param[in]   mode  目标模式
 * @return      无
 * @note        产测模式下可以使用更多的测试指令
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void at_set_mode(at_mode_t mode)
{
    /* 进入产测模式 */
    if (mode == AT_MODE_PRODUCTION_TEST && g_at_mode != AT_MODE_PRODUCTION_TEST) {
        at_response_send("\r\n");
        at_response_send("╔══════════════════════════════════════════════════════════╗\r\n");
        at_response_send("║                    ★ PRODUCTION TEST ★                  ║\r\n");
        at_response_send("║              ⚡ TEST MODE ACTIVATED ⚡                  ║\r\n");
        at_response_send("╚══════════════════════════════════════════════════════════╝\r\n");
        at_response_send(">\r\n");
    }
    /* 退出产测模式 */
    else if (mode == AT_MODE_NORMAL && g_at_mode == AT_MODE_PRODUCTION_TEST) {
        at_response_send("\r\n");
        at_response_send("╔══════════════════════════════════════════════════════════╗\r\n");
        at_response_send("║              🔄 EXITING PRODUCTION TEST 🔄              ║\r\n");
        at_response_send("║              ✓ Normal operations resumed                 ║\r\n");
        at_response_send("╚══════════════════════════════════════════════════════════╝\r\n");
        at_response_send(">\r\n");
    }

    g_at_mode = mode;
}

at_mode_t at_get_mode(void)
{
    return g_at_mode;
}

void at_print_help(void)
{
    at_response_send("Supported AT Commands:\r\n");

    if (g_at_command_count == 0) {
        at_response_send("No commands registered\r\n");
        return;
    }

    for (int i = 0; i < g_at_command_count; i++) {
        const at_command_t* cmd = &g_at_commands[i];

        /* 检查是否应该显示此命令 */
        if (cmd->production_only && g_at_mode != AT_MODE_PRODUCTION_TEST) {
            continue;
        }

        at_response_send("%s - %s\r\n",
                        cmd->command,
                        cmd->help_text ? cmd->help_text : "No description");
    }
    at_response_ok();
}

/*******************************************************************************
 * 本地函数实现
 ******************************************************************************/

/*******************************************************************************
 * @fn          static void at_process_line(const char* line)
 *******************************************************************************
 * @brief       处理单行AT指令
 * @details     核心处理流程：
 *              1. 解析AT指令
 *              2. 查找对应的处理函数
 *              3. 检查模式权限
 *              4. 调用处理函数
 *              5. 返回响应
 * @param[in]   line  AT指令行
 * @return      无
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void at_process_line(const char* line)
{
    at_parse_result_t result;

    /* 解析AT指令 */
    if (!at_parse_command(line, &result)) {
        at_response_error();
        return;
    }

    /* 查找对应的指令处理函数 */
    at_command_t* cmd = at_find_command(result.command);
    if (!cmd) {
        at_response_error();
        return;
    }

    /* 检查是否在正确的模式下 */
    if (cmd->production_only && g_at_mode != AT_MODE_PRODUCTION_TEST) {
        at_response_cme_error(AT_ERROR_NOT_SUPPORTED);
        return;
    }

    /* 调用指令处理函数 */
    if (cmd->handler) {
        int ret = cmd->handler(result.type, result.params);
        if (ret != AT_ERROR_OK) {
            at_response_cme_error(ret);
        }
        /* 重置输入非活动定时器，防止系统进入休眠
         * 注意：无论命令执行成功与否，只要是有效的AT命令就重置定时器
         */
        at_reset_input_inactivity_timer();
    } else {
        at_response_error();
    }
}

static at_command_t* at_find_command(const char* cmd_name)
{
    if (!cmd_name) {
        return NULL;
    }

    for (int i = 0; i < g_at_command_count; i++) {
        if (strcmp(g_at_commands[i].command, cmd_name) == 0) {
            return &g_at_commands[i];
        }
    }

    return NULL;
}

/*******************************************************************************
 * 工具函数实现
 ******************************************************************************/

bool at_str_to_int(const char* str, int* value)
{
    if (!str || !value) {
        return false;
    }

    char* endptr;
    long result = strtol(str, &endptr, 10);

    /* 检查转换是否成功 */
    if (endptr == str || *endptr != '\0') {
        return false;
    }

    *value = (int)result;
    return true;
}

bool at_str_to_float(const char* str, float* value)
{
    if (!str || !value) {
        return false;
    }

    char* endptr;
    float result = strtof(str, &endptr);

    /* 检查转换是否成功 */
    if (endptr == str || *endptr != '\0') {
        return false;
    }

    *value = result;
    return true;
}

char* at_str_trim(char* str)
{
    if (!str) {
        return NULL;
    }

    /* 移除前面的空格 */
    while (isspace((unsigned char)*str)) {
        str++;
    }

    /* 如果字符串全是空格 */
    if (*str == '\0') {
        return str;
    }

    /* 移除后面的空格 */
    char* end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) {
        end--;
    }

    *(end + 1) = '\0';

    return str;
}

int at_split_params(char* params, char delimiter, char** tokens, int max_tokens)
{
    if (!params || !tokens || max_tokens <= 0) {
        return 0;
    }

    int count = 0;
    char* token = strtok(params, &delimiter);

    while (token && count < max_tokens) {
        tokens[count] = at_str_trim(token);
        count++;
        token = strtok(NULL, &delimiter);
    }

    return count;
}
