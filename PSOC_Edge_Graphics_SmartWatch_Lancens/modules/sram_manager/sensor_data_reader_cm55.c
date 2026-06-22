/*******************************************************************************
 * @file        sensor_data_reader_cm55.c
 * @brief       CM55 端传感器数据读取模块实现
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-03-12
 *
 * @details     该模块运行在 CM55 上，负责从 SRAM 共享区读取
 *              PPG 和 G-sensor 数据，供 UI 显示使用
 * @note        使用双缓冲机制确保读取到完整一致的数据
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-03-12  liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#include "sensor_data_reader_cm55.h"
#include "sram_manager.h"
#include <stdio.h>
#include <string.h>
#include <cmsis_compiler.h>

/*******************************************************************************
 * Local Variables
 ******************************************************************************/
static bool reader_initialized = false;
static uint32_t read_count = 0;
static uint32_t last_sequence = 0;

/* 指向 SRAM 共享区的指针 */
static sensor_shared_memory_t *shared_mem = NULL;

/*******************************************************************************
 * Local Functions
 ******************************************************************************/

/**
 * @brief 获取当前活动缓冲区的索引
 * 
 * 读取 CM33-NS 设置的 active_buffer_idx
 */
static inline uint8_t get_active_buffer_idx(void)
{
    if (shared_mem == NULL) {
        return 0;
    }
    
    /* 读取活动缓冲区索引 */
    uint8_t idx = shared_mem->active_buffer_idx;
    __DSB();  /* 数据同步屏障 */
    
    /* 确保索引有效 */
    return (idx < SENSOR_DATA_BUFFER_COUNT) ? idx : 0;
}

/**
 * @brief 获取当前活动缓冲区的指针
 */
static inline const sensor_data_buffer_t *get_active_buffer(void)
{
    if (shared_mem == NULL) {
        return NULL;
    }
    return &shared_mem->buffer[get_active_buffer_idx()];
}

/*******************************************************************************
 * Public Functions
 ******************************************************************************/

