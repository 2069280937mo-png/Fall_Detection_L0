/*******************************************************************************
 * @file        sensor_data_shared.h
 * @brief       传感器数据共享结构体定义（CM33-CM55 双核共用）
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-03-12
 *
 * @details     该文件定义了 PPG 心率/血氧和 G-sensor 加速度数据的共享结构体
 *              用于 CM33-NS 和 CM55 之间的传感器数据交换
 *              数据存储在 SRAM 共享区，双核均可直接访问
 *              
 *              内存布局（基于 SRAM_SHARED_BASE_ADDR = 0x26220000）：
 *              - 偏移 0x0000-0x00FF: 传感器数据区（256 bytes）
 *              - 偏移 0x0100-0x01FF: 保留区
 *              
 * @note        该头文件被 CM33-NS 和 CM55 同时包含，结构体必须保持同步
 *              使用 volatile 确保编译器不会优化掉内存访问
 *              使用 __attribute__((packed)) 确保结构体布局一致
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-03-12  liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#ifndef SENSOR_DATA_SHARED_H_
#define SENSOR_DATA_SHARED_H_

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * Macros
 ******************************************************************************/

/* 传感器数据在 SRAM 共享区的偏移地址 */
#define SENSOR_DATA_SRAM_OFFSET     0x0000UL    /**< 传感器数据区偏移 */
#define SENSOR_DATA_SRAM_SIZE       256UL       /**< 传感器数据区大小 */

/* 双缓冲机制 */
#define SENSOR_DATA_BUFFER_COUNT    2           /**< 双缓冲区数量 */

/* 数据有效标志 */
#define SENSOR_DATA_MAGIC_VALID     0x5344UL    /**< "SD" = Sensor Data */
#define SENSOR_DATA_VERSION         0x0100      /**< 版本 1.0 */

/*******************************************************************************
 * Data Structures
 ******************************************************************************/

/**
 * @brief PPG 传感器数据结构
 * 
 * 包含心率、血氧测量数据及状态信息
 * 大小: 16 bytes
 */
typedef struct __attribute__((packed)) {
    volatile uint8_t  hr_value;           /**< 心率值 (BPM), 0=无效 */
    volatile uint8_t  spo2_value;         /**< 血氧值 (%), 0=无效 */
    volatile uint8_t  hr_quality;         /**< 心率信号质量 (0-100) */
    volatile uint8_t  spo2_quality;       /**< 血氧信号质量 (0-100) */
    volatile uint32_t timestamp_ms;       /**< 时间戳 (毫秒) */
    volatile uint8_t  touch_flag;         /**< 触摸检测标志 (1=有触摸) */
    volatile uint8_t  spo2_opt_flag;      /**< SpO2算法品质标志 (0=未出值, 1=好信号, 3=信号弱, 4=运动干扰, 5=不出值, 6=复用前值) */
    volatile uint16_t touch_value;        /**< 触摸原始ADC值 (0-65535) */
    volatile uint8_t  reserved[4];        /**< 保留对齐 (填充至16字节) */
} ppg_sensor_data_t;

/**
 * @brief G-sensor 加速度数据结构
 * 
 * 包含三轴加速度数据
 * 大小: 8 bytes
 */
typedef struct __attribute__((packed)) {
    volatile int16_t  acc_x;              /**< X轴加速度 (原始值) */
    volatile int16_t  acc_y;              /**< Y轴加速度 (原始值) */
    volatile int16_t  acc_z;              /**< Z轴加速度 (原始值) */
    volatile uint16_t reserved;           /**< 保留对齐 */
} gsensor_data_t;

/**
 * @brief 步数计数器数据结构
 * 
 * 包含步数及相关运动数据
 * 大小: 16 bytes
 */
typedef struct __attribute__((packed)) {
    volatile uint32_t step_count;         /**< 当前步数 */
    volatile uint32_t step_target;        /**< 步数目标 (如 10000)，0=无目标 */
    volatile uint16_t distance_m;         /**< 距离 (米) */
    volatile uint16_t calories_kcal;      /**< 卡路里 (千卡) */
    volatile uint8_t  reserved[4];        /**< 保留对齐 (填充至16字节) */
} step_counter_data_t;

/**
 * @brief 传感器状态标志
 * 
 * 记录各传感器的工作状态
 */
typedef struct __attribute__((packed)) {
    volatile uint8_t  ppg_mode;           /**< PPG 模式: 0=idle, 1=HR, 2=SpO2 */
    volatile uint8_t  ppg_running;        /**< PPG 运行状态: 0=停止, 1=运行中 */
    volatile uint8_t  gsensor_running;    /**< G-sensor 运行状态 */
    volatile uint8_t  reserved;           /**< 保留对齐 */
} sensor_status_flags_t;

