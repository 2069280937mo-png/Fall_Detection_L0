/*******************************************************************************
 * @file        bq27426_at_commands.c
 * @brief       BQ27426电量计AT指令实现
 * @author      liangxiaohu
 * @version     1.1.0
 * @date        2025-10-07
 *
 * @details     实现BQ27426电量计相关的AT指令处理，包括：
 *              - 电池基本参数读取（电压、电流、SOC、温度）
 *              - 电池容量信息（剩余容量、满充容量）
 *              - Qmax学习状态监控
 *              - 电池健康度和老化补偿
 *              - 产测配置指令（化学ID、设计容量、封装控制）
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-10-07    liangxiaohu     1.0.0     从example移植并规范化
 *  2025-10-07    liangxiaohu     1.1.0     优化 AT+BAT_INFO 输出格式为易读形式
 *                                          修正 Flags 标志位解析（移除错误的 CHG 位）
 *                                          改进电流状态判断逻辑（增加 10mA 死区）
 *                                          添加 Chemistry ID 解释（4.35V/4.2V/4.4V）
 * @endverbatim
 ******************************************************************************/

#include "bq27426_at_commands.h"
#include "bq27426.h"
#include "at_core.h"
#include <stdio.h>
#include <string.h>

/*******************************************************************************
 * 本地宏定义
 ******************************************************************************/

#define BQ27426_TYPICAL_CAPACITY    362     /**< M442430电池典型容量(mAh) */

/*******************************************************************************
 * 辅助函数
 ******************************************************************************/

/*******************************************************************************
 * @fn          static const char* get_chemid_name(uint16_t chemid)
 *******************************************************************************
 * @brief       获取化学ID名称
 * @param[in]   chemid  化学ID值
 * @return      const char* 化学ID对应的电压名称
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static const char* get_chemid_name(uint16_t chemid)
{
    switch (chemid) {
        case 0x3230: return "4.35V";
        case 0x1202: return "4.2V";
        case 0x3142: return "4.4V";
        default:     return "Unknown";
    }
}

/*******************************************************************************
 * @fn          static const char* get_flags_description(uint16_t flags)
 *******************************************************************************
 * @brief       获取状态标志位描述
 * @param[in]   flags  状态标志位
 * @return      const char* 标志位文字描述
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static const char* get_flags_description(uint16_t flags)
{
    static char desc[128];
    desc[0] = '\0';

    if (flags & (1 << 0)) strcat(desc, "DISCHARGING ");
    if (flags & (1 << 2)) strcat(desc, "SOC1 ");
    if (flags & (1 << 3)) strcat(desc, "SOCF ");
    if (flags & (1 << 4)) strcat(desc, "OTD ");
    if (flags & (1 << 5)) strcat(desc, "OTC ");
    if (flags & (1 << 6)) strcat(desc, "CFGUPMODE ");

    if (strlen(desc) == 0) {
        strcpy(desc, "NORMAL");
    }

    return desc;
}

/*******************************************************************************
 * AT指令处理函数实现
 ******************************************************************************/

