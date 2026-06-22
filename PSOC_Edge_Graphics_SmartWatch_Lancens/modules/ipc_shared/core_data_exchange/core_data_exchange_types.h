/*******************************************************************************
 * @file        core_data_exchange_types.h
 * @brief       双核核心数据交换类型定义 (CM33-CM55)
 * @version     1.0.0
 * @date        2026-02-28
 *
 * @details     基于英飞凌官方 IPC Pipes demo 设计
 *              结构体与官方 demo 完全一致
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#ifndef CORE_DATA_EXCHANGE_TYPES_H_
#define CORE_DATA_EXCHANGE_TYPES_H_

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include "cy_result.h"

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * 编译器特性支持
 ******************************************************************************/

#if defined(__GNUC__)
    #define CORE_PACKED     __attribute__((packed))
#elif defined(__ARMCC_VERSION) || defined(__CC_ARM)
    #define CORE_PACKED     __packed
#else
    #define CORE_PACKED
#endif

/*******************************************************************************
 * 核心 IPC 消息格式 - 与英飞凌官方 demo 完全一致
 * 
 * 重要：不使用结构体，直接使用 uint32_t msgData[2] 数组，避免对齐问题！
 * 
 * 内存布局（小端）：
 *  msgData[0]:
 *    bit 0-7:   client_id    - 目标 Client ID
 *    bit 8-15:  intr_mask    - 中断掩码低8位（实际使用）
 *    bit 16-31: release mask - 英飞凌驱动强制覆盖！
 *  msgData[1]:
 *    bit 0-7:   cmd          - 消息类型
 *    bit 8-31:  data         - 实际数据
 ******************************************************************************/

/* 打包 msgData[0]：client_id + intr_mask */
static inline uint32_t ipc_pack_word0(uint8_t client_id, uint8_t intr_mask)
{
    return ((uint32_t)client_id) | (((uint32_t)intr_mask) << 8);
}

/* 打包 msgData[1]：cmd + data */
static inline uint32_t ipc_pack_word1(uint8_t cmd, uint32_t data)
{
    return ((data << 8) | (uint32_t)cmd);
}

/* 从 msgData[1] 解包 cmd */
static inline uint8_t ipc_unpack_cmd(uint32_t word1)
{
    return (uint8_t)(word1 & 0xFF);
}

/* 从 msgData[1] 解包 data */
static inline uint32_t ipc_unpack_data(uint32_t word1)
{
    return (word1 >> 8);
}

/* 打包完整消息到数组 */
static inline void ipc_pack_msg(uint32_t *msgData, uint8_t client_id, 
                                 uint8_t intr_mask, uint8_t cmd, uint32_t data)
{
    msgData[0] = ipc_pack_word0(client_id, intr_mask);
    msgData[1] = ipc_pack_word1(cmd, data);
}

/* 从数组解析消息（只解析需要的信息） */
static inline uint8_t ipc_parse_client_id(uint32_t word0)
{
    return (uint8_t)(word0 & 0xFF);
}

/* 消息大小检查 */
#define IPC_MSG_SIZE_BYTES  8
#define IPC_MSG_SIZE_WORDS  2

/*******************************************************************************
 * 消息类型定义 (cmd 字段，8-bit)
 ******************************************************************************/

/* 系统消息 (0x00 - 0x0F) - 双向 */
#define CORE_MSG_HANDSHAKE_REQ      0x01U   /* 握手请求 */
#define CORE_MSG_HANDSHAKE_ACK      0x02U   /* 握手确认 */
#define CORE_MSG_HEARTBEAT          0x03U   /* 心跳消息 */
#define CORE_MSG_ACK                0x04U   /* 通用 ACK */
#define CORE_MSG_NACK               0x05U   /* 通用 NACK */

/* 下行消息：CM55 → CM33 (0x10 - 0x3F) */
/* 功耗状态消息 (0x10 - 0x1F) */
#define CORE_MSG_POWER_STATE        0x10U   /* 功耗状态通知 */
#define CORE_MSG_POWER_REQ          0x11U   /* 功耗状态请求 */
#define CORE_MSG_POWER_ACK          0x12U   /* 功耗状态响应 */

/* 看门狗控制消息 (0x20 - 0x2F) */
#define CORE_MSG_WDOG_PAUSE         0x20U   /* 请求暂停看门狗 */
#define CORE_MSG_WDOG_RESUME        0x21U   /* 请求恢复看门狗 */

