/*******************************************************************************
 * @file        bq25188.h
 * @brief       BQ25188充电管理芯片驱动接口
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-01-20
 *
 * @details     定义BQ25188充电管理芯片的驱动接口，包括数据结构、
 *              枚举类型和函数原型等。
 * @note        该头文件提供了BQ25188芯片的完整驱动接口
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-20    liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#ifndef BQ25188_H
#define BQ25188_H

#include <stdint.h>
#include <stdbool.h>

// 包含寄存器定义
#include "bq25188_registers.h"

// 调试打印宏定义
#define BQ25188_DEBUG_ENABLE           0U    /**< 启用BQ25188调试打印 */
#define BQ25188_DEBUG_ERROR_ENABLE     0U    /**< 启用BQ25188错误打印 */
#define BQ25188_DEBUG_WARN_ENABLE      0U    /**< 启用BQ25188警告打印 */
#define BQ25188_DEBUG_INFO_ENABLE      0U    /**< 启用BQ25188信息打印 */
#define BQ25188_DEBUG_VERBOSE_ENABLE   0U    /**< 启用BQ25188详细打印 */

#if BQ25188_DEBUG_ENABLE
    #define BQ25188_DEBUG_PRINT(fmt, ...)     printf("[BQ25188] " fmt "\r\n", ##__VA_ARGS__)
#else
    #define BQ25188_DEBUG_PRINT(fmt, ...)     ((void)0)
#endif

#if BQ25188_DEBUG_ERROR_ENABLE
    #define BQ25188_ERROR_PRINT(fmt, ...)     printf("[BQ25188] ERROR: " fmt "\r\n", ##__VA_ARGS__)
#else
    #define BQ25188_ERROR_PRINT(fmt, ...)     ((void)0)
#endif

#if BQ25188_DEBUG_WARN_ENABLE
    #define BQ25188_WARN_PRINT(fmt, ...)      printf("[BQ25188] WARNING: " fmt "\r\n", ##__VA_ARGS__)
#else
    #define BQ25188_WARN_PRINT(fmt, ...)      ((void)0)
#endif

#if BQ25188_DEBUG_INFO_ENABLE
    #define BQ25188_INFO_PRINT(fmt, ...)      printf("[BQ25188] INFO: " fmt "\r\n", ##__VA_ARGS__)
#else
    #define BQ25188_INFO_PRINT(fmt, ...)      ((void)0)
#endif

#if BQ25188_DEBUG_VERBOSE_ENABLE
    #define BQ25188_VERBOSE_PRINT(fmt, ...)   printf("[BQ25188] VERBOSE: " fmt "\r\n", ##__VA_ARGS__)
#else
    #define BQ25188_VERBOSE_PRINT(fmt, ...)   ((void)0)
#endif

