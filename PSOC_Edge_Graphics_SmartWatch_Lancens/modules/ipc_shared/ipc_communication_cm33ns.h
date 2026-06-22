/*******************************************************************************
 * @file        ipc_communication_cm33ns.h
 * @brief       CM33 NS IPC communication header
 * @version     1.0.0
 * @date        2026-02-20
 *
 * @details     CM33 Non-Secure IPC communication with CM55
 *              配置与官方 demo 完全一致 (PSOC_Edge_IPC_pipes)
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#ifndef IPC_COMMUNICATION_CM33NS_H_
#define IPC_COMMUNICATION_CM33NS_H_

#include "cy_result.h"
#include <stdbool.h>

/*******************************************************************************
 * Macros - 与官方 demo 完全一致
 ******************************************************************************/

/* IPC 端点配置 - 与官方 demo 一致 */
#define CY_IPC_MAX_ENDPOINTS            (5UL)
#define CY_IPC_CYPIPE_CLIENT_CNT        (8UL)

/* 兼容性定义 */
#define CY_IPC_CM33_MAX_ENDPOINTS       CY_IPC_MAX_ENDPOINTS
#define CY_IPC_CM33_CLIENT_CNT          CY_IPC_CYPIPE_CLIENT_CNT

/* 通道配置 - 与官方 demo 完全一致 */
#define CY_IPC_CHAN_CYPIPE_EP1          (4UL)   // CM33 通道
#define CY_IPC_INTR_CYPIPE_EP1          (4UL)   // CM33 中断
#define CY_IPC_CHAN_CYPIPE_EP2          (15UL)  // CM55 通道
#define CY_IPC_INTR_CYPIPE_EP2          (5UL)   // CM55 中断

/* 中断掩码 - 关键：两端使用相同的掩码 */
#define CY_IPC_CYPIPE_CHAN_MASK_EP1     CY_IPC_CH_MASK(CY_IPC_CHAN_CYPIPE_EP1)   // 0x10
#define CY_IPC_CYPIPE_CHAN_MASK_EP2     CY_IPC_CH_MASK(CY_IPC_CHAN_CYPIPE_EP2)   // 0x8000
#define CY_IPC_CYPIPE_INTR_MASK         (CY_IPC_CYPIPE_CHAN_MASK_EP1 | CY_IPC_CYPIPE_CHAN_MASK_EP2)  // 0x8010

/* CM33 端点配置 */
#define CM33_IPC_PIPE_EP_ADDR           (1UL)
#define CM33_IPC_PIPE_CLIENT_ID         (3UL)
#define CY_IPC_INTR_CYPIPE_PRIOR_EP1    (1UL)
#define CY_IPC_INTR_CYPIPE_MUX_EP1      (CY_IPC0_INTR_MUX(CY_IPC_INTR_CYPIPE_EP1))

/* CM55 端点配置 */
#define CM55_IPC_PIPE_EP_ADDR           (2UL)
#define CM55_IPC_PIPE_CLIENT_ID         (5UL)
#define CY_IPC_INTR_CYPIPE_PRIOR_EP2    (1UL)
#define CY_IPC_INTR_CYPIPE_MUX_EP2      (CY_IPC0_INTR_MUX(CY_IPC_INTR_CYPIPE_EP2))

/* 兼容性定义 - core_data_exchange 使用 */
#define CM33_IPC_EP_ADDR                CM33_IPC_PIPE_EP_ADDR
#define CM55_IPC_EP_ADDR                CM55_IPC_PIPE_EP_ADDR
#define CM33_IPC_CLIENT_ID              CM33_IPC_PIPE_CLIENT_ID
#define CM55_IPC_CLIENT_ID              CM55_IPC_PIPE_CLIENT_ID

/* 保留旧配置兼容性 */
#define CY_IPC_CM33_CHAN                CY_IPC_CHAN_CYPIPE_EP1
#define CY_IPC_CM33_INTR                CY_IPC_INTR_CYPIPE_EP1
#define CY_IPC_CM33_INTR_PRIORITY       (5UL)
#define CY_IPC_CM33_MUX                 CY_IPC_INTR_CYPIPE_MUX_EP1
#define CY_IPC_CM33_INTR_MASK           CY_IPC_CYPIPE_INTR_MASK
#define CY_IPC_CM33_CHAN                CY_IPC_CHAN_CYPIPE_EP1
#define CY_IPC_CM33_INTR                CY_IPC_INTR_CYPIPE_EP1

#define CY_IPC_CM55_CHAN                CY_IPC_CHAN_CYPIPE_EP2
#define CY_IPC_CM55_INTR                CY_IPC_INTR_CYPIPE_EP2
#define CY_IPC_CM55_INTR_PRIORITY       (5UL)
#define CY_IPC_CM55_MUX                 CY_IPC_INTR_CYPIPE_MUX_EP2
#define CY_IPC_CM55_INTR_MASK           CY_IPC_CYPIPE_INTR_MASK

/* 握手消息类型 */
#define IPC_CM33_HANDSHAKE_REQUEST     (0x01U)
#define IPC_CM33_HANDSHAKE_ACK         (0x02U)
#define IPC_CM33_HANDSHAKE_COMPLETE    (0x03U)

/*******************************************************************************
 * Type Definitions
 ******************************************************************************/

/* IPC 消息结构 - 与英飞凌官方 demo 一致 */
typedef struct {
    uint8_t  client_id;    /* 目标 Client ID (1 byte) */
    uint16_t intr_mask;    /* 中断掩码 (2 bytes) - 硬件修改 */
    uint8_t  cmd;          /* 消息类型 (1 byte) */
    uint32_t value;        /* 数据/序列号 (4 bytes) */
} ipc_cm33_msg_t;          /* Total: 8 字节 */

/*******************************************************************************
 * Function Prototypes
 ******************************************************************************/

/* IPC 初始化 */
cy_rslt_t ipc_communication_cm33ns_init(void);

/* 握手功能 */
cy_rslt_t ipc_handshake_cm33ns_init(void);
cy_rslt_t ipc_handshake_cm33ns_send_ack(void);
bool ipc_handshake_cm33ns_is_complete(void);

/* 中断服务函数 */
void Cy_SysIpcPipeIsrCm33(void);

#endif /* IPC_COMMUNICATION_CM33NS_H_ */
