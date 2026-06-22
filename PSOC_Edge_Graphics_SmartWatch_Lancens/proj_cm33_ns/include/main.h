/*******************************************************************************
 * @file        main.h
 * @brief       CM33 非安全核心主程序头文件
 * @author      liangxiaohu
 * @version     1.0.3
 * @date        2026-02-28
 *
 * @details     该文件定义了 CM33 非安全核心主程序的宏开关
 *              包括 I2C 控制器、LSM6DS3TR 六轴传感器等功能模块
 * @note        通过宏定义控制各功能模块的启用/禁用
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         修改日志
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-02-15  liangxiaohu     1.0.0     初始创建，从 CM55 独立出来
 *  2026-02-16  liangxiaohu     1.0.1     统一宏命名格式为 MODULE_FEATURE_cm33ns
 *  2026-02-28  liangxiaohu     1.0.2     新增 core_data_exchange 模块开关
 *  2026-03-04  liangxiaohu     1.0.3     新增 UART 时钟同步和时钟监控模块开关
 * @endverbatim
 ******************************************************************************/

#ifndef MAIN_H
#define MAIN_H

#include <stdint.h>

/*******************************************************************************
* 日志级别控制宏
* 在 main.h 中修改此宏即可控制日志级别，避免修改 main.c
*******************************************************************************/
#include "log_control_cm33ns.h"
#define MAIN_LOG_LEVEL_CM33NS    LOG_LEVEL_OFF_CM33NS    /* 可选: LOG_LEVEL_OFF_CM33NS, LOG_LEVEL_ERROR_CM33NS, LOG_LEVEL_WARN_CM33NS, LOG_LEVEL_INFO_CM33NS, LOG_LEVEL_DEBUG_CM33NS, LOG_LEVEL_VERBOSE_CM33NS */

/*******************************************************************************
* Feature Enable Flags
*******************************************************************************/

/* Hibernate 外设关闭修复方案开关 */
#define ENABLE_HIBERNATE_SHUTDOWN   1   /* 1=启用: CM33侧注册Hibernate回调、关闭PPG/IMU/I2C/任务/中断, 0=禁用(回退到旧逻辑) */

/* 看门狗功能开关 */
#define ENABLE_WATCHDOG_cm33ns             1   /* 启用看门狗功能 (CM33-NS 专用版)，默认关闭 */
#if ENABLE_WATCHDOG_cm33ns
/* 看门狗复位测试开关 */
#define ENABLE_WATCHDOG_RESET_TEST         0   /* 启用看门狗复位测试：设置为 1 后，系统将在 20 秒后停止喂狗并复位，用于验证看门狗功能 */
#endif

/* I2C 控制器开关 */
#define ENABLE_I2C_PERIPHERALS_cm33ns      1   /* 启用 I2C 总线控制器 (SCB5:电池/充电, SCB8: LSM6DS3TR/MMC5603NJ) (CM33-NS 专用版) */
#if ENABLE_I2C_PERIPHERALS_cm33ns
    /* LSM6DS3TR 六轴传感器开关 */
    #define ENABLE_LSM6DS3TR_SENSOR_cm33ns     1   /* 启用 LSM6DS3TR 六轴传感器 (CM33-NS 专用版) */

    #if ENABLE_LSM6DS3TR_SENSOR_cm33ns
        #define ENABLE_LSM6DS3TR_READ_DATA_cm33ns  1   /* 启用数据读取功能 (CM33-NS 专用版) */
        #define ENABLE_LSM6DS3TR_READ_STEP_cm33ns  1   /* 启用计步器功能 (CM33-NS 专用版) */
        #define ENABLE_LSM6DS3TR_DEBUG_PRINT_cm33ns 0   /* 启用数据打印调试 (每100个样本打印一次) */
        #define ENABLE_LSM6DS3TR_DEBUG_STEP_PRINT_cm33ns 0
    #endif

    /* 磁力传感器开关 */
    //#define ENABLE_MMC5603NJ_SENSOR_cm33ns     0   /* 启用 MMC5603NJ 磁力传感器 (CM33-NS 专用版) */

    /* I2C Finder 任务开关 */
    #define ENABLE_I2C_FINDER_TASK_cm33ns      0   /* 启用 I2C Finder 任务 (查找 I2C 设备地址) (CM33-NS 专用版) */

    /* PPG 心率传感器开关 */
    #define ENABLE_PPG_SENSOR_cm33ns           1   /* 启用 PPG 心率传感器 (CM33-NS 专用版) */
    #if ENABLE_PPG_SENSOR_cm33ns
        /* 虚拟数据测试开关 */
        //#define USE_VIRTUAL_PPG_DATA_cm33ns     /* 使用虚拟 PPG 数据（用于测试） */

        /* PPG 触摸检测阈值：用于判断手表是否接触人体
         * 影响手动/自动心率、血氧测量时的佩戴检测
         * 可根据实际佩戴情况调整，数值越小检测越灵敏 */
        #define PPG_TOUCH_VALUE_THRESHOLD       6000    /* touch_value >= 此值认为已佩戴 */
    #endif

    /* PPG HRD 算法库测试开关 - 用于验证新库兼容性 */
    #define ENABLE_PPG_HRD_TEST_cm33ns         0   /* 启用 PPG HRD 算法库测试 (CM33-NS 专用版) */
    #if ENABLE_PPG_HRD_TEST_cm33ns
        /* 注：此测试不需要 ENABLE_PPG_SENSOR_cm33ns = 1，独立运行 */
    #endif
