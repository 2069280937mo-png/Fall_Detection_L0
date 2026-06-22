/*******************************************************************************
 * @file        sensor_data_writer_cm33ns.c
 * @brief       CM33-NS 端传感器数据写入模块实现
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-03-12
 *
 * @details     该模块运行在 CM33-NS 上，负责将 PPG 和 G-sensor 数据
 *              写入 SRAM 共享区，供 CM55 读取显示
 * @note        使用双缓冲机制确保数据一致性
 *              写操作使用非缓冲区索引，读操作使用 active_buffer_idx
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-03-12  liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#include "sensor_data_writer_cm33ns.h"
#include "sram_manager.h"
#include <stdio.h>
#include <string.h>
#include <cmsis_compiler.h>

/*******************************************************************************
 * Local Variables
 ******************************************************************************/
static bool writer_initialized = false;
static uint32_t write_sequence = 0;
static uint32_t write_count = 0;

/* 当前写入的缓冲区索引（0 或 1） */
static volatile uint8_t current_write_idx = 0;

/* 指向 SRAM 共享区的指针 */
static sensor_shared_memory_t *shared_mem = NULL;

/*******************************************************************************
 * Local Functions
 ******************************************************************************/

/**
 * @brief 获取下一个写入缓冲区索引
 * 
 * 双缓冲机制：在缓冲区 0 和 1 之间切换
 */
static inline uint8_t get_next_buffer_idx(void)
{
    return (current_write_idx == 0) ? 1 : 0;
}

/**
 * @brief 切换写入缓冲区
 * 
 * 更新 current_write_idx 到下一个缓冲区
 */
static inline void switch_buffer(void)
{
    current_write_idx = get_next_buffer_idx();
}

/**
 * @brief 获取当前写入缓冲区的指针
 */
static inline sensor_data_buffer_t *get_write_buffer(void)
{
    if (shared_mem == NULL) {
        return NULL;
    }
    return &shared_mem->buffer[current_write_idx];
}

/*******************************************************************************
 * Public Functions
 ******************************************************************************/

cy_rslt_t sensor_data_writer_init(void)
{
    if (writer_initialized) {
        printf("[SR_WR] Already init\r\n");
        return CY_RSLT_SUCCESS;
    }

    printf("[SR_WR] Init...\r\n");

    /* 初始化 SRAM 管理器 */
    cy_rslt_t result = sram_manager_init();
    if (result != CY_RSLT_SUCCESS) {
        printf("[SR_WR] Err: SRAM init\r\n");
        return result;
    }

    /* 获取 SRAM 共享区基地址 */
    uint32_t base_addr = sram_manager_get_base_addr();
    shared_mem = (sensor_shared_memory_t *)(base_addr + SENSOR_DATA_SRAM_OFFSET);

    printf("[SR_WR] Mem @0x%08lX\r\n", (uint32_t)shared_mem);

    /* 初始化双缓冲区 */
    for (int i = 0; i < SENSOR_DATA_BUFFER_COUNT; i++) {
        sensor_data_buffer_t *buf = &shared_mem->buffer[i];
        
        /* 初始化包头 */
        buf->header.magic = SENSOR_DATA_MAGIC_VALID;
        buf->header.version = SENSOR_DATA_VERSION;
        buf->header.sequence_num = 0;
        
        /* 初始化状态 */
        buf->status.ppg_mode = 0;
        buf->status.ppg_running = 0;
        buf->status.gsensor_running = 0;
        
        /* 初始化 PPG 数据 */
        buf->ppg.hr_value = 0;
        buf->ppg.spo2_value = 0;
        buf->ppg.hr_quality = 0;
        buf->ppg.spo2_quality = 0;
        buf->ppg.timestamp_ms = 0;
        buf->ppg.touch_flag = 0;
        
        /* 初始化 G-sensor 数据 */
        buf->gsensor.acc_x = 0;
        buf->gsensor.acc_y = 0;
        buf->gsensor.acc_z = 0;
        
        /* 初始化步数数据 */
        buf->steps.step_count = 0;
        buf->steps.step_target = 0;
        buf->steps.distance_m = 0;
        buf->steps.calories_kcal = 0;
        
        /* 初始化校验和 */
        buf->checksum = 0;
        
        /* 数据内存屏障，确保写入完成 */
        __DMB();
    }

    /* 初始化活动缓冲区索引 */
    shared_mem->active_buffer_idx = 0;
    current_write_idx = 0;
    __DMB();

    writer_initialized = true;
    printf("[SR_WR] Init OK %luB x%d\r\n", 
           (unsigned long)sizeof(sensor_data_buffer_t), SENSOR_DATA_BUFFER_COUNT);

    return CY_RSLT_SUCCESS;
}