/**
 * @brief 传感器数据包头
 * 
 * 用于数据完整性校验
 * 大小: 8 bytes
 */
typedef struct __attribute__((packed)) {
    volatile uint16_t magic;              /**< 魔术字 0x5344 */
    volatile uint16_t version;            /**< 数据格式版本 */
    volatile uint32_t sequence_num;       /**< 数据包序列号 */
} sensor_data_header_t;

/**
 * @brief 完整的传感器数据结构（双缓冲）
 * 
 * 这是实际存储在 SRAM 中的数据结构
 * 使用双缓冲机制确保数据一致性
 * 总大小: 128 bytes * 2 = 256 bytes
 */
typedef struct __attribute__((packed)) {
    sensor_data_header_t   header;        /**< 数据包头 (8字节) */
    sensor_status_flags_t  status;        /**< 状态标志 (4字节) */
    ppg_sensor_data_t      ppg;           /**< PPG 数据 (16字节) */
    gsensor_data_t         gsensor;       /**< G-sensor 数据 (8字节) */
    step_counter_data_t    steps;         /**< 步数数据 (16字节) */
    volatile uint32_t      checksum;      /**< 校验和 (4字节) */
    volatile uint32_t      reserved[2];   /**< 保留扩展 (8字节，填充至64字节) */
} sensor_data_buffer_t;

/**
 * @brief SRAM 传感器数据共享区结构
 * 
 * 完整的 SRAM 传感器数据区布局
 */
typedef struct __attribute__((packed)) {
    sensor_data_buffer_t buffer[SENSOR_DATA_BUFFER_COUNT];  /**< 双缓冲区 (64*2=128字节) */
    volatile uint8_t     active_buffer_idx;                 /**< 当前活动缓冲区索引 (0 或 1) */
    volatile uint8_t     ppg_manual_discard_request;        /**< 0=无, 1=discard HR, 2=discard SpO2 */
    volatile uint8_t     reserved[126];                     /**< 填充至 256 bytes (256-128-2=126) */
} sensor_shared_memory_t;

/*******************************************************************************
 * Static Assertions
 ******************************************************************************/

/* 编译时检查结构体大小 */
#define STATIC_ASSERT(condition, msg) _Static_assert(condition, msg)

STATIC_ASSERT(sizeof(ppg_sensor_data_t) == 16, "ppg_sensor_data_t size mismatch");
STATIC_ASSERT(sizeof(gsensor_data_t) == 8, "gsensor_data_t size mismatch");
STATIC_ASSERT(sizeof(step_counter_data_t) == 16, "step_counter_data_t size mismatch");
STATIC_ASSERT(sizeof(sensor_data_buffer_t) == 64, "sensor_data_buffer_t size mismatch");
STATIC_ASSERT(sizeof(sensor_shared_memory_t) == 256, "sensor_shared_memory_t size mismatch");

/*******************************************************************************
 * Inline Functions
 ******************************************************************************/

/**
 * @brief 计算数据包校验和
 * 
 * @param data 指向数据包的指针
 * @return uint32_t 校验和值
 */
static inline uint32_t sensor_data_calc_checksum(const sensor_data_buffer_t *data)
{
    const uint8_t *bytes = (const uint8_t *)data;
    uint32_t checksum = 0;
    
    /* 计算除 checksum 字段外的所有字节的和 */
    for (size_t i = 0; i < offsetof(sensor_data_buffer_t, checksum); i++) {
        checksum += bytes[i];
    }
    
    return checksum;
}

/**
 * @brief 验证数据包有效性
 * 
 * @param data 指向数据包的指针
 * @return true 数据有效
 * @return false 数据无效
 */
static inline bool sensor_data_is_valid(const sensor_data_buffer_t *data)
{
    if (data == NULL) {
        return false;
    }
    
    /* 检查魔术字 */
    if (data->header.magic != SENSOR_DATA_MAGIC_VALID) {
        return false;
    }
    
    /* 检查版本 */
    if (data->header.version != SENSOR_DATA_VERSION) {
        return false;
    }
    
    /* 校验和检查（可选，性能敏感时可禁用） */
    /* if (data->checksum != sensor_data_calc_checksum(data)) {
        return false;
    } */
    
    return true;
}

#ifdef __cplusplus
}
#endif

#endif /* SENSOR_DATA_SHARED_H_ */
