/**
 * @file        ppg_config.h
 * @brief       PPG（光电容积脉搏波）传感器模块配置头文件
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2025-11-11
 *
 * @details     提供PPG传感器相关的配置宏定义
 *              用于控制PPG任务的运行模式和测试代码的启用
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-11-11    liangxiaohu     1.0.0     初始创建 - PPG配置分离
 * @endverbatim
 */

#ifndef PPG_CONFIG_H
#define PPG_CONFIG_H

#if defined(__cplusplus)
extern "C" {
#endif

/*******************************************************************************
 * 宏定义 - PPG测试模式选择
 * 注意：以下宏定义是互斥的，只能启用其中一个
 ******************************************************************************/

/*******************************************************************************
 * HRD算法版本选择
 * 说明：原厂提供不同版本的库，针对不同MCU架构优化
 * 
 * V307009_11: hard float, 适用于 CM55 (高性能浮点单元)
 * V307009_12: softfp, 适用于 CM33NS (兼容性好，当前默认)
 ******************************************************************************/
#ifndef PPG_ALG_HRD_VERSION_307009_11
#define PPG_ALG_HRD_VERSION_307009_11    11  /**< hard float, 适用于 CM55 */
#endif

#ifndef PPG_ALG_HRD_VERSION_307009_12
#define PPG_ALG_HRD_VERSION_307009_12    12  /**< softfp, 适用于 CM33NS (当前默认) */
#endif

/* 当前使用的HRD算法版本 - 修改此宏即可切换版本 */
#ifndef PPG_ALG_HRD_CURRENT_VERSION
#define PPG_ALG_HRD_CURRENT_VERSION    PPG_ALG_HRD_VERSION_307009_12
#endif

/*******************************************************************************
 * PPG任务模式选择 - 请确保只启用其中一个模式
 ******************************************************************************/

#ifndef PPG_TASK_MODE_RAW_DATA
#define PPG_TASK_MODE_RAW_DATA        1   /* 原始数据采集模式 */
#endif

#ifndef PPG_TASK_MODE_HRD_TEST
#define PPG_TASK_MODE_HRD_TEST        0   /* HRD算法测试模式 (基于test_library_HRD_V307009) - 使用新的 ppg_alg_test_hrd.c */
#endif

#ifndef PPG_TASK_MODE_HRD_ALGORITHM
#define PPG_TASK_MODE_HRD_ALGORITHM   0   /* HRD算法心率检测模式 (基于厂家示例) */
#endif

/*******************************************************************************
 * 调试和测试相关宏
 ******************************************************************************/

/* PPG传感器数据读取调试 */
#ifndef PPG_DEBUG_READ_RAW_DATA
#define PPG_DEBUG_READ_RAW_DATA       1   /* 启用PPG原始数据读取调试信息 */
#endif

/* HRD算法调试 */
#ifndef PPG_DEBUG_HRD_ALGORITHM
#define PPG_DEBUG_HRD_ALGORITHM       1   /* 启用HRD算法调试信息 */
#endif

/* PPG传感器状态调试 */
#ifndef PPG_DEBUG_SENSOR_STATUS
#define PPG_DEBUG_SENSOR_STATUS       0   /* 启用PPG传感器状态调试信息 */
#endif

/* PPG任务创建调试 */
#ifndef PPG_DEBUG_TASK_CREATION
#define PPG_DEBUG_TASK_CREATION       0   /* 启用PPG任务创建调试信息 */
#endif

/* PPG驱动调试打印开关 */
#ifndef PPG_DEBUG_DRV_INIT
#define PPG_DEBUG_DRV_INIT            1   /* 启用PPG驱动初始化调试信息 */
#endif

#ifndef PPG_DEBUG_DRV_START
#define PPG_DEBUG_DRV_START           1   /* 启用PPG驱动启动调试信息 */
#endif

/*******************************************************************************
 * 算法专用日志级别配置 (由 alg_log_control 管理)
 * 0: OFF, 1: RESULT (HR/SPO2), 2: DEBUG (Flow), 3: INTERNAL (Raw Data/Vars)
 ******************************************************************************/
#ifndef PPG_ALG_LOG_LEVEL
#define PPG_ALG_LOG_LEVEL             2   /* 提高到 DEBUG 级别以查看算法流程 */
#endif

#ifndef PPG_DEBUG_DRV_TASK
#define PPG_DEBUG_DRV_TASK            1   /* 启用PPG驱动任务调试信息 */
#endif

#ifndef PPG_DEBUG_DRV_COMM
#define PPG_DEBUG_DRV_COMM            1   /* 启用PPG驱动通信调试信息 */
#endif

#ifndef PPG_DEBUG_DRV_LED
#define PPG_DEBUG_DRV_LED             1   /* 启用PPG驱动LED调试信息 */
#endif

/*******************************************************************************
 * 性能和资源相关配置
 ******************************************************************************/

/* PPG数据队列大小 */
// #ifndef PPG_DATA_QUEUE_SIZE
// #define PPG_DATA_QUEUE_SIZE           16  /* PPG数据队列大小 */
// #endif

/* PPG任务堆栈大小 */
#ifndef PPG_TASK_STACK_SIZE
#define PPG_TASK_STACK_SIZE           2048 /* PPG任务堆栈大小 (words) */
#endif

/* PPG任务优先级 */
#ifndef PPG_TASK_PRIORITY
#define PPG_TASK_PRIORITY             (tskIDLE_PRIORITY + 3)  /* PPG任务优先级 */
#endif

/*******************************************************************************
 * 验证配置 - 确保只启用一种任务模式
 ******************************************************************************/
#if (PPG_TASK_MODE_RAW_DATA + PPG_TASK_MODE_HRD_TEST + PPG_TASK_MODE_HRD_ALGORITHM) != 1
#error "PPG任务模式配置错误：必须且只能启用一种PPG任务模式"
#endif

#if defined(__cplusplus)
}
#endif

#endif /* PPG_CONFIG_H */