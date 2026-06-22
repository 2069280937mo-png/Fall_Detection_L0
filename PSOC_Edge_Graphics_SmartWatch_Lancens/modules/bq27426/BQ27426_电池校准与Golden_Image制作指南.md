# BQ27426 电池校准与 Golden Image 制作指南

> **适用范围**：本指南适用于 PSOC Edge E84 智能手表项目，电池型号为 **M442430 / LF432427**（362mAh，钴酸锂，4.4V 满充电压）。
> 
> **核心目标**：通过 TI GPCCEDV 工具获取 CEDV 系数，制作可用于量产的 Golden Image，并借助项目中已实现的 Data Flash 导出/导入功能完成批量烧录。

---

## 一、前置条件

### 1.1 硬件清单

| 物品 | 型号/规格 | 用途 | 备注 |
|:---|:---|:---|:---|
| 电池实物 | M442430 / LF432427 | 放电实验对象 | 必须与量产电池同型号同批次 |
| 恒流负载/电子负载 | 支持 50mA ~ 500mA 恒流 | 控制放电电流 | 也可用精密电阻负载 |
| 温控箱 | 支持 5°C / 30°C / 50°C | 提供稳定环境温度 | 温度切换后需静置 2h |
| I2C-USB 接口板 | **EV2300** 或 **EV2400** | 连接 PC 与 BQ27426 | 需安装驱动 |
| 测试夹具 | 电池板或手表主板 | 夹持 BQ27426 的 SDA/SCL/GND | 确保电池供电正常 |

### 1.2 软件清单

| 软件 | 下载地址 | 用途 |
|:---|:---|:---|
| **bqStudio** (Battery Management Studio) | https://www.ti.com/tool/BQSTUDIO | 读取寄存器、记录放电日志、写入 Data Flash |
| **GPC Packager** | 随 GPCCEDV 页面提供 | 打包 csv 和 config.txt 为 zip |
| 浏览器 | - | 登录 https://www.ti.com.cn/tool/cn/GPCCEDV 上传数据 |

### 1.3 项目代码支持

本项目已内置以下 AT 命令，用于 Data Flash 的导出和导入：

| AT 命令 | 功能 |
|:---|:---|
| `AT+BAT_INIT_CONFIG` | 初始化电池配置（Design Capacity / Terminate Voltage / ChemID） |
| `AT+BAT_DF_EXPORT` | 导出完整 Data Flash（Golden Image 源数据） |
| `AT+BAT_DF_GOLDEN` | 快速导入硬编码的 Golden Image |
| `AT+BAT_DF_IMPORT` | 完整导入 Data Flash |

**注意**：执行 Data Flash 操作前，建议暂停后台 `bq27426_task` 以避免 I2C 竞争。

---

## 二、确认电池核心参数

根据规格书 **432427-250811**，校准前请核对以下参数：

| 参数 | 规格书值 | 代码配置（bq27426.h） | 状态 |
|:---|:---|:---|:---|
| 电池型号 | M442430 / LF432427 | `M442430` | ✅ 已修正 |
| 典型容量 | **362 mAh**（0.2C） | `362` | ✅ 已修正 |
| 最小容量 | **355 mAh**（0.2C） | `355` | ✅ 已修正 |
| 标称电压 | **3.85 V** | `3850 mV` | ✅ 已修正 |
| 限制充电电压 | **4.4 V** | `4400 mV` | ✅ 已修正 |
| 放电终止电压 | **3.0 V** | `3000 mV` | ✅ 已修正 |
| 化学体系 | 钴酸锂 (LiCoO2) | Chem C (`0x3142`) | ✅ 一致 |
| 最大内阻 | ≤280 mΩ | `280 mΩ` | ✅ 一致 |
| 标准充电 | 0.2C / 4.4V | - | 实验参考 |
| 标准放电 | 0.2C / 3.0V | - | 实验参考 |
| 最大放电电流 | 1C（0~60°C） | 约 362 mA | High rate 上限参考 |

