# HealthWatch 项目版本号管理说明

## 版本号格式

```
HealthWatch-v{主版本}.{次版本}.{构建号}[.{临时版本}]-{外设标识}
```

> **注意**: 临时版本号仅在大于0时显示，当临时版本号为0时，版本格式为 `v{主版本}.{次版本}.{构建号}-{外设标识}`

## 版本号增加规则

### 1. 临时版本号递增 (频繁调试)

* **当前版本**: HealthWatch-v1.7.2-DLTKHBI

* **新版本**: HealthWatch-v1.7.2.1-DLTKHBI

* **使用场景**: 频繁的调试版本、小的修复、临时功能测试

* **示例**:

  ```
  v1.7.2-DLTKHBI → v1.7.2.1-DLTKHBI (修复心率传感器精度问题)
  v1.7.2.1-DLTKHBI → v1.7.2.2-DLTKHBI (优化电池管理算法)
  v1.7.2.2-DLTKHBI → v1.7.2.3-DLTKHBI (调整UI响应速度)
  ```

### 2. 构建号递增 (日常调试)

* **当前版本**: HealthWatch-v1.7.2-DLTKHBI

* **新版本**: HealthWatch-v1.7.3-DLTKHBI

* **使用场景**: Bug修复、小改动、调试版本

* **示例**:

  ```
  v1.7.2-DLTKHBI → v1.7.3-DLTKHBI (修复睡眠模式唤醒问题)
  v1.7.3-DLTKHBI → v1.7.4-DLTKHBI (优化触摸屏响应)
  v1.7.4-DLTKHBI → v1.7.5-DLTKHBI (调整传感器校准算法)
  ```

### 3. 次版本号递增 (新增外设)

* **当前版本**: HealthWatch-v1.7.5-DLTKHBI

* **新版本**: HealthWatch-v1.8.0-DLTKHBI (新增功能模块)

* **使用场景**: 新增外设功能、重要功能更新

* **示例**:

  ```
  v1.7.5-DLTKHBI → v1.8.0-DLTKHBI (新增血氧检测功能)
  v1.8.2-DLTKHBI → v1.9.0-DLTKHBIM (新增GPS模块)
  v1.9.3-DLTKHBIM → v1.10.0-DLTKHBIMG (新增蓝牙5.2支持)
  ```

### 4. 主版本号递增 (重大变更)

* **当前版本**: HealthWatch-v1.9.x-DLTBHMI

* **新版本**: HealthWatch-v2.0.0-DLTBHMI

* **使用场景**: 重大架构变更、硬件平台变更、不兼容的API修改

* **示例**:

  ```
  v1.9.x → v2.0.0 (从E84平台迁移到新平台)
  v2.9.x → v3.0.0 (重新设计软件架构)
  v3.9.x → v4.0.0 (引入AI算法优化)
  ```

## 版本号使用策略

### 临时版本号使用场景

临时版本号适用于以下情况：

1. **快速迭代调试**: 在一个构建号基础上进行频繁的小修改
2. **功能测试**: 临时添加或修改功能进行测试
3. **Bug修复**: 快速修复小问题，无需递增构建号
4. **团队协作**: 多个开发者在同一个构建号基础上进行不同功能的开发

### 版本号递增优先级

1. **最高优先级**: 临时版本号 (用于快速调试)
2. **高优先级**: 构建号 (用于正式的调试版本)
3. **中优先级**: 次版本号 (用于功能更新)
4. **低优先级**: 主版本号 (用于架构变更)

## 外设标识码

| 标识 | 外设名称    | 芯片型号        | 说明   |
| -- | ------- | ----------- | ---- |
| D  | MIPI显示屏 | CO5300      | 显示驱动 |
| L  | LDO电源管理 | TPS628438   | 电源管理 |
| T  | 触控面板    | CST820      | 触摸输入 |
| K  | 按键      | SW1/SW2     | 物理按键 |
| H  | 心率传感器   | ALPS1A      | 健康监测 |
| B  | 电量计     | BQ27426     | 电池管理 |
| M  | 地磁传感器   | MMC5603NJ   | 方向检测 |
| I  | 六轴IMU   | LSM6DS3TR-C | 运动检测 |

