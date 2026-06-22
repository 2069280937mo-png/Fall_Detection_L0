# PSOC Edge Graphics SmartWatch 内存分区分析

## 概述

本文档详细分析了PSOC Edge Graphics SmartWatch项目中Serial Flash (S25FS128S)的内存分区情况。该系统使用多核架构（CM33S、CM33、CM55），每个核都有对应的非易失性存储区（NVM）和Trailer区域，以及OTA升级槽。

## 内存分区表

| 分区名称              | 起始地址       | 大小                  | 偏移量        | 说明               |
| ----------------- | ---------- | ------------------- | ---------- | ---------------- |
| m33s_nvm          | 0x60100000 | 0x00080000 (512KB)  | 0x00100000 | CM33S安全核非易失性存储区  |
| m33s_trailer      | 0x60180000 | 0x00040000 (256KB)  | 0x00180000 | CM33S安全核Trailer区 |
| m33_nvm           | 0x601C0000 | 0x00200000 (2MB)    | 0x001C0000 | CM33非安全核非易失性存储区  |
| m33_trailer       | 0x603C0000 | 0x00040000 (256KB)  | 0x003C0000 | CM33非安全核Trailer区 |
| m55_nvm           | 0x60400000 | 0x003C0000 (3.75MB) | 0x00400000 | CM55核非易失性存储区     |
| m55_trailer       | 0x607C0000 | 0x00040000 (256KB)  | 0x007C0000 | CM55核Trailer区    |
| m33s_upgrade_slot | 0x60800000 | 0x000C0000 (768KB)  | 0x00800000 | CM33S安全核升级槽      |
| m33_upgrade_slot  | 0x608C0000 | 0x00240000 (2.25MB) | 0x008C0000 | CM33非安全核升级槽      |
| m55_upgrade_slot  | 0x60B00000 | 0x00400000 (4MB)    | 0x00B00000 | CM55核升级槽         |
| UserData          | 0x60F00000 | 0x00100000 (1MB)    | 0x00F00000 | 用户数据存储区          |

## 内存布局可视化



```
内存分区时间线视图 (按地址顺序):

地址范围             分区名称          核心       类型       大小
──────────────────────────────────────────────────
0x60000000 - 0x600FFFFF   保留区域          -         保留       1MB
0x60100000 - 0x6017FFFF   m33s_nvm          CM33S      NVM       512KB
0x60180000 - 0x601BFFFF   m33s_trailer        CM33S     Trailer     256KB
0x601C0000 - 0x603BFFFF   m33_nvm           CM33       NVM       2MB
0x603C0000 - 0x603FFFFF   m33_trailer        CM33       Trailer    256KB
0x60400000 - 0x607BFFFF   m55_nvm           CM55       NVM       3.75MB
0x607C0000 - 0x607FFFFF   m55_trailer        CM55       Trailer    256KB
0x60800000 - 0x608BFFFF   m33s_upgrade_slot    CM33S      升级槽     768KB
0x608C0000 - 0x60AFFFFF   m33_upgrade_slot     CM33       升级槽     2.25MB
0x60B00000 - 0x60EFFFFF   m55_upgrade_slot     CM55       升级槽     4MB
0x60F00000 - 0x60FFFFFF   UserData          -      		用户数据   	1MB
```

## 分区说明

### NVM (Non-Volatile Memory) 区域

* **m33s_nvm**: 存储CM33S安全核的固件代码

* **m33_nvm**: 存储CM33非安全核的固件代码

* **m55_nvm**: 存储CM55核的固件代码

### Trailer 区域

* **m33s_trailer**: 存储CM33S安全核的固件元数据、安全相关信息和MCUBoot trailer

* **m33_trailer**: 存储CM33非安全核的固件元数据、安全相关信息和MCUBoot trailer

* **m55_trailer**: 存储CM55核的固件元数据、安全相关信息和MCUBoot trailer

### Upgrade Slot 区域

* **m33s_upgrade_slot**: CM33S安全核OTA升级时使用的备用存储区域

* **m33_upgrade_slot**: CM33非安全核OTA升级时使用的备用存储区域

* **m55_upgrade_slot**: CM55核OTA升级时使用的备用存储区域

### 其他区域

* **UserData**: 专门用于存储用户数据的区域

## 核心架构说明

该系统采用多核架构：

* **CM33S**: 安全核，处理安全相关任务

* **CM33**: 非安全核，处理常规任务

* **CM55**: 高性能核，处理复杂计算任务

每个核都有独立的NVM和Trailer区域，以确保安全隔离和独立的固件管理。升级槽的设计允许系统进行OTA（Over-The-Air）更新，提高系统的可维护性。

## 地址空间说明

* 所有地址均为外部串行Flash (SMIF) 地址

* 系统使用MCUBoot作为引导加载程序，支持安全启动和固件验证

* Trailer区域用于存储固件签名验证、版本信息和回滚保护数据