**如果代码中的参数与上表不一致，务必先修改 `bq27426.h` 并重新编译烧录。**

---

## 三、放电实验步骤（获取 6 组 CSV）

BQ27426 使用 CEDV 算法，需要上传 **6 组连续放电数据** 到 TI GPCCEDV 工具进行离线拟合。

### 3.1 实验矩阵

| 温度环境 | 低倍率放电 | 高倍率放电 |
|:---|:---|:---|
| **低温：5°C** | `lowtemp_lowrate.csv` | `lowtemp_highrate.csv` |
| **室温：30°C** | `roomtemp_lowrate.csv` | `roomtemp_highrate.csv` |
| **高温：50°C** | `hightemp_lowrate.csv` | `hightemp_highrate.csv` |

**倍率选择建议**（基于 362mAh）：
- **Low rate**：手表平均工作电流，建议 **~72 mA**（0.2C）
- **High rate**：最大持续平均电流，建议 **~180~200 mA**（0.5C 左右），**不要选峰值电流**

### 3.2 单次实验标准流程

1. **恒温静置**：电池在目标温度下静置 **≥2 小时**，确保热平衡。
2. **标准充电**：以 0.2C（72mA）恒流充电至 4.4V，转恒压至电流 ≤0.02C。
3. **连接记录设备**：
   - 方式 A：用 **bqStudio + EV2300** 直接读取 BQ27426 的 Voltage / Current / Temperature 寄存器并记录。
   - 方式 B：用高精度万用表/数据采集器独立记录。
4. **恒流放电**：以选定电流持续放电，直到电压达到 **3.0V**。
5. **数据要求**：全程记录四列数据（按此顺序）：
   - `Elapsed Time`（秒）
   - `Voltage`（毫伏 mV）
   - `Temperature`（摄氏度 °C，可保留 1 位小数）
   - `Current`（毫安 mA，**放电必须为负值**）

### 3.3 CSV 格式规范

```csv
0,4400,30.0,-72
10,4395,30.1,-72
20,4390,30.1,-72
...
```

- **不要表头**、不要单位、不要注释
- 纯数字，逗号分隔
- 每文件大小 **< 2MB**
- 放电开始前和结束后可以有 `Current=0` 的静置段

---

## 四、编写 config.txt

在与 6 个 csv 同目录下创建 `config.txt`，内容如下（已根据 M442430 参数填写）：

```ini
NumCellSeries=1
CellTermV=3000
ChemType=1
VoltageColumn=1
CurrentColumn=3
TemperatureColumn=2
ElapsedTimeColumn=0
FitMaxSOC%=12
FitMinSOC%=6
LearnSOC%=7
```

**参数说明**：
- `NumCellSeries=1`：单节电池
- `CellTermV=3000`：终止电压 3.0V
- `ChemType=1`：钴酸锂（LiCoO2），NMC 三元锂请改为 `6`
- `VoltageColumn=1`：电压在第 2 列（从 0 开始）
- `CurrentColumn=3`：电流在第 4 列
- `TemperatureColumn=2`：温度在第 3 列
- `ElapsedTimeColumn=0`：时间在第 1 列
- `FitMaxSOC%=12` / `FitMinSOC%=6` / `LearnSOC%=7`：TI 推荐默认值

---

## 五、上传 GPCCEDV 获取 CEDV 系数

1. 访问 https://www.ti.com.cn/tool/cn/GPCCEDV
2. 登录 TI 账号（培训文档中提供的是公司邮箱）
3. 将以下 7 个文件打包为 **zip**（文件名任意）：
   ```
   config.txt
   lowtemp_lowrate.csv
   lowtemp_highrate.csv
   roomtemp_lowrate.csv
   roomtemp_highrate.csv
   hightemp_lowrate.csv
   hightemp_highrate.csv
   ```
4. 上传 zip，等待 TI 工程师邮件回复（通常 2~5 个工作日）

