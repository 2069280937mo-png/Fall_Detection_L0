/*******************************************************************************
 * File    : lsm6ds3tr_config_cm33ns.h
 * Author  : liangxiaohu
 * Version : 1.0.0
 * Date    : 2026-02-16
 * Note    : LSM6DS3TR驱动模块配置文件 (CM33-NS 专用版)
 *           用于配置LSM6DS3TR驱动模块使用cm33ns专用的日志系统
 * SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#ifndef LSM6DS3TR_CONFIG_CM33NS_H
#define LSM6DS3TR_CONFIG_CM33NS_H

// 定义使用cm33ns专用的日志系统
#define LSM6DS3TR_USE_CM33NS_LOG_CONTROL

#ifdef LSM6DS3TR_USE_CM33NS_LOG_CONTROL
    #include "log_control_cm33ns.h"
    
    // 重新映射日志宏到cm33ns版本
    #undef LOG_INFO
    #undef LOG_DEBUG  
    #undef LOG_ERROR
    #undef LOG_WARNING
    
    #define LOG_INFO(...)    LOG_INFO_CM33NS(__VA_ARGS__)
    #define LOG_DEBUG(...)   LOG_DEBUG_CM33NS(__VA_ARGS__)  
    #define LOG_ERROR(...)   LOG_ERROR_CM33NS(__VA_ARGS__)
    #define LOG_WARNING(...) LOG_WARNING_CM33NS(__VA_ARGS__)
#else
    #include "log_control.h"  // 使用标准版本
#endif

#endif /* LSM6DS3TR_CONFIG_CM33NS_H */