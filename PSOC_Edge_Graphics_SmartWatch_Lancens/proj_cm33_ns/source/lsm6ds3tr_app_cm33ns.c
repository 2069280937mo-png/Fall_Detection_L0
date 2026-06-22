/*******************************************************************************
 * @file        lsm6ds3tr_app.c
 * @brief       LSM6DS3TR六轴传感器应用层实现
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-02-15
 *
 * @details     该文件实现LSM6DS3TR六轴传感器应用层功能，包括初始化、
 *              数据读取任务等。从 main.c 分离出来以保持主文件简洁。
 *              
 *              数据采集模式：
 *              - LSM6DS3TR以26Hz持续采集加速度数据
 *              - 数据存入环形缓冲区，供PPG任务和计步算法使用
 *              - PPG任务需要数据时直接读取缓冲区，不影响LSM6DS3TR采集
 * @note        依赖 lsm6ds3tr_adapter.h 提供的底层接口
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         修改日志
 * @verbatim
 *  日期          作者          版本      描述
 * ------------- --------------- --------- -------------------------------------
 *  2026-02-15  liangxiaohu     1.0.0     初始创建，从 main.c 分离
 *  2026-03-12  liangxiaohu     2.0.0     改为持续采集模式，使用环形缓冲区
 * @endverbatim
 ******************************************************************************/

/*******************************************************************************
 * Header Files
 ******************************************************************************/
#include <stdio.h>
#include <FreeRTOS.h>
#include <task.h>
#include "lsm6ds3tr_app_cm33ns.h"
#include "lsm6ds3tr_adapter.h"
#include "main.h"

/* 跌倒检测算法接口 */
#if ENABLE_FALL_ALGORITHM_cm33ns
#include "fall_algorithm_app_cm33ns.h"
#endif

/* 传感器数据共享 - 将步数写入 SRAM 供 CM55 读取 */
#include "sensor_data_writer_cm33ns.h"

/* 步数历史管理 */
/* 步数历史管理已移至 CM55，CM33-NS 只更新实时数据 */

/* 定义使用cm33ns专用的日志系统 */
#define LSM6DS3TR_USE_CM33NS_LOG_CONTROL
#include "log_control_cm33ns.h"

/*******************************************************************************
 * Macros
 ******************************************************************************/

/*******************************************************************************
 * Global Variables
 ******************************************************************************/
/* 任务句柄 - 在头文件中声明为extern */
TaskHandle_t lsm6ds3tr_task_handle = NULL;

/*******************************************************************************
 * Function Prototypes
 ******************************************************************************/
static void lsm6ds3tr_task(void *pvParameters);

/*******************************************************************************
 * Function Definitions
 ******************************************************************************/

/**
 * @fn          cy_rslt_t lsm6ds3tr_app_init(void)
 *******************************************************************************
 * @brief       初始化LSM6DS3TR六轴传感器应用
 * @details     完成以下初始化步骤：
 *              1. 调用lsm6ds3tr_c_hia_init()初始化LSM6DS3TR传感器
 *              2. 创建LSM6DS3TR数据读取任务
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - 其他值 : 失败错误码
 * @note        仅在 ENABLE_LSM6DS3TR_SENSOR=1 时执行
 * @see         lsm6ds3tr_c_hia_init(), lsm6ds3tr_task()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-15
 *******************************************************************************/
cy_rslt_t lsm6ds3tr_app_init(void)
{
#ifdef ENABLE_LSM6DS3TR_SENSOR_cm33ns
    BaseType_t task_result;

    LOG_INFO_CM33NS("[CM33-NS] Initializing LSM6DS3TR-C six-axis sensor...");

    /* 初始化LSM6DS3TR传感器 */
    lsm6ds3tr_c_hia_init();

#if ENABLE_FALL_ALGORITHM_cm33ns
    /* 初始化跌倒检测算法(依赖LSM6DS3TR数据) */
    fall_algorithm_app_init();
#endif

    /* 创建LSM6DS3TR数据读取任务 */
    task_result = xTaskCreate(
        lsm6ds3tr_task,
        "LSM6DS3TR",
        LSM6DS3TR_TASK_STACK_SIZE,
        NULL,
        LSM6DS3TR_TASK_PRIORITY,
        &lsm6ds3tr_task_handle
    );

    if (pdPASS != task_result)
    {
        LOG_ERROR_CM33NS("[CM33-NS] ERROR: Failed to create LSM6DS3TR task");
        return CY_RSLT_TYPE_ERROR;
    }

    LOG_INFO_CM33NS("[CM33-NS] LSM6DS3TR six-axis sensor initialized successfully");
    return CY_RSLT_SUCCESS;
#else
    LOG_INFO_CM33NS("[CM33-NS] LSM6DS3TR sensor disabled via macro");
    return CY_RSLT_SUCCESS;
#endif
}

