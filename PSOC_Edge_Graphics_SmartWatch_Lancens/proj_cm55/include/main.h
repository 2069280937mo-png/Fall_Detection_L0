/*******************************************************************************
 * @file        main.h
 * @brief       CM55 核心主程序头文件，定义系统初始化和任务管理的接口
 * @author      liangxiaohu
 * @version     1.2.4
 * @date        2026-02-28
 *
 * @details     该文件定义了 CM55 核心主程序的宏开关、函数声明和全局变量
 *              包括系统功能开关、PPG 传感器管理、用户数据存储、SRAM 数据存储等功能模块
 * @note        通过宏定义控制各功能模块的启用/禁用
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-10-07  liangxiaohu     1.0.0     初始创建
 *  2026-01-09  liangxiaohu     1.1.0     新增用户数据存储模块开关
 *  2026-01-10  liangxiaohu     1.2.0     新增 SRAM 数据存储模块开关
 *  2026-01-13  liangxiaohu     1.2.1     新增电机震动模块开关
 *  2026-01-18  liangxiaohu     1.2.2     新增 I2C Finder 任务开关
 *  2026-02-20  liangxiaohu     1.2.3     将 PSRAM 改为 SRAM
 *  2026-02-20  liangxiaohu     1.2.4     使用独立的 sram_manager_shared 分区（128KB）
 *  2026-02-28  liangxiaohu     1.2.5     新增 core_data_exchange 模块开关
 * @endverbatim
 ******************************************************************************/

#ifndef MAIN_H
#define MAIN_H

#include <stdint.h>

/*******************************************************************************
* 日志级别控制宏
* 在 main.h 中修改此宏即可控制日志级别，避免修改 main.c
*******************************************************************************/
#include "log_control.h"
#define MAIN_LOG_LEVEL    LOG_LEVEL_OFF    /* 可选: LOG_LEVEL_OFF, LOG_LEVEL_ERROR, LOG_LEVEL_WARN, LOG_LEVEL_INFO, LOG_LEVEL_DEBUG, LOG_LEVEL_VERBOSE */

/* 健康数据保存/加载详细内容打印开关 */
#define ENABLE_HEALTH_DATA_DETAIL_LOG   0   /* 1=启用: hibernate关机/开机时打印每条数据的详细字段, 0=禁用(仅打印条数) */

/*******************************************************************************
* Macros
*******************************************************************************/

/* Hibernate 外设关闭修复方案开关 */
#define ENABLE_HIBERNATE_SHUTDOWN   1   /* 1=启用: 统一Hibernate入口、IPC通知CM33、补充外设关闭, 0=禁用(回退到旧逻辑) */

/* 蓝牙功能开关 */
#define ENABLE_BLUETOOTH            1   /* 启用蓝牙功能 */

/* Wi-Fi 功能开关 */
#define ENABLE_WIFI                 1   /* 启用 Wi-Fi 功能 */

/* Feature Enable Flags */
#define ENABLE_HEARTBEAT_TASK       0   /* 启用心跳任务用于调试 */
#define ENABLE_MEM_MONITOR_CM55     0   /* 启用内存监控任务 - 定期打印堆和任务栈使用情况 */
                                    /* 注意：开启本宏时，需同时开启 FreeRTOSConfig.h 中的
                                     * configGENERATE_RUN_TIME_STATS 和
                                     * configUSE_STATS_FORMATTING_FUNCTIONS */
#define ENABLE_BUTTON_DRIVER        1   /* 启用按键驱动 */
#define ENABLE_BUTTON_HIBERNATE_TEST 0  /* 启用测试版按键驱动，专门用于功耗测试 */
#define ENABLE_SMARTWATCH_APP       1   /* 启用 smart watch app */
#define ENABLE_I2C_PERIPHERALS      1   /* 启用 I2C 总线控制器 (SCB5, 触控屏 CST820/BQ27426 电量计/BQ25175 充电管理器/I2C 扫描器) */
#define ENABLE_TP_I2C_CONTROL       1   /* 启用 TP 的 I2C 控制器 */
#define ENABLE_BQ27426_BATTERY      1   /* 启用 BQ27426 电池管理 */
#define ENABLE_AT_COMMAND_SYSTEM    1   /* 启用 AT 指令系统 */
#define ENABLE_I2C_FINDER_TASK_CM55      0   /* 启用 I2C Finder 任务 (查找 I2C 设备地址)20260118 加入*/
#define ENABLE_PPG_SENSOR           0   /* 启用 PPG 心率传感器 */

