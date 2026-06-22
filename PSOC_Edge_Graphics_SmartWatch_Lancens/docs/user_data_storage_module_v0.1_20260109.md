# 用户数据存储模块

| 历史修改版本 | 时间       | 修改内容     | 作者          |
| :----- | :------- | :------- | :---------- |
| 0.1    | 20260109 | 用户数据存储模块 | liangxiaohu |

## 概述

本模块提供对外部Flash存储器中用户数据进行管理的功能函数。该模块专为S25FS128S Flash芯片设计，使用偏移地址0x00F00000、大小为0x00100000（1MB）的专用分区。

## 功能特性

* 初始化用户数据存储系统

* 在指定偏移地址写入数据到Flash

* 从指定偏移地址读取Flash数据

* 擦除用户数据区域的部分内容

* 格式化整个用户数据区域

* 以十六进制格式打印数据用于调试

## API函数接口

* `user_data_init()` - 初始化用户数据存储系统

* `user_data_write(offset, data, length)` - 写入数据到Flash

* `user_data_read(offset, data, length)` - 从Flash读取数据

* `user_data_erase(offset, length)` - 擦除Flash中的数据

* `user_data_format()` - 格式化整个用户数据区域

* `user_data_print_hex(data, length)` - 以十六进制格式打印数据

## 依赖关系

* mtb_serial_memory库

* cy_result类型定义



flash_manager.c 和 user_data_storage.c 是相互配合工作的两个模块：

1. flash_manager.c：

   * 负责底层Flash硬件的初始化

   * 调用mtb_serial_memory库的API来设置SMIF（串行存储器接口）控制器

   * 初始化S25FS128S Flash芯片的驱动

   * 创建并初始化serial_memory_obj对象，这是与Flash芯片交互的核心对象

   * 提供Flash接口的初始化和状态管理功能

2. user_data_storage.c：

   * 依赖于flash_manager.c初始化好的Flash接口

   * 通过extern mtb_serial_memory_t serial_memory_obj;声明来使用flash_manager.c中初始化的串行内存对象

   * 提供高级别的用户数据存储功能（读、写、擦除、格式化）

   * 实现了在预定义分区（0x00F00000偏移，1MB大小）上的数据操作

关系总结：

* flash_manager.c负责底层硬件初始化，创建serial_memory_obj实例

* user_data_storage.c使用这个实例来进行用户数据的读写操作

* 必须先调用flash_manager_init()完成Flash初始化，然后才能使用user_data_storage模块的功能

* 这是一种典型的分层架构：底层硬件抽象层（flash_manager）和上层应用功能层（user_data_storage）

在main.c中，首先调用flash_manager_init()，然后调用user_data_init()，确保了正确的初始化顺序。