/* 电池信息消息 (0x30 - 0x3F) */
#define CORE_MSG_BAT_SOC_REQ        0x30U   /* 请求电池电量 (SOC) */
#define CORE_MSG_BAT_VOLTAGE_REQ    0x31U   /* 请求电池电压 */
#define CORE_MSG_BAT_SOC_RSP        0x32U   /* 电池电量响应 */
#define CORE_MSG_BAT_VOLTAGE_RSP    0x33U   /* 电池电压响应 */
#define CORE_MSG_CHARGER_STATUS     0x34U   /* 充电状态通知 (CM55 -> CM33) */

/* PPG 控制消息 (0x40 - 0x4F) - CM55 → CM33 */
#define CORE_MSG_PPG_CONTROL        0x40U   /* PPG 控制命令 */
#define CORE_MSG_PPG_ACK            0x41U   /* PPG 控制确认 */

/* 健康数据保存消息 (0x50 - 0x5F) - CM55 → CM33 */
#define CORE_MSG_HEALTH_DATA_SAVE   0x50U   /* 请求保存健康数据到Flash */
#define CORE_MSG_HEALTH_DATA_ACK    0x51U   /* 健康数据保存确认 */

/* 自动健康监测消息 (0x60 - 0x6F) - CM55 → CM33 */
#define CORE_MSG_AUTO_HEALTH_PAUSE  0x60U   /* 暂停自动健康监测 */
#define CORE_MSG_AUTO_HEALTH_RESUME 0x61U   /* 恢复自动健康监测 */

/* 工厂测试消息 (0x70 - 0x7F) - CM55 → CM33 */
#define CORE_MSG_FACTORY_TEST       0x70U   /* 启动工厂测试 */
#define CORE_MSG_FACTORY_TEST_DONE  0x71U   /* 工厂测试完成通知 */

/* 工厂测试子命令（data 字段低 8 位） */
#define FACTORY_TEST_CMD_GREY_CARD  0x01U
#define FACTORY_TEST_CMD_LEAKAGE    0x02U

/* PPG 控制命令定义 (data 字段低 8 位) */
#define PPG_CMD_STOP                0x00U   /* 停止 PPG */
#define PPG_CMD_START_HR            0x01U   /* 启动心率测量 */
#define PPG_CMD_START_SPO2          0x02U   /* 启动血氧测量 */

/* 上行消息：CM33 → CM55 (0x40 - 0x7F) */
#define CORE_MSG_HR_DATA            0x40U   /* 心率数据 */
#define CORE_MSG_SPO2_DATA          0x41U   /* 血氧数据 */
#define CORE_MSG_STEPS_DATA         0x50U   /* 步数数据 */
#define CORE_MSG_MOTION_DATA        0x51U   /* 运动数据 */
#define CORE_MSG_FALL_DETECT        0x52U   /* 跌倒检测 */
#define CORE_MSG_FALL_CANCEL_ACK    0x53U   /* 跌倒取消确认 */
#define CORE_MSG_FALL_CONFIRM_ACK   0x54U   /* 跌倒确认响应 */

/* 下行消息：CM55 → CM33 (0x80 - 0x9F) */
#define CORE_MSG_FALL_CANCEL        0x80U   /* 取消跌倒报警 */
#define CORE_MSG_FALL_CONFIRM       0x81U   /* 确认跌倒报警 */
#define CORE_MSG_FALL_DATA_REQ      0x82U   /* 请求跌倒数据 */

/* 跌倒事件类型定义（用于 CORE_MSG_FALL_DETECT 的 data 字段低 8 位） */
typedef enum {
    FALL_EVENT_NONE           = 0x00,  /* 无事件 */
    FALL_EVENT_DETECTED       = 0x01,  /* 跌倒检测到 */
    FALL_EVENT_CONFIRMED      = 0x02,  /* 用户已确认 */
    FALL_EVENT_CANCELLED      = 0x03   /* 用户已取消 */
} fall_event_type_t;

/* 打包跌倒事件消息到 32-bit value */
static inline uint32_t core_pack_fall_event(fall_event_type_t event_type, uint32_t timestamp_ms)
{
    /* bit 0-7:   event_type (跌倒事件类型) */
    /* bit 8-31:  timestamp_ms (时间戳，低24位) */
    return ((timestamp_ms & 0xFFFFFFU) << 8) | ((uint32_t)event_type & 0xFFU);
}