/**
 * @fn          TaskHandle_t lsm6ds3tr_app_get_task_handle(void)
 *******************************************************************************
 * @brief       获取LSM6DS3TR任务句柄
 * @return      任务句柄，如果任务未创建则返回NULL
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-15
 *******************************************************************************/
TaskHandle_t lsm6ds3tr_app_get_task_handle(void)
{
#ifdef ENABLE_LSM6DS3TR_SENSOR_cm33ns
    return lsm6ds3tr_task_handle;
#else
    return NULL;
#endif
}

/**
 * @fn          void lsm6ds3tr_task(void *pvParameters)
 *******************************************************************************
 * @brief       LSM6DS3TR数据读取任务
 * @details     FreeRTOS任务函数，以50Hz持续采集加速度数据：
 *              1. 等待数据就绪中断
 *              2. 读取加速度数据
 *              3. 写入环形缓冲区
 *              4. 计步算法处理（如果启用）
 *              
 *              PPG任务需要数据时，直接从环形缓冲区读取，不需要与
 *              此任务交互，实现解耦。
 * @param[in]   pvParameters  FreeRTOS任务参数 (未使用)
 * @return      无 (任务永不退出)
 * @note        仅在 ENABLE_LSM6DS3TR_SENSOR_cm33ns=1 时运行
 *              ODR=50Hz，每约20ms采集一个样本
 * @see         lsm6ds3tr_c_hia_wait_data_ready(), lsm6ds3tr_acc_buffer_write()
 * @since       v2.0.0
 * @author      liangxiaohu
 * @date        2026-03-12
 *******************************************************************************/
