/*******************************************************************************
 * @file        include/boot_reason_app_cm55.h
 * @brief       CM55 开机原因检测模块头文件
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-02-17
 *
 * @details     本模块提供系统开机原因检测功能，包括：
 *              - 开机原因类型定义
 *              - 开机原因检测函数
 *              - 复位原因信息打印
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#ifndef BOOT_REASON_APP_CM55_H
#define BOOT_REASON_APP_CM55_H

/*******************************************************************************
* Header Files
*******************************************************************************/
#include <stdint.h>
#include <stdbool.h>

/*******************************************************************************
* Macros
*******************************************************************************/

/* 模块版本信息 */
#define BOOT_REASON_APP_VERSION_MAJOR   (1U)
#define BOOT_REASON_APP_VERSION_MINOR   (0U)
#define BOOT_REASON_APP_VERSION_PATCH   (0U)

/*******************************************************************************
* Typedefs and Enumerations
*******************************************************************************/

/**
 * @brief 开机原因枚举类型
 * @details 定义系统启动的各种原因类型
 */
typedef enum
{
    BOOT_REASON_HIBERNATE_WAKEUP = 0,   /**< 从 Hibernate 模式唤醒 */
    BOOT_REASON_POWER_ON,               /**< 普通上电启动（含外部复位） */
    BOOT_REASON_OTHER                   /**< 其他复位原因（软件复位、看门狗等） */
} boot_reason_t;

/*******************************************************************************
* Function Prototypes
*******************************************************************************/

/**
 * @brief 检测系统开机原因
 * @param[out] raw_reason 可选参数，用于接收原始复位原因值（可为 NULL）
 * @return 开机原因类型
 */
boot_reason_t boot_reason_detect(uint32_t *raw_reason);

/**
 * @brief 打印开机原因信息
 * @param[in] reset_reason 原始复位原因寄存器值
 * @param[in] reason 解析后的开机原因类型
 */
void boot_reason_print_info(uint32_t reset_reason, boot_reason_t reason);

/**
 * @brief 将开机原因枚举转换为可读字符串
 * @param[in] reason 开机原因枚举值
 * @return 对应的描述字符串
 */
const char* boot_reason_to_string(boot_reason_t reason);

/**
 * @brief 判断是否为 Hibernate 唤醒
 * @return true: 是 Hibernate 唤醒；false: 不是 Hibernate 唤醒
 */
bool boot_reason_is_hibernate_wakeup(void);

/**
 * @brief 处理 Hibernate 唤醒后的按键检测
 * @details 原 check_power_button_press_duration() 函数迁移至此
 */
void boot_reason_handle_hibernate_check(void);

/**
 * @brief 开机原因检测与处理（打包函数，供 main.c 直接调用）
 * @details 整合检测、打印、按键检测等操作
 */
void boot_reason_init(void);

/*******************************************************************************
* Global Variables
*******************************************************************************/

/**
 * @brief 标记是否从 Hibernate 唤醒（供按键任务使用）
 * @details 按键任务在启动后检查此标记，如果是 Hibernate 唤醒且 SW1 还按着，
 *          则等待松开后才进入正常按键处理，防止误触发
 */
extern volatile bool g_boot_from_hibernate;
extern volatile bool g_boot_from_hibernate_plus;
extern volatile bool long_press_sw1;

#endif /* BOOT_REASON_APP_CM55_H */

/* [] END OF FILE */
