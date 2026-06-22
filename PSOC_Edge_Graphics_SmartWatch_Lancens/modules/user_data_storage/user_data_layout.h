/*******************************************************************************
 * @file        user_data_layout.h
 * @brief       用户数据存储布局定义头文件
 * @author      liangxiaohu
 * @version     2.0.0
 * @date        2026-04-21
 *
 * @details     v2.0.0: 重构健康数据Flash分区
 *              - 新增单次采集历史区（合并心率+血氧）
 *              - 新增自动监测心率区（5040条）
 *              - 新增自动监测血氧区（336条）
 * @note        所有偏移地址相对于 user_data_base_address (0x00000000)
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#ifndef USER_DATA_LAYOUT_H_
#define USER_DATA_LAYOUT_H_

#include <stdint.h>

/*******************************************************************************
 * 用户数据区总体定义
 ******************************************************************************/

#define USER_DATA_BASE_ADDRESS              (0x00000000u)
#define USER_DATA_TOTAL_SIZE                (0x00100000u)
#define USER_DATA_SECTOR_SIZE               (0x00010000u)

/*******************************************************************************
 * MQTT 相关数据存储区域 (128KB)
 ******************************************************************************/

#define USER_DATA_OFFSET_MQTT_BASE          (0x00000000u)
#define USER_DATA_SIZE_MQTT                 (0x00020000u)
#define USER_DATA_OFFSET_MQTT_SERVER        (0x00000000u)
#define USER_DATA_SIZE_MQTT_SERVER          USER_DATA_SECTOR_SIZE
#define USER_DATA_OFFSET_MQTT_SERVER_ALT    (0x00010000u)
#define USER_DATA_SIZE_MQTT_SERVER_ALT      USER_DATA_SECTOR_SIZE

/******************************************************************************
 * AWS IoT 相关数据存储区域 (128KB)
 ******************************************************************************/

#define USER_DATA_OFFSET_AWS_BASE           (0x00020000u)
#define USER_DATA_SIZE_AWS                  (0x00020000u)
#define USER_DATA_OFFSET_AWS_DEVICE_CREDS   (0x00020000u)
#define USER_DATA_SIZE_AWS_DEVICE_CREDS     USER_DATA_SECTOR_SIZE
#define USER_DATA_OFFSET_AWS_TOKEN          (0x00030000u)
#define USER_DATA_SIZE_AWS_TOKEN            USER_DATA_SECTOR_SIZE

/*******************************************************************************
 * 系统预留区域 (256KB)
 ******************************************************************************/

#define USER_DATA_OFFSET_SYSTEM_BASE        (0x00040000u)
#define USER_DATA_SIZE_SYSTEM               (0x00040000u)
#define USER_DATA_OFFSET_SYSTEM_CONFIG      (0x00040000u)
#define USER_DATA_SIZE_SYSTEM_CONFIG        USER_DATA_SECTOR_SIZE
#define USER_DATA_OFFSET_SYSTEM_RESERVED1   (0x00050000u)
#define USER_DATA_SIZE_SYSTEM_RESERVED1     USER_DATA_SECTOR_SIZE
#define USER_DATA_OFFSET_SYSTEM_RESERVED2   (0x00060000u)
#define USER_DATA_SIZE_SYSTEM_RESERVED2     USER_DATA_SECTOR_SIZE
#define USER_DATA_OFFSET_SYSTEM_RESERVED3   (0x00070000u)
#define USER_DATA_SIZE_SYSTEM_RESERVED3     USER_DATA_SECTOR_SIZE

/*******************************************************************************
 * 用户应用数据区域 (512KB)
 ******************************************************************************/

#define USER_DATA_OFFSET_APP_BASE           (0x00080000u)
#define USER_DATA_SIZE_APP                  (0x00080000u)
#define USER_DATA_OFFSET_APP_CONFIG         (0x00080000u)
#define USER_DATA_SIZE_APP_CONFIG           USER_DATA_SECTOR_SIZE

/*******************************************************************************
 * 健康数据存储区域 (256KB)
 * 用途: 计步、单次采集历史、自动监测心率/血氧
 ******************************************************************************/

/* 计步数据区 - 偏移 0x00090000, 大小 64KB */
#define USER_DATA_OFFSET_CM33NS_STEPS       (0x00090000u)
#define USER_DATA_SIZE_CM33NS_STEPS         USER_DATA_SECTOR_SIZE

