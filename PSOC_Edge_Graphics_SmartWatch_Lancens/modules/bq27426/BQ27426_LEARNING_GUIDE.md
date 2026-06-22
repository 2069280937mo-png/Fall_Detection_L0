# BQ27426 库仑计学习流程指南

本文档描述 BQ27426 电量计的学习（Learning）机制及 Golden Image 批量生产工艺。

---

## 一、什么是"学习"？

### 1.1 学习的目的

BQ27426 是一款基于阻抗跟踪（Impedance Track）算法的电量计芯片。为了让芯片准确计算电池剩余电量（SOC），它需要先"学习"电池的真实特性：

| 学习参数 | 说明 | 默认值 | 学习后 |
|---------|------|--------|--------|
| **Qmax** | 电池最大容量 | 16384（未校准） | 实际值（如 316mAh） |
| **Update Status** | 学习状态 | 非 0（学习中） | 0x0000（学习完成） |
| **Ra Table** | 电池阻抗表 | 默认值 | 实际阻抗曲线 |

### 1.2 为什么要学习？

- 每块电池的实际容量有 **±5%** 个体差异
- 温度、老化程度影响电量计算精度
- 未经学习的电量计可能显示 **100%→20% 突然掉电**

---

## 二、学习条件

### 2.1 触发学习的必要条件

芯片自动学习需要同时满足：

1. **温度范围**：15°C ~ 35°C（最佳）
2. **放电状态**：必须处于放电（未充电）
3. **SOC 范围**：5% ~ 95%（避免过充过放）
4. **SOC 变化**：单次循环变化 > 35%

### 2.2 完成学习所需周期

| 项目 | 要求 |
|------|------|
| **最少周期** | 3 次完整充放电 |
| **推荐周期** | 5 次完整充放电 |
| **每次循环** | 100% → 0% → 100% |
| **总耗时** | 约 1~2 周（正常使用） |

---

## 三、Golden Image 批量生产方案

### 3.1 方案概述

为了避免每台设备都经历 1~2 周的学习周期，采用 **Golden Image（金镜像）** 方案：

```
┌─────────────────┐     ┌─────────────────┐     ┌─────────────────┐
│  ① 参考设备学习  │ ──→ │  ② 导出数据     │ ──→ │  ③ 量产设备导入  │
│  (1台, 1~2周)   │     │  (Golden Image) │     │  (批量烧录)      │
└─────────────────┘     └─────────────────┘     └─────────────────┘
```

### 3.2 适用场景

| 场景 | 建议方案 |
|------|----------|
| **量产（同一批次新电池）** | ✅ 使用 Golden Image |
| **不同批次电池** | 每批次单独学习 |
| **售后更换电池** | 必须重新学习 |
| **高精度要求** | 每台单独学习 |

---

## 四、详细操作流程

### 4.1 阶段一：参考设备学习

**目标**：让 1 台参考设备完成学习，获取 Golden Image。

#### 步骤 1：初始化配置

```bash
AT+BAT_INIT_CONFIG
```

**预期输出**：
```
+BAT_INIT_CONFIG: SUCCESS
OK
```

#### 步骤 2：正常使用设备

- 充满电（100%）
- 正常使用至低电量（< 10%）
- 再次充满
- **重复 3~5 次**

#### 步骤 3：验证学习完成

```bash
AT+BAT_QMAX
```

**预期输出**（学习完成）：
```
+BAT_QMAX: 316,LEARNED,0x0000
OK
```

**说明**：
- `316`：学习后的 Qmax 值（mAh）
- `LEARNED`：学习完成状态
- `0x0000`：Update Status（0 表示学习完成）

#### 步骤 4：导出 Golden Image

```bash
AT+BAT_DF_EXPORT
```

**预期输出**（关键部分）：
```c
/* state_block0 (hex string for copy) */
const char* state_block0_str = "26040000314200000000000C0D0000...";

/* 完整 64 字符十六进制字符串示例：
 * 26040000314200000000000C0D0000000000000000000000000000000000000000
 */
```

**记录这 64 字符的十六进制字符串**，这是 Golden Image 的核心数据。

---

### 4.2 阶段二：量产设备导入

**目标**：将 Golden Image 烧录到新设备，跳过学习过程。

#### 步骤 1：初始化基础配置

```bash
AT+BAT_INIT_CONFIG
```

#### 步骤 2：导入 Golden Image

```bash
AT+BAT_DF_GOLDEN=26040000314200000000000C0D0000000000000000000000000000000000000000
```

**注意**：将 `=` 后面的内容替换为实际导出的 64 字符数据。

**预期输出**：
```
Importing Golden Image (State Block 0 only)...
[1/2] Entering CONFIG UPDATE mode...
      OK

[2/4] Writing State Subclass...
      Block 0: OK
[4/4] Exiting CONFIG UPDATE mode...
      OK

Verifying imported data:
  Voltage: 4200 mV
  SOC: 85%
  Qmax: 316 mAh
  Update Status: 0x0000 (LEARNED)
OK
```

#### 步骤 3：验证导入成功

```bash
AT+BAT_QMAX
```

**预期输出**：
```
+BAT_QMAX: 316,LEARNED,0x0000
OK
```

**关键指标**：
- ✅ Qmax > 300（不是 16384）
- ✅ 状态为 `LEARNED`
- ✅ Update Status = `0x0000`

---

## 五、AT 命令速查表

### 5.1 学习相关命令

