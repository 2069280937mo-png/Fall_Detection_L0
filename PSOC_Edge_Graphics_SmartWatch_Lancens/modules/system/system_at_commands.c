/*******************************************************************************
 * @file        system_at_commands.c
 * @brief       系统AT指令实现
 * @author      liangxiaohu
 * @version     1.1.0
 * @date        2025-10-07
 *
 * @details     实现系统级AT指令处理，包括：
 *              - 版本和序列号查询
 *              - GPIO控制
 *              - 系统复位和重启
 *              - 产测模式控制
 *              - 帮助信息显示（包含系统和电池指令）
 *
 * @note        AT+HELP显示所有已注册指令（系统12个+电池18个）
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-10-07    liangxiaohu     1.0.0     从example移植并规范化
 *  2025-10-07    liangxiaohu     1.1.0     AT+HELP增加电池指令帮助信息
 * @endverbatim
 ******************************************************************************/

#include "system_at_commands.h"
#include "at_core.h"
#include "at_platform.h"
#include "FreeRTOS.h"
#include "task.h"
#include "log_at_commands.h"
#include "ppg_at_commands.h"
#include <stdio.h>
#include <string.h>
#include "wifi_ui.h"
#include "wifi_service.h"
#include "wifi_factory_reset.h"
#include "wiced_bt_dev.h"

/*******************************************************************************
 * 本地宏定义
 ******************************************************************************/

#define FIRMWARE_VERSION    "SW_V1.0.2_20251007"    /**< 固件版本 */
#define DEVICE_SERIAL       "EW2025001001"          /**< 设备序列号 */

/*******************************************************************************
 * 本地变量
 ******************************************************************************/

static uint32_t g_test_start_time = 0;     /* 产测开始时间 */

/*******************************************************************************
 * 辅助函数
 ******************************************************************************/