#define ENABLE_LSM6DS3TR_SENSOR_CM55     0   /* 启用 LSM6DS3TR 六轴传感器 */
#define ENABLE_MMC5603NJ_SENSOR     0   /* 启用 MMC5603NJ 磁力传感器 */
#define ENABLE_USER_DATA_STORAGE    1   /* 启用用户数据存储模块 */
#define ENABLE_SRAM_DATA_STORAGE    1   /* 启用 SRAM 数据存储模块 */
#define ENABLE_MOTOR_VIBRATOR       1   /* 启用电机震动模块 */

/* RRAM 共享存储模块初始化开关 */
#define ENABLE_AUTO_SPO2_cm55            0   /* 启用自动血氧监测: 0=禁用 1=启用 */
#define ENABLE_RRAM_SHARED_STORAGE_cm55  0   /* 启用 RRAM 共享存储模块初始化 (用于 CM33-CM55 双核通信) */

/* IPC 握手功能开关 */
#define ENABLE_IPC_HANDSHAKE_cm55        0   /* 启用 IPC 握手功能 (用于 CM33-CM55 双核通信) - 旧版，已废弃 */

/* IPC 任务功能开关 - 已删除，启用将触发编译错误 */
#define ENABLE_IPC_TASK_cm55 0
#if ENABLE_IPC_TASK_cm55
    #error "ENABLE_IPC_TASK_cm55 is obsolete. ipc_task module has been removed. Use ENABLE_CORE_DATA_EXCHANGE_cm55."
#endif

/* 数据交换模块开关 - 已删除，启用将触发编译错误 */
#define ENABLE_DATA_EXCHANGE_cm55 0
#define ENABLE_POWER_STATE_PUBLISHER_cm55 0
#if ENABLE_DATA_EXCHANGE_cm55
    #error "ENABLE_DATA_EXCHANGE_cm55 is obsolete. data_exchange module has been removed. Use ENABLE_CORE_DATA_EXCHANGE_cm55."
#endif
#if ENABLE_POWER_STATE_PUBLISHER_cm55
    #error "ENABLE_POWER_STATE_PUBLISHER_cm55 is obsolete. power_state_publisher module has been removed."
#endif

/* 核心数据交换模块开关 - 新版简化版数据交换模块 (基于 ipc_task 心跳测试) */
#define ENABLE_CORE_DATA_EXCHANGE_cm55      1   /* 启用 core_data_exchange 模块 (测试中) */

/* IPC 看门狗相关说明：
 * CM55 侧只需要发送心跳，由 CM33NS 侧的 IPC 看门狗监控
 * CM55 侧不需要单独配置 IPC 看门狗 */
#if ENABLE_CORE_DATA_EXCHANGE_cm55
    /* 心跳间隔配置 - 与 CM33NS 侧 IPC 看门狗超时时间匹配 */
    #define CM55_HEARTBEAT_INTERVAL_MS        5000  /* 心跳间隔：5秒 */
    
    /* IPC 看门狗测试模式 */
    #define IPC_WDOG_TEST_MODE_cm55             0   /* 设置为1启用测试：停止发送心跳，验证CM33NS是否会复位 */
    #if IPC_WDOG_TEST_MODE_cm55
        #warning "IPC Watchdog Test Mode Enabled! System will reset after 15s!"
    #endif
#endif

/* 系统功能开关 */
#define ENABLE_LONG_TIME_TO_SLEEP_FUNCTION       0   /* 启用延长时间才睡眠功能（屏幕超时自动关闭） */

