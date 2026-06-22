/*******************************************************************************
 * @file        bq27426_dataflash_dump.c
 * @brief       BQ27426 Data Flash 导出/导入工具
 * @author      AI Assistant
 * @version     1.0.0
 * @date        2026-04-01
 *
 * @details     用于导出和导入 BQ27426 的 Data Flash 数据，便于 Golden Image 管理
 *              - 支持读取所有 Data Flash Subclass
 *              - 以 C 数组格式输出，可直接复制到代码中
 *              - 支持从十六进制数据恢复
 ******************************************************************************/

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include "bq27426.h"
#include "cy_syslib.h"
#include "cy_scb_i2c.h"
#include "cycfg_pins.h"
#include "cycfg.h"

/*******************************************************************************
 * 内部定义
 ******************************************************************************/

/* Data Flash Subclass ID 定义 */
#define SUBCLASS_ID_IT_CFG              0x50    // IT Configuration
#define SUBCLASS_ID_IT_CFG_BLOCKS       2       // 通常有 2 个 block
#define SUBCLASS_ID_STATE               0x52    // State
#define SUBCLASS_ID_STATE_BLOCKS        2       // 通常有 2 个 block
#define SUBCLASS_ID_ID_CFG              0x58    // ID Configuration
#define SUBCLASS_ID_ID_CFG_BLOCKS       2

#define BLOCK_DATA_SIZE                 32      // 每个 block 32 字节

/* 外部变量声明 (来自 bq27426.c) */
extern cy_stc_scb_i2c_context_t i2c_context;
extern void bq27426_delay_ms(uint32_t ms);

/* I2C 地址 */
#define BQ27426_I2C_ADDRESS             0x55

/* 控制命令 */
#define BQ27426_CONTROL_SEALED          0x0020
#define BQ27426_CONTROL_SET_CFGUPDATE   0x0013
#define BQ27426_CONTROL_SOFT_RESET      0x0042
#define BQ27426_UNSEAL_KEY_1            0x8000
#define BQ27426_UNSEAL_KEY_2            0x8000
#define BQ27426_COMMAND_FLAGS           0x06
#define BQ27426_FLAG_CFGUPMODE          (1 << 4)

/*******************************************************************************
 * 内部 I2C 函数（重新实现，因为 bq27426.c 中的版本是 static）
 ******************************************************************************/

static uint32_t sensor_i2c_write(uint8_t reg, uint8_t *bufp, uint16_t size)
{
    cy_en_scb_i2c_status_t status = CY_SCB_I2C_SUCCESS;
    uint16_t timeoutMs = 1000;

    status = Cy_SCB_I2C_MasterSendStart(CYBSP_TP_I2C_CONTROL_HW,
        BQ27426_I2C_ADDRESS, CY_SCB_I2C_WRITE_XFER, timeoutMs,
        &i2c_context);

    if (CY_SCB_I2C_SUCCESS == status) {
        status = Cy_SCB_I2C_MasterWriteByte(CYBSP_TP_I2C_CONTROL_HW, reg,
                          timeoutMs, &i2c_context);

        while (size > 0 && CY_SCB_I2C_SUCCESS == status) {
            status = Cy_SCB_I2C_MasterWriteByte(CYBSP_TP_I2C_CONTROL_HW, *bufp,
                              timeoutMs, &i2c_context);
            bufp++;
            size--;
        }
    }

    Cy_SCB_I2C_MasterSendStop(CYBSP_TP_I2C_CONTROL_HW, timeoutMs, &i2c_context);
    return (uint32_t)status;
}