static void lsm6ds3tr_task(void *pvParameters)
{
#ifdef ENABLE_LSM6DS3TR_SENSOR_cm33ns
    (void)pvParameters;
    
    LOG_INFO_CM33NS("[LSM6DS3TR] Task started - Continuous 50Hz data collection");
    LOG_DEBUG_CM33NS("[LSM6DS3TR] Step counter macro = %d", ENABLE_LSM6DS3TR_READ_STEP_cm33ns);

#if ENABLE_LSM6DS3TR_READ_STEP_cm33ns
    uint16_t steps = 0;
    uint32_t step_print_counter = 0;

    LOG_INFO_CM33NS("[LSM6DS3TR] Initializing step counter functionality...");
    LOG_DEBUG_CM33NS("[LSM6DS3TR] Config params: threshold=0x%02X, min_ths=0x%02X, min_step=0x%02X, latency=0x%02X",
           0x1E, 0x1E, 0x06, 0x0D);
    
    /* 
     * 【架构说明】步数历史管理已移至 CM55
     * CM33-NS 只负责：
     * 1. 从传感器读取实时步数
     * 2. 写入 SRAM 实时数据区 (sensor_data_update_steps)
     * CM55 负责：
     * 1. 从实时区读取步数
     * 2. 维护 7 天历史记录
     * 3. 保存到 Flash
     */
    LOG_INFO_CM33NS("[LSM6DS3TR] Step history managed by CM55, CM33-NS only updates real-time data");
    
    int32_t step_ret = lsm6ds3tr_configure_step_counter(
        0x1E,   /* threshold (ths_min): 峰值检测阈值 = 30，写入 CONFIG_PEDO_THS_MIN */
        0x1E,   /* min_threshold: 无独立寄存器，与 threshold 同值作为辅助校验 */
        0x06,   /* min_step (deb_step): 恢复 ST 出厂默认值 6 */
        0x0D    /* latency (deb_time): 恢复 ST 出厂默认值 13 (1040ms) */
    );
    if(step_ret == 0)
    {
        LOG_INFO_CM33NS("[LSM6DS3TR] Step counter configured OK!");
        step_ret = lsm6ds3tr_step_counter_enable();
        if(step_ret == 0)
        {
            LOG_INFO_CM33NS("[LSM6DS3TR] Step counter ENABLED successfully!");
            /* 读取初始步数 */
            step_ret = lsm6ds3tr_read_step_counter(&steps);
            if(step_ret == 0)
            {
                LOG_INFO_CM33NS("[LSM6DS3TR] Initial step count: %u", steps);
            }
            else
            {
                LOG_WARNING_CM33NS("[LSM6DS3TR] WARN: Failed to read initial step count (err=%ld)", step_ret);
            }
        }
        else
        {
            LOG_ERROR_CM33NS("[LSM6DS3TR] ERROR: Failed to enable step counter (error: %ld)", step_ret);
        }
    }
    else
    {
        LOG_ERROR_CM33NS("[LSM6DS3TR] ERROR: Failed to configure step counter (error: %ld)", step_ret);
    }
#endif /* ENABLE_LSM6DS3TR_READ_STEP_cm33ns */

    /* 清空环形缓冲区，准备开始采集 */
    lsm6ds3tr_acc_buffer_clear();
    
    uint32_t sample_count = 0;
    uint32_t debug_print_counter = 0;

    uint32_t timeout_count = 0;
    
    for(;;)
    {
        /* 等待数据就绪（中断驱动，50Hz约20ms一次） */
        bool data_ready = lsm6ds3tr_c_hia_wait_data_ready(100);
        
        if (data_ready)
        {
            timeout_count = 0;  /* 重置超时计数 */
            int16_t acc[3];
            
            /* 读取加速度数据 */
            uint8_t result = lsm6ds3tr_c_hia_read_raw(acc);
            if (result & 0x01)
            {
                /* 写入环形缓冲区（供PPG任务使用） */
                lsm6ds3tr_acc_buffer_write(acc);
                sample_count++;
                
#if ENABLE_FALL_ALGORITHM_cm33ns
                /* 同时输入到跌倒检测算法 */
                uint32_t current_timestamp = xTaskGetTickCount() * portTICK_PERIOD_MS;
                fall_algorithm_input_data(acc, current_timestamp);
#endif
                
#if ENABLE_LSM6DS3TR_DEBUG_PRINT_cm33ns
                /* 每100个样本打印一次调试信息 */
                debug_print_counter++;
                if (debug_print_counter >= 100)
                {
                    LOG_DEBUG_CM33NS("[LSM6DS3TR] Accel [raw]: X=%d, Y=%d, Z=%d (total: %lu)",
                           acc[0], acc[1], acc[2], sample_count);
                    debug_print_counter = 0;
                }
#endif
            }
        }
        else
        {
            /* 超时 - 中断可能未触发 */
            timeout_count++;
            if (timeout_count % 50 == 0)  /* 每5秒打印一次 */
            {
                LOG_WARNING_CM33NS("[LSM6DS3TR] Warning: No interrupt for %lu times (irq sem=%p)", 
                       timeout_count, lsm6ds3tr_c_hia_get_sem());
            }
            
            /* 如果连续超时超过100次(10秒)，尝试轮询读取 */
            if (timeout_count > 100)
            {
                LOG_WARNING_CM33NS("[LSM6DS3TR] Falling back to polling mode");
                int16_t acc[3];
                uint8_t result = lsm6ds3tr_c_hia_read_raw(acc);
                if (result & 0x01)
                {
                    /* 写入环形缓冲区（供PPG任务使用） */
                    lsm6ds3tr_acc_buffer_write(acc);
                    sample_count++;
                    
#if ENABLE_FALL_ALGORITHM_cm33ns
                    /* 同时输入到跌倒检测算法 */
                    uint32_t current_timestamp = xTaskGetTickCount() * portTICK_PERIOD_MS;
                    fall_algorithm_input_data(acc, current_timestamp);
#endif
                    
                    LOG_DEBUG_CM33NS("[LSM6DS3TR] Polling read: X=%d, Y=%d, Z=%d",
                           acc[0], acc[1], acc[2]);
                }
                timeout_count = 0;
            }
        }
        
#if ENABLE_LSM6DS3TR_READ_STEP_cm33ns
        /* 每约1秒读取一次步数（52个样本） */
        step_print_counter++;
        if (step_print_counter >= 52)
        {
            int32_t step_ret = lsm6ds3tr_read_step_counter(&steps);
            if(step_ret == 0)
            {
                #if ENABLE_LSM6DS3TR_DEBUG_STEP_PRINT_cm33ns
                LOG_DEBUG_CM33NS("[LSM6DS3TR] Step Count: %u", steps);
                #endif
                /* 将步数写入 SRAM 共享区，供 CM55 读取显示 */
                sensor_data_update_steps((uint32_t)steps);
                
            }
            step_print_counter = 0;
        }
#endif /* ENABLE_LSM6DS3TR_READ_STEP_cm33ns */

        /* 短暂延时，让出CPU给其他任务 */
        /* 注意：实际数据采集由中断驱动，这里的延时只是避免任务占用100% CPU */
        vTaskDelay(pdMS_TO_TICKS(1));
    }
#else
    /* 当传感器被禁用时，任务简单地无限循环 */
    for(;;)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
#endif /* ENABLE_LSM6DS3TR_SENSOR_cm33ns */
}

/* [] END OF FILE */
