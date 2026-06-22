/*******************************************************************************
 * @file        bq25175.h
 * @brief       BQ25175充电管理芯片驱动接口
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2025-10-07
 *
 * @details     BQ25175是一款高效率单节锂电池充电管理芯片
 *              主要功能：
 *              - 单节锂电池充电控制 (4.2V)
 *              - 充电状态指示 (STAT引脚)
 *              - 过温保护、过压保护
 *              - 1Hz闪烁故障指示
 *
 *              硬件连接：
 *              - STAT引脚 -> P21[3] (CH_INT)  # 实际配置来自设备配置器
 *              - 外部上拉电阻 100kΩ 到 1.8V
 *
 *              充电状态指示：
 *              - STAT低电平: 正在充电
 *              - STAT高电平: 充电完成/禁用
 *              - STAT 1Hz闪烁: 故障状态
 *
 * @note        实现方式：通过轮询P21[3]引脚电平状态检测充电状态，
 *              中断功能当前已禁用（通过 #if 0 注释）
 *
 * @note        依赖硬件配置：
 *              - GPIO P21[3] 配置为输入（来自设备配置器，中断功能当前已禁用，使用轮询方式）
 *              - 需要 FreeRTOS 支持
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-10-07    liangxiaohu     1.0.0     初始创建，从example移植并规范化
 *  2026-01-16    liangxiaohu     1.0.1     更新：中断功能已禁用，使用轮询方式检测STAT引脚
 *  2026-01-16    liangxiaohu     1.0.2     更新：修正硬件引脚信息为P21[3]（来自设备配置器）
 * @endverbatim
 ******************************************************************************/

#ifndef BQ25175_H
#define BQ25175_H

#include <stdint.h>
#include <stdbool.h>
#include "cy_gpio.h"
#include "cy_sysint.h"
#include "cycfg_pins.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * 宏定义
 ******************************************************************************/

/* 模块版本信息 */
#define BQ25175_VERSION_MAJOR       1
#define BQ25175_VERSION_MINOR       0
#define BQ25175_VERSION_PATCH       0
#define BQ25175_VERSION_STRING      "1.0.0"
#if 0
/* 硬件配置 - 管脚定义 */
#define BQ25175_CH_INT_PORT         CH_INT_PORT         /* GPIO_PRT21 - 实际配置来自设备配置器 */
#define BQ25175_CH_INT_PIN          CH_INT_PIN          /* 3U - 实际配置来自设备配置器 */
#define BQ25175_CH_INT_IRQ          CH_INT_IRQ          /* ioss_interrupts_gpio_21_IRQn - 实际配置来自设备配置器 */
#endif
/* 中断优先级 */
#define BQ25175_INT_PRIORITY        3

/* FreeRTOS任务配置 */
#define BQ25175_TASK_PRIORITY       (tskIDLE_PRIORITY + 1)
#define BQ25175_TASK_STACK_SIZE     (512)

/* 状态检测配置 */
#define BQ25175_CHECK_INTERVAL_MS   100     /* 状态检测间隔(ms) */
#define BQ25175_DEBOUNCE_DELAY_MS   500     /* 防抖延时(ms) */
#define BQ25175_FLASH_DETECT_MS     2000    /* 闪烁检测周期(ms) */
#define BQ25175_FLASH_1HZ_MIN       3       /* 1Hz闪烁最小计数 */
#define BQ25175_FLASH_1HZ_MAX       8       /* 1Hz闪烁最大计数 */

/*******************************************************************************
 * 类型定义
 ******************************************************************************/

/**
 * @brief 充电状态枚举
 */
typedef enum {
    BQ25175_STATUS_CHARGING = 0,        /**< 正在充电 (STAT低电平) */
    BQ25175_STATUS_CHARGE_COMPLETE,     /**< 充电完成 (STAT高电平) */
    BQ25175_STATUS_CHARGE_DISABLED,     /**< 充电禁用 (STAT高电平) */
    BQ25175_STATUS_FAULT_1HZ,           /**< 故障状态 (1Hz闪烁) */
    BQ25175_STATUS_UNKNOWN              /**< 未知状态 */
} bq25175_charge_status_t;

