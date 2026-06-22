#pragma once
/**
 * Copyright (c) 2018-2019 PixArt Imaging Inc.
 * All Rights Reserved.
 * Confidential and Proprietary - PixArt Imaging Inc.
 **/
#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>


// PXI bsp
#include "pah831x.h"
#include "pah831x_main.h"
#include "pah_plat.h"
#include "pah_ret.h"
#include "cycfg_peripherals.h"
#include "ppg_i2c_adapter.h"
#include "log_control_cm33ns.h"
#include "alg_log_control.h"

// 定义一些原厂代码中可能需要的宏
#ifndef UNUSED_VAR
#define UNUSED_VAR(var)             (void)(var)    
#endif

#define UNUSED_VAR(var)             (void)(var)    

//=========== log  Define =====================//
//#define DEBUG_LOG
//#define ENABLE_DATA_LOG
//#define ENABLE_ALG_LOG

// PPG打印级别控制宏 - 用于统一管理PPG相关打印 - 现在使用统一的LOG系统
#define ENABLE_PPG_INIT_DEBUG          1    // PPG初始化调试信息
#define ENABLE_PPG_START_DEBUG         1    // PPG启动调试信息
#define ENABLE_PPG_TASK_DEBUG          1    // PPG任务调试信息
#define ENABLE_PPG_LED_DEBUG           0    // PPG LED控制调试信息
#define ENABLE_PPG_COMM_DEBUG          1    // PPG通信调试信息
#define ENABLE_PPG_REG_DEBUG           0    // PPG寄存器调试信息

// 平台接口相关函数
void pah_set_plat_ptr(pah_plat* plat);
pah_plat* pah831x_get_plat_ptr(void);
pah_plat* pah831x_get_plat_ptr_internal(void);

#ifdef  DEBUG_LOG
#define DEBUG_PRINT(format, ...)    ALG_LOG_DEBUG("PAH831X-COMM: " format, ##__VA_ARGS__)
#else
#define DEBUG_PRINT(...) do {} while (0)
#endif

#ifdef  ENABLE_DATA_LOG
#define LOG_PRINT(format, ...)    ALG_LOG_INTERNAL("PAH831X-COMM: " format, ##__VA_ARGS__)
#else
#define LOG_PRINT(...) do {} while (0)
#endif

#ifdef  ENABLE_ALG_LOG
#define ALG_PRINT(format, ...)    ALG_LOG_INTERNAL("PAH831X-COMM: " format, ##__VA_ARGS__)
#else
#define ALG_PRINT(...) do {} while (0)
#endif

// PPG专用调试打印宏 - 更细粒度控制 - 现在使用统一的LOG系统
#if ENABLE_PPG_INIT_DEBUG
#define PPG_INIT_DEBUG(fmt, ...)        LOG_DEBUG_CM33NS("PAH831X-INIT: " fmt, ##__VA_ARGS__)
#else
#define PPG_INIT_DEBUG(fmt, ...)        do {} while(0)
#endif

#if ENABLE_PPG_START_DEBUG
#define PPG_START_DEBUG(fmt, ...)       LOG_DEBUG_CM33NS("PAH831X-START: " fmt, ##__VA_ARGS__)
#else
#define PPG_START_DEBUG(fmt, ...)       do {} while(0)
#endif

#if ENABLE_PPG_TASK_DEBUG
#define PPG_TASK_DEBUG(fmt, ...)        LOG_DEBUG_CM33NS("PAH831X-TASK: " fmt, ##__VA_ARGS__)
#else
#define PPG_TASK_DEBUG(fmt, ...)        do {} while(0)
#endif

#if ENABLE_PPG_LED_DEBUG
#define PPG_LED_DEBUG(fmt, ...)         LOG_DEBUG_CM33NS("PAH831X-LED: " fmt, ##__VA_ARGS__)
#else
#define PPG_LED_DEBUG(fmt, ...)         do {} while(0)
#endif

#if ENABLE_PPG_COMM_DEBUG
#define PPG_COMM_DEBUG(fmt, ...)        LOG_DEBUG_CM33NS("PAH831X-COMM: " fmt, ##__VA_ARGS__)
#else
#define PPG_COMM_DEBUG(fmt, ...)        do {} while(0)
#endif

#if ENABLE_PPG_REG_DEBUG
#define PPG_REG_DEBUG(fmt, ...)         LOG_DEBUG_CM33NS("PAH831X-REG: " fmt, ##__VA_ARGS__)
#else
#define PPG_REG_DEBUG(fmt, ...)         do {} while(0)
#endif
//=====================================================//    
#define ENABLE_CORE_PRINT (1)
#define ENABLE_PLAT_PRINT (0)
#if 0
void pah_print(const char* format, ...);
#endif
pah_ret pah_comm_i2c_write( uint8_t addr, const uint8_t *data, size_t write_size);
pah_ret pah_comm_i2c_read( uint8_t addr, uint8_t *data, size_t read_size);
#if 0//似乎用不上20251202
void pah_delay_ms( uint32_t ms);
#endif
//============================================================================
// PUBLIC FUNCTION DEFINITIONS
//============================================================================
#define LOG_FLOAT_MARKER "%c%d.%05d"

/**
 * @brief Macro for dissecting a float number into two numbers (integer and residuum).
 */
#define LOG_FLOAT(val) ((val >= 0.0f)?32:45),(int32_t)((val >= 0.0f)?val:val*-1) , (int32_t)(((val > 0) ? (val) - (int32_t)(val): (int32_t)(val) - (val))*100000)              

