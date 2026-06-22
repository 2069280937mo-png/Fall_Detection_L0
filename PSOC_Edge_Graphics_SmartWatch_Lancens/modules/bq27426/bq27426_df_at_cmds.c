/*******************************************************************************
 * @file        bq27426_df_at_cmds.c
 * @brief       BQ27426 Data Flash 导出/导入 AT 命令
 * @author      AI Assistant
 * @version     1.0.0
 * @date        2026-04-01
 ******************************************************************************/

#include "bq27426_at_commands.h"
#include "bq27426_dataflash_dump.h"
#include "bq27426.h"
#include "at_core.h"
#include <stdio.h>
#include <string.h>

/*******************************************************************************
 * 外部声明
 ******************************************************************************/
extern bool bq27426_import_from_hex_strings(const char *, const char *, const char *, const char *);

/*******************************************************************************
 * @fn          at_cmd_bat_df_export_handler
 * @brief       AT+BAT_DF_EXPORT 命令处理 - 导出 Data Flash
 ******************************************************************************/
static int at_cmd_bat_df_export_handler(at_cmd_type_t type, char* params)
{
    (void)params;
    
    switch (type) {
        case AT_CMD_TYPE_EXECUTE: {
            // 导出完整 Data Flash
            bq27426_export_dataflash();
            printf("OK\r\n");
            break;
        }
        
        case AT_CMD_TYPE_QUERY: {
            // 导出简化版关键参数
            bq27426_export_key_params();
            printf("OK\r\n");
            break;
        }
        
        case AT_CMD_TYPE_TEST:
            printf("+BAT_DF_EXPORT: Export Data Flash as Golden Image\r\n");
            printf("  EXEC: Export full Data Flash (all subclasses)\r\n");
            printf("  QUERY (?): Export key parameters only\r\n");
            printf("OK\r\n");
            break;
            
        default:
            return AT_ERROR_NOT_SUPPORTED;
    }
    
    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          at_cmd_bat_df_import_handler
 * @brief       AT+BAT_DF_IMPORT 命令处理 - 导入 Data Flash
 * @details     格式: AT+BAT_DF_IMPORT=<state_b0_hex>[,<state_b1_hex>[,<it_cfg_b0_hex>[,<it_cfg_b1_hex>]]]
 *              示例: AT+BAT_DF_IMPORT=AABBCC...DDEEFF
 ******************************************************************************/
static int at_cmd_bat_df_import_handler(at_cmd_type_t type, char* params)
{
    switch (type) {
        case AT_CMD_TYPE_SET: {
            if (params == NULL || strlen(params) < 64) {
                printf("ERROR: Invalid parameter\r\n");
                return AT_ERROR_INVALID_PARAMETER;
            }
            
            // 解析参数: 逗号分隔的十六进制字符串
            char param_copy[512];
            strncpy(param_copy, params, sizeof(param_copy) - 1);
            param_copy[sizeof(param_copy) - 1] = '\0';
            
            char *tokens[4] = {NULL, NULL, NULL, NULL};
            int token_count = 0;
            
            char *token = strtok(param_copy, ",");
            while (token != NULL && token_count < 4) {
                tokens[token_count++] = token;
                token = strtok(NULL, ",");
            }
            
            // 参数顺序: state_b0, state_b1, it_cfg_b0, it_cfg_b1
            const char *state_b0 = tokens[0];
            const char *state_b1 = (token_count > 1) ? tokens[1] : NULL;
            const char *it_cfg_b0 = (token_count > 2) ? tokens[2] : NULL;
            const char *it_cfg_b1 = (token_count > 3) ? tokens[3] : NULL;
            
            printf("Importing Data Flash...\r\n");
            printf("  State Block 0: %s\r\n", state_b0 ? "provided" : "skip");
            printf("  State Block 1: %s\r\n", state_b1 ? "provided" : "skip");
            printf("  IT CFG Block 0: %s\r\n", it_cfg_b0 ? "provided" : "skip");
            printf("  IT CFG Block 1: %s\r\n", it_cfg_b1 ? "provided" : "skip");
            
            if (bq27426_import_from_hex_strings(it_cfg_b0, it_cfg_b1, state_b0, state_b1)) {
                printf("OK\r\n");
            } else {
                printf("ERROR: Import failed\r\n");
                return AT_ERROR_OPERATION_FAILED;
            }
            break;
        }
        
        case AT_CMD_TYPE_TEST:
            printf("+BAT_DF_IMPORT: Import Data Flash from hex strings\r\n");
            printf("  Format: AT+BAT_DF_IMPORT=<state_b0>[,<state_b1>[,<it_cfg_b0>[,<it_cfg_b1>]]]\r\n");
            printf("  Each parameter: 64 hex chars = 32 bytes\r\n");
            printf("  Example: AT+BAT_DF_IMPORT=AABBCC...DDEE\r\n");
            printf("OK\r\n");
            break;
            
        default:
            return AT_ERROR_NOT_SUPPORTED;
    }
    
    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          at_cmd_bat_df_read_block_handler
 * @brief       AT+BAT_DF_READ 命令处理 - 读取单个 Block
 * @details     格式: AT+BAT_DF_READ=<subclass>,<block>
 *              示例: AT+BAT_DF_READ=82,0  (读取 State Subclass Block 0)
 ******************************************************************************/
static int at_cmd_bat_df_read_block_handler(at_cmd_type_t type, char* params)
{
    switch (type) {
        case AT_CMD_TYPE_SET: {
            if (params == NULL) {
                return AT_ERROR_INVALID_PARAMETER;
            }
            
            // 解析参数: subclass,block
            int subclass_id, block_id;
            if (sscanf(params, "%d,%d", &subclass_id, &block_id) != 2) {
                // 尝试十六进制格式
                if (sscanf(params, "0x%x,%d", &subclass_id, &block_id) != 2 &&
                    sscanf(params, "%x,%d", &subclass_id, &block_id) != 2) {
                    printf("ERROR: Invalid format. Use: subclass,block (e.g., 82,0 or 0x52,0)\r\n");
                    return AT_ERROR_INVALID_PARAMETER;
                }
            }
            
            if (subclass_id < 0 || subclass_id > 0xFF || block_id < 0 || block_id > 7) {
                printf("ERROR: Invalid range. Subclass: 0-255, Block: 0-7\r\n");
                return AT_ERROR_INVALID_PARAMETER;
            }
            
            uint8_t buffer[32];
            if (bq27426_read_raw_block((uint8_t)subclass_id, (uint8_t)block_id, buffer)) {
                printf("+BAT_DF_READ: Subclass=0x%02X(%d), Block=%d\r\n", 
                       subclass_id, subclass_id, block_id);
                printf("RAW: ");
                for (int i = 0; i < 32; i++) {
                    printf("%02X", buffer[i]);
                }
                printf("\r\n");
                
                // 也以数组格式输出
                printf("ARRAY: { ");
                for (int i = 0; i < 32; i++) {
                    printf("0x%02X%s", buffer[i], (i < 31) ? ", " : "");
                    if ((i + 1) % 8 == 0 && i < 31) {
                        printf("\r\n       ");
                    }
                }
                printf(" }\r\n");
                printf("OK\r\n");
            } else {
                printf("ERROR: Failed to read block\r\n");
                return AT_ERROR_OPERATION_FAILED;
            }
            break;
        }
        
        case AT_CMD_TYPE_TEST:
            printf("+BAT_DF_READ: Read raw Data Flash block\r\n");
            printf("  Format: AT+BAT_DF_READ=<subclass>,<block>\r\n");
            printf("  Subclass: 0-255 (decimal) or 0x00-0xFF (hex)\r\n");
            printf("  Block: 0-7\r\n");
            printf("  Examples:\r\n");
            printf("    AT+BAT_DF_READ=82,0    (State block 0)\r\n");
            printf("    AT+BAT_DF_READ=0x52,0  (State block 0, hex format)\r\n");
            printf("    AT+BAT_DF_READ=80,0    (IT Config block 0)\r\n");
            printf("OK\r\n");
            break;
            
        default:
            return AT_ERROR_NOT_SUPPORTED;
    }
    
    return AT_ERROR_OK;
}

/*******************************************************************************
 * @fn          at_cmd_bat_df_golden_handler
 * @brief       AT+BAT_DF_GOLDEN 命令处理 - 快速导入简化版 Golden Image
 * @details     格式: AT+BAT_DF_GOLDEN=<state_b0_hex>
 *              仅导入 State Block 0（包含关键参数）
 ******************************************************************************/
static int at_cmd_bat_df_golden_handler(at_cmd_type_t type, char* params)
{
    switch (type) {
        case AT_CMD_TYPE_SET: {
            if (params == NULL || strlen(params) != 64) {
                printf("ERROR: Parameter must be 64 hex characters (32 bytes)\r\n");
                return AT_ERROR_INVALID_PARAMETER;
            }
            
            printf("Importing Golden Image (State Block 0 only)...\r\n");
            
            if (bq27426_import_from_hex_strings(NULL, NULL, params, NULL)) {
                // 验证导入结果
                printf("\r\nVerifying imported data:\r\n");
                uint16_t voltage = bq27426_get_voltage();
                uint16_t soc = bq27426_get_soc();
                uint16_t qmax = bq27426_get_qmax();
                uint16_t update_status = bq27426_get_update_status();
                
                printf("  Voltage: %d mV\r\n", voltage);
                printf("  SOC: %d%%\r\n", soc);
                printf("  Qmax: %d mAh\r\n", qmax);
                printf("  Update Status: 0x%04X (%s)\r\n", 
                       update_status, update_status == 0 ? "LEARNED" : "LEARNING");
                printf("OK\r\n");
            } else {
                printf("ERROR: Import failed\r\n");
                return AT_ERROR_OPERATION_FAILED;
            }
            break;
        }
        
        case AT_CMD_TYPE_TEST:
            printf("+BAT_DF_GOLDEN: Quick import Golden Image\r\n");
            printf("  Format: AT+BAT_DF_GOLDEN=<state_b0_hex_64chars>\r\n");
            printf("  Only imports State Block 0 (contains key parameters)\r\n");
            printf("  Use after AT+BAT_DF_EXPORT to get the hex string\r\n");
            printf("OK\r\n");
            break;
            
        default:
            return AT_ERROR_NOT_SUPPORTED;
    }
    
    return AT_ERROR_OK;
}

/*******************************************************************************
 * 命令表
 ******************************************************************************/

static const at_command_t bq27426_df_commands[] = {
    {"BAT_DF_EXPORT", at_cmd_bat_df_export_handler, 
     "Export Data Flash as Golden Image (EXEC=full, QUERY=key params)"},
    {"BAT_DF_IMPORT", at_cmd_bat_df_import_handler, 
     "Import Data Flash from hex strings"},
    {"BAT_DF_READ",   at_cmd_bat_df_read_block_handler, 
     "Read raw Data Flash block (subclass,block)"},
    {"BAT_DF_GOLDEN", at_cmd_bat_df_golden_handler, 
     "Quick import Golden Image (State Block 0 only)"},
};

/*******************************************************************************
 * @fn          bq27426_df_at_commands_register
 * @brief       注册 Data Flash AT 命令
 ******************************************************************************/
bool bq27426_df_at_commands_register(void)
{
    int count = sizeof(bq27426_df_commands) / sizeof(bq27426_df_commands[0]);
    
    if (at_core_register_commands(bq27426_df_commands, count)) {
        printf("[BQ27426 DF] Registered %d Data Flash AT commands\r\n", count);
        return true;
    }
    
    printf("[BQ27426 DF] Failed to register Data Flash AT commands\r\n");
    return false;
}