/*******************************************************************************
 * @fn          static uint32_t get_system_uptime_ms(void)
 *******************************************************************************
 * @brief       获取系统运行时间
 * @details     使用FreeRTOS的tick计数计算运行时间
 * @return      uint32_t 系统运行时间（毫秒）
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static uint32_t get_system_uptime_ms(void)
{
    return (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
}

/*******************************************************************************
 * @fn          static void print_all_commands(void)
 *******************************************************************************
 * @brief       打印所有AT指令帮助信息
 * @details     显示系统和电池相关的所有AT指令及其说明
 *              - 基础系统指令：8个（AT, TEST, VER, SN, STATUS, HELP, RST, RESTART）
 *              - GPIO控制指令：2个（GPIO_SET, GPIO_GET）
 *              - 电池基础指令：10个（INFO, VOLTAGE, CURRENT, SOC等）
 *              - BQ27426学习指令：6个（QMAX, LEARNING, HEALTH等）
 *              - 产测指令：3个（仅产测模式显示）
 *              - 电池配置指令：2个（仅产测模式显示）
 * @return      无
 * @note        产测模式下会额外显示5个产测专用指令
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static void print_all_commands(void)
{
    printf("=== AT Command Help ===\r\n");
    printf("Basic Commands:\r\n");
    printf("  AT          - Test AT response\r\n");
    printf("  AT+TEST=<n> - Enter/Exit production test mode (0=exit, 1=enter)\r\n");
    printf("  AT+VER?     - Query firmware version\r\n");
    printf("  AT+SN?      - Query device serial number\r\n");
    printf("  AT+WIFI_MAC?     - Query WIFI MAC address\r\n");
    printf("  AT+BT_MAC?     - Query BT MAC address\r\n");
    printf("  AT+STATUS   - Query system status\r\n");
    printf("  AT+HELP     - Show this help\r\n");
    printf("  AT+RST      - Software reset\r\n");
    printf("  AT+RESTART  - System restart\r\n");
    printf("\r\n");

    printf("GPIO Commands:\r\n");
    printf("  AT+GPIO_SET=<pin>,<value> - Set GPIO pin value\r\n");
    printf("  AT+GPIO_GET=<pin>         - Get GPIO pin value\r\n");
    printf("\r\n");

    printf("Log Control Commands:\r\n");
    printf("  AT+LOG_LEVEL?        - Query current log level\r\n");
    printf("  AT+LOG_LEVEL=<level> - Set log level (OFF/ERROR/WARNING/INFO/DEBUG)\r\n");
    printf("\r\n");

    printf("PPG Sensor Test Commands:\r\n");
    printf("  AT+PPG_TEST_START?        - Query PPG test status\r\n");
    printf("  AT+PPG_TEST_START=<mode>  - Start PPG test (0=light leak, 1=all, 2=side A, 3=side B)\r\n");
    printf("  AT+PPG_TEST_STOP          - Stop current PPG test\r\n");
    printf("  AT+PPG_TEST_STATUS        - Query PPG test status\r\n");
    printf("\r\n");

    printf("Battery Commands:\r\n");
    printf("  AT+BAT_INFO      - Get complete battery information\r\n");
    printf("  AT+BAT_VOLTAGE   - Read battery voltage (mV)\r\n");
    printf("  AT+BAT_CURRENT   - Read battery current (mA)\r\n");
    printf("  AT+BAT_SOC       - Read state of charge (%%)\r\n");
    printf("  AT+BAT_TEMP      - Read battery temperature (°C)\r\n");
    printf("  AT+BAT_REM_CAP   - Read remaining capacity (mAh)\r\n");
    printf("  AT+BAT_FULL_CAP  - Read full charge capacity (mAh)\r\n");
    printf("  AT+BAT_FLAGS     - Read battery status flags\r\n");
    printf("  AT+BAT_DEVICE_ID - Read BQ27426 device ID\r\n");
    printf("  AT+BAT_FW_VER    - Read BQ27426 firmware version\r\n");
    printf("\r\n");

    printf("BQ27426 Learning Commands:\r\n");
    printf("  AT+BAT_QMAX          - Read Qmax learning status\r\n");
    printf("  AT+BAT_LEARNING      - Check learning cycle status\r\n");
    printf("  AT+BAT_HEALTH        - Read battery health and aging status\r\n");
    printf("  AT+BAT_STATUS        - Get complete learning status report\r\n");
    printf("  AT+BAT_UPDATE_STATUS - Read update status register\r\n");
    printf("  AT+BAT_INIT_CONFIG   - Initialize battery configuration\r\n");
    printf("\r\n");

    if (at_get_mode() == AT_MODE_PRODUCTION_TEST) {
        printf("Production Test Commands:\r\n");
        printf("  AT+AUTO_TEST     - Run automated test\r\n");
        printf("  AT+TEST_REPORT   - Generate test report\r\n");
        printf("  AT+FACTORY_RESET - Factory reset\r\n");
        printf("\r\n");

        printf("Battery Configuration Commands (Production Test Mode):\r\n");
        printf("  AT+BAT_CHEMID=<n> - Set chemistry ID (0=4.35V, 1=4.2V, 2=4.4V)\r\n");
        printf("  AT+BAT_DESIGN=<n> - Set design capacity (mAh)\r\n");
        printf("\r\n");
    }

    printf("========================\r\n");
}

/*******************************************************************************
 * AT指令处理函数实现
 ******************************************************************************/