static uint32_t sensor_i2c_read(uint8_t reg, uint8_t *bufp, uint16_t size)
{
    cy_en_scb_i2c_status_t status = CY_SCB_I2C_SUCCESS;
    uint16_t timeoutMs = 1000;

    status = Cy_SCB_I2C_MasterSendStart(CYBSP_TP_I2C_CONTROL_HW,
        BQ27426_I2C_ADDRESS, CY_SCB_I2C_WRITE_XFER, timeoutMs,
        &i2c_context);

    if (CY_SCB_I2C_SUCCESS == status) {
        status = Cy_SCB_I2C_MasterWriteByte(CYBSP_TP_I2C_CONTROL_HW, reg,
                          timeoutMs, &i2c_context);
    }

    if (CY_SCB_I2C_SUCCESS == status) {
        status = Cy_SCB_I2C_MasterSendReStart(CYBSP_TP_I2C_CONTROL_HW,
            BQ27426_I2C_ADDRESS, CY_SCB_I2C_READ_XFER, timeoutMs,
            &i2c_context);
    }

    if (CY_SCB_I2C_SUCCESS == status) {
        while (size > 1 && CY_SCB_I2C_SUCCESS == status) {
            status = Cy_SCB_I2C_MasterReadByte(CYBSP_TP_I2C_CONTROL_HW,
                              CY_SCB_I2C_ACK, bufp, timeoutMs,
                              &i2c_context);
            bufp++;
            size--;
        }

        if (size == 1) {
            status = Cy_SCB_I2C_MasterReadByte(CYBSP_TP_I2C_CONTROL_HW,
                              CY_SCB_I2C_NAK, bufp, timeoutMs,
                              &i2c_context);
        }
    }

    Cy_SCB_I2C_MasterSendStop(CYBSP_TP_I2C_CONTROL_HW, timeoutMs, &i2c_context);
    return (uint32_t)status;
}

static int32_t write_i2c_data(uint8_t reg, uint8_t *data, uint16_t length)
{
    return (int32_t)sensor_i2c_write(reg, data, length);
}

static int32_t read_i2c_data(uint8_t reg, uint8_t *data, uint16_t length)
{
    return (int32_t)sensor_i2c_read(reg, data, length);
}

static int32_t execute_control_command(uint16_t subcommand)
{
    uint8_t buf[2];
    buf[0] = subcommand & 0xFF;
    buf[1] = (subcommand >> 8) & 0xFF;
    return (int32_t)sensor_i2c_write(0x00, buf, 2);
}

static bool unseal(void)
{
    if (execute_control_command(BQ27426_UNSEAL_KEY_1) != 0) return false;
    bq27426_delay_ms(1);
    if (execute_control_command(BQ27426_UNSEAL_KEY_2) != 0) return false;
    bq27426_delay_ms(1);
    return true;
}

static bool seal(void)
{
    return execute_control_command(BQ27426_CONTROL_SEALED) == 0;
}

static bool enter_config_update_mode(void)
{
    if (!unseal()) return false;
    if (execute_control_command(BQ27426_CONTROL_SET_CFGUPDATE) != 0) return false;
    
    // 等待 CFGUPMODE 位置 1
    uint16_t flags = 0;
    uint8_t buf[2];
    for (int i = 0; i < 100; i++) {
        bq27426_delay_ms(50);
        if (sensor_i2c_read(BQ27426_COMMAND_FLAGS, buf, 2) == 0) {
            flags = (uint16_t)buf[1] << 8 | buf[0];
            if (flags & BQ27426_FLAG_CFGUPMODE) {
                return true;
            }
        }
    }
    return false;
}

static bool exit_config_update_mode(void)
{
    if (execute_control_command(BQ27426_CONTROL_SOFT_RESET) != 0) return false;
    
    // 等待 CFGUPMODE 位清 0
    uint16_t flags = 0;
    uint8_t buf[2];
    for (int i = 0; i < 100; i++) {
        bq27426_delay_ms(50);
        if (sensor_i2c_read(BQ27426_COMMAND_FLAGS, buf, 2) == 0) {
            flags = (uint16_t)buf[1] << 8 | buf[0];
            if (!(flags & BQ27426_FLAG_CFGUPMODE)) {
                bq27426_delay_ms(500);
                return true;
            }
        }
    }
    return false;
}

/*******************************************************************************
 * @brief 选择 Data Flash Subclass 和 Block
 ******************************************************************************/
