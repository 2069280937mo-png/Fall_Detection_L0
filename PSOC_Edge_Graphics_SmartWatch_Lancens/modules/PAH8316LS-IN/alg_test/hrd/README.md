# PPG HRD 算法测试代码

本文档说明 HRD（心率检测）算法测试代码的使用方法。

## 目录结构

```
alg_test/hrd/
├── ppg_alg_test_hrd.c       # 统一的测试代码实现
├── ppg_alg_test_hrd.h       # 统一的测试代码头文件
│
├── V307009_11/              # V307009_11 版本测试数据
│   ├── test_library_HRD_V307009.c
│   └── pah8151_testpattern_STATIC_HRD.h
│
└── V307009_12/              # V307009_12 版本测试数据
    ├── test_library_HRD_V307009.c   # 原厂提供的测试代码（参考用）
    └── pah8151_testpattern_STATIC_HRD.h
```

## 快速开始

### 1. 启用测试模式

在 `ppg_config.h` 中：

```c
#define PPG_TASK_MODE_RAW_DATA        0
#define PPG_TASK_MODE_HRD_TEST        1   /* 启用测试模式 */
#define PPG_TASK_MODE_HRD_ALGORITHM   0
```

### 2. 选择算法版本（可选）

```c
/* 默认已设置为 CM33NS 兼容版本 */
#define PPG_ALG_HRD_CURRENT_VERSION    PPG_ALG_HRD_VERSION_307009_12
```

### 3. 在代码中使用

```c
#include "alg_test/hrd/ppg_alg_test_hrd.h"

/* 初始化测试 */
ppg_alg_test_hrd_init();

/* 运行测试 */
ppg_alg_test_hrd_run();

/* 反初始化 */
ppg_alg_test_hrd_deinit();
```

## API 说明

### ppg_alg_test_hrd_init()
- **功能**：初始化HRD算法测试
- **返回值**：`CY_RSLT_SUCCESS` 成功，其他失败
- **注意**：必须先调用此函数才能运行测试

### ppg_alg_test_hrd_run()
- **功能**：运行HRD算法测试
- **返回值**：`CY_RSLT_SUCCESS` 成功，其他失败
- **注意**：此函数会阻塞直到测试完成，数据量较大时请耐心等待

### ppg_alg_test_hrd_deinit()
- **功能**：反初始化，释放资源
- **返回值**：`CY_RSLT_SUCCESS` 成功

### 辅助函数

```c
int32_t ppg_alg_test_hrd_get_version(void);           /* 获取算法版本 */
uint32_t ppg_alg_test_hrd_get_mem_size(void);         /* 获取所需内存大小 */
bool ppg_alg_test_hrd_is_initialized(void);           /* 检查是否已初始化 */
const char* ppg_alg_test_hrd_get_version_string(void); /* 获取版本字符串 */
```

## 测试流程

测试代码使用预定义的静态数据（`pah8151_testpattern_STATIC_HRD.h`）进行算法验证：

1. **初始化阶段**：
   - 分配算法所需内存
   - 打开算法库
   - 配置算法参数

2. **测试阶段**：
   - 逐帧读取测试数据
   - 调用 `PxiAlg_Process_Expo()` 处理数据
   - 调用 `PxiAlg_HrGet()` 获取心率
   - 调用 `PxiAlg_GetSigGrade()` 获取信号质量
   - 输出结果到串口

3. **清理阶段**：
   - 关闭算法库
   - 释放内存

## 算法参数

当前使用的算法参数（与原厂测试代码一致）：

| 参数 | 值 | 说明 |
|------|-----|------|
| QualityThreshold | 0.35f | 质量阈值 |
| HRSmoothWeight | 0.9f | 心率平滑权重 |
| ProcWindow | 5.0f, 5.0f | 处理窗口 |
| TimeoutLength | 30.0f | 超时长度 |
| SkipSampleNum | 10 | 跳过的样本数 |
| MemsScaleBase | 1, 0 | MEMS量程基准 |

## 注意事项

1. **内存使用**：算法需要约 XX KB 内存（具体大小请查看运行时输出）
2. **测试时间**：完整测试需要一定时间，请耐心等待
3. **串口输出**：测试过程中会输出大量日志，请确保串口缓冲区足够
4. **版本匹配**：确保测试代码与库版本匹配

## 故障排除

| 问题 | 可能原因 | 解决方法 |
|------|----------|----------|
| 初始化失败 | 内存不足 | 检查堆内存大小 |
| 版本不匹配 | 库与头文件不匹配 | 确认 `PPG_ALG_HRD_CURRENT_VERSION` 设置正确 |
| 测试结果异常 | 测试数据损坏 | 检查 `pah8151_testpattern_STATIC_HRD.h` 是否完整 |

## 原厂测试代码

原厂提供的测试代码位于 `V307009_XX/test_library_HRD_V307009.c`，可直接参考。

统一的测试代码 `ppg_alg_test_hrd.c` 是基于原厂代码整合的，提供更方便的调用接口。