/* 从 value 解包跌倒事件类型 */
static inline fall_event_type_t core_unpack_fall_event_type(uint32_t value)
{
    return (fall_event_type_t)(value & 0xFFU);
}

/* 从 value 解包跌倒时间戳 */
static inline uint32_t core_unpack_fall_timestamp(uint32_t value)
{
    return (value >> 8) & 0xFFFFFFU;
}

/*******************************************************************************
 * QoS 等级定义
 ******************************************************************************/

typedef enum {
    CORE_QOS_BEST_EFFORT = 0,   /* 不等待 ACK，用于高频数据 */
    CORE_QOS_RELIABLE = 1,      /* 等待 ACK，用于重要消息 */
    CORE_QOS_CRITICAL = 2       /* 等待 ACK + 重传，用于关键消息 */
} core_qos_t;

/*******************************************************************************
 * 功耗状态定义
 ******************************************************************************/

typedef enum {
    CORE_POWER_STATE_HP         = 0x00,  /* High Performance, 400MHz */
    CORE_POWER_STATE_LP         = 0x01,  /* Low Power, 140MHz */
    CORE_POWER_STATE_ULP        = 0x02,  /* Ultra Low Power, 50MHz */
    CORE_POWER_STATE_DEEP_SLEEP = 0x03,  /* Deep Sleep */
    CORE_POWER_STATE_HIBERNATE  = 0x04,  /* Hibernate */
    CORE_POWER_STATE_INVALID    = 0xFF
} core_power_state_t;

/*******************************************************************************
 * 功耗状态消息 - 打包到 value 字段的高 24 位
 *
 * 注意：value 的低 8 位 (bit 0-7) 用于存储 cmd！
 * 
 * 编码（在 msgData[1] 中）：
 *  bit 0-7:   cmd (由 IPC 消息填充)
 *  bit 8-15:  new_state (core_power_state_t)
 *  bit 16-23: old_state (core_power_state_t)
 *  bit 24-31: uart_divider (uint8_t, 只存低 8 位，最大 255 足够覆盖 62)
 ******************************************************************************/

typedef struct {
    uint8_t  new_state;      /* 新功耗状态 */
    uint8_t  old_state;      /* 原功耗状态 */
    uint8_t  uart_divider;   /* UART 分频器值（低 8 位） */
} core_power_state_msg_t;

/*******************************************************************************
 * UART 分频器配置 (与硬件匹配)
 ******************************************************************************/

#define CORE_UART_DIV_HP            62U   /* 400MHz / 115200 ≈ 62 */
#define CORE_UART_DIV_LP            22U   /* 140MHz / 115200 ≈ 22 */
#define CORE_UART_DIV_ULP           8U    /* 50MHz / 115200 ≈ 8 */

#define CORE_SYSCLK_FREQ_HP_HZ      400000000U
#define CORE_SYSCLK_FREQ_LP_HZ      140000000U
#define CORE_SYSCLK_FREQ_ULP_HZ     50000000U

/*******************************************************************************
 * 辅助函数：获取系统时钟频率（查表法）
 ******************************************************************************/

static inline uint32_t core_get_sysclk_freq(core_power_state_t state)
{
    switch (state) {
        case CORE_POWER_STATE_HP:   return CORE_SYSCLK_FREQ_HP_HZ;
        case CORE_POWER_STATE_LP:   return CORE_SYSCLK_FREQ_LP_HZ;
        case CORE_POWER_STATE_ULP:  return CORE_SYSCLK_FREQ_ULP_HZ;
        default:                    return 0U;
    }
}

/*******************************************************************************
 * 辅助函数：获取 UART 分频器（查表法）
 ******************************************************************************/

static inline uint8_t core_get_uart_divider(core_power_state_t state)
{
    switch (state) {
        case CORE_POWER_STATE_HP:   return (uint8_t)CORE_UART_DIV_HP;
        case CORE_POWER_STATE_LP:   return (uint8_t)CORE_UART_DIV_LP;
        case CORE_POWER_STATE_ULP:  return (uint8_t)CORE_UART_DIV_ULP;
        default:                    return (uint8_t)CORE_UART_DIV_HP;
    }
}

/*******************************************************************************
 * 功耗状态消息打包/解包辅助函数
 * 
 * 注意：value 的低 8 位 (bit 0-7) 用于存储 cmd！
 * 
 * 数据布局（在 msgData[1] / value 中）：
 *   bit 0-7:   cmd (由 IPC 消息填充，打包时保持为 0)
 *   bit 8-15:  new_state
 *   bit 16-23: old_state  
 *   bit 24-31: uart_divider
 ******************************************************************************/