/*******************************************************************************
 * @fn          static int at_cmd_bat_info_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_INFO指令处理
 * @details     获取电池完整信息（电压、电流、温度、SOC、容量、标志等）
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_info_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE: {
            /* 可读格式输出 */
            uint16_t voltage = bq27426_get_voltage();
            int16_t current = bq27426_get_average_current();
            float temp = bq27426_get_temperature();
            uint16_t soc = bq27426_get_soc();
            uint16_t rem_cap = bq27426_get_remaining_capacity();
            uint16_t full_cap = bq27426_get_full_charge_capacity();
            uint16_t flags = bq27426_get_flags();
            uint16_t device_id = bq27426_get_device_type();
            uint16_t fw_ver = bq27426_get_fw_version();
            uint16_t chemid = bq27426_read_chemID();

            printf("=== BQ27426 Battery Info ===\r\n");
            printf("  Voltage: %d mV\r\n", voltage);
            printf("  Current: %d mA", current);
            if (current > 10) {
                printf(" (Charging)\r\n");
            } else if (current < -10) {
                printf(" (Discharging)\r\n");
            } else {
                printf(" (Idle/Relaxed)\r\n");
            }
            printf("  SOC: %d%%\r\n", soc);
            printf("  Remaining: %d mAh\r\n", rem_cap);
            printf("  Full Capacity: %d mAh\r\n", full_cap);
            printf("  Temperature: %.1f°C\r\n", temp);
            printf("  Device ID: 0x%04X\r\n", device_id);
            printf("  FW Version: 0x%04X\r\n", fw_ver);
            printf("  Chemistry ID: 0x%04X", chemid);
            if (chemid == 0x3230) {
                printf(" (4.35V)\r\n");
            } else if (chemid == 0x1202) {
                printf(" (4.2V)\r\n");
            } else if (chemid == 0x3142) {
                printf(" (4.4V)\r\n");
            } else {
                printf(" (Unknown)\r\n");
            }
            printf("  Flags: 0x%04X\r\n", flags);
            printf("    - DSG (Discharging): %s\r\n", (flags & 0x0001) ? "YES" : "NO");
            printf("    - SOCF (SOC Low): %s\r\n", (flags & 0x0002) ? "YES" : "NO");
            printf("    - SOC1 (SOC Threshold): %s\r\n", (flags & 0x0004) ? "YES" : "NO");
            printf("    - BAT_DET (Battery Detected): %s\r\n", (flags & 0x0008) ? "YES" : "NO");
            printf("    - CHG_INH (Charge Inhibit): %s\r\n", (flags & 0x0080) ? "YES" : "NO");
            printf("    - FC (Fully Charged): %s\r\n", (flags & 0x0200) ? "YES" : "NO");
            printf("============================\r\n");
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_QUERY: {
            /* 紧凑格式输出（兼容性） */
            uint16_t voltage = bq27426_get_voltage();
            int16_t current = bq27426_get_average_current();
            float temp = bq27426_get_temperature();
            uint16_t soc = bq27426_get_soc();
            uint16_t rem_cap = bq27426_get_remaining_capacity();
            uint16_t full_cap = bq27426_get_full_charge_capacity();
            uint16_t flags = bq27426_get_flags();
            uint16_t device_id = bq27426_get_device_type();
            uint16_t fw_ver = bq27426_get_fw_version();
            uint16_t chemid = bq27426_read_chemID();

            printf("+BAT_INFO: %d,%d,%.1f,%d,%d,%d,0x%04X,0x%04X,0x%04X,0x%04X\r\n",
                   voltage, current, temp, soc, rem_cap, full_cap,
                   flags, device_id, fw_ver, chemid);
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_INFO: voltage,current,temperature,soc,remaining_capacity,full_capacity,flags,device_id,fw_version,chemid\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bat_voltage_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_VOLTAGE指令处理
 * @details     读取电池电压（毫伏）
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_voltage_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        case AT_CMD_TYPE_QUERY: {
            uint16_t voltage = bq27426_get_voltage();
            printf("+BAT_VOLTAGE: %d\r\n", voltage);
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_VOLTAGE: Read battery voltage in mV\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bat_current_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_CURRENT指令处理
 * @details     读取电池电流（毫安）
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_current_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        case AT_CMD_TYPE_QUERY: {
            int16_t current = bq27426_get_average_current();
            const char* direction = (current >= 0) ? "CHARGING" : "DISCHARGING";
            printf("+BAT_CURRENT: %d,%s\r\n", current, direction);
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_CURRENT: Read battery current in mA (positive=charging, negative=discharging)\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bat_soc_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_SOC指令处理
 * @details     读取电量百分比（0-100%）
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_soc_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        case AT_CMD_TYPE_QUERY: {
            uint16_t soc = bq27426_get_soc();
            printf("+BAT_SOC: %d\r\n", soc);
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_SOC: Read battery state of charge in percentage\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bat_temp_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_TEMP指令处理
 * @details     读取电池温度（摄氏度）
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_temp_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        case AT_CMD_TYPE_QUERY: {
            float temp = bq27426_get_temperature();
            printf("+BAT_TEMP: %.1f\r\n", temp);
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_TEMP: Read battery temperature in Celsius\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bat_rem_cap_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_REM_CAP指令处理
 * @details     读取剩余容量（毫安时）
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_rem_cap_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        case AT_CMD_TYPE_QUERY: {
            uint16_t rem_cap = bq27426_get_remaining_capacity();
            printf("+BAT_REM_CAP: %d\r\n", rem_cap);
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_REM_CAP: Read remaining capacity in mAh\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bat_full_cap_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_FULL_CAP指令处理
 * @details     读取满充容量（毫安时）
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_full_cap_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        case AT_CMD_TYPE_QUERY: {
            uint16_t full_cap = bq27426_get_full_charge_capacity();
            printf("+BAT_FULL_CAP: %d\r\n", full_cap);
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_FULL_CAP: Read full charge capacity in mAh\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bat_flags_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_FLAGS指令处理
 * @details     读取电池状态标志位
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_flags_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        case AT_CMD_TYPE_QUERY: {
            uint16_t flags = bq27426_get_flags();
            const char* desc = get_flags_description(flags);
            printf("+BAT_FLAGS: 0x%04X,%s\r\n", flags, desc);
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_FLAGS: Read battery status flags\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bat_device_id_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_DEVICE_ID指令处理
 * @details     读取BQ27426设备ID
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_device_id_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        case AT_CMD_TYPE_QUERY: {
            uint16_t device_id = bq27426_get_device_type();
            printf("+BAT_DEVICE_ID: 0x%04X\r\n", device_id);
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_DEVICE_ID: Read BQ27426 device ID\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bat_fw_ver_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_FW_VER指令处理
 * @details     读取BQ27426固件版本
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_fw_ver_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        case AT_CMD_TYPE_QUERY: {
            uint16_t fw_ver = bq27426_get_fw_version();
            printf("+BAT_FW_VER: 0x%04X\r\n", fw_ver);
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_FW_VER: Read BQ27426 firmware version\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bat_chemid_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_CHEMID指令处理
 * @details     读取/设置化学类型ID（产测模式）
 *              SET: AT+BAT_CHEMID=<n> (0=4.35V, 1=4.2V, 2=4.4V)
 *              QUERY: AT+BAT_CHEMID?
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_chemid_handler(at_cmd_type_t type, char* params)
{
    switch (type) {
        case AT_CMD_TYPE_QUERY: {
            uint16_t chemid = bq27426_read_chemID();
            const char* name = get_chemid_name(chemid);
            printf("+BAT_CHEMID: 0x%04X,%s\r\n", chemid, name);
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_SET: {
            int chemid_index;
            if (!at_str_to_int(params, &chemid_index)) {
                return AT_ERROR_INVALID_PARAMETER;
            }

            if (chemid_index < 0 || chemid_index >= BQ27426_FULL_VOLTAGE_NUMBER) {
                return AT_ERROR_INVALID_PARAMETER;
            }

            uint16_t result = bq27426_set_chemID(chemid_index);
            if (result == 0) {
                const char* voltage_names[] = {"4.35V", "4.2V", "4.4V"};
                printf("+BAT_CHEMID: SET_TO_%s\r\n", voltage_names[chemid_index]);
                printf("OK\r\n");
            } else {
                return AT_ERROR_OPERATION_FAILED;
            }
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_CHEMID: Read/Set chemistry ID (0=4.35V, 1=4.2V, 2=4.4V)\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bat_design_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_DESIGN指令处理
 * @details     设置电池设计容量（产测模式）
 *              格式：AT+BAT_DESIGN=<mah>
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_design_handler(at_cmd_type_t type, char* params)
{
    switch (type) {
        case AT_CMD_TYPE_SET: {
            int design_capacity;
            if (!at_str_to_int(params, &design_capacity)) {
                return AT_ERROR_INVALID_PARAMETER;
            }

            if (design_capacity <= 0 || design_capacity > 10000) {
                return AT_ERROR_INVALID_PARAMETER;
            }

            bool result = bq27426_set_design_capacity(design_capacity);
            if (result) {
                printf("+BAT_DESIGN: SET_TO_%dMAH\r\n", design_capacity);
                printf("OK\r\n");
            } else {
                return AT_ERROR_OPERATION_FAILED;
            }
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_DESIGN: Set design capacity in mAh (1-10000)\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bat_qmax_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_QMAX指令处理
 * @details     读取Qmax学习状态
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_qmax_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        case AT_CMD_TYPE_QUERY: {
            uint16_t qmax = bq27426_get_qmax();
            bool qmax_learned = bq27426_is_qmax_learned();
            uint16_t update_status = bq27426_get_update_status();

            printf("+BAT_QMAX: %d,%s,0x%04X\r\n",
                   qmax,
                   qmax_learned ? "LEARNED" : "LEARNING",
                   update_status);
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_QMAX: qmax_value,learning_status,update_status\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bat_learning_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_LEARNING指令处理
 * @details     检查学习周期状态
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_learning_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        case AT_CMD_TYPE_QUERY: {
            bool learning_active = bq27426_check_learning_cycle();
            uint16_t soc = bq27426_get_soc();
            uint16_t flags = bq27426_get_flags();
            bool is_discharging = (flags & (1 << 0)) != 0;

            printf("+BAT_LEARNING: %s,%d,%s\r\n",
                   learning_active ? "ACTIVE" : "INACTIVE",
                   soc,
                   is_discharging ? "DISCHARGING" : "CHARGING");
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_LEARNING: cycle_status,soc_percent,charge_status\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bat_health_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_HEALTH指令处理
 * @details     读取电池健康度和老化状态
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_health_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        case AT_CMD_TYPE_QUERY: {
            uint16_t soh = bq27426_get_battery_health();
            bool health_good = bq27426_monitor_aging_compensation();
            uint16_t full_capacity = bq27426_get_full_charge_capacity();
            uint16_t design_capacity = BQ27426_TYPICAL_CAPACITY;
            uint16_t retention = (full_capacity * 100) / design_capacity;

            printf("+BAT_HEALTH: %d,%s,%d,%d,%d\r\n",
                   soh,
                   health_good ? "GOOD" : "DEGRADED",
                   full_capacity,
                   design_capacity,
                   retention);
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_HEALTH: soh_percent,health_status,full_capacity,design_capacity,retention_percent\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bat_status_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_STATUS指令处理
 * @details     获取完整的电池学习状态报告
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_status_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
            /* 打印完整的学习状态报告 */
            bq27426_print_learning_status();
            printf("OK\r\n");
            break;

        case AT_CMD_TYPE_QUERY: {
            /* 简化的状态查询 */
            uint16_t voltage = bq27426_get_voltage();
            uint16_t soc = bq27426_get_soc();
            int16_t current = bq27426_get_average_current();
            float temperature = bq27426_get_temperature();
            bool qmax_learned = bq27426_is_qmax_learned();
            bool learning_active = bq27426_check_learning_cycle();
            bool health_good = bq27426_monitor_aging_compensation();

            printf("+BAT_STATUS: %d,%d,%d,%.1f,%s,%s,%s\r\n",
                   voltage, soc, current, temperature,
                   qmax_learned ? "QMAX_OK" : "QMAX_LEARNING",
                   learning_active ? "LEARNING_ON" : "LEARNING_OFF",
                   health_good ? "HEALTH_OK" : "HEALTH_WARN");
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_STATUS: voltage,soc,current,temperature,qmax_status,learning_status,health_status\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bat_update_status_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_UPDATE_STATUS指令处理
 * @details     读取更新状态寄存器
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_update_status_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        case AT_CMD_TYPE_QUERY: {
            uint16_t update_status = bq27426_get_update_status();
            const char* status_desc = (update_status == 0) ? "COMPLETE" : "IN_PROGRESS";

            printf("+BAT_UPDATE_STATUS: 0x%04X,%s\r\n",
                   update_status, status_desc);
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_UPDATE_STATUS: status_register,description\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bat_init_config_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_INIT_CONFIG指令处理
 * @details     初始化电池配置（M442430电池，362mAh）
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_init_config_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE: {
            bool result = bq27426_init_battery_config();
            if (result) {
                printf("+BAT_INIT_CONFIG: SUCCESS\r\n");
                printf("OK\r\n");
            } else {
                printf("+BAT_INIT_CONFIG: FAILED\r\n");
                return AT_ERROR_OPERATION_FAILED;
            }
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_INIT_CONFIG: Initialize battery configuration for M442430 (362mAh, 4.4V)\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bat_progress_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_PROGRESS指令处理
 * @details     获取学习进度百分比
 * @since       v1.2.0
 * @author      liangxiaohu
 * @date        2026-04-01
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_progress_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        case AT_CMD_TYPE_QUERY: {
            uint16_t progress = bq27426_get_learning_progress();
            bool qmax_learned = bq27426_is_qmax_learned();
            uint8_t cycles = bq27426_get_learning_monitor()->cycle_count;
            uint8_t target = bq27426_get_learning_monitor()->target_cycles;
            
            printf("+BAT_PROGRESS: %d,%s,%d,%d\r\n",
                   progress,
                   qmax_learned ? "QMAX_LEARNED" : "LEARNING",
                   cycles,
                   target);
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_PROGRESS: progress_percent,qmax_status,completed_cycles,target_cycles\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bat_diagnosis_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_DIAGNOSIS指令处理
 * @details     打印学习诊断报告
 * @since       v1.2.0
 * @author      liangxiaohu
 * @date        2026-04-01
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_diagnosis_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE: {
            bq27426_print_learning_diagnosis();
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_DIAGNOSIS: Print detailed learning diagnosis report\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bat_cycle_history_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_CYCLE_HISTORY指令处理
 * @details     获取学习周期历史记录
 * @since       v1.2.0
 * @author      liangxiaohu
 * @date        2026-04-01
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_cycle_history_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        case AT_CMD_TYPE_QUERY: {
            const bq27426_learning_monitor_t* monitor = bq27426_get_learning_monitor();
            printf("+BAT_CYCLE_HISTORY: %d cycles recorded\r\n", monitor->cycle_count);
            
            for (int i = 0; i < 5 && i < monitor->cycle_count; i++) {
                const bq27426_learning_cycle_t* cycle = bq27426_get_learning_cycle(i);
                if (cycle && cycle->completed) {
                    printf("  [%d] %d%%->%d%%, %dmin, V:%d-%dmV\r\n",
                           i + 1,
                           cycle->start_soc,
                           cycle->end_soc,
                           cycle->duration_sec / 60,
                           cycle->min_voltage,
                           cycle->max_voltage);
                }
            }
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_CYCLE_HISTORY: index,start_soc,end_soc,duration_min,min_v,max_v\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bat_learn_reset_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_LEARN_RESET指令处理
 * @details     复位学习监控数据
 * @since       v1.2.0
 * @author      liangxiaohu
 * @date        2026-04-01
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_learn_reset_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE: {
            bq27426_reset_learning_monitor();
            printf("+BAT_LEARN_RESET: OK\r\n");
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_LEARN_RESET: Reset learning monitor data\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bat_learn_target_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_LEARN_TARGET指令处理
 * @details     设置/获取目标学习周期数
 *              SET: AT+BAT_LEARN_TARGET=<cycles> (1-10)
 *              QUERY: AT+BAT_LEARN_TARGET?
 * @since       v1.2.0
 * @author      liangxiaohu
 * @date        2026-04-01
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_learn_target_handler(at_cmd_type_t type, char* params)
{
    switch (type) {
        case AT_CMD_TYPE_QUERY: {
            uint8_t target = bq27426_get_learning_monitor()->target_cycles;
            printf("+BAT_LEARN_TARGET: %d\r\n", target);
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_SET: {
            int cycles;
            if (!at_str_to_int(params, &cycles)) {
                return AT_ERROR_INVALID_PARAMETER;
            }
            
            if (cycles < 1 || cycles > 10) {
                return AT_ERROR_INVALID_PARAMETER;
            }
            
            if (bq27426_set_target_learning_cycles((uint8_t)cycles)) {
                printf("+BAT_LEARN_TARGET: SET_TO_%d\r\n", cycles);
                printf("OK\r\n");
            } else {
                return AT_ERROR_OPERATION_FAILED;
            }
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_LEARN_TARGET: Set/Get target learning cycles (1-10, default 3)\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bat_log_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BAT_LOG指令处理
 * @details     启动/停止 GPC 放电数据记录
 *              SET: AT+BAT_LOG=1 (开始), AT+BAT_LOG=0 (停止)
 *              EXEC: AT+BAT_LOG (默认开始)
 *              QUERY: AT+BAT_LOG?
 * @since       v1.3.0
 * @author      AI Assistant
 * @date        2026-04-02
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
static int at_cmd_bat_log_handler(at_cmd_type_t type, char* params)
{
    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        case AT_CMD_TYPE_SET: {
            int enable = 0;
            if (params != NULL && strlen(params) > 0) {
                if (!at_str_to_int(params, &enable)) {
                    return AT_ERROR_INVALID_PARAMETER;
                }
            } else {
                /* AT+BAT_LOG 不带参数时，默认开启 */
                enable = 1;
            }

            bq27426_start_data_log(enable != 0);
            printf("+BAT_LOG: %s\r\n", (enable != 0) ? "STARTED" : "STOPPED");
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_QUERY: {
            bool running = bq27426_is_data_log_running();
            printf("+BAT_LOG: %s\r\n", running ? "RUNNING" : "STOPPED");
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BAT_LOG: Start/Stop GPC data logging (0=stop, 1=start)\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * 指令表定义
 ******************************************************************************/

static const at_command_t bq27426_commands[] = {
    /* 电池信息读取指令 */
    {"BAT_INFO",          at_cmd_bat_info_handler,          "Get complete battery information"},
    {"BAT_VOLTAGE",       at_cmd_bat_voltage_handler,       "Read battery voltage (mV)"},
    {"BAT_CURRENT",       at_cmd_bat_current_handler,       "Read battery current (mA)"},
    {"BAT_SOC",           at_cmd_bat_soc_handler,           "Read state of charge (%)"},
    {"BAT_TEMP",          at_cmd_bat_temp_handler,          "Read battery temperature (°C)"},
    {"BAT_REM_CAP",       at_cmd_bat_rem_cap_handler,       "Read remaining capacity (mAh)"},
    {"BAT_FULL_CAP",      at_cmd_bat_full_cap_handler,      "Read full charge capacity (mAh)"},
    {"BAT_FLAGS",         at_cmd_bat_flags_handler,         "Read battery status flags"},
    {"BAT_DEVICE_ID",     at_cmd_bat_device_id_handler,     "Read BQ27426 device ID"},
    {"BAT_FW_VER",        at_cmd_bat_fw_ver_handler,        "Read BQ27426 firmware version"},

    /* BQ27426学习功能指令 */
    {"BAT_QMAX",          at_cmd_bat_qmax_handler,          "Read Qmax learning status"},
    {"BAT_LEARNING",      at_cmd_bat_learning_handler,      "Check learning cycle status"},
    {"BAT_HEALTH",        at_cmd_bat_health_handler,        "Read battery health and aging status"},
    {"BAT_STATUS",        at_cmd_bat_status_handler,        "Get complete learning status report"},
    {"BAT_UPDATE_STATUS", at_cmd_bat_update_status_handler, "Read update status register"},
    {"BAT_INIT_CONFIG",   at_cmd_bat_init_config_handler,   "Initialize battery configuration"},

    /* 学习监控增强指令 */
    {"BAT_PROGRESS",      at_cmd_bat_progress_handler,      "Get learning progress (0-100%)"},
    {"BAT_DIAGNOSIS",     at_cmd_bat_diagnosis_handler,     "Print learning diagnosis report"},
    {"BAT_CYCLE_HISTORY", at_cmd_bat_cycle_history_handler, "Get learning cycle history"},
    {"BAT_LEARN_RESET",   at_cmd_bat_learn_reset_handler,   "Reset learning monitor data"},
    {"BAT_LEARN_TARGET",  at_cmd_bat_learn_target_handler,  "Set/Get target learning cycles"},

    /* GPC 数据记录指令 */
    {"BAT_LOG",           at_cmd_bat_log_handler,           "Start/Stop GPC data logging"},

    /* 电池配置指令（产测模式）*/
    {"BAT_CHEMID",        at_cmd_bat_chemid_handler,        "Read/Set chemistry ID"},
    {"BAT_DESIGN",        at_cmd_bat_design_handler,        "Set design capacity (mAh)"},
};

/*******************************************************************************
 * 公共函数实现
 ******************************************************************************/

/*******************************************************************************
 * @fn          bool bq27426_at_commands_register(void)
 *******************************************************************************
 * @brief       注册BQ27426电量计AT指令
 * @details     将所有BQ27426相关AT指令注册到AT核心框架
 * @return      bool
 *              - true  : 注册成功
 *              - false : 注册失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq27426_at_commands_register(void)
{
    int count = sizeof(bq27426_commands) / sizeof(bq27426_commands[0]);

    if (at_core_register_commands(bq27426_commands, count)) {
        printf("[BQ27426 AT] Registered %d battery AT commands\r\n", count);
        return true;
    }

    printf("[BQ27426 AT] Failed to register battery AT commands\r\n");
    return false;
}