/**
 * @brief 事件类型枚举
 */
typedef enum {
    BQ25175_EVENT_CHARGE_START,         /**< 开始充电事件 */
    BQ25175_EVENT_CHARGE_COMPLETE,      /**< 充电完成事件 */
    BQ25175_EVENT_CHARGE_DISABLED,      /**< 充电禁用事件 */
    BQ25175_EVENT_FAULT_DETECTED,       /**< 故障检测事件 */
    BQ25175_EVENT_STATUS_CHANGE         /**< 状态变化事件 */
} bq25175_event_t;

/**
 * @brief 状态信息结构体
 */
typedef struct {
    bq25175_charge_status_t current_status;    /**< 当前充电状态 */
    bq25175_charge_status_t last_status;       /**< 上次充电状态 */
    uint32_t status_duration_ms;               /**< 当前状态持续时间(ms) */
    uint32_t total_charge_time_ms;             /**< 总充电时间(ms) */
    uint32_t interrupt_count;                  /**< 中断次数统计 */
    uint32_t status_change_count;              /**< 状态变化次数 */
    bool stat_pin_level;                       /**< STAT引脚当前电平 */
    bool is_charging_active;                   /**< 是否正在充电 */
    bool fault_detected;                       /**< 是否检测到故障 */
} bq25175_status_t;

/**
 * @brief 事件回调函数类型
 */
typedef void (*bq25175_event_callback_t)(bq25175_event_t event, const bq25175_status_t* status);

/**
 * @brief 配置结构体
 */
typedef struct {
    bq25175_event_callback_t event_callback;   /**< 事件回调函数 */
    bool enable_interrupt;                      /**< 是否启用中断 */
    bool enable_status_monitor;                 /**< 是否启用状态监控 */
    uint32_t status_check_interval_ms;          /**< 状态检测间隔(ms) */
} bq25175_config_t;

/*******************************************************************************
 * 函数原型
 ******************************************************************************/

/**
 * @brief 初始化BQ25175模块
 * @param config 配置参数指针
 * @return true 成功, false 失败
 */
bool bq25175_init(const bq25175_config_t* config);

/**
 * @brief 反初始化BQ25175模块
 */
void bq25175_deinit(void);

/**
 * @brief 获取当前充电状态
 * @return bq25175_charge_status_t 当前充电状态
 */
bq25175_charge_status_t bq25175_get_charge_status(void);

/**
 * @brief 获取STAT引脚电平
 * @return true 高电平, false 低电平
 */
bool bq25175_get_stat_pin_level(void);

/**
 * @brief 检查是否正在充电
 * @return true 正在充电, false 未充电
 */
bool bq25175_is_charging(void);

/**
 * @brief 检查是否充电完成
 * @return true 充电完成, false 未完成
 */
bool bq25175_is_charge_complete(void);

/**
 * @brief 检查是否有故障
 * @return true 有故障, false 正常
 */
bool bq25175_is_fault_detected(void);

/**
 * @brief 获取详细状态信息
 * @param status 状态信息结构体指针
 * @return true 成功, false 失败
 */
bool bq25175_get_status_info(bq25175_status_t* status);

/**
 * @brief 获取充电状态字符串
 * @param status 充电状态
 * @return const char* 状态字符串
 */
const char* bq25175_get_status_string(bq25175_charge_status_t status);

/**
 * @brief 重置统计信息
 */
void bq25175_reset_statistics(void);

/**
 * @brief 打印详细状态信息
 */
void bq25175_print_status(void);

/**
 * @brief 手动触发故障诊断
 * @note 当检测到1Hz方波时，会输出详细诊断信息
 */
void bq25175_trigger_fault_diagnosis(void);

/**
 * @brief 获取模块版本信息
 * @return const char* 版本字符串
 */
const char* bq25175_get_version(void);

/**
 * @brief 检查模块是否已初始化
 * @return true 已初始化, false 未初始化
 */
bool bq25175_is_initialized(void);

/**
 * @brief 设置事件回调函数
 * @param callback 回调函数指针
 */
void bq25175_set_event_callback(bq25175_event_callback_t callback);

#ifdef __cplusplus
}
#endif

#endif /* BQ25175_H */