static bool select_subclass_block(uint8_t subclass_id, uint8_t block_id)
{
    uint8_t control = 0x00;
    
    // 写入 BlockDataControl (0x61) = 0x00 启用 block data
    if (write_i2c_data(0x61, &control, 1) != 0) {
        printf("[DF] Error: Failed to write BlockDataControl\r\n");
        return false;
    }
    
    // 写入 DataClass (0x3E) = subclass_id
    if (write_i2c_data(0x3E, &subclass_id, 1) != 0) {
        printf("[DF] Error: Failed to write DataClass\r\n");
        return false;
    }
    
    // 写入 DataBlock (0x3F) = block_id
    if (write_i2c_data(0x3F, &block_id, 1) != 0) {
        printf("[DF] Error: Failed to write DataBlock\r\n");
        return false;
    }
    
    bq27426_delay_ms(1); // 等待数据加载
    return true;
}

/*******************************************************************************
 * @brief 读取指定 Block 的 32 字节数据
 ******************************************************************************/
static bool read_block_data(uint8_t *buffer)
{
    // BlockData 从 0x40 开始，共 32 字节
    if (read_i2c_data(0x40, buffer, BLOCK_DATA_SIZE) != 0) {
        return false;
    }
    return true;
}

/*******************************************************************************
 * @brief 写入指定 Block 的 32 字节数据
 ******************************************************************************/
static bool write_block_data(const uint8_t *buffer)
{
    // BlockData 从 0x40 开始，共 32 字节
    if (write_i2c_data(0x40, (uint8_t*)buffer, BLOCK_DATA_SIZE) != 0) {
        return false;
    }
    bq27426_delay_ms(1);
    return true;
}

/*******************************************************************************
 * @brief 计算并写入校验和
 ******************************************************************************/
static bool update_checksum(void)
{
    uint8_t block_data[BLOCK_DATA_SIZE];
    uint8_t checksum;
    
    // 读取当前 block data
    if (!read_block_data(block_data)) {
        return false;
    }
    
    // 计算校验和: 0xFF - (sum of all bytes in block) & 0xFF
    uint8_t sum = 0;
    for (int i = 0; i < BLOCK_DATA_SIZE; i++) {
        sum += block_data[i];
    }
    checksum = 0xFF - sum;
    
    // 写入校验和到 0x60
    if (write_i2c_data(0x60, &checksum, 1) != 0) {
        return false;
    }
    
    bq27426_delay_ms(1);
    return true;
}

/*******************************************************************************
 * @brief 打印十六进制数据为 C 数组格式
 ******************************************************************************/
static void print_hex_array(const char *name, const uint8_t *data, uint16_t len)
{
    printf("/* %s */\r\n", name);
    printf("static const uint8_t %s[%d] = {\r\n    ", name, len);
    
    for (uint16_t i = 0; i < len; i++) {
        printf("0x%02X", data[i]);
        if (i < len - 1) {
            printf(", ");
        }
        if ((i + 1) % 8 == 0 && i < len - 1) {
            printf("\r\n    ");
        }
    }
    printf("\r\n};\r\n\r\n");
}

/*******************************************************************************
 * @brief 打印紧凑的十六进制字符串格式
 ******************************************************************************/
static void print_hex_string(const char *name, const uint8_t *data, uint16_t len)
{
    printf("/* %s (hex string for copy) */\r\n", name);
    printf("const char* %s_str = \"", name);
    for (uint16_t i = 0; i < len; i++) {
        printf("%02X", data[i]);
    }
    printf("\";\r\n\r\n");
}

/*******************************************************************************
 * @brief 导出完整的 Data Flash
 ******************************************************************************/