/* 充电管理芯片选择宏定义 */
#define ENABLE_BQ25175_CHARGER      0   /* 启用 BQ25175 充电管理（当前使用） */
#define ENABLE_BQ25188_CHARGER      1   /* 启用 BQ25188 充电管理（开发中） */


// 确保两个充电管理芯片不同时启用
#if ENABLE_BQ25175_CHARGER && ENABLE_BQ25188_CHARGER
#error "Cannot enable both BQ25175 and BQ25188 chargers simultaneously"
#endif

#if ENABLE_BUTTON_DRIVER
#define ENABLE_20260113_BUTTON_HARDWARE 1 /*设置 1 就代表用新版本的按键驱动，否则就是旧版本的按键驱动*/
#endif

#if ENABLE_BQ27426_BATTERY
#define ENABLE_BQ27426_MONITOR_TASK 1    /* BQ27426电池监控任务：1=启用（5秒周期检查电压），0=禁用 */
#define ENABLE_BQ27426_LOG        0    /* BQ27426日志打印：1=启用，0=禁用（低电压关机时仍会打印警告） */
#endif

#if ENABLE_PPG_SENSOR
#define USE_VIRTUAL_PPG_DATA    /* 使用虚拟 PPG 数据（用于测试） */
#endif

#if ENABLE_LSM6DS3TR_SENSOR_CM55
#define ENABLE_LSM6DS3TR_READ_DATA 1//设置为 0 代表 task 里面不再打印测试数据，因为无意义
#define ENABLE_LSM6DS3TR_READ_DATA_IN_MAINSCREAN 1//设置 0 代表小红点首页不更新六轴数据
#define ENABLE_LSM6DS3TR_READ_STEP 0//main 里面的计步测试
#endif

//void set_ppg_mode_by_health_monitor(void);
/* 带参数的 PPG 模式设置函数（原版本） */
extern void set_ppg_mode_by_health_monitor_with_param(uint8_t mode);

/* 开关机时电机震动时间 */
#define MOTOR_VIBRATOR_AUTO_STOP_DELAY_MS   500    /**< 自动停止延时时间：500ms = 0.5 秒 */

#define ENABLE_CLOCK_MODE 0 /* 切换时钟来源，设置 0 代表用内部时钟，设置 1 代表用外部时钟 */

/* 看门狗调试开关 - 启用后会打印 WDT 计数器和运行时间 */
#define ENABLE_WATCHDOG_DEBUG_CM55         0   /* 设置为 1 启用看门狗调试打印（查看 WDT CNT 和运行秒数）*/

/* 显示屏亮度相关宏定义 */
#define DEFAULT_BRIGHTNESS_LEVEL            50     /**< 默认亮度级别：50% (范围 0-100) */

/*******************************************************************************
* 手动健康测量（SPO2 / HR）配置宏
*******************************************************************************/
/* SpO2 手动测量：检测到首值后，收集平均值的时长（秒） */
#define SPO2_MANUAL_AVG_COLLECTION_SECONDS      5

/* SpO2 手动测量：单次测量总超时（从进入测量页开始算，等首值阶段最多等这么久） */
#define SPO2_MANUAL_MEASUREMENT_TIMEOUT_SECONDS 30

/* SpO2 数据收集数组大小，必须 >= SPO2_MANUAL_AVG_COLLECTION_SECONDS */
#define SPO2_MANUAL_MAX_SAMPLES                 20

/* 编译期安全检查 */
#if SPO2_MANUAL_AVG_COLLECTION_SECONDS > SPO2_MANUAL_MAX_SAMPLES
    #error "SPO2_MANUAL_AVG_COLLECTION_SECONDS must not exceed SPO2_MANUAL_MAX_SAMPLES"
#endif

/* SpO2 手动测量：触摸松动进入暂停的阈值（秒） */
#define SPO2_MANUAL_TOUCH_LOOSE_PAUSE_SECONDS   1

/* SpO2 手动测量：暂停状态最大超时（秒），超过直接 Failed */
#define SPO2_MANUAL_PAUSE_TIMEOUT_SECONDS       20

