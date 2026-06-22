# BQ27426 Data Flash 导出/导入使用指南

## 功能概述

本功能用于导出和导入 BQ27426 电量计的 Data Flash 数据，实现 **Golden Image（金镜像）** 功能：
- **导出**：将学习完成的设备 Data Flash 读取并打印为 C 数组格式
- **导入**：将导出的数据写入新设备，跳过学习过程

## 文件说明

| 文件 | 说明 |
|------|------|
| `bq27426_dataflash_dump.c/h` | Data Flash 导出/导入核心功能 |
| `bq27426_df_at_cmds.c` | AT 命令接口实现 |

## AT 命令列表

### 1. AT+BAT_DF_EXPORT - 导出 Data Flash

**功能**：读取并打印完整的 Data Flash 数据

**用法**：
```bash
# 导出完整 Data Flash（所有 Subclass）
AT+BAT_DF_EXPORT

# 仅导出关键参数
AT+BAT_DF_EXPORT?

# 查看帮助
AT+BAT_DF_EXPORT=?
```

**示例输出**：
```c
=================================================
    BQ27426 Data Flash Export (Golden Image)
=================================================

[1/4] Entering CONFIG UPDATE mode...
      OK

[2/4] Reading IT Config Subclass (0x50)...
/* it_cfg_block0 */
static const uint8_t it_cfg_block0[32] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

/* it_cfg_block0 (hex string for copy) */
const char* it_cfg_block0_str = "0000000000000000000000000000000000000000000000000000000000000000";

[3/4] Reading State Subclass (0x52)...
/* state_block0 */
static const uint8_t state_block0[32] = {
    0x26, 0x04, 0x00, 0x00, 0x31, 0x42, 0x00, 0x00,
    0x00, 0x00, 0x0C, 0x0D, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};
...
```

### 2. AT+BAT_DF_IMPORT - 导入 Data Flash

**功能**：将导出的十六进制数据写回 BQ27426

**用法**：
```bash
# 完整格式（所有 blocks）
AT+BAT_DF_IMPORT=<state_b0_hex>,<state_b1_hex>,<it_cfg_b0_hex>,<it_cfg_b1_hex>

# 简化格式（仅 State Block 0）
AT+BAT_DF_IMPORT=<state_b0_hex>

# 查看帮助
AT+BAT_DF_IMPORT=?
```

**参数说明**：
- `state_b0_hex`：State Subclass Block 0 的 64 字符十六进制字符串（必需）
- `state_b1_hex`：State Subclass Block 1 的 64 字符十六进制字符串（可选）
- `it_cfg_b0_hex`：IT Config Subclass Block 0 的 64 字符十六进制字符串（可选）
- `it_cfg_b1_hex`：IT Config Subclass Block 1 的 64 字符十六进制字符串（可选）

**示例**：
```bash
AT+BAT_DF_IMPORT=AABBCC...DDEEFF001122...334455
OK
```

### 3. AT+BAT_DF_GOLDEN - 快速导入 Golden Image

**功能**：简化版导入，仅导入 State Block 0（包含关键参数）

**用法**：
```bash
# 导入 State Block 0 的 64 字符十六进制数据
AT+BAT_DF_GOLDEN=00112233445566778899AABBCCDDEEFF00112233445566778899AABBCCDDEEFF

# 查看帮助
AT+BAT_DF_GOLDEN=?
```

**示例**：
```bash
AT+BAT_DF_GOLDEN=26040000314200000000000C0D0000000000000000000000000000000000000000
Importing Golden Image (State Block 0 only)...
Importing Data Flash...
  State Block 0: provided
  State Block 1: skip
  IT CFG Block 0: skip
  IT CFG Block 1: skip
[1/2] Entering CONFIG UPDATE mode...
      OK

[2/4] Writing State Subclass...
      Block 0: OK
[4/4] Exiting CONFIG UPDATE mode...
      OK

=================================================
    Data Flash Import Complete
=================================================

Verifying imported data:
  Voltage: 4200 mV
  SOC: 85%
  Qmax: 316 mAh
  Update Status: 0x0000 (LEARNED)
OK
```

### 4. AT+BAT_DF_READ - 读取单个 Block

**功能**：读取指定 Subclass 和 Block 的原始数据（调试用途）

**用法**：
```bash
# 格式: AT+BAT_DF_READ=<subclass>,<block>
AT+BAT_DF_READ=82,0        # 读取 State (0x52) Block 0
AT+BAT_DF_READ=0x52,0      # 同上，使用十六进制
AT+BAT_DF_READ=80,0        # 读取 IT Config (0x50) Block 0

# 查看帮助
AT+BAT_DF_READ=?
```

## 典型工作流程

### 场景 1：量产前准备 Golden Image

1. **准备参考设备**
   - 取一台代表性设备
   - 完成 3-5 次完整充放电循环
   - 等待 Qmax 学习完成

2. **验证学习完成**
   ```bash
   AT+BAT_QMAX
   +BAT_QMAX: 316,LEARNED,0x0000
   OK
   ```

3. **导出 Data Flash**
   ```bash
   AT+BAT_DF_EXPORT
   ```
   复制输出的十六进制字符串

4. **保存 Golden Image**
   将导出的数据保存到文件或代码中：
   ```c
   // golden_image.h
   #define GOLDEN_STATE_BLOCK0 "2604000031420000..."
   ```

### 场景 2：量产烧录

1. **初始化基础配置**
   ```bash
   AT+BAT_INIT_CONFIG
   ```

2. **导入 Golden Image**
   ```bash
   AT+BAT_DF_GOLDEN=<复制导出的64字符十六进制数据>
   ```

3. **验证导入结果**
   ```bash
   AT+BAT_QMAX
   +BAT_QMAX: 316,LEARNED,0x0000
   OK
   ```

## 数据结构说明

### State Subclass (0x52) - Block 0 关键偏移

| 偏移 | 参数 | 说明 |
|------|------|------|
| 0x00-0x01 | 保留 | - |
| 0x04-0x05 | Chemistry ID | 0x3142 = 4.4V |
| 0x0A-0x0B | Terminate Voltage | 默认 0x0C0D = 3085mV |
| 0x46-0x47 | Design Capacity | 默认 0x0132 = 306mAh |

### IT Config Subclass (0x50) - Block 0 关键偏移

| 偏移 | 参数 | 说明 |
|------|------|------|
| 0x00-0x01 | Qmax | 学习后的最大容量 |
| 0x02-0x03 | Update Status | 0x0000 = 学习完成 |

## 注意事项

1. **电池差异**：Golden Image 适用于同一批次、同一型号电池。不同批次可能需要重新学习。

2. **化学ID必须匹配**：确保导入设备的 ChemID 与导出设备一致（0x3142 = 4.4V）。

3. **导入前必须初始化**：导入前应先运行 `AT+BAT_INIT_CONFIG` 确保基础配置正确。

4. **校验和自动计算**：导入时会自动重新计算并写入校验和。

5. **密封状态**：导入完成后设备会自动密封（SEALED）。

## 故障排除

| 问题 | 可能原因 | 解决方法 |
|------|----------|----------|
| 导出失败 | 设备未初始化 | 先运行 `AT+BAT_INIT_CONFIG` |
| 导入失败 | 十六进制字符串格式错误 | 确保 64 字符，无空格 |
| Update Status 不为 0 | 数据不完整 | 导入所有 4 个 blocks |
| Qmax 未更新 | 未包含 IT Config | 同时导入 IT Config Block 0 |