#endif
/* CM33-NS 专用日志控制系统初始化开关 */
#define ENABLE_LOG_CONTROL_INIT_cm33ns     1	/* 启用 CM33-NS 专用日志控制系统初始化 */

/* RRAM 共享存储模块初始化开关 */
#define ENABLE_RRAM_SHARED_STORAGE_cm33ns  0   /* 启用 RRAM 共享存储模块初始化 (用于 CM33-CM55 双核通信) */

/* IPC 握手功能开关 */
#define ENABLE_IPC_HANDSHAKE_cm33ns        0   /* 启用 IPC 握手功能 (用于 CM33-CM55 双核通信) - 旧版，已废弃 */

/* IPC 任务功能开关 - 已删除，启用将触发编译错误 */
#define ENABLE_IPC_TASK_cm33ns 0
#if ENABLE_IPC_TASK_cm33ns
    #error "ENABLE_IPC_TASK_cm33ns is obsolete. ipc_task module has been removed. Use ENABLE_CORE_DATA_EXCHANGE_cm33ns."
#endif

/* 数据交换模块开关 - 已删除，启用将触发编译错误 */
#define ENABLE_DATA_EXCHANGE_cm33ns 0
#define ENABLE_POWER_STATE_SUBSCRIBER_cm33ns 0
#if ENABLE_DATA_EXCHANGE_cm33ns
    #error "ENABLE_DATA_EXCHANGE_cm33ns is obsolete. data_exchange module has been removed. Use ENABLE_CORE_DATA_EXCHANGE_cm33ns."
#endif
#if ENABLE_POWER_STATE_SUBSCRIBER_cm33ns
    #error "ENABLE_POWER_STATE_SUBSCRIBER_cm33ns is obsolete. power_state_subscriber module has been removed."
#endif

/* 核心数据交换模块开关 - 新版简化版数据交换模块 (基于 ipc_task 心跳测试) */
#define ENABLE_CORE_DATA_EXCHANGE_cm33ns      1   /* 启用 core_data_exchange 模块 (测试中) */

/* 用户数据存储模块开关 - 用于健康数据 Flash 存储 */
#define ENABLE_USER_DATA_STORAGE              1   /* 启用用户数据存储模块 (心率/血氧历史数据存储到 Flash)

/* UART 时钟同步开关 - 解决 CM33 UART 乱码问题 */
#if ENABLE_CORE_DATA_EXCHANGE_cm33ns
    #define ENABLE_UART_CLOCK_SYNC_cm33ns       0   /* 启用 UART 时钟同步 (依赖 core_data_exchange) */
#endif

/* 时钟监控任务开关 - 用于诊断时钟问题 */
#define ENABLE_CLOCK_MONITOR_cm33ns           0   /* 启用时钟监控任务 (调试用途) */