## 版本更新步骤

### 步骤1: 修改版本定义

编辑 `common/healthwatch_version.h`:

```c
// 更新版本号
#define FW_VERSION_MAJOR            1       // 主版本号
#define FW_VERSION_MINOR            7       // 次版本号
#define FW_BUILD_NUMBER             2       // 构建号
#define FW_TEMP_VERSION             3       // 临时版本号 (新增)

// 开启/关闭外设功能
#define FEATURE_DISPLAY_ENABLED     1       // D
#define FEATURE_LDO_ENABLED         1       // L
#define FEATURE_TOUCH_ENABLED       1       // T
#define FEATURE_BUTTON_ENABLED      1       // K
#define FEATURE_HEART_RATE_ENABLED  1       // H
#define FEATURE_BATTERY_ENABLED     1       // B
#define FEATURE_MAGNETOMETER_ENABLED 0      // M
#define FEATURE_IMU_ENABLED         1       // I
```

### 步骤2: 自动生成版本字符串

版本字符串会自动生成，格式为:
- 当临时版本号为0时: `HealthWatch-v1.7.2-DLTKHBI`
- 当临时版本号大于0时: `HealthWatch-v1.7.2.3-DLTKHBI`

### 步骤3: 编译验证

```bash
make build -j32
```

### 步骤4: 记录版本信息

在项目日志中记录:

* 版本号

* 变更内容

* 外设状态

* 测试结果

## 常见版本演进路径

### 开发阶段示例

```
v1.7.2-DLTKHBI   → 基础版本 (完整外设)
v1.7.2.1-DLTKHBI → 修复心率传感器精度
v1.7.2.2-DLTKHBI → 优化电池管理
v1.7.2.3-DLTKHBI → 调整UI响应
v1.7.3-DLTKHBI   → 正式发布版本 (包含上述修复)
v1.7.3.1-DLTKHBI → 临时修复触摸屏问题
v1.7.4-DLTKHBI   → 正式发布版本 (包含触摸屏修复)
v1.8.0-DLTKHBIM  → 新增IMU功能 (次版本更新)
```

### 发布版本示例

```
v1.7.2-DLTKHBI   → 基础健康监测版本
v1.7.2.1-DLTKHBI → 临时修复版本
v1.7.3-DLTKHBI   → 正式修复版本
v1.8.0-DLTKHBIM  → 新增IMU功能版本
v1.9.0-DLTKHBIMG → 新增GPS功能版本
```

## Git标签规范

### Git标签

```bash
git tag -a v1.7.2.1-DLTKHBI -m "HealthWatch v1.7.2.1-DLTKHBI: 临时修复心率传感器精度问题"
git tag -a v1.7.3-DLTKHBI -m "HealthWatch v1.7.3-DLTKHBI: 正式发布包含心率传感器修复"
git tag -a v1.8.0-DLTKHBIM -m "HealthWatch v1.8.0-DLTKHBIM: 新增IMU六轴传感器支持"
```

### 文件命名

```
HealthWatch_v1.7.2.1-DLTKHBI_20260107.hex
HealthWatch_v1.7.3-DLTKHBI_20260108.hex
或者
HealthWatch_v1.7.2.1-DLTKHBI_20260107.rar
HealthWatch_v1.7.3-DLTKHBI_20260108.rar
```

## 调试阶段建议

1. **日常调试**: 使用临时版本号进行快速迭代 (1.7.2.1 → 1.7.2.2)

2. **稳定版本**: 递增构建号 (1.7.2.5 → 1.7.3)

3. **新功能**: 递增次版本号 (1.7.x → 1.8.0)

4. **里程碑**: 考虑递增主版本号 (1.x.x → 2.0.0)