void bq27426_export_dataflash(void)
{
    uint8_t block_buffer[BLOCK_DATA_SIZE];
    
    printf("\r\n");
    printf("=================================================\r\n");
    printf("    BQ27426 Data Flash Export (Golden Image)\r\n");
    printf("=================================================\r\n\n");
    
    // 进入配置模式
    printf("[1/4] Entering CONFIG UPDATE mode...\r\n");
    if (!enter_config_update_mode()) {
        printf("ERROR: Failed to enter CONFIG UPDATE mode\r\n");
        return;
    }
    printf("      OK\r\n\n");
    
    // 1. 读取 IT Config Subclass (0x50)
    printf("[2/4] Reading IT Config Subclass (0x50)...\r\n");
    for (uint8_t block = 0; block < SUBCLASS_ID_IT_CFG_BLOCKS; block++) {
        if (!select_subclass_block(SUBCLASS_ID_IT_CFG, block)) {
            printf("      ERROR: Failed to select block %d\r\n", block);
            continue;
        }
        if (!read_block_data(block_buffer)) {
            printf("      ERROR: Failed to read block %d\r\n", block);
            continue;
        }
        
        char name[32];
        snprintf(name, sizeof(name), "it_cfg_block%d", block);
        print_hex_array(name, block_buffer, BLOCK_DATA_SIZE);
        print_hex_string(name, block_buffer, BLOCK_DATA_SIZE);
    }
    
    // 2. 读取 State Subclass (0x52)
    printf("[3/4] Reading State Subclass (0x52)...\r\n");
    for (uint8_t block = 0; block < SUBCLASS_ID_STATE_BLOCKS; block++) {
        if (!select_subclass_block(SUBCLASS_ID_STATE, block)) {
            printf("      ERROR: Failed to select block %d\r\n", block);
            continue;
        }
        if (!read_block_data(block_buffer)) {
            printf("      ERROR: Failed to read block %d\r\n", block);
            continue;
        }
        
        char name[32];
        snprintf(name, sizeof(name), "state_block%d", block);
        print_hex_array(name, block_buffer, BLOCK_DATA_SIZE);
        print_hex_string(name, block_buffer, BLOCK_DATA_SIZE);
    }
    
    // 3. 读取 ID Config Subclass (0x58)
    printf("[4/4] Reading ID Config Subclass (0x58)...\r\n");
    for (uint8_t block = 0; block < SUBCLASS_ID_ID_CFG_BLOCKS; block++) {
        if (!select_subclass_block(SUBCLASS_ID_ID_CFG, block)) {
            printf("      ERROR: Failed to select block %d\r\n", block);
            continue;
        }
        if (!read_block_data(block_buffer)) {
            printf("      ERROR: Failed to read block %d\r\n", block);
            continue;
        }
        
        char name[32];
        snprintf(name, sizeof(name), "id_cfg_block%d", block);
        print_hex_array(name, block_buffer, BLOCK_DATA_SIZE);
        print_hex_string(name, block_buffer, BLOCK_DATA_SIZE);
    }
    
    // 退出配置模式
    printf("[Done] Exiting CONFIG UPDATE mode...\r\n");
    if (!exit_config_update_mode()) {
        printf("       WARNING: Failed to exit CONFIG UPDATE mode\r\n");
    }
    seal();
    printf("       OK\r\n");
    
    printf("\n=================================================\r\n");
    printf("    Data Flash Export Complete\r\n");
    printf("=================================================\r\n\n");
}

/*******************************************************************************
 * @brief 从十六进制字符串解析数据
 ******************************************************************************/
static bool parse_hex_string(const char *hex_str, uint8_t *output, uint16_t expected_len)
{
    uint16_t str_len = strlen(hex_str);
    if (str_len != expected_len * 2) {
        printf("[DF] Error: Hex string length mismatch (expected %d, got %d)\r\n", 
               expected_len * 2, str_len);
        return false;
    }
    
    for (uint16_t i = 0; i < expected_len; i++) {
        unsigned int byte;
        if (sscanf(&hex_str[i * 2], "%2x", &byte) != 1) {
            printf("[DF] Error: Invalid hex at position %d\r\n", i * 2);
            return false;
        }
        output[i] = (uint8_t)byte;
    }
    return true;
}

/*******************************************************************************
 * @brief 导入 Data Flash（从硬编码数据恢复）
 ******************************************************************************/
