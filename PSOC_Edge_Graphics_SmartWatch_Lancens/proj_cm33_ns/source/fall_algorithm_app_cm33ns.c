/*******************************************************************************
 * @file        fall_algorithm_app_cm33ns.c
 * @brief       跌倒检测算法应用层实现 (CM33-NS 专用版)
 * @author      kimi
 * @version     1.0.0
 * @date        2026-03-24
 *
 * @details     该文件实现跌倒检测算法在CM33-NS上的应用层功能
 *              
 *              工作流程：
 *              1. LSM6DS3TR以50Hz采集加速度数据
 *              2. lsm6ds3tr_task()将数据写入环形缓冲区
 *              3. lsm6ds3tr_task()同时调用fall_algorithm_input_data()输入数据
 *              4. fall_algorithm_input_data()调用fall_pipeline_step()处理数据
 *              5. 检测到跌倒时，通过回调或IPC上报给CM55
 *
 * @note        依赖fall-algorithm-features模块的pipeline实现
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         修改日志
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-03-24    kimi            1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

/*******************************************************************************
 *                              头文件
 ******************************************************************************/
#include <stdio.h>
#include <string.h>
#include <math.h>

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "queue.h"

#include "fall_algorithm_app_cm33ns.h"
#include "main.h"

/* SRAM数据写入模块 - 用于向CM55上报跌倒事件 */
#include "sensor_data_writer_cm33ns.h"
/* 注意：跌倒事件通过回调机制上报，后续可添加专门的IPC通道 */

/* 跌倒算法pipeline头文件 - 只在启用时包含 */
#ifdef ENABLE_FALL_ALGORITHM_cm33ns
#include "fall_pipeline.h"
#include "imu_sample.h"
#endif

/*******************************************************************************
 *                              默认宏定义(当功能禁用时使用)
 ******************************************************************************/
#ifndef ENABLE_FALL_ALGORITHM_cm33ns
    #define ENABLE_FALL_ALGORITHM_cm33ns        0
#endif

#if !ENABLE_FALL_ALGORITHM_cm33ns
    #ifndef FALL_ALGORITHM_TASK_PRIORITY
        #define FALL_ALGORITHM_TASK_PRIORITY        (tskIDLE_PRIORITY + 2)
    #endif
    #ifndef FALL_ALGORITHM_TASK_STACK_SIZE
        #define FALL_ALGORITHM_TASK_STACK_SIZE      (1024)
    #endif
    #ifndef FALL_ALGORITHM_SAMPLE_RATE_HZ
        #define FALL_ALGORITHM_SAMPLE_RATE_HZ       50
    #endif
    #ifndef FALL_ALGORITHM_DEBUG_PRINT_cm33ns
        #define FALL_ALGORITHM_DEBUG_PRINT_cm33ns   0
    #endif
    #ifndef FALL_ALGORITHM_REPORT_TO_CM55
        #define FALL_ALGORITHM_REPORT_TO_CM55       0
    #endif
#endif

/*******************************************************************************
 *                              宏定义
 ******************************************************************************/

/* 调试日志宏 */
#if FALL_ALGORITHM_DEBUG_PRINT_cm33ns
    #define FALL_DBG_PRINT(fmt, ...)    printf("[FALL-ALG] " fmt "\r\n", ##__VA_ARGS__)
#else
    #define FALL_DBG_PRINT(fmt, ...)    ((void)0)
#endif

/* 跌倒检测处理间隔(毫秒) - 与50Hz对应 */
#define FALL_ALGORITHM_PROCESS_INTERVAL_MS  (1000 / FALL_ALGORITHM_SAMPLE_RATE_HZ)

/* 队列深度 - 约380ms缓冲(26Hz, 10 samples) */
#define FALL_QUEUE_DEPTH                    30

/* 队列满时的处理策略: 0=丢弃最新, 1=覆盖最旧 */
#define FALL_QUEUE_OVERWRITE_OLD            1

/*******************************************************************************
 *                            全局变量
 ******************************************************************************/

/* 跌倒检测任务句柄 */
static TaskHandle_t fall_algorithm_task_handle = NULL;

/* 跌倒检测运行状态 */
static volatile bool fall_algorithm_running = false;

/* 回调函数 */
static fall_detection_cb_cm33ns_t fall_detection_callback = NULL;

