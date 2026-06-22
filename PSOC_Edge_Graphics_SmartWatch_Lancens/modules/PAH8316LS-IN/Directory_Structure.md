# PAH8316LS-IN 模块目录结构

本文档说明 PPG 模块的目录结构和文件组织方式。

## 更新记录

- **2026-03-16**: 添加 `alg_lib/` 和 `alg_test/` 目录，支持多版本算法库管理

## 目录结构

```
PAH8316LS-IN/
├── alg_lib/                      # 【新增】算法库管理目录
│   └── hrd/                      # HRD心率检测算法
│       ├── V307009_11/           # hard float, CM55
│       ├── V307009_12/           # softfp, CM33NS (默认)
│       └── README.md             # 版本管理说明
│
├── alg_test/                     # 【新增】算法测试代码目录
│   └── hrd/                      # HRD算法测试
│       ├── V307009_11/           # V307009_11 测试数据
│       ├── V307009_12/           # V307009_12 测试数据
│       ├── ppg_alg_test_hrd.c    # 统一测试代码实现
│       ├── ppg_alg_test_hrd.h    # 统一测试代码头文件
│       └── README.md             # 测试代码使用说明
│
├── bsp/                          # 平台BSP演示代码
│   ├── nordic/                   # Nordic平台
│   └── stm32f4/                  # STM32F4平台
│
├── hrd_alg/                      # 【旧】HRD算法（保留兼容）
│   ├── pxialg.h
│   ├── pxivar.h
│   ├── pah8151_testpattern_STATIC_HRD.h
│   ├── test_library_HRD_V307009.c
│   └── README.md
│
├── pah/                          # PAH通用头文件
│   ├── pah_plat.h
│   ├── pah_reg.h
│   └── ...
│
├── pah831x_factory_20251013/     # 工厂测试代码
│   └── ...
│
├── pah_sensor/                   # PAH831X驱动函数代码
│   ├── pah831x.c
│   ├── pah831x.h
│   └── ...
│
├── PXI_ALG/                      # Pixart算法库
│   ├── HRD/                      # HRD算法
│   ├── SHRD/                     # SHRD算法
│   ├── SPO2/                     # 血氧算法
│   ├── HRV/                      # 心率变异性算法
│   └── RAW_PPG/                  # 原始PPG数据
│
├── ppg.c / ppg.h                 # PPG模块主文件
├── ppg_config.h                  # PPG配置文件
├── ppg_i2c_adapter.c / .h        # I2C适配器
├── pah831x_drv.c / .h            # PAH831X驱动
└── libpaw8001_ofn_v307009_11_m33_hard_gcc.a  # 【旧】算法库（保留兼容）
```

## 重要目录说明

### alg_lib/ - 算法库管理【重要】

用于管理不同版本的算法库，方便在 CM55 和 CM33NS 之间切换。

**使用方式**：
1. 在 `ppg_config.h` 中设置 `PPG_ALG_HRD_CURRENT_VERSION`
2. 编译时会自动选择对应版本的库

**当前支持的版本**：
- `V307009_11`: hard float，适用于 CM55
- `V307009_12`: softfp，适用于 CM33NS（当前默认）

### alg_test/ - 算法测试代码【重要】

提供统一的算法测试接口，支持版本切换。

**主要文件**：
- `ppg_alg_test_hrd.c/h`: 统一测试接口
- `V307009_XX/`: 各版本的测试数据

**使用方式**：
```c
#include "alg_test/hrd/ppg_alg_test_hrd.h"

ppg_alg_test_hrd_init();    // 初始化
ppg_alg_test_hrd_run();     // 运行测试
ppg_alg_test_hrd_deinit();  // 清理
```

### hrd_alg/ - 旧版HRD算法【保留】

保留旧的算法目录，用于向后兼容。新代码建议使用 `alg_lib/` 和 `alg_test/`。

## 配置文件

### ppg_config.h

PPG模块的配置中心，包含：
- 任务模式选择（RAW_DATA / HRD_TEST / HRD_ALGORITHM）
- 算法版本选择（V307009_11 / V307009_12）
- 调试开关

## 快速切换指南

### 从 CM55 切换到 CM33NS

1. 修改 `ppg_config.h`:
```c
#define PPG_ALG_HRD_CURRENT_VERSION    PPG_ALG_HRD_VERSION_307009_12
```

2. 确保链接时加入正确的库：
```cmake
# V307009_12 版本（softfp）
target_link_libraries(${PROJECT_NAME} 
    ${CMAKE_SOURCE_DIR}/alg_lib/hrd/V307009_12/libpaw8001_ofn_v307009_12_m33_softfp_gcc.a
)
```

### 启用算法测试模式

1. 修改 `ppg_config.h`:
```c
#define PPG_TASK_MODE_RAW_DATA        0
#define PPG_TASK_MODE_HRD_TEST        1
#define PPG_TASK_MODE_HRD_ALGORITHM   0
```

2. 重新编译运行

## 注意事项

1. **不要删除 `hrd_alg/` 目录**：保留用于向后兼容
2. **使用 `alg_lib/` 管理新库**：方便版本切换
3. **优先使用 `ppg_alg_test_hrd.c/h`**：提供统一接口
4. **及时更新文档**：添加新库时更新 `alg_lib/hrd/README.md`