/* 单次采集历史数据区 - 偏移 0x000A0000, 大小 64KB */
#define USER_DATA_OFFSET_SINGLE_HISTORY     (0x000A0000u)
#define USER_DATA_SIZE_SINGLE_HISTORY       USER_DATA_SECTOR_SIZE

/* 自动监测血氧数据区 - 偏移 0x000B0000, 大小 64KB */
#define USER_DATA_OFFSET_AUTO_SPO2          (0x000B0000u)
#define USER_DATA_SIZE_AUTO_SPO2            USER_DATA_SECTOR_SIZE

/* 自动监测心率数据区 - 偏移 0x000C0000, 大小 64KB */
#define USER_DATA_OFFSET_AUTO_HR            (0x000C0000u)
#define USER_DATA_SIZE_AUTO_HR              USER_DATA_SECTOR_SIZE

/*******************************************************************************
 * CM55 RTC 备份存储区域 (64KB)
 ******************************************************************************/

#define USER_DATA_OFFSET_CM55_RTC_BACKUP    (0x000D0000u)
#define USER_DATA_SIZE_CM55_RTC_BACKUP      USER_DATA_SECTOR_SIZE

/*******************************************************************************
 * 扩展预留区域 (128KB)
 ******************************************************************************/

#define USER_DATA_OFFSET_RESERVED1          (0x000E0000u)
#define USER_DATA_SIZE_RESERVED1            USER_DATA_SECTOR_SIZE
#define USER_DATA_OFFSET_RESERVED2          (0x000F0000u)
#define USER_DATA_SIZE_RESERVED2            USER_DATA_SECTOR_SIZE

/*******************************************************************************
 * 兼容性宏定义 (旧名称映射到新地址)
 * ⚠️ 旧代码逐步迁移，新代码请使用 USER_DATA_OFFSET_* 命名
 ******************************************************************************/

/* MQTT 兼容宏 */
#define MQTT_USERDATA_OFFSET_SERVER         USER_DATA_OFFSET_MQTT_SERVER
#define MQTT_USERDATA_OFFSET_TEST_SERVER    USER_DATA_OFFSET_MQTT_SERVER
#define MQTT_USERDATA_OFFSET_PROD_SERVER    USER_DATA_OFFSET_MQTT_SERVER_ALT
#define MQTT_USERDATA_SECTOR_SIZE_BYTES     USER_DATA_SIZE_MQTT

/* AWS 兼容宏 */
#define AWS_USERDATA_OFFSET_DEVICE_CREDS_CN USER_DATA_OFFSET_AWS_DEVICE_CREDS
#define AWS_USERDATA_OFFSET_TOKEN_CN        USER_DATA_OFFSET_AWS_TOKEN
#define AWS_USERDATA_OFFSET_DEVICE_CREDS_US USER_DATA_OFFSET_AWS_DEVICE_CREDS
#define AWS_USERDATA_OFFSET_TOKEN_US        USER_DATA_OFFSET_AWS_TOKEN
#define AWS_USERDATA_OFFSET_DEVICE_CREDS_EU USER_DATA_OFFSET_AWS_DEVICE_CREDS
#define AWS_USERDATA_OFFSET_TOKEN_EU        USER_DATA_OFFSET_AWS_TOKEN
#define AWS_USERDATA_SECTOR_SIZE_BYTES      USER_DATA_SECTOR_SIZE

/* 健康数据旧兼容宏 - 指向新的单次采集区 */
#define USER_DATA_OFFSET_CM33NS_HR_HISTORY  USER_DATA_OFFSET_SINGLE_HISTORY
#define USER_DATA_OFFSET_CM33NS_SPO2_HISTORY USER_DATA_OFFSET_AUTO_SPO2
#define USER_DATA_OFFSET_CM33NS_RESERVED    USER_DATA_OFFSET_AUTO_HR

/*******************************************************************************
 * 地址合法性检查宏
 ******************************************************************************/

#define USER_DATA_OFFSET_IS_VALID(offset) \
    (((uint32_t)(offset)) < USER_DATA_TOTAL_SIZE)

#define USER_DATA_OFFSET_IS_ALIGNED(offset) \
    ((((uint32_t)(offset)) & (USER_DATA_SECTOR_SIZE - 1)) == 0)

#define USER_DATA_RANGE_IS_VALID(offset, length) \
    (USER_DATA_OFFSET_IS_VALID(offset) && \
     (((uint32_t)(offset) + (uint32_t)(length)) <= USER_DATA_TOTAL_SIZE))

#endif /* USER_DATA_LAYOUT_H_ */
