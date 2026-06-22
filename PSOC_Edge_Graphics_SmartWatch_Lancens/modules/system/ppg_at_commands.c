/*******************************************************************************
 * @file        ppg_at_commands.c
 * @brief       PPG传感器测试AT指令实现
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-02-04
 *
 * @details     实现PPG传感器测试相关的AT指令处理，包括：
 *              - 创建PPG传感器测试任务
 *              - 执行指定的PPG传感器测试（支持多种测试模式）
 *              - 自动停止和删除测试任务
 *
 * @note        需要包含PAH8316LS-IN工厂测试相关头文件
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-02-04    liangxiaohu     1.0.0     从graycard_at_commands.c重构而来，
 *                                          支持多种PPG传感器测试模式（漏光、灰卡等）
 * @endverbatim
 ******************************************************************************/

#include "ppg_at_commands.h"
#include "at_core.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

/* PPG传感器工厂测试头文件 */
#include "pah831x_factory_test_v4.h"

/* LOG管控系统头文件 */
#include "log_control.h"

/*******************************************************************************
 * 本地宏定义
 ******************************************************************************/

#define PPG_TEST_TASK_NAME          "ppg_test"
#define PPG_TEST_TASK_STACK_SIZE    4096
#define PPG_TEST_TASK_PRIORITY      (tskIDLE_PRIORITY + 3)

/*******************************************************************************
 * 测试模式枚举
 ******************************************************************************/
typedef enum {
    TEST_MODE_LIGHT_LEAK = 0,           /* 漏光测试 */
    TEST_MODE_GRAYCARD_ALL = 1,         /* 执行所有灰卡测试 */
    TEST_MODE_GRAYCARD_SIDE_A = 2,      /* 执行Side A灰卡测试 */
    TEST_MODE_GRAYCARD_SIDE_B = 3,      /* 执行Side B灰卡测试 */
    TEST_MODE_MAX
} test_mode_t;

/*******************************************************************************
 * 本地变量
 ******************************************************************************/

static TaskHandle_t g_ppg_test_task_handle = NULL;  /* PPG测试任务句柄 */
static volatile bool g_test_running = false;        /* 测试运行标志 */

/*******************************************************************************
 * 本地函数声明
 ******************************************************************************/

static void ppg_test_task(void *pvParameters);
static int at_cmd_ppg_test_start_handler(at_cmd_type_t type, char* params);
static int at_cmd_ppg_test_stop_handler(at_cmd_type_t type, char* params);
static int at_cmd_ppg_test_status_handler(at_cmd_type_t type, char* params);

