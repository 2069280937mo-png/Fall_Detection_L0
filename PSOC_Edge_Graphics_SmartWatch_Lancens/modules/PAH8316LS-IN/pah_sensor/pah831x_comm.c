//#pragma once
/**
 * Copyright (c) 2018-2021 PixArt Imaging Inc.
 * All Rights Reserved.
 * Confidential and Proprietary - PixArt Imaging Inc.
 **/
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdarg.h>
#include <stdio.h>

#include "pah831x_comm.h"
#include "pah831x.h"
#include "pah_plat.h"
#include "FreeRTOS.h"
#include "task.h"
#include "cycfg_peripherals.h"
#include "log_control.h"
#include "ppg.h"
#include "semphr.h"
#include "cy_syslib.h"
#include "cy_scb_i2c.h"
#include "cy_result.h"

/** PPG传感器I2C通信参数 */
#define PPG_I2C_TIMEOUT_MS                  (1U)      // I2C操作超时时间
#define PPG_SENSOR_DEFAULT_ADDR             (0x40U)     // PPG传感器默认I2C地址

/* PPG I2C上下文变量 - 在main.c中定义 */
extern cy_stc_scb_i2c_context_t ppg_i2c_context;


static uint8_t _curr_bank = 0xFF;

// 声明外部函数
uint32_t ppg_sensor_i2c_write(uint8_t i2c_addr, uint8_t reg, uint8_t *bufp, uint16_t size, uint16_t timeoutMs);
uint32_t ppg_sensor_i2c_read(uint8_t i2c_addr, uint8_t reg, uint8_t *bufp, uint16_t size, uint16_t timeoutMs);
#if 0
void pah_print(const char* format, ...)
{

    char dest[256];
    va_list argptr;
    int char_num = 0;

    va_start(argptr, format);
    char_num = vsprintf(dest, format, argptr);
    va_end(argptr);

    LOG_DEBUG("PAH831X-COMM: %s", dest);
}
#endif
// 全局变量保存平台接口指针
pah_plat* g_pah_plat = NULL;

// 设置平台接口指针的函数
void pah_set_plat_ptr(pah_plat* plat) {
    LOG_DEBUG("PAH831X-COMM: pah_set_plat_ptr called with plat=%p\r\n", plat);
    if (plat != NULL) {
        LOG_DEBUG("PAH831X-COMM: Platform interface address: comm.write=%p, comm.read=%p\r\n",
               plat->comm.write, plat->comm.read);
    }
    g_pah_plat = plat;
    LOG_DEBUG("PAH831X-COMM: Platform pointer stored in g_pah_plat=%p\r\n", g_pah_plat);
}

// 获取平台接口指针的函数
pah_plat* pah831x_get_plat_ptr(void) {
    LOG_DEBUG("PAH831X-COMM: pah831x_get_plat_ptr called, returning %p\r\n", g_pah_plat);
    if (g_pah_plat != NULL) {
        LOG_DEBUG("PAH831X-COMM: Retrieved platform interface: comm.write=%p, comm.read=%p\r\n",
               g_pah_plat->comm.write, g_pah_plat->comm.read);
    }
    return g_pah_plat;
}

// 内部函数：获取平台接口指针
pah_plat* pah831x_get_plat_ptr_internal(void) {
    LOG_DEBUG("PAH831X-COMM: pah831x_get_plat_ptr_internal called, returning %p\r\n", g_pah_plat);
    return g_pah_plat;
}

