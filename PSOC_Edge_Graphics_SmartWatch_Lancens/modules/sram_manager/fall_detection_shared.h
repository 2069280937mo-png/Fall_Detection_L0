/*******************************************************************************
 * @file        fall_detection_shared.h
 * @brief       跌倒检测SRAM共享结构定义
 * @version     1.0.0
 * @date        2026-06-04
 *
 * @details     CM33-NS 检测到跌倒后写入事件数据和快照，CM55 读取并显示
 *              存储位置：SRAM 预留扩展区
 *
 * @note        该头文件被 CM33-NS 和 CM55 同时包含，必须保持同步
 * @copyright   xiaomo
 ******************************************************************************/

#ifndef FALL_DETECTION_SHARED_H_
#define FALL_DETECTION_SHARED_H_

#include <stdint.h>
#include <stdbool.h>
#include "sram_layout.h"

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * SRAM 布局定义
 ******************************************************************************/

/* 跌倒检测数据区 - 放在 SRAM 预留扩展区 */
#define FALL_DETECTION_SRAM_OFFSET    (SRAM_OFFSET_RESERVED + 0x0000UL)  /**< 0x11000 */
#define FALL_DETECTION_SRAM_SIZE      (256UL)                             /**< 分配 256B (仅事件状态) */

/*******************************************************************************
 * 跌倒事件状态定义
 ******************************************************************************/

typedef enum {
    FALL_STATE_IDLE           = 0x00,  /**< 空闲状态 */
    FALL_STATE_DETECTED       = 0x01,  /**< 跌倒已检测 */
    FALL_STATE_USER_CANCELLED = 0x02,  /**< 用户已取消 */
    FALL_STATE_USER_CONFIRMED = 0x03,  /**< 用户已确认 */
    FALL_STATE_AUTO_DIALING   = 0x04   /**< 自动拨号中 */
} fall_state_t;

/*******************************************************************************
 * 跌倒事件数据结构（简化版）
 ******************************************************************************/
typedef struct __attribute__((packed)) {
    volatile uint8_t  event_state;           /**< 当前状态 (fall_state_t) */
    volatile uint8_t  confidence;            /**< ML置信度 (0-100) */
    volatile uint16_t stillness_duration_ms; /**< 静止持续时间 (ms) */
    volatile uint32_t fall_timestamp_ms;     /**< 跌倒发生时间戳 (ms) */
    volatile uint32_t detection_timestamp_ms;/**< 检测完成时间戳 (ms) */
    volatile uint8_t  reserved[8];           /**< 预留扩展 */
} fall_event_data_t;

/*******************************************************************************
 * 完整的跌倒检测共享数据结构
 ******************************************************************************/
typedef struct __attribute__((packed)) {
    volatile uint8_t  magic[2];              /**< 魔术字 "FD" = 0x4644 */
    volatile uint8_t  version;               /**< 数据格式版本 (0x01) */
    volatile uint8_t  data_ready;            /**< 数据就绪标志 (0=未就绪, 1=就绪) */
    
    fall_event_data_t    event;              /**< 跌倒事件数据 */
    
    volatile uint32_t checksum;              /**< 校验和 */
    volatile uint8_t  reserved[16];          /**< 预留对齐 */
} fall_detection_shared_t;

/*******************************************************************************
 * 辅助宏
 ******************************************************************************/

/* 获取 SRAM 地址 */
#define FALL_DETECTION_SRAM_ADDR      (SRAM_SHARED_BASE_ADDR + FALL_DETECTION_SRAM_OFFSET)

/* 获取结构体指针 */
#define FALL_DETECTION_DATA_PTR       ((fall_detection_shared_t *)FALL_DETECTION_SRAM_ADDR)

/* 魔术字定义 */
#define FALL_DETECTION_MAGIC          0x4644UL  /* "FD" */
#define FALL_DETECTION_VERSION        0x01

/* 数据有效性检查 */
#define FALL_DETECTION_IS_VALID(ptr)  \
    ((ptr) != NULL && \
     (ptr)->magic[0] == 0x46 && \
     (ptr)->magic[1] == 0x44 && \
     (ptr)->version == FALL_DETECTION_VERSION)

/*******************************************************************************
 * 函数声明
 ******************************************************************************/

#ifdef __cplusplus
}
#endif

#endif /* FALL_DETECTION_SHARED_H_ */