/* 回调函数互斥锁 */
static SemaphoreHandle_t callback_mutex = NULL;
//跌倒检测算法互斥锁
static SemaphoreHandle_t pipeline_mutex = NULL;


/* FreeRTOS队列 - 生产者(lsm6ds3tr_task) -> 消费者(fall_algorithm_task) */
static QueueHandle_t fall_queue = NULL;

/* 队列统计信息 */
static volatile uint32_t queue_send_count = 0;
static volatile uint32_t queue_drop_count = 0;
static volatile uint32_t queue_recv_count = 0;

/* 跌倒状态 */
static volatile bool fall_detected = false;
static volatile uint32_t fall_timestamp_ms = 0;

/*******************************************************************************
 *                          函数声明
 ******************************************************************************/
static void fall_algorithm_task(void *pvParameters);

/*******************************************************************************
 *                          函数实现
 ******************************************************************************/

/**
 * @fn          cy_rslt_t fall_algorithm_app_init(void)
 *******************************************************************************
 * @brief       初始化跌倒检测算法应用 (CM33-NS 专用版)
 *******************************************************************************/
cy_rslt_t fall_algorithm_app_init(void)
{
#ifdef ENABLE_FALL_ALGORITHM_cm33ns
    BaseType_t task_result;

    printf("[FALL-ALG] Initializing fall detection algorithm (Async Queue Mode)...\r\n");

    /* 创建队列 - 生产者消费者模式 */
    if (fall_queue == NULL) {
        fall_queue = xQueueCreate(FALL_QUEUE_DEPTH, sizeof(imu_sample_t));
        if (fall_queue == NULL) {
            printf("[FALL-ALG] ERROR: Failed to create sample queue\r\n");
            return CY_RSLT_TYPE_ERROR;
        }
        printf("[FALL-ALG] Queue created: depth=%d, item_size=%d\r\n", 
               FALL_QUEUE_DEPTH, (int)sizeof(imu_sample_t));
    }

    /* 创建回调互斥锁 */
    if (callback_mutex == NULL) {
        callback_mutex = xSemaphoreCreateMutex();
        if (callback_mutex == NULL) {
            printf("[FALL-ALG] ERROR: Failed to create callback mutex\r\n");
            return CY_RSLT_TYPE_ERROR;
        }
    }

    /* 创建 Pipeline 互斥锁 */
    if (pipeline_mutex == NULL) 
    {
        pipeline_mutex = xSemaphoreCreateMutex();
        if (pipeline_mutex == NULL) 
        {
            printf("[FALL-ALG] ERROR: Failed to create pipeline mutex\r\n");
            return CY_RSLT_TYPE_ERROR;
        }
        printf("[FALL-ALG] Pipeline mutex created\r\n");
    }

    /* 初始化跌倒检测pipeline */
    fall_pipeline_init();
    printf("[FALL-ALG] Pipeline initialized\r\n");
    // FALL_DBG_PRINT("Pipeline initialized");

    /* 创建跌倒检测处理任务 */
    task_result = xTaskCreate(
        fall_algorithm_task,
        "FallAlg",
        FALL_ALGORITHM_TASK_STACK_SIZE,
        NULL,
        FALL_ALGORITHM_TASK_PRIORITY,
        &fall_algorithm_task_handle
    );

    if (pdPASS != task_result)
    {
        printf("[FALL-ALG] ERROR: Failed to create fall algorithm task\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    fall_algorithm_running = true;
    printf("[FALL-ALG] Fall detection algorithm initialized successfully\r\n");
    return CY_RSLT_SUCCESS;
#else
    printf("[FALL-ALG] Fall detection algorithm disabled via macro\r\n");
    return CY_RSLT_SUCCESS;
#endif
}

/**
 * @fn          cy_rslt_t fall_algorithm_app_deinit(void)
 *******************************************************************************
 * @brief       反初始化跌倒检测算法应用
 *******************************************************************************/
cy_rslt_t fall_algorithm_app_deinit(void)
{
#ifdef ENABLE_FALL_ALGORITHM_cm33ns
    printf("[FALL-ALG] Deinitializing fall detection algorithm...\r\n");

    fall_algorithm_running = false;

    /* 删除任务 */
    if (fall_algorithm_task_handle != NULL) {
        vTaskDelete(fall_algorithm_task_handle);
        fall_algorithm_task_handle = NULL;
    }

    /* 释放队列 */
    if (fall_queue != NULL) {
        vQueueDelete(fall_queue);
        fall_queue = NULL;
    }

    if (callback_mutex != NULL) {
        vSemaphoreDelete(callback_mutex);
        callback_mutex = NULL;
    }

    /* 清除回调 */
    fall_detection_callback = NULL;

    /* 清除状态 */
    fall_detected = false;
    fall_timestamp_ms = 0;
    
    /* 重置队列统计 */
    queue_send_count = 0;
    queue_drop_count = 0;
    queue_recv_count = 0;

    printf("[FALL-ALG] Fall detection algorithm deinitialized\r\n");
    return CY_RSLT_SUCCESS;
#else
    return CY_RSLT_SUCCESS;
#endif
}

/**
 * @fn          bool fall_algorithm_input_data(int16_t *acc_data, uint32_t timestamp_ms)
 *******************************************************************************
 * @brief       输入加速度数据到跌倒检测算法
 * @details     此函数由LSM6DS3TR任务调用，以26Hz频率输入数据
 *******************************************************************************/
/* 输入数据计数器 - 用于调试 */
static uint32_t input_data_count = 0;

bool fall_algorithm_input_data(int16_t *acc_data, uint32_t timestamp_ms)
{
#ifdef ENABLE_FALL_ALGORITHM_cm33ns
    input_data_count++;
    
    if (!fall_algorithm_running) {
        return false;
    }
    
    if (fall_queue == NULL) {
        return false;
    }

    /* 构建样本 */
    imu_sample_t sample;
    sample.ax = acc_data[0];
    sample.ay = acc_data[1];
    sample.az = acc_data[2];
    sample.ts = timestamp_ms;

    /* 生产者: 非阻塞方式发送到队列 */
    BaseType_t result = xQueueSend(fall_queue, &sample, 0);
    
    if (result == pdPASS) {
        queue_send_count++;
        return true;
    } else {
        /* 队列满 - 根据策略处理 */
        queue_drop_count++;
        
#if FALL_QUEUE_OVERWRITE_OLD
        /* 覆盖最旧的样本 */
        imu_sample_t dummy;
        if (xQueueReceive(fall_queue, &dummy, 0) == pdPASS) {
            if (xQueueSend(fall_queue, &sample, 0) == pdPASS) {
                queue_send_count++;
                /* 每100次打印一次警告，避免刷屏 */
                if (queue_drop_count % 100 == 0) {
                    printf("[FALL-ALG] WARNING: Queue overflow, dropped old sample (total drops: %lu)\r\n", 
                           queue_drop_count);
                }
                return true;
            }
        }
#endif
        /* 丢弃最新样本 */
        if (queue_drop_count % 100 == 0) {
            printf("[FALL-ALG] WARNING: Queue full, dropped new sample (total drops: %lu)\r\n", 
                   queue_drop_count);
        }
        return false;
    }
#else
    (void)acc_data;
    (void)timestamp_ms;
    return false;
#endif
}

/**
 * @fn          void fall_algorithm_task(void *pvParameters)
 *******************************************************************************
 * @brief       跌倒检测处理任务 (消费者)
 * @details     FreeRTOS任务，从队列中获取IMU样本并执行ML推理
 *              生产者: lsm6ds3tr_task (26Hz) -> fall_queue
 *              消费者: fall_algorithm_task -> fall_pipeline_step()
 *******************************************************************************/
static void fall_algorithm_task(void *pvParameters)
{
#ifdef ENABLE_FALL_ALGORITHM_cm33ns
    (void)pvParameters;

    printf("[FALL-ALG] Task started (Consumer Mode) - Fall detection active\r\n");
    FALL_DBG_PRINT("Sample rate: %d Hz, Queue depth: %d", 
                   FALL_ALGORITHM_SAMPLE_RATE_HZ, FALL_QUEUE_DEPTH);

    uint32_t sample_count = 0;
    bool last_fall_state = false;
    imu_sample_t sample;

    for (;;)
    {
        /* 消费者: 阻塞等待队列中的新样本 */
        if (fall_queue == NULL) {
            vTaskDelay(pdMS_TO_TICKS(10));
            continue;
        }

        // BaseType_t recv_result = xQueueReceive(fall_queue, &sample, portMAX_DELAY);
        //xiaomo--------------------------------------------------------------------
        static uint32_t queue_timeout_count = 0;
        BaseType_t recv_result = xQueueReceive(fall_queue, &sample, pdMS_TO_TICKS(100));

        if (recv_result != pdPASS) 
        {
            queue_timeout_count++;
            if (queue_timeout_count % 10 == 0) 
            {
                printf("[FALL-ALG] WARNING: Queue receive timeout (%lu times)\r\n", queue_timeout_count);
            }
            continue;
        }
        queue_timeout_count = 0;
        //xiaomo--------------------------------------------------------------------

/*        if (recv_result != pdPASS) {
             接收失败，短暂等待后继续 
            vTaskDelay(pdMS_TO_TICKS(1));
            continue;
        }*/

        if (!fall_algorithm_running) {
            break;
        }

        queue_recv_count++;
        sample_count++;
        
#if FALL_ALGORITHM_CORE_DISABLED  /* 测试模式：禁用核心推理，保留数据流 */
        /* 测试模式：跳过ML推理，只统计样本 */
        fall_event_t event = FALL_EVENT_NONE;
        (void)sample;  /* 避免未使用警告 */
#else
        /* 正常模式：执行pipeline处理 (ML推理) */
        //xaiomo--------------------------------------------------
        /* 使用静态变量跟踪每次处理的开始时间，检测是否有阻塞 */
        static uint32_t last_step_start_ms = 0;
        static uint32_t step_timeout_count = 0;
        uint32_t step_start_ms = xTaskGetTickCount() * portTICK_PERIOD_MS;
        fall_event_t event = FALL_EVENT_NONE;
        /* 检测上一次处理是否超时 */
        if (last_step_start_ms > 0 && (step_start_ms - last_step_start_ms) > 100) {
            step_timeout_count++;
            printf("[FALL-ALG] WARNING: Pipeline step timeout detected! prev_start=%lu, curr_start=%lu, count=%lu\r\n",
                   last_step_start_ms, step_start_ms, step_timeout_count);
        }
        last_step_start_ms = step_start_ms;
		
		//xaiomo--------------------------------------------------
		if (pipeline_mutex != NULL && xSemaphoreTake(pipeline_mutex, pdMS_TO_TICKS(10)) == pdTRUE) 
        {
            event = fall_pipeline_step(&sample);
            xSemaphoreGive(pipeline_mutex);
        }
        else
        {
            printf("[FALL-ALG] WARNING: Failed to acquire pipeline mutex!\r\n");
        }
        
        //xaiomo--------------------------------------------------
        /* 检查本次处理耗时 */
        uint32_t step_duration_ms = (xTaskGetTickCount() * portTICK_PERIOD_MS) - step_start_ms;
        if (step_duration_ms > 50) 
        {
            printf("[FALL-ALG] WARNING: Pipeline step took %lu ms (over 50ms threshold)\r\n", step_duration_ms);
        }
        //xaiomo--------------------------------------------------
        
        /* 处理检测结果 */
        if (event == FALL_EVENT_DETECTED) 
        {
            fall_detected = true;
            fall_timestamp_ms = sample.ts;
            
            printf("[FALL-APP] DETECTED! ts=%lu\r\n", sample.ts);
            FALL_DBG_PRINT("FALL DETECTED! timestamp=%lu ms", sample.ts);

            /* 调用回调函数 */
            if (callback_mutex != NULL && fall_detection_callback != NULL) 
            {
                if (xSemaphoreTake(callback_mutex, pdMS_TO_TICKS(10)) == pdTRUE) 
                {
                    if (fall_detection_callback != NULL) 
                    {
                        fall_detection_callback(FALL_EVENT_DETECTED_cm33ns, sample.ts);
                    }
                    xSemaphoreGive(callback_mutex);
                }
            }
        }
#endif

        /* 心跳打印 - 每100个样本打印一次 */
        if (sample_count % 100 == 0) {
            UBaseType_t queue_items = uxQueueMessagesWaiting(fall_queue);
            printf("[FALL-ALG] ALIVE - Processed %lu samples, queue=%u, fall=%d\r\n", 
                   sample_count, (unsigned int)queue_items, fall_detected);
        }

        /* 检测跌倒状态变化 */
        if (fall_detected != last_fall_state) {
            if (fall_detected) {
                printf("[FALL-ALG] *** FALL EVENT CONFIRMED *** at %lu ms\r\n", 
                       fall_timestamp_ms);
            }
            last_fall_state = fall_detected;
        }
    }

    printf("[FALL-ALG] Task stopped\r\n");
    fall_algorithm_task_handle = NULL;
    vTaskDelete(NULL);
#else
    /* 当算法被禁用时，任务简单地无限循环 */
    for (;;)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
#endif
}

/**
 * @fn          bool fall_algorithm_register_callback(fall_detection_cb_cm33ns_t callback)
 *******************************************************************************
 * @brief       注册跌倒检测回调函数
 *******************************************************************************/
bool fall_algorithm_register_callback(fall_detection_cb_cm33ns_t callback)
{
#ifdef ENABLE_FALL_ALGORITHM_cm33ns
    // if (callback_mutex == NULL) {
    //     return false;
    // }
//xiaomo.........................................................................
        /* 如果 mutex 不存在，先创建 */
    if (callback_mutex == NULL) {
        callback_mutex = xSemaphoreCreateMutex();
        if (callback_mutex == NULL) {
            printf("[FALL-ALG] ERROR: Failed to create callback mutex in register_callback\r\n");
            return false;
        }
    }
//xiaomo.........................................................................
    /* 尝试获取互斥锁 */
    if (xSemaphoreTake(callback_mutex, pdMS_TO_TICKS(100)) != pdTRUE) {
        return false;
    }

    fall_detection_callback = callback;
    xSemaphoreGive(callback_mutex);

    FALL_DBG_PRINT("Callback registered: %p", callback);
    return true;
#else
    (void)callback;
    return false;
#endif
}

/**
 * @fn          TaskHandle_t fall_algorithm_app_get_task_handle(void)
 *******************************************************************************
 * @brief       获取跌倒检测任务句柄
 *******************************************************************************/
TaskHandle_t fall_algorithm_app_get_task_handle(void)
{
#ifdef ENABLE_FALL_ALGORITHM_cm33ns
    return fall_algorithm_task_handle;
#else
    return NULL;
#endif
}

/**
 * @fn          bool fall_algorithm_is_running(void)
 *******************************************************************************
 * @brief       检查跌倒检测是否正在运行
 *******************************************************************************/
bool fall_algorithm_is_running(void)
{
#ifdef ENABLE_FALL_ALGORITHM_cm33ns
    return fall_algorithm_running;
#else
    return false;
#endif
}

/**
 * @fn          void fall_algorithm_user_cancel(void)
 *******************************************************************************
 * @brief       用户取消跌倒报警
 *******************************************************************************/
void fall_algorithm_user_cancel(void)
{
#ifdef ENABLE_FALL_ALGORITHM_cm33ns
    printf("[FALL-ALG] User cancelled fall alarm\r\n");
    fall_pipeline_user_cancel();
    
    /* 重置跌倒状态 */
    fall_detected = false;

    /* 上报取消状态 - 可通过IPC或SRAM实现 */
    /* TODO: 添加专门的IPC通道上报跌倒取消事件 */
#else
    /* 空实现 */
#endif
}

/**
 * @fn          void fall_algorithm_user_confirm(void)
 *******************************************************************************
 * @brief       用户确认跌倒报警
 *******************************************************************************/
void fall_algorithm_user_confirm(void)
{
#ifdef ENABLE_FALL_ALGORITHM_cm33ns
    printf("[FALL-ALG] User confirmed fall alarm\r\n");
    fall_pipeline_user_confirm();
    
    /* 重置跌倒状态 */
    fall_detected = false;

    /* 上报确认状态 - 可通过IPC或SRAM实现 */
    /* TODO: 添加专门的IPC通道上报跌倒确认事件 */
#else
    /* 空实现 */
#endif
}

/**
 * @fn          const void *fall_algorithm_get_record(void)
 *******************************************************************************
 * @brief       获取跌倒记录数据
 *******************************************************************************/
const void *fall_algorithm_get_record(void)
{
#ifdef ENABLE_FALL_ALGORITHM_cm33ns
    return fall_pipeline_get_record();
#else
    return NULL;
#endif
}

/**
 * @fn          uint32_t fall_algorithm_get_record_size(void)
 *******************************************************************************
 * @brief       获取跌倒记录数据大小
 *******************************************************************************/
uint32_t fall_algorithm_get_record_size(void)
{
#ifdef ENABLE_FALL_ALGORITHM_cm33ns
    return fall_pipeline_get_record_size();
#else
    return 0;
#endif
}

/* [] END OF FILE */
