# PSRAM管理器模块

## 概述

本模块提供管理外部PSRAM（伪静态RAM）的接口，通过SMIF（串行存储器接口）连接到PSOC Edge MCU，工作在Octal-SPI DDR模式下。

## 功能特性

- PSRAM初始化和去初始化
- PSRAM状态检查
- 数据存储操作（读/写/清零/格式化）
- 与mtb_serial_memory库集成

## 文件组成

- `psram_manager.h/c`: 核心PSRAM管理功能
- `psram_data_storage.h/c`: PSRAM数据存储操作

## 使用方法

1. 使用`psram_manager_init()`初始化PSRAM管理器
2. 使用`psram_data_init()`初始化PSRAM数据存储
3. 使用`psram_data_write/read/clear/format`函数进行数据操作

## 注意事项

本模块设计用于与通过SMIF以Octal-SPI DDR模式连接的PSRAM芯片配合使用，类似于PSOC Edge PSRAM示例。