/* IPC 看门狗开关 - 监控 CM55 心跳状态 */
#if ENABLE_CORE_DATA_EXCHANGE_cm33ns
    #define ENABLE_IPC_WATCHDOG_cm33ns          1   /* 启用 IPC 看门狗 (依赖 core_data_exchange) */
    #if ENABLE_IPC_WATCHDOG_cm33ns
        /* IPC 看门狗配置 */
        #define IPC_WATCHDOG_TIMEOUT_SEC        15  /* 超时时间：15秒（3个心跳周期） */
        #define IPC_WATCHDOG_DEBUG_ENABLE       1   /* 启用调试日志 */
    #endif
#endif

/* 蓝牙功能开关 */
//#define ENABLE_BLUETOOTH_cm33ns            1   /* 启用蓝牙功能 (CM33-NS 专用版) */

/* Wi-Fi 功能开关 */
//#define ENABLE_WIFI_cm33ns                 1   /* 启用 Wi-Fi 功能 (CM33-NS 专用版) */

/* CM55 启动开关 */
#define ENABLE_CM55_BOOT_cm33ns            1   /* 启用 CM55 启动 (CM33-NS 专用版) */

/* 电机震动模块开关 */
#define ENABLE_MOTOR_VIBRATOR_cm33ns       0   /* 启用电机震动模块 (CM33-NS 专用版) */
#if ENABLE_MOTOR_VIBRATOR_cm33ns
    /* 开关机时电机震动时间 */
    #define MOTOR_VIBRATOR_AUTO_STOP_DELAY_MS   500    /**< 自动停止延时时间：500ms = 0.5 秒 */
#endif

/* 内存监控任务开关 */
#define ENABLE_MEM_MONITOR_cm33ns          0   /* 启用内存监控任务 (周期性打印堆和任务栈使用情况) */
                                    /* 注意：开启本宏时，需同时开启 FreeRTOSConfig.h 中的
                                     * configGENERATE_RUN_TIME_STATS 和
                                     * configUSE_STATS_FORMATTING_FUNCTIONS */

/*******************************************************************************
* 自动健康监测（SPO2 / HR）配置宏
*******************************************************************************/
/* 自动血氧测量间隔（秒） */
#define AUTO_SPO2_INTERVAL_S            1800    /* 30分钟 */

/* 自动血氧测量：等首值超时（秒），跟随手动配置 */
#define AUTO_SPO2_TIMEOUT_S             45

/* 自动血氧测量：出首值后收集时长（秒） */
#define AUTO_SPO2_COLLECTION_S          5

/* 自动血氧测量数据收集数组大小，必须 >= AUTO_SPO2_COLLECTION_S */
#define AUTO_SPO2_MAX_SAMPLES           20

/* 编译期安全检查 */
#if AUTO_SPO2_COLLECTION_S > AUTO_SPO2_MAX_SAMPLES
    #error "AUTO_SPO2_COLLECTION_S must not exceed AUTO_SPO2_MAX_SAMPLES"
#endif

/* 自动血氧测量：连续未佩戴提前退出阈值（秒） */
#define AUTO_SPO2_NO_TOUCH_EXIT_S       5

/* 自动血氧监测功能开关：0=禁用，1=启用（与CM55侧统一宏名） */
#define ENABLE_AUTO_SPO2_cm55           0

/* 自动心率测量间隔（秒） */
#define AUTO_HR_INTERVAL_S              120     /* 2分钟 */

/* 自动心率测量时长（秒） */
#define AUTO_HR_DURATION_S              60      /* 1分钟 */

/* 跌倒检测算法开关 */
#define ENABLE_FALL_ALGORITHM_cm33ns       1   /* 启用跌倒检测算法 (CM33-NS 专用版) */
#if ENABLE_FALL_ALGORITHM_cm33ns
    /* 跌倒检测相关配置 */
    #define FALL_ALGORITHM_TASK_PRIORITY        (tskIDLE_PRIORITY + 3)
    #define FALL_ALGORITHM_TASK_STACK_SIZE      (1024 * 60)  /* 60KB，参考feature分支配置避免栈溢出 */
    #define FALL_ALGORITHM_SAMPLE_RATE_HZ       50   /* 与LSM6DS3TR采样率一致 */
    
    /* 跌倒检测调试开关 */
    #define FALL_ALGORITHM_DEBUG_PRINT_cm33ns   1   /* 启用跌倒检测调试打印 */
    
    /* 跌倒事件上报开关 */
    #define FALL_ALGORITHM_REPORT_TO_CM55       1   /* 跌倒事件上报给CM55 */
#endif

#endif // MAIN_H