pah_ret pah_comm_i2c_write( uint8_t addr, const uint8_t *data, size_t write_size)
{
    //printf("[PAH831X-DEBUG] pah_comm_i2c_write called\r\n");
    cy_en_scb_i2c_status_t status = CY_SCB_I2C_BAD_PARAM;

    // 获取互斥锁以确保I2C总线访问的安全性 (防止其他任务同时访问)
    if (s_ppg_i2c_mutex != NULL)
    {
        // 使用有限超时，防止无限期等待导致任务阻塞
        if (xSemaphoreTake(s_ppg_i2c_mutex, pdMS_TO_TICKS(250)) != pdTRUE)  // 250ms超时
        {
            LOG_ERROR("PAH831X-COMM: Failed to take I2C mutex for write operation (timeout)\r\n");
            return PAH_RET_PLAT_FAILED;
        }
    }
    else
    {
        LOG_ERROR("PAH831X-COMM: I2C mutex is NULL\r\n");
        return PAH_RET_PLAT_FAILED;
    }

    // 进入临界区，禁用中断和任务调度 (确保I2C时序不受干扰)
    taskENTER_CRITICAL();

    // 正确解释参数：addr是寄存器地址，data是要写入的数据，write_size是要写入的字节数
    // 通信序列：START + (器件地址+写) + 寄存器地址 + 数据 + ... + STOP
    //printf("[PPG-I2C-DEBUG] Writing %zu bytes to register 0x%02X inside critical section\r\n", write_size, addr);
    status = ppg_sensor_i2c_write(PPG_SENSOR_DEFAULT_ADDR, addr, (uint8_t *)data, write_size, PPG_I2C_TIMEOUT_MS);
    //printf("[PPG-I2C-DEBUG] Register write result: 0x%02X (%s)\r\n", status, (status == CY_SCB_I2C_SUCCESS) ? "OK" : "FAIL");

    // 退出临界区，恢复中断和任务调度
    taskEXIT_CRITICAL();

    // 释放互斥锁
    xSemaphoreGive(s_ppg_i2c_mutex);

    //printf("[PPG-I2C-DEBUG] I2C Write: RegAddr=0x%02X, Size=%zu, Status=0x%02X\r\n", addr, write_size, status);

    //PPG_COMM_DEBUG("Write { 0x%02X, 0x%02X,0x%X }\r\n", addr, data[0], write_size);

    return (CY_SCB_I2C_SUCCESS == status) ? PAH_RET_SUCCESS : PAH_RET_PLAT_FAILED;
}


pah_ret pah_comm_i2c_read( uint8_t addr, uint8_t *data, size_t read_size)
{
    //printf("[PAH831X-DEBUG] pah_comm_i2c_read called\r\n");
    cy_en_scb_i2c_status_t status = CY_SCB_I2C_BAD_PARAM;

    // 获取互斥锁以确保I2C总线访问的安全性 (防止其他任务同时访问)
    if (s_ppg_i2c_mutex != NULL)
    {
        // 使用有限超时，防止无限期等待导致任务阻塞
        if (xSemaphoreTake(s_ppg_i2c_mutex, pdMS_TO_TICKS(250)) != pdTRUE)  // 250ms超时
        {
            LOG_ERROR("PAH831X-COMM: Failed to take I2C mutex for read operation (timeout)\r\n");
            return PAH_RET_PLAT_FAILED;
        }
    }
    else
    {
        LOG_ERROR("PAH831X-COMM: I2C mutex is NULL\r\n");
        return PAH_RET_PLAT_FAILED;
    }

    // 进入临界区，禁用中断和任务调度 (确保I2C时序不受干扰)
    taskENTER_CRITICAL();

    // 正确解释参数：addr是寄存器地址，data是用于存储读取数据的缓冲区，read_size是要读取的字节数
    // 通信序列：START + (器件地址+写) + 寄存器地址 + RESTART + (器件地址+读) + 数据 + ... + STOP
    //printf("[PPG-I2C-DEBUG] Reading %zu bytes from register 0x%02X inside critical section\r\n", read_size, addr);
    status = ppg_sensor_i2c_read(PPG_SENSOR_DEFAULT_ADDR, addr, data, read_size, PPG_I2C_TIMEOUT_MS);
    //printf("[PPG-I2C-DEBUG] I2C read result: 0x%02X (%s)\r\n", status, (status == CY_SCB_I2C_SUCCESS) ? "OK" : "FAIL");

    // 退出临界区，恢复中断和任务调度
    taskEXIT_CRITICAL();

    // 释放互斥锁
    xSemaphoreGive(s_ppg_i2c_mutex);

    //printf("[PPG-I2C-DEBUG] I2C Read: RegAddr=0x%02X, Size=%zu, Status=0x%02X\r\n", addr, read_size, status);
    //PPG_COMM_DEBUG("Read { 0x%02X }, Length = %d\r\n", addr, read_size);

    return (CY_SCB_I2C_SUCCESS == status) ? PAH_RET_SUCCESS : PAH_RET_PLAT_FAILED;
}


#if 0//似乎用不上20251202
void pah_delay_ms( uint32_t ms)
{
   // UNUSED_VAR(plat_time);

#if ENABLE_PLAT_PRINT
    LOG_DEBUG("PAH831X-COMM: delay_ms(%d)", ms);
#endif

    vTaskDelay(pdMS_TO_TICKS(ms));
}
#endif


//void uart_print(const char* format, ...)
//{
//    static char dest[256];
//    va_list argptr;
//    int char_num = 0;

//    va_start(argptr, format);
//    char_num = vsprintf(dest, format, argptr);
//    va_end(argptr);
//
//    dest[char_num] = '\n';
//
//    pxi_nrf_uart_transmit((uint8_t*)dest, (uint16_t)(char_num + 1));
//}