#ifdef __cplusplus
extern "C" {
#endif

// I2C相关定义
#define BQ25188_I2C_TIMEOUT_MS    100     // I2C超时时间

// 状态监控任务配置
#define BQ25188_MONITOR_TASK_PRIORITY    (tskIDLE_PRIORITY + 1)
#define BQ25188_MONITOR_TASK_STACK_SIZE  512
#define BQ25188_DEFAULT_CHECK_INTERVAL   2000  // 默认状态检测间隔(ms)，改为2秒

/**
 * @brief 充电状态枚举
 * @par 与BQ25175保持一致的接口定义
 */
typedef enum {
    BQ25188_STATUS_CHARGING = 0,        /**< 正在充电 */
    BQ25188_STATUS_CHARGE_COMPLETE,     /**< 充电完成 */
    BQ25188_STATUS_CHARGE_DISABLED,     /**< 充电禁用 */
    BQ25188_STATUS_FAULT,               /**< 故障状态 */
    BQ25188_STATUS_UNKNOWN              /**< 未知状态 */
} bq25188_charge_status_t;

/**
 * @brief 事件类型枚举
 * @par 与BQ25175保持一致的接口定义
 */
typedef enum {
    BQ25188_EVENT_CHARGE_START,         /**< 开始充电事件 */
    BQ25188_EVENT_CHARGE_COMPLETE,      /**< 充电完成事件 */
    BQ25188_EVENT_CHARGE_DISABLED,      /**< 充电禁用事件 */
    BQ25188_EVENT_FAULT_DETECTED,       /**< 故障检测事件 */
    BQ25188_EVENT_STATUS_CHANGE         /**< 状态变化事件 */
} bq25188_event_t;

/**
 * @brief 充电状态机枚举
 * @par BQ25188特有功能，用于详细充电状态跟踪
 */
typedef enum {
    BQ25188_CHARGE_STATE_IDLE = 0,        /**< 空闲状态 */
    BQ25188_CHARGE_STATE_TRICKLE,         /**< 预充/涓流充电状态 */
    BQ25188_CHARGE_STATE_PRECHARGE,       /**< 预充电状态 */
    BQ25188_CHARGE_STATE_FAST_CC,         /**< 快速充电-恒流模式 */
    BQ25188_CHARGE_STATE_FAST_CV,         /**< 快速充电-恒压模式 */
    BQ25188_CHARGE_STATE_CHARGE_DONE,     /**< 充电完成状态 */
    BQ25188_CHARGE_STATE_FAULT            /**< 故障状态 */
} bq25188_charge_state_t;

/**
 * @brief 充电状态枚举（来自寄存器）
 * @par 从BQ25188寄存器读取的原始充电状态
 */
typedef enum {
    BQ25188_CHG_NOT_CHARGING = 0x00,        /**< 未充电 */
    BQ25188_CHG_CONSTANT_CURRENT = 0x01,    /**< 恒流充电 */
    BQ25188_CHG_CONSTANT_VOLTAGE = 0x02,    /**< 恒压充电 */
    BQ25188_CHG_CHARGE_DONE = 0x03          /**< 充电完成 */
} bq25188_chg_stat_t;

/**
 * @brief 温度监控状态枚举（来自寄存器）
 * @par 从BQ25188寄存器读取的原始温度监控状态
 */
typedef enum {
    BQ25188_TS_NORMAL = 0x00,                    /**< 正常 */
    BQ25188_TS_CHARGING_SUSPENDED = 0x01,        /**< 充电暂停 */
    BQ25188_TS_CHARGING_CURRENT_REDUCED = 0x02,  /**< 充电电流降低 */
    BQ25188_TS_CHARGING_VOLTAGE_REDUCED = 0x03   /**< 充电电压降低 */
} bq25188_ts_stat_t;

// 状态寄存器结构体定义（根据参考代码）
/**
 * @brief STAT0寄存器结构体
 */
typedef struct {
    uint8_t ts_open_stat;              /**< TS开路状态 */
    bq25188_chg_stat_t chg_stat;       /**< 充电状态 */
    uint8_t ilim_active_stat;          /**< 限流激活状态 */
    uint8_t vdppm_active_stat;         /**< VDPPM激活状态 */
    uint8_t vindpm_active_stat;        /**< VINDPM激活状态 */
    uint8_t thermreg_active_stat;      /**< 热调节激活状态 */
    uint8_t vin_pgood_stat;            /**< VIN电源良好状态 */
} bq25188_stat0_t;

/**
 * @brief STAT1寄存器结构体
 */
typedef struct {
    uint8_t vin_ovp_stat;              /**< VIN过压保护状态 */
    uint8_t buvlo_stat;                /**< BUVLO状态 */
    bq25188_ts_stat_t ts_stat;         /**< TS状态 */
    uint8_t safety_tmr_fault_flag;     /**< 安全定时器故障标志 */
    uint8_t wake1_flag;                /**< 唤醒1标志 */
    uint8_t wake2_flag;                /**< 唤醒2标志 */
} bq25188_stat1_t;

/**
 * @brief FLAG0寄存器结构体
 */
typedef struct {
    bool ts_fault;                     /**< TS故障 */
    bool ilim_active_flag;             /**< 限流激活标志 */
    bool vdppm_active_flag;            /**< VDPPM激活标志 */
    bool vindpm_active_flag;           /**< VINDPM激活标志 */
    bool thermreg_active_flag;         /**< 热调节激活标志 */
    bool vin_ovp_fault_flag;           /**< VIN过压故障标志 */
    bool buvlo_fault_flag;             /**< BUVLO故障标志 */
    bool bat_ocp_fault;                /**< 电池过流保护故障 */
} bq25188_flag0_t;

/**
 * @brief 状态信息结构体
 */
typedef struct {
    bq25188_charge_status_t charge_status;    /**< 充电状态 */
    bq25188_charge_state_t charge_state;      /**< 充电状态机状态 */
    bool is_charging;                         /**< 是否正在充电 */
    bool is_charge_complete;                  /**< 是否充电完成 */
    bool is_fault_detected;                   /**< 是否检测到故障 */
    uint16_t battery_voltage_mv;              /**< 电池电压(mV) */
    uint16_t vbus_voltage_mv;                 /**< VBUS电压(mV) */
    uint8_t charge_current_ma;                /**< 充电电流(mA) */
    uint8_t input_current_limit_ma;           /**< 输入电流限制(mA) */
    uint8_t chip_id;                          /**< 芯片ID */
    uint32_t last_update_time_ms;             /**< 最后更新时间(ms) */

    // 原始寄存器数据
    bq25188_stat0_t raw_stat0;                /**< 原始STAT0寄存器数据 */
    bq25188_stat1_t raw_stat1;                /**< 原始STAT1寄存器数据 */
    bq25188_flag0_t raw_flag0;                /**< 原始FLAG0寄存器数据 */

    // 解析后的状态信息
    bq25188_chg_stat_t detailed_chg_stat;     /**< 详细充电状态 */
    bq25188_ts_stat_t ts_stat;                /**< TS状态 */

    // 用于API函数的故障标志
    bool ts_fault;                            /**< TS故障标志 */
    bool vin_ovp_fault;                       /**< VIN过压故障 */
    bool buvlo_fault;                         /**< BUVLO故障 */
    bool thermal_reg_active;                  /**< 热调节激活 */
    bool vindpm_active;                       /**< VINDPM激活 */
    bool ilim_active;                         /**< 限流激活 */
    bool bat_ocp_fault;                       /**< 电池过流保护故障 */
} bq25188_status_t;

/**
 * @brief 事件回调函数类型定义
 */
typedef void (*bq25188_event_callback_t)(bq25188_event_t event, const bq25188_status_t* status);

/**
 * @brief 配置结构体
 */
typedef struct {
    bq25188_event_callback_t event_callback;   /**< 事件回调函数 */
    bool enable_interrupt;                     /**< 是否启用中断 */
    bool enable_status_monitor;                /**< 是否启用状态监控 */
    uint32_t status_check_interval_ms;         /**< 状态检测间隔(ms) */
} bq25188_config_t;

/*******************************************************************************
 * @fn          bool bq25188_init(const bq25188_config_t* config)
 *******************************************************************************
 * @brief       初始化BQ25188模块
 * @details     初始化BQ25188充电管理芯片，包括配置参数、创建互斥锁、
 *              验证芯片ID、应用推荐配置以及创建监控任务
 * @param[in]   config      配置参数指针
 * @return      bool        true 成功, false 失败
 * @note        必须在使用其他BQ25188功能之前调用此函数
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_init(const bq25188_config_t* config);

/*******************************************************************************
 * @fn          void bq25188_deinit(void)
 *******************************************************************************
 * @brief       反初始化BQ25188模块
 * @details     释放BQ25188模块占用的资源，包括停止监控任务和删除互斥锁
 * @return      void
 * @note        调用此函数后，需要重新初始化才能使用BQ25188功能
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void bq25188_deinit(void);

/*******************************************************************************
 * @fn          bq25188_charge_status_t bq25188_get_charge_status(void)
 *******************************************************************************
 * @brief       获取当前充电状态
 * @details     获取BQ25188芯片当前的充电状态，包括充电、完成、禁用或故障
 * @return      bq25188_charge_status_t 当前充电状态
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bq25188_charge_status_t bq25188_get_charge_status(void);

/*******************************************************************************
 * @fn          bool bq25188_is_charging(void)
 *******************************************************************************
 * @brief       检查是否正在充电
 * @details     检查BQ25188芯片当前是否处于充电状态
 * @return      bool        true 正在充电, false 未充电
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_is_charging(void);

/*******************************************************************************
 * @fn          bool bq25188_is_charge_complete(void)
 *******************************************************************************
 * @brief       检查是否充电完成
 * @details     检查BQ25188芯片当前是否已完成充电
 * @return      bool        true 充电完成, false 未完成
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_is_charge_complete(void);

/*******************************************************************************
 * @fn          bool bq25188_is_fault_detected(void)
 *******************************************************************************
 * @brief       检查是否有故障
 * @details     检查BQ25188芯片当前是否检测到故障状态
 * @return      bool        true 有故障, false 正常
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_is_fault_detected(void);

/*******************************************************************************
 * @fn          bool bq25188_get_status_info(bq25188_status_t* status)
 *******************************************************************************
 * @brief       获取详细状态信息
 * @details     获取BQ25188芯片的完整状态信息结构体
 * @param[out]  status      状态信息结构体指针
 * @return      bool        true 成功, false 失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_get_status_info(bq25188_status_t* status);

/*******************************************************************************
 * @fn          const char* bq25188_get_status_string(bq25188_charge_status_t status)
 *******************************************************************************
 * @brief       获取充电状态字符串
 * @details     将充电状态枚举值转换为对应的字符串表示
 * @param[in]   status      充电状态
 * @return      const char* 状态字符串
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
const char* bq25188_get_status_string(bq25188_charge_status_t status);

/*******************************************************************************
 * @fn          void bq25188_print_status(void)
 *******************************************************************************
 * @brief       打印详细状态信息
 * @details     打印BQ25188芯片的当前状态信息到调试输出
 * @return      void
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void bq25188_print_status(void);

/*******************************************************************************
 * @fn          void bq25188_set_event_callback(bq25188_event_callback_t callback)
 *******************************************************************************
 * @brief       设置事件回调函数
 * @details     设置BQ25188芯片事件发生时的回调函数
 * @param[in]   callback    回调函数指针
 * @return      void
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void bq25188_set_event_callback(bq25188_event_callback_t callback);

/*******************************************************************************
 * @fn          bool bq25188_set_charge_current(uint8_t current_ma)
 *******************************************************************************
 * @brief       BQ25188特有功能：设置充电电流
 * @details     设置BQ25188芯片的充电电流值
 * @param[in]   current_ma  充电电流值(mA)，范围根据芯片规格
 * @return      bool        true 成功, false 失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_set_charge_current(uint8_t current_ma);

/*******************************************************************************
 * @fn          bool bq25188_set_input_current_limit(uint8_t limit_ma)
 *******************************************************************************
 * @brief       BQ25188特有功能：设置输入电流限制
 * @details     设置BQ25188芯片的输入电流限制值
 * @param[in]   limit_ma    输入电流限制值(mA)
 * @return      bool        true 成功, false 失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_set_input_current_limit(uint8_t limit_ma);

/*******************************************************************************
 * @fn          bool bq25188_set_charge_voltage(uint16_t voltage_mv)
 *******************************************************************************
 * @brief       BQ25188特有功能：设置充电电压
 * @details     设置BQ25188芯片的充电电压值
 * @param[in]   voltage_mv  充电电压值(mV)
 * @return      bool        true 成功, false 失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_set_charge_voltage(uint16_t voltage_mv);

/*******************************************************************************
 * @fn          uint16_t bq25188_get_vbus_voltage(void)
 *******************************************************************************
 * @brief       BQ25188特有功能：获取VBUS电压
 * @details     获取BQ25188芯片检测到的VBUS电压值
 * @return      uint16_t    VBUS电压值(mV)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint16_t bq25188_get_vbus_voltage(void);

/*******************************************************************************
 * @fn          uint16_t bq25188_get_battery_voltage(void)
 *******************************************************************************
 * @brief       BQ25188特有功能：获取电池电压
 * @details     获取BQ25188芯片检测到的电池电压值
 * @return      uint16_t    电池电压值(mV)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint16_t bq25188_get_battery_voltage(void);

/*******************************************************************************
 * @fn          uint8_t bq25188_get_charge_current(void)
 *******************************************************************************
 * @brief       BQ25188特有功能：获取充电电流
 * @details     获取BQ25188芯片当前的充电电流值
 * @return      uint8_t     充电电流值(mA)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint8_t bq25188_get_charge_current(void);

/*******************************************************************************
 * @fn          uint8_t bq25188_get_input_current_limit(void)
 *******************************************************************************
 * @brief       BQ25188特有功能：获取输入电流限制
 * @details     获取BQ25188芯片当前的输入电流限制值
 * @return      uint8_t     输入电流限制值(mA)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint8_t bq25188_get_input_current_limit(void);

/*******************************************************************************
 * @fn          bool bq25188_get_chip_id(uint8_t* id)
 *******************************************************************************
 * @brief       BQ25188特有功能：获取芯片ID
 * @details     获取BQ25188芯片的ID标识符
 * @param[out]  id          芯片ID输出指针
 * @return      bool        true 成功, false 失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_get_chip_id(uint8_t* id);

/*******************************************************************************
 * @fn          bq25188_charge_state_t bq25188_get_charge_state(void)
 *******************************************************************************
 * @brief       BQ25188特有功能：获取充电状态机状态
 * @details     获取BQ25188芯片当前详细的充电状态机状态
 * @return      bq25188_charge_state_t 当前充电状态机状态
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bq25188_charge_state_t bq25188_get_charge_state(void);

/*******************************************************************************
 * @fn          bool bq25188_enter_ship_mode(void)
 *******************************************************************************
 * @brief       BQ25188特有功能：进入船运模式
 * @details     将BQ25188芯片设置为船运模式以降低功耗
 * @return      bool        true 成功, false 失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_enter_ship_mode(void);

/*******************************************************************************
 * @fn          bool bq25188_exit_ship_mode(void)
 *******************************************************************************
 * @brief       BQ25188特有功能：退出船运模式
 * @details     使BQ25188芯片退出船运模式恢复正常工作
 * @return      bool        true 成功, false 失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_exit_ship_mode(void);

/*******************************************************************************
 * @fn          bool bq25188_enable_charge(bool enable)
 *******************************************************************************
 * @brief       BQ25188特有功能：启用/禁用充电
 * @details     控制BQ25188芯片的充电功能启用或禁用
 * @param[in]   enable      true启用充电, false禁用充电
 * @return      bool        true 成功, false 失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_enable_charge(bool enable);

/*******************************************************************************
 * @fn          bool bq25188_is_initialized(void)
 *******************************************************************************
 * @brief       检查BQ25188是否已初始化
 * @details     检查BQ25188模块是否已完成初始化
 * @return      bool        true 已初始化, false 未初始化
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq25188_is_initialized(void);

/*******************************************************************************
 * @fn          const char* bq25188_get_version(void)
 *******************************************************************************
 * @brief       获取BQ25188驱动版本
 * @details     返回BQ25188驱动程序的版本字符串
 * @return      const char* 驱动版本字符串
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
const char* bq25188_get_version(void);

// 状态寄存器结构体定义（根据参考代码）
/**
 * @brief ICHG_CTRL寄存器结构体
 */
typedef struct {
    uint8_t chg_dis;                   /**< 充电禁用 */
    uint8_t ichg;                      /**< 充电电流设置 */
} bq25188_ichg_ctrl_t;

/**
 * @brief 内部寄存器访问函数（供高级配置使用）
 * @{
 */

/**
 * @brief 读取STAT0寄存器
 * @param stat0 STAT0寄存器结构体指针
 * @return true 成功, false 失败
 */
bool bq25188_fetch_stat0(bq25188_stat0_t* stat0);

/**
 * @brief 读取STAT1寄存器
 * @param stat1 STAT1寄存器结构体指针
 * @return true 成功, false 失败
 */
bool bq25188_fetch_stat1(bq25188_stat1_t* stat1);

/**
 * @brief 读取FLAG0寄存器
 * @param flag0 FLAG0寄存器结构体指针
 * @return true 成功, false 失败
 */
bool bq25188_fetch_flag0(bq25188_flag0_t* flag0);

/**
 * @brief 设置ICHG_CTRL寄存器
 * @param chg_dis 充电禁用位
 * @param ichg 充电电流设置
 * @return true 成功, false 失败
 */
bool bq25188_set_ichg_ctrl(uint8_t chg_dis, uint8_t ichg);

/**
 * @brief 设置CHARGECTRL0寄存器
 * @param iprechg 预充电电流倍数
 * @param iterm 终止电流比例
 * @param vindpm VINDPM阈值
 * @param therm_reg 热调节温度阈值
 * @return true 成功, false 失败
 */
bool bq25188_set_chargectrl0(uint8_t iprechg, uint8_t iterm, uint8_t vindpm, uint8_t therm_reg);

/** @} */

// 推荐配置函数声明
bool bq25188_apply_recommended_settings(void);

// 内部函数声明（供bq25188_config.c使用）
bool bq25188_read_register_internal(uint8_t reg_addr, uint8_t* data);
bool bq25188_write_register_internal(uint8_t reg_addr, uint8_t data);
bool charge_is_going_on(void);
bool bq25188_update_status(void);
#ifdef __cplusplus
}
#endif

#endif // BQ25188_H