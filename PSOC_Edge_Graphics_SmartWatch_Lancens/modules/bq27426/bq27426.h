/*******************************************************************************
 * @file        bq27426.h
 * @brief       BQ27426 电量计驱动头文件，提供电池状态监控 API
 * @author      liangxiaohu
 * @version     2.1.0
 * @date        2026-01-22
 *
 * @details     TI BQ27426 电量计驱动接口定义
 *              - 支持电池电压、电流、SOC、温度、健康度监控
 *              - 支持电池设计容量、终止电压、化学配置
 *              - 支持 Qmax 学习算法和电池老化补偿
 * @note        本驱动适配 PSOC Edge E84 平台，使用 SCB5 I2C 总线
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-09-27    liangxiaohu     1.0.0     初始创建
 *  2025-10-03    liangxiaohu     2.0.0     移植到 modules/bq27426_driver
 *  2026-01-22    liangxiaohu     2.1.0     更新版权信息，符合项目规范
 * @endverbatim
 ******************************************************************************/

#ifndef BQ27426_H
#define BQ27426_H

#include <stdint.h>
#include <stdbool.h>

/*===========================================================================*/
/* 延时函数声明                                                              */
/*===========================================================================*/

/*******************************************************************************
 * @fn          void bq27426_delay_ms(uint32_t)
 *******************************************************************************
 * @brief       毫秒级延时函数
 * @param[in]   ms  延时毫秒数（1~10000）
 * @note        内部使用 Cy_SysLib_Delay() 实现
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-09-27
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void bq27426_delay_ms(uint32_t ms);


/*===========================================================================*/
/* 电池化学配置枚举                                                          */
/*===========================================================================*/

/**
 * @brief BQ27426 化学配置枚举（对应不同充电电压）
 */
enum {
    BQ27426_FULL_VOLTAGE_4_35V = 0, /**< Chemistry A: 4.35V 充电电压 */
    BQ27426_FULL_VOLTAGE_4_2V  = 1, /**< Chemistry B: 4.2V 充电电压 */
    BQ27426_FULL_VOLTAGE_4_4V  = 2, /**< Chemistry C: 4.4V 充电电压（本项目使用） */
    BQ27426_FULL_VOLTAGE_NUMBER,    /**< 化学配置数量 */
};

/*===========================================================================*/
/* API 函数声明                                                              */
/*===========================================================================*/

/*******************************************************************************
 * @fn          bool bq27426_init(void)
 *******************************************************************************
 * @brief       初始化 BQ27426 电量计
 * @details     执行以下初始化步骤：
 *              1. 通过 I2C 读取设备类型寄存器
 *              2. 确认设备 ID 为 0x0426
 *              3. 如果通信失败，尝试软复位设备后重试
 *              4. 按标准流程获取设备ID并验证
 * @return      true    初始化成功，设备 ID 验证通过
 *              false   初始化失败（I2C 通信失败或设备 ID 不匹配）
 * @note        需在 smartwatch_app_init() 之后调用，确保 I2C 总线已初始化
 *              本函数增强了容错性，支持设备软复位恢复
 * @warning     本函数不进行电池参数配置，需单独调用 bq27426_init_battery_config()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq27426_init(void);

/*******************************************************************************
 * @fn          bool bq27426_set_design_capacity(uint16_t)
 *******************************************************************************
 * @brief       设置电池设计容量
 * @details     进入 CONFIG UPDATE 模式，写入电池设计容量到 State Subclass
 * @param[in]   design_capacity  电池设计容量（100~1000 mAh）
 * @return      true    设置成功
 *              false   设置失败（进入配置模式失败或 I2C 错误）
 * @note        本操作会更新 Flash 数据，执行时间约 500ms
 * @warning     频繁写入会影响 Flash 寿命，建议仅在首次配置或电池更换时调用
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq27426_set_design_capacity(uint16_t design_capacity);

/*******************************************************************************
 * @fn          bool bq27426_set_terminate_voltage(uint16_t)
 *******************************************************************************
 * @brief       设置电池终止电压
 * @param[in]   terminate_voltage_mv  电池终止电压（2500~3500 mV）
 * @return      true    设置成功
 *              false   设置失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq27426_set_terminate_voltage(uint16_t terminate_voltage_mv);

/*******************************************************************************
 * @fn          bool bq27426_init_battery_config(void)
 *******************************************************************************
 * @brief       初始化电池配置参数（根据 M22223 电池规格）
 * @details     自动配置：
 *              - 设计容量：306 mAh
 *              - 终止电压：3000 mV
 *              - 化学配置：Chemistry C (4.4V)
 * @return      true    配置成功
 *              false   配置失败
 * @note        本函数应在 bq27426_init() 成功后调用一次
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool bq27426_init_battery_config(void);

/*******************************************************************************
 * @fn          uint16_t bq27426_read_chemID(void)
 *******************************************************************************
 * @brief       读取当前化学配置 ID
 * @return      化学配置 ID（0x3230, 0x1202, 0x3142）
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint16_t bq27426_read_chemID(void);

/*******************************************************************************
 * @fn          uint16_t bq27426_set_chemID(uint8_t)
 *******************************************************************************
 * @brief       设置化学配置 ID
 * @param[in]   chemID_index  化学配置索引（0=4.35V, 1=4.2V, 2=4.4V）
 * @return      0       设置成功
 *              非0     设置失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-22
 * @copyright   Copyright (c) 2005-2006 深圳市乐福点科技有限公司. All Rights Reserved. SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint16_t bq27426_set_chemID(uint8_t chemID_index);

/*===========================================================================*/
/* BQ27426 学习算法与状态监控 API                                            */
/*===========================================================================*/