/* HR 手动测量超时（秒） */
#define HR_MANUAL_MEASUREMENT_TIMEOUT_SECONDS   30

/*******************************************************************************
* Deepsleep 任务挂起控制宏
* 用于控制在进入 Deepsleep 状态时是否挂起相应的任务，以降低功耗
*******************************************************************************/
/* 主开关：启用 Deepsleep 任务挂起功能 */
#define ENABLE_DEEPSLEEP_TASK_SUSPEND       1

#if ENABLE_DEEPSLEEP_TASK_SUSPEND
/* 子开关：控制具体哪些任务在 Deepsleep 时被挂起 */
#define DEEPSLEEP_SUSPEND_BQ27426           1   /**< 挂起 BQ27426 电量计任务 */
#define DEEPSLEEP_SUSPEND_LSM6DS3TR         0   /**< 挂起 LSM6DS3TR 六轴传感器任务 */
#define DEEPSLEEP_SUSPEND_HEARTBEAT         0   /**< 挂起心跳调试任务 */
#define DEEPSLEEP_SUSPEND_STEP_COUNT        0   /**< 挂起步数统计任务 */
#define DEEPSLEEP_SUSPEND_PPG               0   /**< 停止 PPG 心率传感器任务 */
#define DEEPSLEEP_SUSPEND_AT_UART           0   /**< 挂起 AT UART 任务 (建议关闭，AT指令可能用于唤醒调试) */
#endif /* ENABLE_DEEPSLEEP_TASK_SUSPEND */

/*******************************************************************************
* 功耗模式选择宏 - 三选一
*******************************************************************************/
/* 
 * 功耗模式选择说明：
 * 1. POWER_MODE_HP_LP_ULP: HP -> LP -> ULP 三段式
 *    - 30秒无操作: HP -> LP (降低亮度，CPU降频)
 *    - 再10秒无操作: LP -> ULP (灭屏，CPU更低频率)
 * 
 * 2. POWER_MODE_HP_DEEPSLEEP: HP -> Deepsleep 直接跳转
 *    - 30秒无操作: HP -> Deepsleep (直接进入深度睡眠)
 *    - 唤醒后: Deepsleep -> HP
 * 
 * 3. POWER_MODE_HP_SCREEN_OFF: HP 模式下仅屏幕休眠
 *    - 30秒无操作: 仅关闭屏幕显示，CPU保持HP模式(400MHz)
 *    - 触摸屏幕: 立即亮屏恢复显示
 *    - 优点: 响应最快，无需切换功耗模式
 *    - 缺点: 功耗比LP/ULP/Deepsleep高
 */

/* 模式1: HP -> LP -> ULP 三段式（30秒HP→LP，再10秒LP→ULP）*/
//#define POWER_MODE_HP_LP_ULP        1

/* 模式2: HP -> Deepsleep 直接跳转（30秒HP→Deepsleep）*/

//#define POWER_MODE_HP_DEEPSLEEP     1



/* 模式3: HP 模式下仅屏幕休眠（30秒灭屏，触摸亮屏）*/
#define POWER_MODE_HP_SCREEN_OFF    1

/* 安全检查：三个宏不能同时定义多个 */
#if (defined(POWER_MODE_HP_LP_ULP) && defined(POWER_MODE_HP_DEEPSLEEP)) || \
    (defined(POWER_MODE_HP_LP_ULP) && defined(POWER_MODE_HP_SCREEN_OFF)) || \
    (defined(POWER_MODE_HP_DEEPSLEEP) && defined(POWER_MODE_HP_SCREEN_OFF))
    #error "Cannot define multiple power modes simultaneously"
#endif

/* 默认模式：如果没有定义任何宏，默认使用 HP_SCREEN_OFF 模式 */
#if !defined(POWER_MODE_HP_LP_ULP) && !defined(POWER_MODE_HP_DEEPSLEEP) && !defined(POWER_MODE_HP_SCREEN_OFF)
    #define POWER_MODE_HP_SCREEN_OFF    1
#endif

#endif

