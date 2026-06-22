/*******************************************************************************
 * @file        at_core.h
 * @brief       AT指令核心框架接口
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2025-10-07
 *
 * @details     AT指令系统核心框架，提供以下功能：
 *              - AT指令解析（执行、设置、查询、测试）
 *              - AT指令注册管理
 *              - AT响应格式化输出
 *              - 工具函数（字符串转换、参数分割）
 *
 *              支持的AT指令格式：
 *              - AT              : 基础测试指令
 *              - AT+CMD          : 执行指令
 *              - AT+CMD=param    : 设置指令
 *              - AT+CMD?         : 查询指令
 *              - AT+CMD=?        : 测试指令
 *
 * @note        本框架支持产测模式和正常模式切换
 *              使用前需调用 at_core_init() 初始化
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-10-07    liangxiaohu     1.0.0     从example移植并规范化
 * @endverbatim
 ******************************************************************************/

#ifndef AT_CORE_H
#define AT_CORE_H

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "at_input_control.h"

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * 宏定义
 ******************************************************************************/

/* AT指令错误码 */
#define AT_ERROR_OK                 0
#define AT_ERROR_INVALID_COMMAND    1
#define AT_ERROR_INVALID_PARAMETER  2
#define AT_ERROR_OPERATION_FAILED   3
#define AT_ERROR_NOT_SUPPORTED      4
#define AT_ERROR_TIMEOUT            5
#define AT_ERROR_HARDWARE_FAULT     6

/* AT指令系统配置 */
#define AT_CMD_MAX_LENGTH           128     /**< AT指令最大长度 */
#define AT_RESPONSE_MAX_LENGTH      256     /**< 响应最大长度 */
#define AT_PARAM_MAX_LENGTH         64      /**< 参数最大长度 */
#define AT_CMD_BUFFER_SIZE          256     /**< 接收缓冲区大小 */
#define AT_MAX_REGISTERED_COMMANDS  100     /**< 最大注册指令数 */

/*******************************************************************************
 * 类型定义
 ******************************************************************************/

/**
 * @brief AT指令模式
 */
typedef enum {
    AT_MODE_NORMAL = 0,                     /**< 正常模式 */
    AT_MODE_PRODUCTION_TEST = 1             /**< 产测模式 */
} at_mode_t;

/**
 * @brief AT指令类型
 */
typedef enum {
    AT_CMD_TYPE_EXECUTE = 0,                /**< 执行指令 AT+CMD */
    AT_CMD_TYPE_SET,                        /**< 设置指令 AT+CMD=param */
    AT_CMD_TYPE_QUERY,                      /**< 查询指令 AT+CMD? */
    AT_CMD_TYPE_TEST                        /**< 测试指令 AT+CMD=? */
} at_cmd_type_t;

/**
 * @brief AT指令处理函数类型
 * @param type 指令类型
 * @param params 参数字符串
 * @return AT_ERROR_OK 成功, 其他值表示错误
 */
typedef int (*at_cmd_handler_t)(at_cmd_type_t type, char* params);

/**
 * @brief AT指令结构体
 */
typedef struct {
    const char* command;                    /**< 指令名称（如 "AT+VER"） */
    at_cmd_handler_t handler;               /**< 指令处理函数 */
    const char* help_text;                  /**< 帮助文本 */
    bool production_only;                   /**< 是否仅在产测模式下可用 */
} at_command_t;

/**
 * @brief AT指令解析结果
 */
typedef struct {
    at_cmd_type_t type;                     /**< 指令类型 */
    char command[32];                       /**< 指令名称 */
    char params[AT_PARAM_MAX_LENGTH];       /**< 参数 */
    bool valid;                             /**< 解析是否成功 */
} at_parse_result_t;

/*******************************************************************************
 * 全局变量声明
 ******************************************************************************/

extern at_mode_t g_at_mode;                /**< 当前AT模式 */

/*******************************************************************************
 * 函数原型
 ******************************************************************************/

/**
 * @brief 初始化AT指令核心框架
 * @return true 成功, false 失败
 */
bool at_core_init(void);

/**
 * @brief 处理AT指令字符串
 * @param input AT指令字符串
 * @return AT_ERROR_OK 成功, 其他值表示错误
 */
int at_core_process(const char* input);

/**
 * @brief 注册AT指令组
 * @param commands AT指令数组
 * @param count 指令数量
 * @return true 成功, false 失败
 */
bool at_core_register_commands(const at_command_t* commands, int count);

/**
 * @brief 解析AT指令
 * @param input 输入字符串
 * @param result 解析结果
 * @return true 成功, false 失败
 */
bool at_parse_command(const char* input, at_parse_result_t* result);

/**
 * @brief 发送AT响应
 * @param format 格式化字符串
 * @param ... 参数
 */
void at_response_send(const char* format, ...);

/**
 * @brief 发送OK响应
 */
void at_response_ok(void);

/**
 * @brief 发送ERROR响应
 */
void at_response_error(void);

/**
 * @brief 发送CME ERROR响应
 * @param error_code 错误码
 */
void at_response_cme_error(int error_code);

/**
 * @brief 设置AT模式
 * @param mode 模式
 */
void at_set_mode(at_mode_t mode);

/**
 * @brief 获取AT模式
 * @return 当前模式
 */
at_mode_t at_get_mode(void);

/**
 * @brief 打印所有已注册的AT指令帮助信息
 */
void at_print_help(void);

/*******************************************************************************
 * 工具函数
 ******************************************************************************/

/**
 * @brief 字符串转整数
 * @param str 字符串
 * @param value 输出的整数值
 * @return true 成功, false 失败
 */
bool at_str_to_int(const char* str, int* value);

/**
 * @brief 字符串转浮点数
 * @param str 字符串
 * @param value 输出的浮点数值
 * @return true 成功, false 失败
 */
bool at_str_to_float(const char* str, float* value);

/**
 * @brief 移除字符串首尾空格
 * @param str 字符串
 * @return 处理后的字符串
 */
char* at_str_trim(char* str);

/**
 * @brief 分割参数字符串
 * @param params 参数字符串
 * @param delimiter 分隔符
 * @param tokens 输出的token数组
 * @param max_tokens 最大token数量
 * @return 实际token数量
 */
int at_split_params(char* params, char delimiter, char** tokens, int max_tokens);

#ifdef __cplusplus
}
#endif

#endif /* AT_CORE_H */
