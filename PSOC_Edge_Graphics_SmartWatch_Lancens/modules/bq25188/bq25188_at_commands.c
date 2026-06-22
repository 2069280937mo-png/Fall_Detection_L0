/*******************************************************************************
 * @file        bq25188_at_commands.c
 * @brief       BQ25188充电管理芯片AT指令实现
 * @author      liangxiaohu
 * @version     1.1.0
 * @date        2026-05-19
 *
 * @details     实现BQ25188充电管理芯片相关的AT指令处理，包括：
 *              - 关键寄存器状态查询（0x00~0x0C）
 *              - 单寄存器写入（0x02~0xFF，拒绝只读寄存器0x00/0x01）
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#include "bq25188_at_commands.h"
#include "bq25188.h"
#include "bq25188_registers.h"
#include "at_core.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/*******************************************************************************
 * 私有变量
 ******************************************************************************/

/* 最后一次BQ25188_WR写入记录 */
static struct {
    bool valid;
    uint8_t addr;
    uint8_t value;
    uint8_t readback;
    bool match;
} s_last_write = {0};

/*******************************************************************************
 * 辅助函数
 ******************************************************************************/

/**
 * @brief 解析十六进制或十进制字符串
 * @param str 输入字符串（支持 0x 前缀或纯数字）
 * @param value 输出整数值
 * @return true 成功, false 失败
 */
static bool parse_hex_or_dec(const char* str, int* value)
{
    if (!str || !value) {
        return false;
    }

    char* endptr;
    int base = (str[0] == '0' && (str[1] == 'x' || str[1] == 'X')) ? 16 : 10;
    long result = strtol(str, &endptr, base);

    if (endptr == str || *endptr != '\0') {
        return false;
    }

    *value = (int)result;
    return true;
}

/**
 * @brief 打印STAT0寄存器各位含义
 * @param val STAT0寄存器值
 */
static void print_stat0_bits(uint8_t val)
{
    const char* chg_stat_str;
    uint8_t chg_stat = (val & BQ25188_STAT0_CHG_STAT_MASK) >> BQ25188_STAT0_CHG_STAT_SHIFT;
    switch (chg_stat) {
        case 0x00: chg_stat_str = "NOT_CHARGING"; break;
        case 0x01: chg_stat_str = "CC"; break;
        case 0x02: chg_stat_str = "CV"; break;
        case 0x03: chg_stat_str = "DONE"; break;
        default:   chg_stat_str = "UNKNOWN"; break;
    }

    printf("    |-- CHG_STAT     : %s\r\n", chg_stat_str);
    printf("    |-- TS_OPEN      : %s\r\n", (val & BQ25188_STAT0_TS_OPEN_STAT_MASK) ? "YES" : "NO");
    printf("    |-- ILIM_ACTIVE  : %s\r\n", (val & BQ25188_STAT0_ILIM_ACTIVE_STAT_MASK) ? "YES" : "NO");
    printf("    |-- VDPPM_ACTIVE : %s\r\n", (val & BQ25188_STAT0_VDPPM_ACTIVE_STAT_MASK) ? "YES" : "NO");
    printf("    |-- VINDPM_ACTIVE: %s\r\n", (val & BQ25188_STAT0_VINDPM_ACTIVE_STAT_MASK) ? "YES" : "NO");
    printf("    |-- THERMREG     : %s\r\n", (val & BQ25188_STAT0_THERMREG_ACTIVE_STAT_MASK) ? "YES" : "NO");
    printf("    |-- VIN_PGOOD    : %s\r\n", (val & BQ25188_STAT0_VIN_PGOOD_STAT_MASK) ? "YES" : "NO");
}

/*******************************************************************************
 * AT指令处理函数实现
 ******************************************************************************/

