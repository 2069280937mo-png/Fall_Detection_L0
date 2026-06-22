/*******************************************************************************
 * @file        bq27426_dataflash_dump.h
 * @brief       BQ27426 Data Flash 导出/导入工具头文件
 * @author      AI Assistant
 * @version     1.0.0
 * @date        2026-04-01
 ******************************************************************************/

#ifndef BQ27426_DATAFLASH_DUMP_H
#define BQ27426_DATAFLASH_DUMP_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * @brief 导出完整的 Data Flash（Golden Image）
 * @details 读取所有 Subclass 并以 C 数组格式打印到串口
 *          可直接复制输出到代码中使用
 ******************************************************************************/
void bq27426_export_dataflash(void);

/*******************************************************************************
 * @brief 导出关键参数（简化版）
 * @details 仅导出 Design Capacity, Terminate Voltage, Chem ID 等关键参数
 ******************************************************************************/
void bq27426_export_key_params(void);

/*******************************************************************************
 * @brief 导入 Data Flash（从硬编码数据恢复）
 * @param it_cfg_block0 IT Config Subclass Block 0 数据（32字节，可为NULL）
 * @param it_cfg_block1 IT Config Subclass Block 1 数据（32字节，可为NULL）
 * @param state_block0  State Subclass Block 0 数据（32字节，可为NULL）
 * @param state_block1  State Subclass Block 1 数据（32字节，可为NULL）
 * @return true 导入成功，false 失败
 ******************************************************************************/
bool bq27426_import_dataflash(const uint8_t *it_cfg_block0, const uint8_t *it_cfg_block1,
                               const uint8_t *state_block0, const uint8_t *state_block1);

/*******************************************************************************
 * @brief 从十六进制字符串导入 Data Flash
 * @param it_cfg_b0_hex IT Config Block 0 十六进制字符串（64字符，可为NULL）
 * @param it_cfg_b1_hex IT Config Block 1 十六进制字符串（64字符，可为NULL）
 * @param state_b0_hex  State Block 0 十六进制字符串（64字符，可为NULL）
 * @param state_b1_hex  State Block 1 十六进制字符串（64字符，可为NULL）
 * @return true 导入成功，false 失败
 * @note 字符串格式: "00112233..."（64个十六进制字符 = 32字节）
 ******************************************************************************/
bool bq27426_import_from_hex_strings(const char *it_cfg_b0_hex, const char *it_cfg_b1_hex,
                                      const char *state_b0_hex, const char *state_b1_hex);

/*******************************************************************************
 * @brief 读取单个 Block 的原始数据（用于调试）
 * @param subclass_id Subclass ID (如 0x52)
 * @param block_id    Block ID (如 0)
 * @param buffer      输出缓冲区（至少32字节）
 * @return true 读取成功
 ******************************************************************************/
bool bq27426_read_raw_block(uint8_t subclass_id, uint8_t block_id, uint8_t *buffer);

#ifdef __cplusplus
}
#endif

#endif /* BQ27426_DATAFLASH_DUMP_H */