| 命令 | 功能 | 使用场景 |
|------|------|----------|
| `AT+BAT_INIT_CONFIG` | 初始化电池配置 | 导入前必须执行 |
| `AT+BAT_QMAX` | 查看 Qmax 学习状态 | 验证学习/导入结果 |
| `AT+BAT_PROGRESS` | 查看学习进度 | 监控学习过程 |
| `AT+BAT_DIAGNOSIS` | 打印学习诊断报告 | 排查学习失败原因 |

### 5.2 Golden Image 命令

| 命令 | 功能 | 使用场景 |
|------|------|----------|
| `AT+BAT_DF_EXPORT` | 导出完整 Data Flash | 参考设备导出数据 |
| `AT+BAT_DF_GOLDEN=<hex>` | 快速导入 Golden Image | 量产设备导入（推荐） |
| `AT+BAT_DF_IMPORT=<hex>,<hex>...` | 完整导入多个 Block | 需要完整数据时使用 |
| `AT+BAT_DF_READ=<subclass>,<block>` | 读取单个 Block | 调试使用 |

---

## 六、数据结构说明

### 6.1 State Subclass (0x52) - Block 0 关键偏移

| 偏移 | 参数 | 典型值 | 说明 |
|------|------|--------|------|
| 0x04-0x05 | Chemistry ID | 0x3142 | 4.4V 充电电压 |
| 0x0A-0x0B | Terminate Voltage | 0x0C0D | 终止电压 3085mV |
| 0x46-0x47 | Design Capacity | 0x0132 | 设计容量 306mAh |

### 6.2 Golden Image 数据格式

```c
/* State Block 0 - 32 字节 */
static const uint8_t golden_state_block0[32] = {
    0x26, 0x04, 0x00, 0x00, 0x31, 0x42, 0x00, 0x00,  // 0x00-0x07
    0x00, 0x00, 0x0C, 0x0D, 0x00, 0x00, 0x00, 0x00,  // 0x08-0x0F
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  // 0x10-0x17
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00   // 0x18-0x1F
};

/* 十六进制字符串格式（64字符） */
const char* golden_hex_str = "26040000314200000000000C0D0000000000000000000000000000000000000000";
```

---

## 七、常见问题与故障排除

### 7.1 导入失败

| 现象 | 原因 | 解决 |
|------|------|------|
| `Invalid parameter` | 十六进制字符串长度不对 | 确保 64 字符，无空格 |
| `Failed to enter CONFIG UPDATE mode` | 设备未初始化 | 先执行 `AT+BAT_INIT_CONFIG` |
| `Checksum error` | 数据损坏 | 重新导出 Golden Image |

### 7.2 验证失败

| 现象 | 原因 | 解决 |
|------|------|------|
| Qmax = 16384 | 学习未完成/导入失败 | 重新导入或等待学习完成 |
| Update Status ≠ 0 | 只导入了部分数据 | 导入时包含 IT Config Block |
| SOC 显示异常 | Chemistry ID 不匹配 | 确认电池型号一致 |

### 7.3 学习不开始

| 现象 | 原因 | 解决 |
|------|------|------|
| 长时间 LEARNING 状态 | 温度不达标 | 在 15~35°C 环境使用 |
| 无放电检测 | 一直连接充电器 | 断开充电，使用电池供电 |
| SOC 变化 < 35% | 使用时长不够 | 每次使用消耗 > 35% 电量 |

---

## 八、批量生产脚本示例

```python
# 产线烧录脚本示例（Python）
import serial

def program_battery_gauge(port, golden_image_hex):
    """
    批量烧录 Golden Image
    
    Args:
        port: 串口号（如 'COM3'）
        golden_image_hex: 64 字符十六进制字符串
    """
    ser = serial.Serial(port, 115200, timeout=2)
    
    # 1. 初始化
    ser.write(b'AT+BAT_INIT_CONFIG\r\n')
    wait_for_ok(ser)
    
    # 2. 导入 Golden Image
    cmd = f'AT+BAT_DF_GOLDEN={golden_image_hex}\r\n'.encode()
    ser.write(cmd)
    wait_for_ok(ser)
    
    # 3. 验证
    ser.write(b'AT+BAT_QMAX\r\n')
    response = ser.read_until(b'OK').decode()
    
    if 'LEARNED' in response and '0x0000' in response:
        print(f"[{port}] ✓ 烧录成功")
        return True
    else:
        print(f"[{port}] ✗ 烧录失败: {response}")
        return False

# 使用示例
golden_data = "26040000314200000000000C0D0000000000000000000000000000000000000000"
program_battery_gauge('COM3', golden_data)
```

---

## 九、总结

### 9.1 关键流程图

```
参考设备                    量产设备
    │                          │
    ▼                          ▼
AT+BAT_INIT_CONFIG      AT+BAT_INIT_CONFIG
    │                          │
    ▼                          ▼
正常使用 1~2 周          AT+BAT_DF_GOLDEN=<hex>
(3-5次充放电)                │
    │                          ▼
    ▼                    AT+BAT_QMAX 验证
AT+BAT_QMAX 检查               │
(LEARNED?)                   ▼
    │                      完成
    ▼
AT+BAT_DF_EXPORT
    │
    ▼
复制 64 字符 hex
```

### 9.2 一句话总结

> **参考设备充放电 3-5 次完成学习 → 导出 64 字符 Golden Image → 量产设备导入 → 跳过学习直接可用**

---

*文档版本: v1.0*  
*创建日期: 2026-04-01*  
*适用硬件: BQ27426 库仑计 + M22223 电池*