/*******************************************************************************
 * @fn          static int at_cmd_bq25188_reg_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BQ25188_REG指令处理
 * @details     读取并打印BQ25188状态寄存器（0x00~0x02）和关键配置寄存器（0x03~0x0C）的当前值
 *              用于验证领导要求的寄存器配置是否被改动：
 *              0x3=0x5A, 0x4=0x39, 0x5=0x14, 0x6=0x82, 0x7=0x87,
 *              0x8=0x6D, 0x9=0x10, 0xA=0x00, 0xB=0x00, 0xC=0x44
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 ******************************************************************************/
static int at_cmd_bq25188_reg_handler(at_cmd_type_t type, char* params)
{
    (void)params;

    switch (type) {
        case AT_CMD_TYPE_EXECUTE:
        case AT_CMD_TYPE_QUERY: {
            uint8_t reg_values[13];
            const uint8_t reg_addrs[13] = {
                0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
                0x08, 0x09, 0x0A, 0x0B, 0x0C
            };
            const char* reg_names[13] = {
                "STAT0", "STAT1", "FLAG0", "VBAT_CTRL", "ICHG_CTRL",
                "CHARGECTRL0", "CHARGECTRL1", "IC_CTRL",
                "TMR_ILIM", "SHIP_RST", "SYS_REG", "TS_CONTROL", "MASK_ID"
            };
            const uint8_t expected_values[13] = {
                0xFF, 0xFF, 0xFF, 0x5A, 0x39, 0x14, 0x82, 0x87,
                0x6D, 0x10, 0x00, 0x00, 0x44
            };
            bool all_ok = true;

            /* 读取所有目标寄存器 */
            for (int i = 0; i < 13; i++) {
                if (!bq25188_read_register_internal(reg_addrs[i], &reg_values[i])) {
                    reg_values[i] = 0xFF; /* 标记读取失败 */
                }
            }

            /* 输出结果 */
            printf("=== BQ25188 Register Status (0x00~0x0C) ===\r\n");
            for (int i = 0; i < 13; i++) {
                const char* status;
                if (expected_values[i] == 0xFF) {
                    /* 0x00(STAT0)、0x01(STAT1)、0x02(FLAG0) 为动态状态寄存器，不做期望值比对 */
                    if (reg_values[i] == 0xFF) {
                        status = "READ_FAIL";
                    } else {
                        status = "DYNAMIC";
                    }
                } else if (reg_values[i] == 0xFF) {
                    status = "READ_FAIL";
                    all_ok = false;
                } else if (reg_values[i] == expected_values[i]) {
                    status = "OK";
                } else {
                    status = "MISMATCH";
                    all_ok = false;
                }
                if (expected_values[i] == 0xFF) {
                    printf("  0x%02X %-12s: 0x%02X [%s]\r\n",
                           reg_addrs[i], reg_names[i],
                           reg_values[i], status);
                } else {
                    printf("  0x%02X %-12s: 0x%02X (expect 0x%02X) [%s]\r\n",
                           reg_addrs[i], reg_names[i],
                           reg_values[i], expected_values[i], status);
                }
                /* STAT0 增加位解析 */
                if (reg_addrs[i] == 0x00 && reg_values[i] != 0xFF) {
                    print_stat0_bits(reg_values[i]);
                }
            }
            printf("  ----------------------------------------\r\n");
            printf("  Overall: %s\r\n", all_ok ? "ALL_MATCH" : "HAS_MISMATCH");
            printf("==========================================\r\n");
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BQ25188_REG: Read BQ25188 registers (0x00~0x0C)\r\n");
            printf("  Status:   0x0=STAT0 0x1=STAT1 0x2=FLAG0 (dynamic)\r\n");
            printf("  Expected: 0x3=0x5A 0x4=0x39 0x5=0x14 0x6=0x82 0x7=0x87\r\n");
            printf("            0x8=0x6D 0x9=0x10 0xA=0x00 0xB=0x00 0xC=0x44\r\n");
            printf("OK\r\n");
            break;

        default:
            return AT_ERROR_NOT_SUPPORTED;
    }

    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          static int at_cmd_bq25188_wr_handler(at_cmd_type_t type, char* params)
 *******************************************************************************
 * @brief       AT+BQ25188_WR指令处理
 * @details     对BQ25188单个寄存器进行写入，并回读验证
 *              格式：AT+BQ25188_WR=<addr>,<value>
 *              参数支持十六进制（0x前缀）或十进制
 *              拒绝写入只读寄存器 0x00(STAT0) 和 0x01(STAT1)
 * @param[in]   type    指令类型
 * @param[in]   params  参数字符串
 * @return      int AT错误码
 ******************************************************************************/
static int at_cmd_bq25188_wr_handler(at_cmd_type_t type, char* params)
{
    switch (type) {
        case AT_CMD_TYPE_SET: {
            if (!params || strlen(params) == 0) {
                return AT_ERROR_INVALID_PARAMETER;
            }

            char* tokens[2];
            char params_copy[64];
            strncpy(params_copy, params, sizeof(params_copy) - 1);
            params_copy[sizeof(params_copy) - 1] = '\0';

            int token_count = at_split_params(params_copy, ',', tokens, 2);
            if (token_count != 2) {
                return AT_ERROR_INVALID_PARAMETER;
            }

            int addr, value;
            if (!parse_hex_or_dec(tokens[0], &addr) || !parse_hex_or_dec(tokens[1], &value)) {
                return AT_ERROR_INVALID_PARAMETER;
            }

            if (addr < 0 || addr > 0xFF || value < 0 || value > 0xFF) {
                return AT_ERROR_INVALID_PARAMETER;
            }

            /* 拒绝只读寄存器 */
            if (addr == 0x00 || addr == 0x01) {
                printf("+BQ25188_WR: ERROR, register 0x%02X is READ-ONLY\r\n", addr);
                printf("OK\r\n");
                return AT_ERROR_OK;
            }

            /* 执行写入 */
            bool write_ok = bq25188_write_register_internal((uint8_t)addr, (uint8_t)value);
            if (!write_ok) {
                printf("+BQ25188_WR: WRITE_FAIL\r\n");
                printf("OK\r\n");
                return AT_ERROR_OK;
            }

            /* 回读验证 */
            uint8_t readback = 0xFF;
            bool read_ok = bq25188_read_register_internal((uint8_t)addr, &readback);
            bool match = read_ok && (readback == (uint8_t)value);

            /* 记录历史 */
            s_last_write.valid = true;
            s_last_write.addr = (uint8_t)addr;
            s_last_write.value = (uint8_t)value;
            s_last_write.readback = read_ok ? readback : 0xFF;
            s_last_write.match = match;

            printf("+BQ25188_WR: ADDR=0x%02X, WRITE=0x%02X, READ=0x%02X, %s\r\n",
                   addr, value, read_ok ? readback : 0xFF,
                   match ? "OK" : (read_ok ? "MISMATCH" : "READ_FAIL"));
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_QUERY: {
            if (s_last_write.valid) {
                printf("+BQ25188_WR: LAST=ADDR=0x%02X,WRITE=0x%02X,READ=0x%02X,%s\r\n",
                       s_last_write.addr, s_last_write.value, s_last_write.readback,
                       s_last_write.match ? "OK" : "MISMATCH");
            } else {
                printf("+BQ25188_WR: NO_RECORD\r\n");
            }
            printf("OK\r\n");
            break;
        }

        case AT_CMD_TYPE_TEST:
            printf("+BQ25188_WR: Write single BQ25188 register\r\n");
            printf("  Usage: AT+BQ25188_WR=<addr>,<value>\r\n");
            printf("  Example: AT+BQ25188_WR=0x03,0x5A\r\n");
            printf("  Example: AT+BQ25188_WR=3,90\r\n");
            printf("  Note: 0x00(STAT0) and 0x01(STAT1) are READ-ONLY\r\n");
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

static const at_command_t bq25188_commands[] = {
    {"BQ25188_REG", at_cmd_bq25188_reg_handler, "Read BQ25188 registers (0x00~0x0C)"},
    {"BQ25188_WR",  at_cmd_bq25188_wr_handler,  "Write single BQ25188 register"},
};

/*******************************************************************************
 * 公共函数实现
 ******************************************************************************/

/*******************************************************************************
 * @fn          bool bq25188_at_commands_register(void)
 *******************************************************************************
 * @brief       注册BQ25188充电管理芯片AT指令
 * @details     将所有BQ25188相关AT指令注册到AT核心框架
 * @return      bool
 *              - true  : 注册成功
 *              - false : 注册失败
 ******************************************************************************/
bool bq25188_at_commands_register(void)
{
    int count = sizeof(bq25188_commands) / sizeof(bq25188_commands[0]);

    if (at_core_register_commands(bq25188_commands, count)) {
        printf("[BQ25188 AT] Registered %d BQ25188 AT commands\r\n", count);
        return true;
    }

    printf("[BQ25188 AT] Failed to register BQ25188 AT commands\r\n");
    return false;
}