uint16_t bq27426_get_update_status(void);        /**< 读取更新状态寄存器 (0=学习完成) */
uint16_t bq27426_get_qmax(void);                 /**< 获取当前 Qmax 值 (mAh) */
bool bq27426_is_qmax_learned(void);              /**< 检查 Qmax 是否已学习 */
bool bq27426_check_learning_cycle(void);         /**< 检查学习周期状态 */
uint16_t bq27426_get_battery_health(void);       /**< 获取电池健康百分比 (%) */
bool bq27426_monitor_aging_compensation(void);   /**< 监控电池老化补偿状态 */
void bq27426_print_learning_status(void);        /**< 打印完整学习状态报告 */

/*===========================================================================*/
/* BQ27426 学习监控增强功能                                                  */
/*===========================================================================*/

/**
 * @brief 学习失败原因枚举
 */
typedef enum {
    BQ27426_LEARN_OK = 0,               /**< 学习正常 */
    BQ27426_LEARN_FAIL_TEMP_LOW,        /**< 温度过低 */
    BQ27426_LEARN_FAIL_TEMP_HIGH,       /**< 温度过高 */
    BQ27426_LEARN_FAIL_NO_DISCHARGE,    /**< 未检测到放电 */
    BQ27426_LEARN_FAIL_SOC_CHANGE_LOW,  /**< SOC变化不足 */
    BQ27426_LEARN_FAIL_I2C_ERROR,       /**< I2C通信错误 */
    BQ27426_LEARN_FAIL_TIMEOUT,         /**< 学习超时 */
    BQ27426_LEARN_FAIL_UNKNOWN          /**< 未知原因 */
} bq27426_learn_fail_reason_t;

/**
 * @brief 学习周期历史记录结构
 */
typedef struct {
    uint16_t start_soc;                 /**< 周期开始SOC */
    uint16_t end_soc;                   /**< 周期结束SOC */
    uint16_t min_voltage;               /**< 周期内最小电压 */
    uint16_t max_voltage;               /**< 周期内最大电压 */
    uint32_t duration_sec;              /**< 周期持续时间（秒） */
    bool completed;                     /**< 是否完成有效学习 */
} bq27426_learning_cycle_t;

/**
 * @brief 学习监控状态结构
 */
typedef struct {
    uint8_t cycle_count;                /**< 已完成的学习周期数 */
    uint8_t target_cycles;              /**< 目标学习周期数（默认3） */
    uint16_t progress_percent;          /**< 学习进度百分比（0-100） */
    bool is_learning;                   /**< 是否处于学习状态 */
    uint32_t learning_start_tick;       /**< 学习开始时间戳 */
    bq27426_learn_fail_reason_t last_fail_reason;  /**< 上次失败原因 */
    bq27426_learning_cycle_t cycles[5]; /**< 最近5次学习周期记录 */
} bq27426_learning_monitor_t;

