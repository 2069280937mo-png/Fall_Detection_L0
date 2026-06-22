/*******************************************************************************
 * @file        ipc_watchdog_pipe.h
 * @brief       IPC 看门狗心跳专用通道配置头文件
 * @details     物理隔离看门狗心跳与业务消息，使用 IPC0 内独立通道
 *              CH6/INTR6 (CM33) + CH14/INTR7 (CM55)
 * @version     1.0.0
 * @date        2026-05-27
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#ifndef IPC_WATCHDOG_PIPE_H_
#define IPC_WATCHDOG_PIPE_H_

#include "cy_result.h"
#include <stdint.h>
#include <stdbool.h>

/*******************************************************************************
 * 端点数组配置
 ******************************************************************************/
#define CY_IPC_WDOG_MAX_ENDPOINTS       (5UL)
#define CY_IPC_WDOG_CLIENT_CNT          (8UL)

/*******************************************************************************
 * 看门狗心跳通道 — IPC0 内，与业务完全隔离
 * 
 * 选择依据：
 * - IPC0 CH0/1: Secure Enclave 预留
 * - IPC0 CH2: RRAM 锁预留
 * - IPC0 CH3: PDL 信号量预留
 * - IPC0 CH4: 业务 CM33
 * - IPC0 CH5: CM33_NS 预留
 * - IPC0 CH15: 业务 CM55
 * - 可用范围: CH6-CH14
 ******************************************************************************/
#define CY_IPC_CHAN_WDOG_CM33           (6UL)   // CM33 接收通道
#define CY_IPC_INTR_WDOG_CM33           (6UL)   // CM33 中断
#define CY_IPC_CHAN_WDOG_CM55           (14UL)  // CM55 接收通道
#define CY_IPC_INTR_WDOG_CM55           (7UL)   // CM55 中断

/*******************************************************************************
 * 中断掩码 — 必须同时包含两端通道（v2 关键修复原则）
 * CH6 -> bit6 = 0x0040, CH14 -> bit14 = 0x4000
 ******************************************************************************/
#define CY_IPC_WDOG_CHAN_MASK_CM33      CY_IPC_CH_MASK(CY_IPC_CHAN_WDOG_CM33)   // 0x0040
#define CY_IPC_WDOG_CHAN_MASK_CM55      CY_IPC_CH_MASK(CY_IPC_CHAN_WDOG_CM55)   // 0x4000
#define CY_IPC_WDOG_INTR_MASK           (CY_IPC_WDOG_CHAN_MASK_CM33 | CY_IPC_WDOG_CHAN_MASK_CM55)  // 0x4040

/*******************************************************************************
 * 端点地址 — 避开业务 EP1/EP2
 ******************************************************************************/
#define CY_IPC_WDOG_EP_ADDR_CM33        (3UL)
#define CY_IPC_WDOG_EP_ADDR_CM55        (3UL)

/*******************************************************************************
 * Client ID — 避开业务 Client 3/5
 ******************************************************************************/
#define CY_IPC_WDOG_CLIENT_ID           (7UL)

/*******************************************************************************
 * 中断优先级 — 高于业务优先级 5，确保看门狗及时响应
 ******************************************************************************/
#define CY_IPC_WDOG_INTR_PRIORITY       (3UL)

/*******************************************************************************
 * NVIC 中断映射 — 使用 CY_IPC0_INTR_MUX（同业务 Pipe，经过验证）
 ******************************************************************************/
#define CY_IPC_WDOG_INTR_MUX_CM33       (CY_IPC0_INTR_MUX(CY_IPC_INTR_WDOG_CM33))
#define CY_IPC_WDOG_INTR_MUX_CM55       (CY_IPC0_INTR_MUX(CY_IPC_INTR_WDOG_CM55))

/*******************************************************************************
 * 看门狗心跳消息类型（业务消息范围 0x01-0x61 之外）
 ******************************************************************************/
#define CORE_MSG_WDOG_HEARTBEAT         0x70U
#define CORE_MSG_WDOG_HEARTBEAT_ACK     0x71U

/*******************************************************************************
 * CM33 侧函数声明
 ******************************************************************************/
#if defined(CY_CPU_CORTEX_M33)
cy_rslt_t ipc_watchdog_pipe_cm33_init(void);
void Cy_SysIpcPipeIsrWdogCm33(void);
#endif

/*******************************************************************************
 * CM55 侧函数声明
 ******************************************************************************/
#if (defined(__ARM_ARCH_8_1M_MAIN__) && (__ARM_ARCH_8_1M_MAIN__ == 1)) || \
    (defined(__ARM_ARCH_8M_MAIN__) && (__ARM_ARCH_8M_MAIN__ == 1))
cy_rslt_t ipc_watchdog_pipe_cm55_init(void);
cy_rslt_t ipc_watchdog_pipe_cm55_send_hb(uint32_t seq_num);
#endif

#endif /* IPC_WATCHDOG_PIPE_H_ */