void sensor_data_writer_deinit(void)
{
    if (!writer_initialized) {
        return;
    }

    printf("[SR_WR] Deinit\r\n");

    /* 清除数据 */
    if (shared_mem != NULL) {
        for (int i = 0; i < SENSOR_DATA_BUFFER_COUNT; i++) {
            shared_mem->buffer[i].header.magic = 0;
            shared_mem->buffer[i].status.ppg_running = 0;
            shared_mem->buffer[i].status.gsensor_running = 0;
        }
        shared_mem->active_buffer_idx = 0;
        __DMB();
    }

    shared_mem = NULL;
    writer_initialized = false;
    write_count = 0;

    printf("[SR_WR] Deinit OK\r\n");
}

bool sensor_data_writer_is_initialized(void)
{
    return writer_initialized;
}

void sensor_data_update_ppg(uint8_t hr, uint8_t spo2, uint8_t quality)
{
    if (!writer_initialized || shared_mem == NULL) {
        return;
    }

    /* 获取下一个缓冲区进行写入 */
    sensor_data_buffer_t *buf = &shared_mem->buffer[get_next_buffer_idx()];

    /* 写入数据 */
    buf->ppg.hr_value = hr;
    buf->ppg.spo2_value = spo2;
    buf->ppg.hr_quality = quality;
    buf->ppg.timestamp_ms = 0;  /* 可以添加时间戳 */

    /* 数据内存屏障 */
    __DMB();

    /* 更新序列号 */
    buf->header.sequence_num = write_sequence++;

    /* 更新校验和 */
    buf->checksum = sensor_data_calc_checksum(buf);

    /* 再次内存屏障，确保所有数据写入完成后再切换缓冲区 */
    __DMB();

    /* 切换缓冲区索引（原子操作） */
    shared_mem->active_buffer_idx = get_next_buffer_idx();
    switch_buffer();
    __DMB();

    write_count++;
}

void sensor_data_update_gsensor(int16_t acc_x, int16_t acc_y, int16_t acc_z)
{
    if (!writer_initialized || shared_mem == NULL) {
        return;
    }

    /* 获取下一个缓冲区进行写入 */
    sensor_data_buffer_t *buf = &shared_mem->buffer[get_next_buffer_idx()];

    /* 写入数据 */
    buf->gsensor.acc_x = acc_x;
    buf->gsensor.acc_y = acc_y;
    buf->gsensor.acc_z = acc_z;

    /* 数据内存屏障 */
    __DMB();

    /* 更新序列号和校验和 */
    buf->header.sequence_num = write_sequence++;
    buf->checksum = sensor_data_calc_checksum(buf);

    __DMB();

    /* 切换缓冲区 */
    shared_mem->active_buffer_idx = get_next_buffer_idx();
    switch_buffer();
    __DMB();

    write_count++;
}

void sensor_data_update_ppg_raw(const ppg_sensor_data_t *ppg_data)
{
    if (!writer_initialized || shared_mem == NULL || ppg_data == NULL) {
        return;
    }

    sensor_data_buffer_t *buf = &shared_mem->buffer[get_next_buffer_idx()];

    /* 复制整个 PPG 数据结构 */
    memcpy((void *)&buf->ppg, ppg_data, sizeof(ppg_sensor_data_t));

    __DMB();

    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    buf->header.sequence_num = write_sequence++;
    buf->checksum = sensor_data_calc_checksum(buf);

    __DMB();

    shared_mem->active_buffer_idx = get_next_buffer_idx();
    switch_buffer();
    __DMB();

    __set_PRIMASK(primask);

    write_count++;
}