**邮件报告将包含以下 CEDV 系数**：
- `EMF`
- `EDVC0`, `EDVC1`
- `EDVR1`, `EDVR0`
- `EDVT0`, `EDVTC`
- `VOC75`, `VOC50`, `VOC25`

---

## 六、用 bqStudio 将系数写入样板电池板

### 6.1 连接硬件
1. EV2300/EV2400 USB 连接电脑
2. I2C 夹子夹到电池板 BQ27426 的 **SDA / SCL / GND**
3. 确保电池有电（BQ27426 必须电池供电才能通信）

### 6.2 写入参数
1. 打开 **bqStudio**，选择 **BQ27426**
2. 进入 **Data Memory**（或 Registers → Flash）页面
3. 找到 `State` 或 `IT Config` subclass 中的 CEDV 参数字段
4. 将邮件中的系数填入对应位置
5. 同时确认以下基础参数是否正确：
   - **Design Capacity**：`362`
   - **Terminate Voltage**：`3000`
   - **Chemistry ID**：`0x3142`（对应 4.4V，Chem C）
6. 点击 **Program / Write to Data Flash**
7. 发送 **SEALED** 命令（可选，产线建议密封）

### 6.3 验证写入
- 用 bqStudio 读取 Control Status，确认 `SS` 位（Sealed Status）和 `CFGUPMODE` 状态
- 做一次完整的充放电循环，观察 SOC 曲线是否平滑、是否准确到达 0% 和 100%

---

## 七、制作 Golden Image（项目量产关键步骤）

### 7.1 从样板板导出 Data Flash

选择以下任一方式：

**方式 A：使用项目 AT 命令（推荐，无需 bqStudio）**

连接串口，发送：
```
AT+BAT_DF_EXPORT
```

串口将输出完整的 Data Flash 数据（以 C 数组和 hex string 两种格式）。

**方式 B：使用 bqStudio 导出**

在 bqStudio 中使用 **Export Data Flash** 功能，保存为文本或 hex。

### 7.2 将导出数据硬编码到固件

把 `AT+BAT_DF_EXPORT` 输出的 hex string 复制到 `bq27426_dataflash_dump.c` 中的 `bq27426_import_dataflash()` 调用处，或做成独立的 `golden_image.h`。

示例（简化）：
```c
// golden_image.h
#define GOLDEN_IT_CFG_B0  "00 01 02 ..."  // 32字节 hex string
#define GOLDEN_IT_CFG_B1  "00 01 02 ..."
#define GOLDEN_STATE_B0   "00 01 02 ..."
#define GOLDEN_STATE_B1   "00 01 02 ..."
```

然后在初始化时调用：
```c
bq27426_import_from_hex_strings(
    GOLDEN_IT_CFG_B0,
    GOLDEN_IT_CFG_B1,
    GOLDEN_STATE_B0,
    GOLDEN_STATE_B1
);
```

### 7.3 量产导入流程

每块新手表出厂时执行以下步骤之一：

**方案 A：AT 命令导入（产线工装推荐）**
```
AT+BAT_DF_GOLDEN
```
一键恢复预置的 Golden Image。

**方案 B：代码自动导入（开机自检）**
在 `main.c` 的初始化流程中，检测 BQ27426 是否为出厂默认状态（如 `ITPOR=1`），如果是，则自动调用 `bq27426_import_dataflash()` 写入 Golden Image。

---

## 八、完整流程图

```
放电实验（3温度 × 2倍率 = 6组）
    ↓
整理为 6 CSV + 1 config.txt
    ↓
打包 ZIP → 上传 GPCCEDV
    ↓
TI 邮件返回 CEDV 系数
    ↓
bqStudio + EV2300 写入样板电池板
    ↓
验证 SOC 曲线（充满→放空→充满）
    ↓
样板板运行 AT+BAT_DF_EXPORT
    ↓
导出数据硬编码为 Golden Image
    ↓
量产时每块手表执行 AT+BAT_DF_GOLDEN
    ↓
完成批量校准
```