/**
 * @brief 检查学习条件（增强版）
 * @details 检查温度、放电状态、SOC范围等完整条件
 * @return true 满足学习条件，false 不满足
 */
bool bq27426_check_learning_conditions(void);

/**
 * @brief 获取学习监控状态
 * @return 指向学习监控结构的指针
 */
const bq27426_learning_monitor_t* bq27426_get_learning_monitor(void);

/**
 * @brief 获取学习进度百分比
 * @return 0-100 表示进度，0xFFFF表示错误
 */
uint16_t bq27426_get_learning_progress(void);

/**
 * @brief 获取上次学习失败原因
 * @return 失败原因枚举值
 */
bq27426_learn_fail_reason_t bq27426_get_last_fail_reason(void);

/**
 * @brief 诊断学习失败原因
 * @details 自动分析当前状态，返回最可能的失败原因
 * @return 诊断结果
 */
bq27426_learn_fail_reason_t bq27426_diagnose_learning_failure(void);

/**
 * @brief 获取学习周期历史
 * @param index 周期索引（0-4，0为最近）
 * @return 指向周期记录的指针，NULL表示无效索引
 */
const bq27426_learning_cycle_t* bq27426_get_learning_cycle(uint8_t index);

/**
 * @brief 打印学习诊断报告
 * @details 输出详细的学习状态、失败原因和建议
 */
void bq27426_print_learning_diagnosis(void);

/**
 * @brief 复位学习监控数据
 * @details 清除周期计数和历史记录，用于重新开始学习
 */
void bq27426_reset_learning_monitor(void);

/**
 * @brief 设置目标学习周期数
 * @param cycles 目标周期数（1-10，推荐3-5）
 * @return true 设置成功，false 参数无效
 */
bool bq27426_set_target_learning_cycles(uint8_t cycles);

/**
 * @brief 更新学习监控状态（需在任务中定期调用）
 * @details 建议每1秒调用一次，用于更新学习周期检测
 */
void bq27426_learning_monitor_update(void);

/*===========================================================================*/
/* BQ27426 错误码定义                                                        */
/*===========================================================================*/

/**
 * @brief BQ27426 错误码枚举
 */
typedef enum {
    BQ27426_ERR_NONE = 0,           /**< 无错误 */
    BQ27426_ERR_I2C_READ,           /**< I2C读取失败 */
    BQ27426_ERR_I2C_WRITE,          /**< I2C写入失败 */
    BQ27426_ERR_INVALID_PARAM,      /**< 参数无效 */
    BQ27426_ERR_NOT_INITIALIZED,    /**< 未初始化 */
    BQ27426_ERR_UNKNOWN,            /**< 未知错误 */
} bq27426_error_t;

/*===========================================================================*/
/* BQ27426 电池状态读取 API                                                  */
/*===========================================================================*/

/**
 * @brief 读取电池电压
 * @return 电池电压值 (mV)，读取失败返回 0xFFFF
 * @note 失败后可通过 bq27426_get_last_error() 获取错误码
 */
uint16_t bq27426_get_voltage(void);

/**
 * @brief 读取平均电流
 * @return 平均电流值 (mA)，正值=充电，负值=放电，读取失败返回 0x7FFF
 * @note 失败后可通过 bq27426_get_last_error() 获取错误码
 */
int16_t bq27426_get_average_current(void);

/**
 * @brief 读取电池荷电状态(SOC)
 * @return SOC百分比值 (0-100%)，读取失败返回 0xFFFF
 * @note 返回缓存值，不直接操作 I2C。缓存由 bq27426_update_soc_cache() 更新
 */
uint16_t bq27426_get_soc(void);

/**
 * @brief 更新 SOC 缓存值（从硬件读取）
 * @details 建议每 5 秒调用一次，在 bq27426_task 中调用
 * @since v2.8.0
 */
void bq27426_update_soc_cache(void);

/**
 * @brief 获取缓存的 SOC 值（不触发 I2C 读取）
 * @return 缓存的 SOC 值 (0-100%)，无效时返回 0xFFFF
 * @since v2.8.0
 */
uint16_t bq27426_get_cached_soc(void);