bool bq27426_import_dataflash(const uint8_t *it_cfg_block0, const uint8_t *it_cfg_block1,
                               const uint8_t *state_block0, const uint8_t *state_block1)
{
    printf("\r\n");
    printf("=================================================\r\n");
    printf("    BQ27426 Data Flash Import (Golden Image)\r\n");
    printf("=================================================\r\n\n");
    
    // 进入配置模式
    printf("[1/2] Entering CONFIG UPDATE mode...\r\n");
    if (!enter_config_update_mode()) {
        printf("ERROR: Failed to enter CONFIG UPDATE mode\r\n");
        return false;
    }
    printf("      OK\r\n\n");
    
    // 写入 IT Config Subclass
    printf("[2/4] Writing IT Config Subclass...\r\n");
    
    // Block 0
    if (it_cfg_block0) {
        if (!select_subclass_block(SUBCLASS_ID_IT_CFG, 0)) {
            printf("      ERROR: Failed to select IT CFG block 0\r\n");
            return false;
        }
        if (!write_block_data(it_cfg_block0)) {
            printf("      ERROR: Failed to write IT CFG block 0\r\n");
            return false;
        }
        if (!update_checksum()) {
            printf("      ERROR: Failed to update checksum for IT CFG block 0\r\n");
            return false;
        }
        printf("      Block 0: OK\r\n");
    }
    
    // Block 1
    if (it_cfg_block1) {
        if (!select_subclass_block(SUBCLASS_ID_IT_CFG, 1)) {
            printf("      ERROR: Failed to select IT CFG block 1\r\n");
            return false;
        }
        if (!write_block_data(it_cfg_block1)) {
            printf("      ERROR: Failed to write IT CFG block 1\r\n");
            return false;
        }
        if (!update_checksum()) {
            printf("      ERROR: Failed to update checksum for IT CFG block 1\r\n");
            return false;
        }
        printf("      Block 1: OK\r\n");
    }
    
    // 写入 State Subclass
    printf("[3/4] Writing State Subclass...\r\n");
    
    // Block 0
    if (state_block0) {
        if (!select_subclass_block(SUBCLASS_ID_STATE, 0)) {
            printf("      ERROR: Failed to select State block 0\r\n");
            return false;
        }
        if (!write_block_data(state_block0)) {
            printf("      ERROR: Failed to write State block 0\r\n");
            return false;
        }
        if (!update_checksum()) {
            printf("      ERROR: Failed to update checksum for State block 0\r\n");
            return false;
        }
        printf("      Block 0: OK\r\n");
    }
    
    // Block 1
    if (state_block1) {
        if (!select_subclass_block(SUBCLASS_ID_STATE, 1)) {
            printf("      ERROR: Failed to select State block 1\r\n");
            return false;
        }
        if (!write_block_data(state_block1)) {
            printf("      ERROR: Failed to write State block 1\r\n");
            return false;
        }
        if (!update_checksum()) {
            printf("      ERROR: Failed to update checksum for State block 1\r\n");
            return false;
        }
        printf("      Block 1: OK\r\n");
    }
    
    // 退出配置模式
    printf("[4/4] Exiting CONFIG UPDATE mode...\r\n");
    if (!exit_config_update_mode()) {
        printf("      WARNING: Failed to exit CONFIG UPDATE mode\r\n");
    }
    seal();
    printf("      OK\r\n");
    
    printf("\n=================================================\r\n");
    printf("    Data Flash Import Complete\r\n");
    printf("=================================================\r\n\n");
    
    return true;
}

/*******************************************************************************
 * @brief 读取单个 Block 的原始数据（用于调试）
 ******************************************************************************/
bool bq27426_read_raw_block(uint8_t subclass_id, uint8_t block_id, uint8_t *buffer)
{
    bool result = false;
    
    if (!enter_config_update_mode()) {
        printf("[DF] Error: Failed to enter CONFIG UPDATE mode\r\n");
        return false;
    }
    
    if (select_subclass_block(subclass_id, block_id)) {
        if (read_block_data(buffer)) {
            result = true;
        }
    }
    
    exit_config_update_mode();
    seal();
    
    return result;
}