cy_rslt_t sensor_data_reader_init(void)
{
    if (reader_initialized) {
        printf("[SR_RD] Already init\r\n");
        return CY_RSLT_SUCCESS;
    }

    printf("[SR_RD] Init...\r\n");

    /* 初始化 SRAM 管理器（如果尚未初始化） */
    cy_rslt_t result = sram_manager_init();
    if (result != CY_RSLT_SUCCESS) {
        printf("[SR_RD] Err: SRAM init\r\n");
        return result;
    }

    /* 获取 SRAM 共享区基地址 */
    uint32_t base_addr = sram_manager_get_base_addr();
    shared_mem = (sensor_shared_memory_t *)(base_addr + SENSOR_DATA_SRAM_OFFSET);

    printf("[SR_RD] Mem @0x%08lX\r\n", (uint32_t)shared_mem);

    /* 验证数据格式 */
    const sensor_data_buffer_t *buf = get_active_buffer();
    if (buf == NULL) {
        printf("[SR_RD] Err: no buf\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    /* 等待数据可用（CM33-NS 可能尚未初始化） */
    int retry = 10;
    while (retry > 0) {
        if (sensor_data_is_available()) {
            break;
        }
        printf("[SR_RD] Wait CM33(%d)\r\n", retry);
        /* 简单延时 */
        for (volatile int i = 0; i < 100000; i++);
        retry--;
    }

    if (retry == 0) {
        printf("[SR_RD] Warn: no data\r\n");
    } else {
        printf("[SR_RD] Data OK V%04X S%lu\r\n",
               buf->header.version, (unsigned long)buf->header.sequence_num);
    }

    reader_initialized = true;
    printf("[SR_RD] Init OK\r\n");

    return CY_RSLT_SUCCESS;
}

void sensor_data_reader_deinit(void)
{
    if (!reader_initialized) {
        return;
    }

    printf("[SR_RD] Deinit\r\n");

    shared_mem = NULL;
    reader_initialized = false;
    read_count = 0;

    printf("[SR_RD] Deinit OK\r\n");
}

bool sensor_data_reader_is_initialized(void)
{
    return reader_initialized;
}

bool sensor_data_is_available(void)
{
    if (!reader_initialized || shared_mem == NULL) {
        return false;
    }

    const sensor_data_buffer_t *buf = get_active_buffer();
    if (buf == NULL) {
        return false;
    }

    return sensor_data_is_valid(buf);
}

bool sensor_data_get_ppg(ppg_sensor_data_t *ppg_data)
{
    if (!reader_initialized || shared_mem == NULL || ppg_data == NULL) {
        return false;
    }

    const sensor_data_buffer_t *buf = get_active_buffer();
    if (buf == NULL) {
        return false;
    }

    /* 复制数据 */
    memcpy(ppg_data, (const void *)&buf->ppg, sizeof(ppg_sensor_data_t));
    __DSB();

    read_count++;
    last_sequence = buf->header.sequence_num;
    return true;
}

bool sensor_data_get_gsensor(gsensor_data_t *gsensor_data)
{
    if (!reader_initialized || shared_mem == NULL || gsensor_data == NULL) {
        return false;
    }

    const sensor_data_buffer_t *buf = get_active_buffer();
    if (buf == NULL) {
        return false;
    }

    memcpy(gsensor_data, (const void *)&buf->gsensor, sizeof(gsensor_data_t));
    __DSB();

    read_count++;
    last_sequence = buf->header.sequence_num;
    return true;
}

bool sensor_data_get_status(sensor_status_flags_t *status)
{
    if (!reader_initialized || shared_mem == NULL || status == NULL) {
        return false;
    }

    const sensor_data_buffer_t *buf = get_active_buffer();
    if (buf == NULL) {
        return false;
    }

    memcpy(status, (const void *)&buf->status, sizeof(sensor_status_flags_t));
    __DSB();

    return true;
}

bool sensor_data_get_all(sensor_data_buffer_t *buffer)
{
    if (!reader_initialized || shared_mem == NULL || buffer == NULL) {
        return false;
    }

    const sensor_data_buffer_t *buf = get_active_buffer();
    if (buf == NULL) {
        return false;
    }

    /* 复制整个数据包 */
    memcpy(buffer, (const void *)buf, sizeof(sensor_data_buffer_t));
    __DSB();

    /* 验证读取的数据 */
    if (!sensor_data_is_valid(buffer)) {
        return false;
    }

    read_count++;
    last_sequence = buf->header.sequence_num;
    return true;
}

uint8_t sensor_data_get_ppg_mode(void)
{
    if (!reader_initialized || shared_mem == NULL) {
        return 0;
    }

    const sensor_data_buffer_t *buf = get_active_buffer();
    if (buf == NULL) {
        return 0;
    }

    return buf->status.ppg_mode;
}

bool sensor_data_is_ppg_running(void)
{
    if (!reader_initialized || shared_mem == NULL) {
        return false;
    }

    const sensor_data_buffer_t *buf = get_active_buffer();
    if (buf == NULL) {
        return false;
    }

    return (buf->status.ppg_running != 0);
}

uint32_t sensor_data_get_read_count(void)
{
    return read_count;
}

uint32_t sensor_data_get_last_sequence(void)
{
    return last_sequence;
}

bool sensor_data_get_steps(step_counter_data_t *step_data)
{
    if (!reader_initialized || shared_mem == NULL || step_data == NULL) {
        return false;
    }

    const sensor_data_buffer_t *buf = get_active_buffer();
    if (buf == NULL) {
        return false;
    }

    memcpy(step_data, (const void *)&buf->steps, sizeof(step_counter_data_t));
    __DSB();

    read_count++;
    last_sequence = buf->header.sequence_num;
    return true;
}

uint32_t sensor_data_get_step_count(void)
{
    if (!reader_initialized || shared_mem == NULL) {
        return 0;
    }

    const sensor_data_buffer_t *buf = get_active_buffer();
    if (buf == NULL) {
        return 0;
    }

    return buf->steps.step_count;
}

void sensor_data_set_ppg_manual_discard_request(uint8_t mode)
{
    if (shared_mem != NULL) {
        shared_mem->ppg_manual_discard_request = mode;  /* 0=清除, 1=HR, 2=SpO2 */
        __DMB();
    }
}