## 版本状态追踪

每个版本应记录:

* [ ] 编译成功

* [ ] 基础功能测试

* [ ] 外设功能测试

* [ ] 稳定性测试

* [ ] 性能测试

## 项目日志系统

### 日志记录位置

项目日志直接集成在代码中，位于 `common/healthwatch_version.c` 的 `version_history` 数组：

```c
static const version_log_t version_history[] = {
    // 格式: {major, minor, build, temp_version, "peripheral_codes", "date", "description", "developer", "test_status"}
    {1, 0, 1, 0, "T", "2025-09-13", "Initial version with CST820 touch driver integrated.", "yangcheng", "IN_PROGRESS"},
    {1, 0, 2, 0, "T", "2025-09-17", "Debugging the CST820 touch functionality on a CM33 core.", "liangxiaohu", "PASS"},
    // 新版本在这里添加...
};
```

### 添加新版本日志步骤

#### 1. 更新版本号

编辑 `common/healthwatch_version.h`：

```c
#define FW_TEMP_VERSION             4       // 递增临时版本号 (可选)
// 或
#define FW_BUILD_NUMBER             3       // 递增构建号
```

#### 2. 添加日志记录

在 `version_history` 数组末尾添加新条目：

```c
{1, 7, 2, 4, "DLTKHBI", "2026-01-07", "Fixed heart rate sensor accuracy issue", "developer_name", "IN_PROGRESS"},
```

#### 3. 重新编译验证

```bash
make clean
make build -j32
```

### 日志字段说明

| 字段               | 说明           | 示例                                         |
| ---------------- | ------------ | ------------------------------------------ |
| major            | 主版本号         | 1                                          |
| minor            | 次版本号         | 7                                          |
| build            | 构建号          | 2                                          |
| temp_version     | 临时版本号        | 4 (新增字段)                                |
| peripheral_codes | 外设功能代码       | "DLTKHBI", "DTLB"                          |
| date             | 版本发布日期       | "2026-01-07"                               |
| description      | 版本变更描述(建议英文) | "Fixed heart rate sensor accuracy issue"   |
| developer        | 开发负责人        | "liangxiaohu"                              |
| test_status      | 测试状态         | "PASS", "IN_PROGRESS", "PLANNED", "FAILED" |

### 测试状态标识

| 状态          | 图标 | 说明        |
| ----------- | -- | --------- |
| PASS        | ✅  | 测试完成，功能正常 |
| IN_PROGRESS | 🔄 | 正在开发或测试中  |
| PLANNED     | 📋 | 计划开发的功能   |
| FAILED      | ❌  | 测试失败或存在问题 |

### 启动时日志显示

程序启动时会自动显示：

1. **项目基本信息**

   * 版本号格式：HealthWatch-v1.7.2.1-DLTKHBI

   * 外设功能状态

   * 内核配置信息

2. **版本历史日志**

   * 最近5个版本的变更记录

   * 开发者和测试状态

   * 功能变更描述

### 实际启动显示效果