/*******************************************************************************
 * @brief 简化的导入接口 - 从字符串导入
 ******************************************************************************/
bool bq27426_import_from_hex_strings(const char *it_cfg_b0_hex, const char *it_cfg_b1_hex,
                                      const char *state_b0_hex, const char *state_b1_hex)
{
    uint8_t it_cfg_b0[BLOCK_DATA_SIZE] = {0};
    uint8_t it_cfg_b1[BLOCK_DATA_SIZE] = {0};
    uint8_t state_b0[BLOCK_DATA_SIZE] = {0};
    uint8_t state_b1[BLOCK_DATA_SIZE] = {0};
    
    uint8_t *p_it_cfg_b0 = NULL;
    uint8_t *p_it_cfg_b1 = NULL;
    uint8_t *p_state_b0 = NULL;
    uint8_t *p_state_b1 = NULL;
    
    if (it_cfg_b0_hex && strlen(it_cfg_b0_hex) == BLOCK_DATA_SIZE * 2) {
        if (!parse_hex_string(it_cfg_b0_hex, it_cfg_b0, BLOCK_DATA_SIZE)) {
            return false;
        }
        p_it_cfg_b0 = it_cfg_b0;
    }
    
    if (it_cfg_b1_hex && strlen(it_cfg_b1_hex) == BLOCK_DATA_SIZE * 2) {
        if (!parse_hex_string(it_cfg_b1_hex, it_cfg_b1, BLOCK_DATA_SIZE)) {
            return false;
        }
        p_it_cfg_b1 = it_cfg_b1;
    }
    
    if (state_b0_hex && strlen(state_b0_hex) == BLOCK_DATA_SIZE * 2) {
        if (!parse_hex_string(state_b0_hex, state_b0, BLOCK_DATA_SIZE)) {
            return false;
        }
        p_state_b0 = state_b0;
    }
    
    if (state_b1_hex && strlen(state_b1_hex) == BLOCK_DATA_SIZE * 2) {
        if (!parse_hex_string(state_b1_hex, state_b1, BLOCK_DATA_SIZE)) {
            return false;
        }
        p_state_b1 = state_b1;
    }
    
    return bq27426_import_dataflash(p_it_cfg_b0, p_it_cfg_b1, p_state_b0, p_state_b1);
}

/*******************************************************************************
 * @brief 仅导出关键参数（简化版 Golden Image）
 ******************************************************************************/
void bq27426_export_key_params(void)
{
    uint8_t state_block0[BLOCK_DATA_SIZE];
    
    printf("\r\n");
    printf("========== BQ27426 Key Parameters ==========\r\n");
    
    // 进入配置模式
    if (!enter_config_update_mode()) {
        printf("ERROR: Failed to enter CONFIG UPDATE mode\r\n");
        return;
    }
    
    // 读取 State Subclass Block 0
    if (select_subclass_block(SUBCLASS_ID_STATE, 0) && read_block_data(state_block0)) {
        // 解析关键参数
        uint16_t design_cap = (state_block0[0x46] << 8) | state_block0[0x47];
        uint16_t term_voltage = (state_block0[0x0A] << 8) | state_block0[0x0B];
        uint16_t chem_id = (state_block0[0x04] << 8) | state_block0[0x05];
        
        printf("/* Golden Image - Key Parameters */\r\n");
        printf("#define GOLDEN_DESIGN_CAPACITY      %d\r\n", design_cap);
        printf("#define GOLDEN_TERMINATE_VOLTAGE    %d\r\n", term_voltage);
        printf("#define GOLDEN_CHEM_ID              0x%04X\r\n", chem_id);
        printf("\r\n");
        printf("/* State Block 0 Raw Data */\r\n");
        print_hex_array("golden_state_block0", state_block0, BLOCK_DATA_SIZE);
    }
    
    exit_config_update_mode();
    seal();
    printf("============================================\r\n\n");
}