/**
 * @brief 读取电池剩余容量
 * @return 剩余容量值 (mAh)，读取失败返回 0xFFFF
 * @note 失败后可通过 bq27426_get_last_error() 获取错误码
 */
uint16_t bq27426_get_remaining_capacity(void);

/**
 * @brief 读取电池满充容量
 * @return 满充容量值 (mAh)，读取失败返回 0xFFFF
 * @note 失败后可通过 bq27426_get_last_error() 获取错误码
 */
uint16_t bq27426_get_full_charge_capacity(void);

/**
 * @brief 读取电池温度
 * @return 电池温度值 (°C)，读取失败返回 -999.0f
 * @note 失败后可通过 bq27426_get_last_error() 获取错误码
 */
float bq27426_get_temperature(void);

/*===========================================================================*/
/* BQ27426 错误检查 API                                                      */
/*===========================================================================*/

bq27426_error_t bq27426_get_last_error(void);    /**< 获取最后一次操作错误码 */
void bq27426_clear_error(void);                  /**< 清除错误状态 */

/*===========================================================================*/
/* BQ27426 设备信息读取 API                                                  */
/*===========================================================================*/

uint16_t bq27426_get_device_type(void);          /**< 读取设备类型 ID */
uint16_t bq27426_get_fw_version(void);           /**< 读取固件版本 */
uint16_t bq27426_get_flags(void);                /**< 读取状态标志位 */

/*===========================================================================*/
/* 默认电池配置参数 (根据M442430电池规格书)                                 */
/*===========================================================================*/

// M442430/LF432427 电池参数常量 (根据规格书 432427-250811)
#define BQ27426_BATTERY_MODEL           "M442430"
#define BQ27426_TYPICAL_CAPACITY        362     // mAh, 0.2C典型容量
#define BQ27426_MINIMUM_CAPACITY        355     // mAh, 0.2C最小容量
#define BQ27426_NOMINAL_VOLTAGE         3850    // mV
#define BQ27426_CHARGE_VOLTAGE          4400    // mV, 限制充电电压
#define BQ27426_TERMINATE_VOLTAGE       3000    // mV, 放电终止电压
#define BQ27426_MAX_IMPEDANCE           280     // mΩ

/* 
 * TI BQ27426 四个必须配置的参数 (根据 SLUUBN3 Quick-Start Guide)
 * 
 * 1. Design Capacity: 已定义 (BQ27426_TYPICAL_CAPACITY = 362 mAh)
 * 2. Terminate Voltage: 已定义 (BQ27426_TERMINATE_VOLTAGE = 3000 mV)
 * 3. Design Energy: Design Capacity × Nominal Voltage
 *    = 362 mAh × 3.85 V = 1393.7 mWh ≈ 1394 mWh
 *    用于恒功率模式下的电量计算
 * 4. Taper Rate: Design Capacity / (0.1 × Taper Current)
 *    Taper Current = 15mA (BQ25188 终止电流 = 5% of 300mA)
 *    = 362 / (0.1 × 15) = 362 / 1.5 = 241
 *    用于检测电池充满，必须与 BQ25188 终止电流匹配
 */
#define BQ27426_DESIGN_ENERGY           1394    // mWh, 362 × 3.85
#define BQ27426_TAPER_RATE              241     // 根据 15mA 终止电流计算

extern const uint16_t BQ27426_DEFAULT_CHEM_ID;  // 默认化学ID (4.4V配置)

/*===========================================================================*/
/* BQ27426 充电优化 API                                                      */
/*===========================================================================*/

/**
 * @brief 检查电池是否已充满（100%）
 * @details 结合 SOC、电压和电流判断电池是否真正充满
 * @return true 已充满，false 未充满
 * @note 用于解决充电到 99% 停止的问题
 */
bool bq27426_is_fully_charged(void);

/**
 * @brief 获取充电状态建议
 * @details 分析当前充电状态，给出优化建议
 * @param buf 输出缓冲区
 * @param len 缓冲区长度
 */
void bq27426_get_charge_status_str(char* buf, uint8_t len);

/*===========================================================================*/
/* BQ27426 GPC 数据记录 API (用于 CEDV 放电数据采集)                          */
/*===========================================================================*/

void bq27426_start_data_log(bool enable);
bool bq27426_is_data_log_running(void);
void bq27426_data_log_update(void);

#endif /* BQ27426_H */