void sensor_data_update_gsensor_raw(const gsensor_data_t *gsensor_data)
{
    if (!writer_initialized || shared_mem == NULL || gsensor_data == NULL) {
        return;
    }

    sensor_data_buffer_t *buf = &shared_mem->buffer[get_next_buffer_idx()];

    /* 复制整个 G-sensor 数据结构 */
    memcpy((void *)&buf->gsensor, gsensor_data, sizeof(gsensor_data_t));

    __DMB();

    buf->header.sequence_num = write_sequence++;
    buf->checksum = sensor_data_calc_checksum(buf);

    __DMB();

    shared_mem->active_buffer_idx = get_next_buffer_idx();
    switch_buffer();
    __DMB();

    write_count++;
}

void sensor_data_set_ppg_mode(uint8_t mode)
{
    if (!writer_initialized || shared_mem == NULL) {
        return;
    }

    /* 更新两个缓冲区的状态，保持一致性 */
    for (int i = 0; i < SENSOR_DATA_BUFFER_COUNT; i++) {
        shared_mem->buffer[i].status.ppg_mode = mode;
    }
    __DMB();
}

void sensor_data_set_ppg_running(bool running)
{
    if (!writer_initialized || shared_mem == NULL) {
        return;
    }

    uint8_t run = running ? 1 : 0;
    for (int i = 0; i < SENSOR_DATA_BUFFER_COUNT; i++) {
        shared_mem->buffer[i].status.ppg_running = run;
    }
    __DMB();
}

uint32_t sensor_data_get_write_count(void)
{
    return write_count;
}

void sensor_data_update_steps(uint32_t step_count)
{
    if (!writer_initialized || shared_mem == NULL) {
        return;
    }

    /* 获取下一个缓冲区进行写入 */
    sensor_data_buffer_t *buf = &shared_mem->buffer[get_next_buffer_idx()];

    /* 写入步数数据 */
    buf->steps.step_count = step_count;

    /* 数据内存屏障 */
    __DMB();

    /* 更新序列号和校验和 */
    buf->header.sequence_num = write_sequence++;
    buf->checksum = sensor_data_calc_checksum(buf);

    __DMB();

    /* 切换缓冲区 */
    shared_mem->active_buffer_idx = get_next_buffer_idx();
    switch_buffer();
    __DMB();

    write_count++;
}

void sensor_data_update_steps_full(uint32_t step_count, uint32_t target, uint16_t distance, uint16_t calories)
{
    if (!writer_initialized || shared_mem == NULL) {
        return;
    }

    /* 获取下一个缓冲区进行写入 */
    sensor_data_buffer_t *buf = &shared_mem->buffer[get_next_buffer_idx()];

    /* 写入完整步数数据 */
    buf->steps.step_count = step_count;
    buf->steps.step_target = target;
    buf->steps.distance_m = distance;
    buf->steps.calories_kcal = calories;

    /* 数据内存屏障 */
    __DMB();

    /* 更新序列号和校验和 */
    buf->header.sequence_num = write_sequence++;
    buf->checksum = sensor_data_calc_checksum(buf);

    __DMB();

    /* 切换缓冲区 */
    shared_mem->active_buffer_idx = get_next_buffer_idx();
    switch_buffer();
    __DMB();

    write_count++;
}

uint8_t sensor_data_get_ppg_manual_discard_request(void)
{
    if (shared_mem != NULL) {
        return shared_mem->ppg_manual_discard_request;
    }
    return 0;
}

void sensor_data_set_ppg_manual_discard_request(uint8_t mode)
{
    if (shared_mem != NULL) {
        shared_mem->ppg_manual_discard_request = mode;
        __DMB();
    }
}