/**
 * @brief 打包功耗状态消息到 32-bit value（cmd 位保持为 0）
 */
static inline uint32_t core_pack_power_state(core_power_state_t new_state,
                                              core_power_state_t old_state,
                                              uint8_t uart_divider)
{
    /* 将数据放在 bit 8-31，bit 0-7 保持为 0（后续由 ipc_pack_word1 填入 cmd） */
    return (((uint32_t)uart_divider << 24) |
            ((uint32_t)old_state << 16) |
            ((uint32_t)new_state << 8));
}

/**
 * @brief 从 32-bit value 解包功耗状态消息（跳过 cmd）
 */
static inline void core_unpack_power_state(uint32_t value, core_power_state_msg_t *msg)
{
    if (msg != NULL) {
        msg->new_state = (uint8_t)((value >> 8) & 0xFF);   /* bit 8-15 */
        msg->old_state = (uint8_t)((value >> 16) & 0xFF);  /* bit 16-23 */
        msg->uart_divider = (uint8_t)((value >> 24) & 0xFF); /* bit 24-31 */
    }
}

/**
 * @brief 从 value 获取新功耗状态（跳过 cmd）
 */
static inline core_power_state_t core_get_power_state_new(uint32_t value)
{
    return (core_power_state_t)((value >> 8) & 0xFF);
}

/**
 * @brief 从 value 获取原功耗状态（跳过 cmd）
 */
static inline core_power_state_t core_get_power_state_old(uint32_t value)
{
    return (core_power_state_t)((value >> 16) & 0xFF);
}

/**
 * @brief 从 value 获取 UART 分频器（跳过 cmd）
 */
static inline uint8_t core_get_uart_divider_from_value(uint32_t value)
{
    return (uint8_t)((value >> 24) & 0xFF);
}

/*******************************************************************************
 * PPG 控制消息打包/解包辅助函数
 ******************************************************************************/

/**
 * @brief 打包 PPG 控制命令到 32-bit value（cmd 位保持为 0）
 * @param ppg_cmd PPG 命令 (PPG_CMD_STOP/START_HR/START_SPO2)
 * @return uint32_t 打包后的值
 */
static inline uint32_t core_pack_ppg_control(uint8_t ppg_cmd)
{
    /* 修正：直接返回命令值，不要在这里移位。
     * 实际的移位由 ipc_pack_word1(CORE_MSG_PPG_CONTROL, value) 中的 (value << 8) 完成。
     */
    return (uint32_t)ppg_cmd;
}

/**
 * @brief 从 32-bit value 解包 PPG 控制命令（跳过 cmd）
 * @param value msgData[1] 的值
 * @return uint8_t PPG 命令
 */
static inline uint8_t core_unpack_ppg_control(uint32_t value)
{
    /* 修正：配合 ipc_unpack_data(value) 使用，或者直接右移 8 位。
     * 因为 ipc_pack_word1 将数据放到了 bit 8-31。
     */
    return (uint8_t)((value >> 8) & 0xFF);
}

/*******************************************************************************
 * ACK 统计结构体
 ******************************************************************************/

typedef struct {
    uint32_t tx_total;
    uint32_t tx_success;
    uint32_t tx_timeout;
    uint32_t tx_retry;
    uint32_t tx_failed;
    uint32_t rx_total;
    uint32_t rx_ack_sent;
    uint16_t last_tx_seq;
    uint16_t last_rx_seq;
    uint32_t seq_mismatch;
} core_ipc_stats_t;

#define CORE_IPC_STATS_INVALID_SEQ  0xFFFF

/*******************************************************************************
 * 配置选项
 ******************************************************************************/

/* ACK 等待超时 (毫秒) */
#define CORE_ACK_TIMEOUT_MS           100U

/* 最大重传次数 */
#define CORE_MAX_RETRIES              3U

/*******************************************************************************
 * 调试宏
 ******************************************************************************/

#ifdef CORE_DATA_EXCHANGE_DEBUG
    #define CORE_DBG_PRINT(fmt, ...)  printf(fmt, ##__VA_ARGS__)
#else
    #define CORE_DBG_PRINT(fmt, ...)  ((void)0)
#endif

#ifdef __cplusplus
}
#endif

#endif /* CORE_DATA_EXCHANGE_TYPES_H_ */