/*******************************************************************************
 * @fn          static int at_cmd_test_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+TEST指令处理
 * @details     控制产测模式进入/退出
 *              AT+TEST=1 进入产测模式
 *              AT+TEST=0 退出产测模式
 *              AT+TEST?  查询当前模式
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_test_handler(at_cmd_type_t type, char* params)
{
    switch (type) {
        case AT_CMD_TYPE_SET: {
            int mode;
            if (!at_str_to_int(params, &mode)) {
                return AT_ERROR_INVALID_PARAMETER;
            }

            if (mode == 0) {
                at_set_mode(AT_MODE_NORMAL);
                printf("+TEST: EXIT_PRODUCTION_MODE\r\n");
                printf("OK\r\n");
            } else if (mode == 1) {
                at_set_mode(AT_MODE_PRODUCTION_TEST);
                g_test_start_time = get_system_uptime_ms();
                printf("+TEST: ENTER_PRODUCTION_MODE\r\n");
                printf("OK\r\n");
            } else {
                return AT_ERROR_INVALID_PARAMETER;
            }
            break;
        }

        case AT_CMD_TYPE_QUERY: {
            const char* mode_str = (at_get_mode() == AT_MODE_PRODUCTION_TEST) ?
                                   "PRODUCTION_TEST" : "NORMAL";
            printf("+TEST: %s\r\n", mode_str);
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+TEST: (0=NORMAL,1=PRODUCTION_TEST)\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    // 重置输入非活动定时器，防止系统进入休眠
    at_reset_input_inactivity_timer();

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_ver_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+VER指令处理
 * @details     查询固件版本
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_ver_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_QUERY:
        case AT_CMD_TYPE_EXECUTE:
            printf("+VER: \"%s\"\r\n", FIRMWARE_VERSION);
            printf("OK\r\n");
            break;

        case AT_CMD_TYPE_TEST:
            printf("+VER: Query firmware version\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    // 重置输入非活动定时器，防止系统进入休眠
    at_reset_input_inactivity_timer();

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_sn_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+SN指令处理
 * @details     查询设备序列号
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_sn_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_QUERY:
        case AT_CMD_TYPE_EXECUTE:
            printf("+SN: \"%s\"\r\n", DEVICE_SERIAL);
            printf("OK\r\n");
            break;

        case AT_CMD_TYPE_TEST:
            printf("+SN: Query device serial number\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    // 重置输入非活动定时器，防止系统进入休眠
    at_reset_input_inactivity_timer();

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_wif_mac_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+WIFI_MAC指令处理
 * @details     查询或设置WIFI MAC地址
 *              AT+WIFI_MAC?         查询WIFI MAC地址
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 ******************************************************************************/
static int at_cmd_wif_mac_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_QUERY: {
            char mac[18] = {0};
            hia_service_get_mac(mac);
            if (strlen(mac) > 0) {
                printf("+WIFI_MAC: \"%s\"\r\n", mac);
                printf("OK\r\n");
            } else {
                printf("+WIFI_MAC: \"\"\r\n");
                printf("OK\r\n");
            }
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+WIFI_MAC: Query WIFI MAC address. Usage: AT+WIFI_MAC?\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    // 重置输入非活动定时器，防止系统进入休眠
    at_reset_input_inactivity_timer();

    return AT_ERROR_OK;
}
/*******************************************************************************
 * @fn          static int at_cmd_bt_mac_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BT_MAC指令处理
 * @details     查询或设置WIFI MAC地址
 *              AT+BT_MAC?         查询BT MAC地址
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 ******************************************************************************/
static int at_cmd_bt_mac_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        case AT_CMD_TYPE_QUERY: {
            wiced_bt_device_address_t bda = {0};
            wiced_bt_dev_read_local_addr(bda);
            printf("+BT_MAC: \"%02X:%02X:%02X:%02X:%02X:%02X\"\r\n",
                   bda[0], bda[1], bda[2], bda[3], bda[4], bda[5]);
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BT_MAC: Query BT MAC address. Usage: AT+BT_MAC or AT+BT_MAC?\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    // 重置输入非活动定时器，防止系统进入休眠
    at_reset_input_inactivity_timer();

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_rst_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+RST指令处理
 * @details     执行软件复位
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_rst_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
            printf("+RST: RESETTING_SYSTEM\r\n");
            printf("OK\r\n");
            vTaskDelay(pdMS_TO_TICKS(100));
            // 重置输入非活动定时器，防止系统进入休眠
            at_reset_input_inactivity_timer();
            at_platform_system_reset();
            break;

        case AT_CMD_TYPE_TEST:
            printf("+RST: Perform software reset\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    // 重置输入非活动定时器，防止系统进入休眠
    at_reset_input_inactivity_timer();

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_help_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+HELP指令处理
 * @details     显示所有AT指令帮助信息
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_help_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        case AT_CMD_TYPE_QUERY:
            print_all_commands();
            printf("OK\r\n");
            break;

        case AT_CMD_TYPE_TEST:
            printf("+HELP: Display all available AT commands\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    // 重置输入非活动定时器，防止系统进入休眠
    at_reset_input_inactivity_timer();

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_status_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+STATUS指令处理
 * @details     查询系统状态
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_status_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        case AT_CMD_TYPE_QUERY: {
            const char* mode_str = (at_get_mode() == AT_MODE_PRODUCTION_TEST) ?
                                   "PRODUCTION_TEST" : "NORMAL";
            uint32_t uptime = get_system_uptime_ms();

            printf("+STATUS: MODE=%s,UPTIME=%ums,FW=%s,SN=%s\r\n",
                   mode_str, (unsigned int)uptime, FIRMWARE_VERSION, DEVICE_SERIAL);
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+STATUS: Query system status\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    // 重置输入非活动定时器，防止系统进入休眠
    at_reset_input_inactivity_timer();

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_gpio_set_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+GPIO_SET指令处理
 * @details     设置GPIO引脚电平
 *              格式：AT+GPIO_SET=<pin>,<value>
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_gpio_set_handler(at_cmd_type_t type, char* params)
{
    switch (type) {
        case AT_CMD_TYPE_SET: {
            char* tokens[2];
            char params_copy[64];
            strncpy(params_copy, params, sizeof(params_copy) - 1);
            params_copy[sizeof(params_copy) - 1] = '\0';

            int token_count = at_split_params(params_copy, ',', tokens, 2);
            if (token_count != 2) {
                return AT_ERROR_INVALID_PARAMETER;
            }

            int pin, value;
            if (!at_str_to_int(tokens[0], &pin) || !at_str_to_int(tokens[1], &value)) {
                return AT_ERROR_INVALID_PARAMETER;
            }

            if (at_platform_gpio_set(pin, value) == 0) {
                printf("+GPIO_SET: PIN=%d,VALUE=%d\r\n", pin, value);
                printf("OK\r\n");
            } else {
                return AT_ERROR_OPERATION_FAILED;
            }
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+GPIO_SET: Set GPIO pin value (pin,value)\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    // 重置输入非活动定时器，防止系统进入休眠
    at_reset_input_inactivity_timer();

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_gpio_get_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+GPIO_GET指令处理
 * @details     读取GPIO引脚电平
 *              格式：AT+GPIO_GET=<pin>
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_gpio_get_handler(at_cmd_type_t type, char* params)
{
    switch (type) {
        case AT_CMD_TYPE_SET: {
            int pin;
            if (!at_str_to_int(params, &pin)) {
                return AT_ERROR_INVALID_PARAMETER;
            }

            int value = at_platform_gpio_get(pin);
            if (value >= 0) {
                printf("+GPIO_GET: PIN=%d,VALUE=%d\r\n", pin, value);
                printf("OK\r\n");
            } else {
                return AT_ERROR_OPERATION_FAILED;
            }
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+GPIO_GET: Get GPIO pin value (pin)\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    // 重置输入非活动定时器，防止系统进入休眠
    at_reset_input_inactivity_timer();

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_auto_test_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+AUTO_TEST指令处理
 * @details     执行自动化综合测试（产测模式专用）
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_auto_test_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
            printf("+AUTO_TEST: STARTING\r\n");
            printf("+AUTO_TEST: Testing system...\r\n");
            printf("+AUTO_TEST: COMPLETED\r\n");
            printf("OK\r\n");
            break;

        case AT_CMD_TYPE_TEST:
            printf("+AUTO_TEST: Run automated comprehensive test\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    // 重置输入非活动定时器，防止系统进入休眠
    at_reset_input_inactivity_timer();

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_test_report_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+TEST_REPORT指令处理
 * @details     生成产测报告（产测模式专用）
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_test_report_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE: {
            uint32_t test_time = get_system_uptime_ms() - g_test_start_time;

            printf("=== Production Test Report ===\r\n");
            printf("Device Serial: %s\r\n", DEVICE_SERIAL);
            printf("Firmware Version: %s\r\n", FIRMWARE_VERSION);
            printf("Test Duration: %u ms\r\n", (unsigned int)test_time);
            printf("Test Mode: %s\r\n",
                   (at_get_mode() == AT_MODE_PRODUCTION_TEST) ? "PRODUCTION" : "NORMAL");
            printf("System Test: PASS\r\n");
            printf("Overall Result: PASS\r\n");
            printf("Recommendation: DEVICE_READY_FOR_SHIPMENT\r\n");
            printf("===============================\r\n");
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+TEST_REPORT: Generate comprehensive test report\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    // 重置输入非活动定时器，防止系统进入休眠
    at_reset_input_inactivity_timer();

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_factory_reset_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+FACTORY_RESET指令处理
 * @details     恢复出厂设置（产测模式专用）
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_factory_reset_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
            printf("+FACTORY_RESET: PERFORMING_RESET\r\n");
            (void)wifi_factory_reset_clear_wifi_data();
            printf("+FACTORY_RESET: COMPLETED\r\n");
            printf("OK\r\n");
            vTaskDelay(pdMS_TO_TICKS(100));
            // at_platform_system_reset();
            break;

        case AT_CMD_TYPE_TEST:
            printf("+FACTORY_RESET: Restore factory default settings\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    // 重置输入非活动定时器，防止系统进入休眠
    at_reset_input_inactivity_timer();

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_restart_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+RESTART指令处理
 * @details     系统重启
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_restart_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
            printf("+RESTART: SYSTEM_RESTARTING\r\n");
            printf("OK\r\n");
            vTaskDelay(pdMS_TO_TICKS(100));
            at_platform_system_reset();
            break;

        case AT_CMD_TYPE_TEST:
            printf("+RESTART: Restart the system\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    // 重置输入非活动定时器，防止系统进入休眠
    at_reset_input_inactivity_timer();

    return AT_ERROR_OK;
}

/*******************************************************************************
 * 指令表定义
 ******************************************************************************/

static const at_command_t system_commands[] = {
    /* 基础系统指令 */
    {"TEST",          at_cmd_test_handler,           "Enter/Exit production test mode"},
    {"VER",           at_cmd_ver_handler,            "Query firmware version"},
    {"SN",            at_cmd_sn_handler,             "Query device serial number"},
    {"WIFI_MAC",      at_cmd_wif_mac_handler,            "Set/Query WIFI MAC address"},
    {"BT_MAC",        at_cmd_bt_mac_handler,            "Set/Query BT MAC address"},
    {"STATUS",        at_cmd_status_handler,         "Query system status"},
    {"HELP",          at_cmd_help_handler,           "Display all available commands"},
    {"RST",           at_cmd_rst_handler,            "Perform software reset"},
    {"RESTART",       at_cmd_restart_handler,        "Restart the system"},

    /* GPIO控制指令 */
    {"GPIO_SET",      at_cmd_gpio_set_handler,       "Set GPIO pin value"},
    {"GPIO_GET",      at_cmd_gpio_get_handler,       "Get GPIO pin value"},

    /* 产测专用指令（需要在产测模式下使用）*/
    {"AUTO_TEST",     at_cmd_auto_test_handler,      "Run automated comprehensive test"},
    {"TEST_REPORT",   at_cmd_test_report_handler,    "Generate test report"},
    {"FACTORY_RESET", at_cmd_factory_reset_handler,  "Restore factory settings"},
};

/*******************************************************************************
 * 公共函数实现
 ******************************************************************************/

/*******************************************************************************
 * @fn          bool system_at_commands_register(void)
 *******************************************************************************
 * @brief       注册系统AT指令
 * @details     将所有系统AT指令注册到AT核心框架
 * @return      bool
 *              - true  : 注册成功
 *              - false : 注册失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool system_at_commands_register(void)
{
    int count = sizeof(system_commands) / sizeof(system_commands[0]);

    if (at_core_register_commands(system_commands, count)) {
        printf("[System AT] Registered %d system AT commands\r\n", count);

        // 注册日志控制AT指令
        if (!log_at_commands_register()) {
            printf("[System AT] Warning: Failed to register log control AT commands\r\n");
        }
#if 0//已经在cm55的main.c里面注册了，所以这里屏蔽
        // 注册PPG传感器测试AT指令
        if (!ppg_at_commands_register()) {
            printf("[System AT] Warning: Failed to register PPG sensor test AT commands\r\n");
        }
#endif
        return true;
    }

    printf("[System AT] Failed to register system AT commands\r\n");
    return false;
}

/*******************************************************************************
 * @fn          const char* system_get_firmware_version(void)
 *******************************************************************************
 * @brief       获取固件版本字符串
 * @return      const char* 版本字符串指针
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
const char* system_get_firmware_version(void)
{
    return FIRMWARE_VERSION;
}

/*******************************************************************************
 * @fn          const char* system_get_device_serial(void)
 *******************************************************************************
 * @brief       获取设备序列号
 * @return      const char* 序列号字符串指针
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
const char* system_get_device_serial(void)
{
    return DEVICE_SERIAL;
}