```
╔══════════════════════════════════════════════════════════════════════════════════════════╗
║                           🏥 HealthWatch Smart Watch Project 🏥                       ║
╠══════════════════════════════════════════════════════════════════════════════════════════╣
║ Project Name: HealthWatch                                                          ║
║ Hardware Platform: Infineon PSoC Edge E84                                     ║
║ Firmware Version: HealthWatch-v1.7.2.1-DLTKHBI                                           ║
║ Peripheral Code: DLTKHBI    (7 peripherals enabled)                          ║
║ Debug Stage: Advanced Function Test                                                          ║
║ Build Time: Jan 07 2026 10:30:15                                                    ║
╠══════════════════════════════════════════════════════════════════════════════════════════╣
║                                  🖥️ Core Configuration                               ║
╠══════════════════════════════════════════════════════════════════════════════════════════╣
║ CM33-S   : ✓ Enabled - ARM Cortex-M33 Secure Core                               ║
║ CM33-NS  : ✓ Enabled - ARM Cortex-M33 Non-Secure Core                               ║
║ CM55     : ✓ Enabled - ARM Cortex-M55 AI/ML Core                               ║
╠══════════════════════════════════════════════════════════════════════════════════════════╣
║                                 📱 Peripheral Status                                  ║
╠══════════════════════════════════════════════════════════════════════════════════════════╣
║ [D] MIPI Display    CO5300       ✅ Enabled  ║
║ [L] LDO Power       TPS628438    ✅ Enabled  ║
║ [T] Touch Panel     CST820       ✅ Enabled  ║
║ [K] Button Keys     SW1/SW2      ✅ Enabled  ║
║ [H] Heart Rate      ALPS1A       ✅ Enabled  ║
║ [B] Battery Gauge   BQ27426      ✅ Enabled  ║
║ [M] Magnetometer    MMC5603NJ    ⭕ Disabled  ║
║ [I] IMU 6-Axis      LSM6DS3TR-C  ✅ Enabled  ║
╚══════════════════════════════════════════════════════════════════════════════════════════╝

╔══════════════════════════════════════════════════════════════════════════════════════════╗
║                                📋 Project Version History                              ║
╠══════════════════════════════════════════════════════════════════════════════════════════╣
║ HealthWatch v1.7.2.1-DLTKHBI │ 2026-01-07 │ liangxiaohu │ 🔄 IN_PROGRESS ║
║   📝 Fixed heart rate sensor accuracy issue                    ║
╠──────────────────────────────────────────────────────────────────────────────────────────╣
║ HealthWatch v1.7.2-DLTKHBI │ 2025-12-24 │ liangxiaohu │ ✅ PASS ║
║   📝 Import GSensor data into PPG to participate in the calculation of heart rate and blood oxygen. Replace deep sleep mode with low-power mode, and the screen will wake up when touched.                    ║
╚══════════════════════════════════════════════════════════════════════════════════════════╝

💡 Tip: Remember to update version history array in healthwatch_version.c when releasing new version
```

### 日志管理最佳实践

#### 版本发布时

```c
// 示例：发布v1.7.2.1-DLTKHBI版本
{1, 7, 2, 1, "DLTKHBI", "2026-01-07", "Fixed heart rate sensor accuracy issue, passed basic tests", "liangxiaohu", "PASS"},
```

#### 调试版本时

```c
// 示例：调试中的v1.7.2.2-DLTKHBI版本
{1, 7, 2, 2, "DLTKHBI", "2026-01-07", "Optimized battery management algorithm, in progress testing", "yangcheng", "IN_PROGRESS"},
```

#### 计划版本时

```c
// 示例：计划的v1.8.0-DLTKHBIM版本
{1, 8, 0, 0, "DLTKHBIM", "2026-02-01", "Add LSM6DS3TR-C IMU support and improve motion detection", "developer", "PLANNED"},
```

### 团队协作建议

1. **每个开发者** 负责更新自己开发版本的日志记录

2. **版本发布前** 确认测试状态为"PASS"

3. **定期清理** 过时的"PLANNED"版本记录

4. **统一格式** 保持描述信息简洁明了(建议使用英文)

5. **状态约定** 使用标准状态码：PASS, IN_PROGRESS, PLANNED, FAILED

### 日志查看函数

代码中提供了以下日志查看函数：

```c
// 显示最近版本日志
print_version_log(0);        // 显示最近5个版本

// 显示所有版本日志
print_version_log(1);        // 显示全部版本历史

// 查找特定版本 (不包含临时版本)
const version_log_t* log = find_version_log(1, 7, 2);

// 查找特定版本 (包含临时版本)
const version_log_t* log = find_version_log_with_temp(1, 7, 2, 1);
```

*这个集成的日志系统让你能够在设备启动时直接看到开发历史，方便现场调试和版本追踪。界面显示使用英文，便于国际化和技术交流，同时保留中文注释方便本土开发者理解。*