/*******************************************************************************
 * @fn          static test_mode_t parse_test_mode(const char* param_str)
 *******************************************************************************
 * @brief       解析测试模式参数
 * @details     将字符串参数转换为测试模式枚举值
 * @param[in]   param_str 参数字符串
 * @return      test_mode_t 测试模式枚举值
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static test_mode_t parse_test_mode(const char* param_str)
{
    if (!param_str) {
        return TEST_MODE_GRAYCARD_ALL;  // 默认执行所有灰卡测试
    }

    // 转换为小写进行比较
    char lower_param[32];
    int len = strlen(param_str) < sizeof(lower_param) ? strlen(param_str) : sizeof(lower_param) - 1;
    for (int i = 0; i < len; i++) {
        lower_param[i] = (char)tolower((unsigned char)param_str[i]);
    }
    lower_param[len] = '\0';

    if (strcmp(lower_param, "light_leak") == 0 || strcmp(lower_param, "leak") == 0 || strcmp(lower_param, "0") == 0) {
        return TEST_MODE_LIGHT_LEAK;
    } else if (strcmp(lower_param, "all") == 0 || strcmp(lower_param, "1") == 0) {
        return TEST_MODE_GRAYCARD_ALL;
    } else if (strcmp(lower_param, "side_a") == 0 || strcmp(lower_param, "a") == 0 || strcmp(lower_param, "2") == 0) {
        return TEST_MODE_GRAYCARD_SIDE_A;
    } else if (strcmp(lower_param, "side_b") == 0 || strcmp(lower_param, "b") == 0 || strcmp(lower_param, "3") == 0) {
        return TEST_MODE_GRAYCARD_SIDE_B;
    }

    // 尝试解析为数字
    int num;
    if (at_str_to_int(param_str, &num)) {
        if (num >= 0 && num < TEST_MODE_MAX) {
            return (test_mode_t)num;
        }
    }

    return TEST_MODE_GRAYCARD_ALL;  // 默认返回所有灰卡测试
}

/*******************************************************************************
 * @fn          static const char* get_test_mode_name(test_mode_t mode)
 *******************************************************************************
 * @brief       获取测试模式名称
 * @details     将测试模式枚举值转换为字符串名称
 * @param[in]   mode 测试模式枚举值
 * @return      const char* 测试模式名称字符串
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static const char* get_test_mode_name(test_mode_t mode)
{
    switch(mode) {
        case TEST_MODE_LIGHT_LEAK:      return "LIGHT_LEAK";
        case TEST_MODE_GRAYCARD_ALL:    return "GRAYCARD_ALL";
        case TEST_MODE_GRAYCARD_SIDE_A: return "GRAYCARD_SIDE_A";
        case TEST_MODE_GRAYCARD_SIDE_B: return "GRAYCARD_SIDE_B";
        default:                        return "UNKNOWN";
    }
}

/*******************************************************************************
 * @fn          ppg_test_task
 *******************************************************************************
 * @brief       PPG传感器测试任务
 * @details     执行PPG传感器测试函数，根据传入的测试模式执行相应的测试
 * @param[in]   pvParameters  任务参数（测试模式）
 * @return      无 (任务在测试完成后自动删除自身)
 * @note        任务会根据传入的测试模式执行相应的测试
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void ppg_test_task(void *pvParameters)
{
    printf("[PPG_TEST] Test task started\r\n");

    // 设置测试运行标志
    g_test_running = true;
    uint16_t sensor_pid = 0 ;
    pah831x_read_id(&sensor_pid);

    if(sensor_pid==0x8311)
    {
        LOG_INFO("PAH831X-FACTORY: ID Check Success. Sensor_pid = 0x%x \n",sensor_pid);
    }
    else
    {
        LOG_ERROR("PAH831X-FACTORY: ID Check Fail.    Sensor_pid = 0x%x \n",sensor_pid);
        g_test_running = false;
        g_ppg_test_task_handle = NULL;
        vTaskDelete(NULL);
        return;
    }
    LOG_INFO("PAH831X-FACTORY: PAH831X_VERIFY_REG_VERSION = 0x%lx \n",get_pah813x_verify_reg_version());

    // 获取测试模式
    test_mode_t test_mode = (test_mode_t)((intptr_t)pvParameters);

    switch(test_mode)
    {
        case TEST_MODE_LIGHT_LEAK:
            printf("[PPG_TEST] Executing test mode: Light_Leak_Test_2_LED (%d)\r\n",
                  Light_Leak_Test_2_LED);
            printf("[PPG_TEST] Starting Light Leak test...\r\n");
            demo_factory_mode(Light_Leak_Test_2_LED);//漏光测试
            printf("[PPG_TEST] Light Leak test completed.\r\n");
            break;

        case TEST_MODE_GRAYCARD_SIDE_A:
            // 执行第一个测试：Check_Brightness_with_mechanical_cover_test_1_Side_A_2_LED
            printf("[PPG_TEST] Executing test mode: Check_Brightness_with_mechanical_cover_test_1_Side_A_2_LED (%d)\r\n",
                   Check_Brightness_with_mechanical_cover_test_1_Side_A_2_LED);
            printf("[PPG_TEST] Starting Gray Card Side A test...\r\n");
            demo_factory_mode(Check_Brightness_with_mechanical_cover_test_1_Side_A_2_LED);
            printf("[PPG_TEST] Gray Card Side A test completed.\r\n");
            break;

        case TEST_MODE_GRAYCARD_SIDE_B:
            // 执行第二个测试：Check_Brightness_with_mechanical_cover_test_2_Side_B_2_LED
            printf("[PPG_TEST] Executing test mode: Check_Brightness_with_mechanical_cover_test_2_Side_B_2_LED (%d)\r\n",
                   Check_Brightness_with_mechanical_cover_test_2_Side_B_2_LED);
            printf("[PPG_TEST] Starting Gray Card Side B test...\r\n");
            demo_factory_mode(Check_Brightness_with_mechanical_cover_test_2_Side_B_2_LED);
            printf("[PPG_TEST] Gray Card Side B test completed.\r\n");
            break;

        case TEST_MODE_GRAYCARD_ALL:
            // 执行两个灰卡测试
            printf("[PPG_TEST] Executing test mode: Check_Brightness_with_mechanical_cover_test_1_Side_A_2_LED (%d)\r\n",
                   Check_Brightness_with_mechanical_cover_test_1_Side_A_2_LED);
            printf("[PPG_TEST] Starting Gray Card Side A test...\r\n");
            demo_factory_mode(Check_Brightness_with_mechanical_cover_test_1_Side_A_2_LED);
            printf("[PPG_TEST] Gray Card Side A test completed.\r\n");

            printf("[PPG_TEST] Executing test mode: Check_Brightness_with_mechanical_cover_test_2_Side_B_2_LED (%d)\r\n",
                   Check_Brightness_with_mechanical_cover_test_2_Side_B_2_LED);
            printf("[PPG_TEST] Starting Gray Card Side B test...\r\n");
            demo_factory_mode(Check_Brightness_with_mechanical_cover_test_2_Side_B_2_LED);
            printf("[PPG_TEST] Gray Card Side B test completed.\r\n");

            // 添加总体结果信息
            printf("[PPG_TEST] Both Gray Card tests completed. Check logs above for individual test results.\r\n");
            break;

        default:
            printf("[PPG_TEST] Unknown test mode: %d\r\n", (int)test_mode);
            break;
    }

    // 测试完成，重置运行标志
    g_test_running = false;

    printf("[PPG_TEST] All tests completed, deleting task\r\n");

    // 清除任务句柄（在删除任务前）
    g_ppg_test_task_handle = NULL;

    // 删除自身任务
    vTaskDelete(NULL);
}

/*******************************************************************************
 * @fn          at_cmd_ppg_test_start_handler
 *******************************************************************************
 * @brief       AT+PPG_TEST_START指令处理
 * @details     创建并启动PPG传感器测试任务，执行指定的测试模式
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串（测试模式）
 * @return      int AT_ERROR_OK 成功, 其他值表示错误
 * @note        支持多种测试模式：
 *              - 0/LIGHT_LEAK: 漏光测试
 *              - 1/ALL: 执行所有灰卡测试
 *              - 2/SIDE_A: Side A灰卡测试
 *              - 3/SIDE_B: Side B灰卡测试
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_ppg_test_start_handler(at_cmd_type_t type, char* params)
{
    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        case AT_CMD_TYPE_SET:
        {
            test_mode_t test_mode = TEST_MODE_GRAYCARD_ALL;  // 默认模式
            
            // 如果是SET类型，解析参数
            if (type == AT_CMD_TYPE_SET && params && strlen(params) > 0) {
                test_mode = parse_test_mode(params);
            }

            // 检查是否已有测试任务在运行
            if (g_test_running || g_ppg_test_task_handle != NULL) {
                printf("+PPG_TEST_START: ERROR - Test already running\r\n");
                return AT_ERROR_OPERATION_FAILED;
            }

            // 创建PPG测试任务，传递测试模式参数
            BaseType_t result = xTaskCreate(
                ppg_test_task,
                PPG_TEST_TASK_NAME,
                PPG_TEST_TASK_STACK_SIZE,
                (void*)((intptr_t)test_mode),  // 传递测试模式参数
                PPG_TEST_TASK_PRIORITY,
                &g_ppg_test_task_handle
            );

            if (result != pdPASS) {
                printf("+PPG_TEST_START: ERROR - Failed to create test task\r\n");
                return AT_ERROR_OPERATION_FAILED;
            }

            printf("+PPG_TEST_START: PPG test task created and started\r\n");
            printf("+PPG_TEST_START: Test mode: %s (%d)\r\n", get_test_mode_name(test_mode), test_mode);
            printf("OK\r\n");

            // 重置输入非活动定时器，防止系统进入休眠
            at_reset_input_inactivity_timer();

            return AT_ERROR_OK;
        }

        case AT_CMD_TYPE_TEST:
            printf("+PPG_TEST_START: Start PPG sensor test with specified mode\r\n");
            printf("  Supported modes:\r\n");
            printf("    0/LIGHT_LEAK - Light leak test\r\n");
            printf("    1/ALL        - Execute all gray card tests\r\n");
            printf("    2/SIDE_A     - Side A gray card test\r\n");
            printf("    3/SIDE_B     - Side B gray card test\r\n");
            printf("  Usage examples:\r\n");
            printf("    AT+PPG_TEST_START        - Execute all gray card tests (default)\r\n");
            printf("    AT+PPG_TEST_START=0      - Execute light leak test\r\n");
            printf("    AT+PPG_TEST_START=LIGHT_LEAK - Execute light leak test\r\n");
            printf("    AT+PPG_TEST_START=2      - Execute side A gray card test\r\n");
            printf("    AT+PPG_TEST_START=SIDE_A - Execute side A gray card test\r\n");
            printf("  The task will automatically stop and delete itself after completion.\r\n");
            printf("OK\r\n");

            // 重置输入非活动定时器，防止系统进入休眠
            at_reset_input_inactivity_timer();

            return AT_ERROR_OK;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }
}

/*******************************************************************************
 * @fn          at_cmd_ppg_test_stop_handler
 *******************************************************************************
 * @brief       AT+PPG_TEST_STOP指令处理
 * @details     停止当前运行的PPG传感器测试任务
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串（未使用）
 * @return      int AT_ERROR_OK 成功, 其他值表示错误
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_ppg_test_stop_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        {
            // 检查是否有测试任务在运行
            if (!g_test_running && g_ppg_test_task_handle == NULL) {
                printf("+PPG_TEST_STOP: No test running\r\n");
                printf("OK\r\n");
                return AT_ERROR_OK;
            }

            // 重置运行标志
            g_test_running = false;

            // 如果有任务句柄，删除任务
            if (g_ppg_test_task_handle != NULL) {
                vTaskDelete(g_ppg_test_task_handle);
                g_ppg_test_task_handle = NULL;
                printf("+PPG_TEST_STOP: Test task stopped and deleted\r\n");
            } else {
                printf("+PPG_TEST_STOP: Test stopped (no task handle)\r\n");
            }

            printf("OK\r\n");

            // 重置输入非活动定时器，防止系统进入休眠
            at_reset_input_inactivity_timer();

            return AT_ERROR_OK;
        }

        case AT_CMD_TYPE_TEST:
            printf("+PPG_TEST_STOP: Stop current PPG sensor test\r\n");
            printf("OK\r\n");

            // 重置输入非活动定时器，防止系统进入休眠
            at_reset_input_inactivity_timer();

            return AT_ERROR_OK;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }
}

/*******************************************************************************
 * @fn          at_cmd_ppg_test_status_handler
 *******************************************************************************
 * @brief       AT+PPG_TEST_STATUS指令处理
 * @details     查询PPG传感器测试任务状态
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串（未使用）
 * @return      int AT_ERROR_OK 成功, 其他值表示错误
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_ppg_test_status_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        {
            printf("+PPG_TEST_STATUS: running=%s, task_handle=0x%p\r\n",
                   g_test_running ? "true" : "false",
                   g_ppg_test_task_handle);
            printf("OK\r\n");

            // 重置输入非活动定时器，防止系统进入休眠
            at_reset_input_inactivity_timer();

            return AT_ERROR_OK;
        }

        case AT_CMD_TYPE_TEST:
            printf("+PPG_TEST_STATUS: Query PPG sensor test status\r\n");
            printf("OK\r\n");

            // 重置输入非活动定时器，防止系统进入休眠
            at_reset_input_inactivity_timer();

            return AT_ERROR_OK;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }
}

/*******************************************************************************
 * 指令表定义
 ******************************************************************************/

static const at_command_t ppg_test_commands[] = {
    {"PPG_TEST_START",   at_cmd_ppg_test_start_handler,   "Start PPG sensor test - supports multiple test modes (0=light leak, 1=all, 2=side A, 3=side B)"},
    {"PPG_TEST_STOP",    at_cmd_ppg_test_stop_handler,    "Stop current PPG sensor test"},
    {"PPG_TEST_STATUS",  at_cmd_ppg_test_status_handler,  "Query PPG sensor test status"},
};

/*******************************************************************************
 * 公共函数实现
 ******************************************************************************/

/*******************************************************************************
 * @fn          ppg_at_commands_register
 *******************************************************************************
 * @brief       注册PPG传感器测试AT指令
 * @details     将所有PPG传感器测试AT指令注册到AT核心框架
 * @return      bool true: 注册成功, false: 注册失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-04
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool ppg_at_commands_register(void)
{
    int count = sizeof(ppg_test_commands) / sizeof(ppg_test_commands[0]);

    if (at_core_register_commands(ppg_test_commands, count)) {
        printf("[PPG AT] Registered %d PPG sensor test AT commands\r\n", count);
        return true;
    }

    printf("[PPG AT] Failed to register PPG sensor test AT commands\r\n");
    return false;
}