---

## 九、常见问题

### Q1: GPCCEDV 回复说数据不合格

**常见原因**：
- 温度未平衡（未静置 2 小时）
- CSV 包含表头或中文注释
- 放电电流符号错误（应为负值）
- High rate 选了峰值电流而非持续平均电流
- 某组实验提前中断（未达到 3.0V）

**解决**：重新按规范做实验并打包上传。

### Q2: bqStudio 识别不到 BQ27426

**排查**：
1. 电池是否有电？（BQ27426 无电池供电时不响应 I2C）
2. EV2300 驱动是否安装？
3. SDA/SCL 是否接反或接触不良？
4. 总线上是否有其他设备在占用 I2C？

### Q3: AT+BAT_DF_EXPORT 提示 "Failed to enter CONFIG UPDATE mode"

**原因**：芯片处于 SEALED 状态，Unseal 失败或 I2C 被其他任务打断。

**解决**：
- 确保 Unseal 密钥正确（BQ27426 为 `0x8000` + `0x8000`）
- SET_CFGUPDATE 后等待 **≥1100ms** 再操作
- 执行 Data Flash 操作前暂停 `bq27426_task`

### Q4: 导入 Golden Image 后 SOC 显示仍不准

**原因**：
- Golden Image 里的 CEDV 系数与当前电池实际曲线不匹配
- 未做完整的 Qmax 学习周期
- 代码中的 `BQ27426_TYPICAL_CAPACITY` 与 Golden Image 不一致

**解决**：
- 核对 `bq27426.h` 中的 362mAh / 3000mV / 4400mV 是否正确
- 让电池完成一次 100% → 0% → 100% 的充放电循环
- 观察 `AT+BAT_QMAX` 和 `AT+BAT_PROGRESS` 是否显示学习完成

---

## 十、快速参考表

### 10.1 实验参数速查

| 项目 | 参数 |
|:---|:---|
| 电池型号 | M442430 / LF432427 |
| 典型容量 | 362 mAh |
| 终止电压 | 3000 mV |
| 限制充电电压 | 4400 mV |
| 化学体系 | LiCoO2（`ChemType=1`，`ChemID=0x3142`）|
| 低温点 | 5°C |
| 室温点 | 30°C |
| 高温点 | 50°C |
| Low rate 建议 | 0.2C ≈ 72 mA |
| High rate 建议 | ~0.5C ≈ 180 mA |

### 10.2 关键文件/命令速查

| 文件/命令 | 路径/用法 |
|:---|:---|
| bqStudio 下载 | https://www.ti.com/tool/BQSTUDIO |
| GPCCEDV 上传 | https://www.ti.com.cn/tool/cn/GPCCEDV |
| 电池规格书 | `电池规格书432427-250811.pdf` |
| 项目 BQ27426 驱动 | `PSOC_Edge_Graphics_SmartWatch_Lancens\modules\bq27426\` |
| 初始化配置 AT 命令 | `AT+BAT_INIT_CONFIG` |
| 导出 Golden Image | `AT+BAT_DF_EXPORT` |
| 导入 Golden Image | `AT+BAT_DF_GOLDEN` 或 `AT+BAT_DF_IMPORT` |

---

## 十一、参考资料

- TI GPCCEDV 工具页面：https://www.ti.com.cn/tool/cn/GPCCEDV
- TI bqStudio 下载页面：https://www.ti.com/tool/BQSTUDIO
- CEDV 数据收集指南：`SLUUB45B` — *Simple Guide to CEDV Data Collection for GPC*
- BQ27426 Datasheet：`SLUSC91`
- BQ27426 Technical Reference Manual：`SLUUBB0`

---

*文档版本: v1.0*  
*创建日期: 2026-04-02*  
*适用电池: M442430 / LF432427 (362mAh, 4.4V, LiCoO2)*  
*适用项目: PSOC_Edge_Graphics_SmartWatch_Lancens*
