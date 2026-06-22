/*******************************************************************************
 * @file        ipc_watchdog_pipe_cm33ns.c
 * @brief       CM33 侧 IPC 看门狗心跳专用通道实现（Drv 层直接驱动）
 * @details     绕过 Cy_IPC_Pipe_* 全局单例，直接使用 Cy_IPC_Drv_* API
 *              操作 CH6/INTR6，与业务 Pipe 完全物理隔离。
 *              
 *              背景：Cy_IPC_Pipe_Config() 是全局单例（static 指针只赋值一次），
 *              业务 Pipe 先初始化后，看门狗 Pipe 调用 Cy_IPC_Pipe_Config() 被静默忽略，
 *              Cy_IPC_Pipe_Init() 第二次调用会覆盖业务端点数组和中断向量表，
 *              导致启动卡死或业务 IPC 损坏。
 * @version     2.0.0
 * @date        2026-05-27
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#include "ipc_watchdog_pipe.h"
#include "ipc_watchdog.h"
#include "core_data_exchange_cm33ns.h"
#include "main.h"  /* 获取 ENABLE_IPC_WATCHDOG_cm33ns 宏 */
#include "cy_ipc_drv.h"
#include "cy_sysint.h"
#include <stdio.h>

#if ENABLE_IPC_WATCHDOG_cm33ns

/*******************************************************************************
 * Static Function Prototypes
 ******************************************************************************/

static void wdog_hb_callback(uint32_t *msgData);

/*******************************************************************************
 * Function Definitions
 ******************************************************************************/

/*******************************************************************************
 * @fn          void Cy_SysIpcPipeIsrWdogCm33(void)
 * @brief       WDOG IPC ISR — 直接操作 Drv 层，不依赖 Pipe 全局端点数组
 * @details     处理 INTR6 的 notify（CM55 发送消息）和 release 中断。
 *              完全复制 Cy_IPC_Pipe_ExecCallback 的核心逻辑，但只操作
 *              看门狗专用的 CH6/INTR6，不触及业务 Pipe 的任何资源。
 ******************************************************************************/
void Cy_SysIpcPipeIsrWdogCm33(void)
{
#if 0
    printf("[WDOG_ISR] INTR6 triggered\r\n");
#endif

    IPC_INTR_STRUCT_Type *ipcIntr = Cy_IPC_Drv_GetIntrBaseAddr(CY_IPC_INTR_WDOG_CM33);
    uint32_t shadowIntr = Cy_IPC_Drv_GetInterruptStatusMasked(ipcIntr);

    /* ---------- 处理 notify 中断（CM55 发送的心跳消息） ---------- */
    uint32_t notifyMask = Cy_IPC_Drv_ExtractAcquireMask(shadowIntr);
    if (0UL != notifyMask)
    {
        /* 清除 notify 中断 */
        Cy_IPC_Drv_ClearInterrupt(ipcIntr, CY_IPC_NO_NOTIFICATION, notifyMask);

        IPC_STRUCT_Type *ipcChan = Cy_IPC_Drv_GetIpcBaseAddress(CY_IPC_CHAN_WDOG_CM33);
        if (Cy_IPC_Drv_IsLockAcquired(ipcChan))
        {
            void *msgTempPtr = NULL;
            if (CY_IPC_DRV_SUCCESS == Cy_IPC_Drv_ReadMsgPtr(ipcChan, &msgTempPtr))
            {
                uint32_t *msgPtr = (uint32_t *)GET_ALIAS_ADDRESS(msgTempPtr);
#if 0
                uint32_t word1 = msgPtr[1];
                uint8_t cmd = (uint8_t)(word1 & 0xFF);
                uint32_t seq = (word1 >> 8) & 0xFFFF;
                printf("[WDOG_ISR] HB recv, cmd=0x%02X, seq=%u\r\n", (unsigned)cmd, (unsigned)seq);
#endif
                wdog_hb_callback(msgPtr);
#if 0
                printf("[WDOG_ISR] Feed OK\r\n");
#endif
            }

            /* 
             * 释放通道。
             * CM55 不需要 ACK/release 中断（单向心跳），因此传 CY_IPC_NO_NOTIFICATION。
             * 这避免了 CM55 侧需要配置 INTR7 ISR 的复杂性。
             */
            (void)Cy_IPC_Drv_LockRelease(ipcChan, CY_IPC_NO_NOTIFICATION);
        }
    }

    /* ---------- 处理 release 中断（如有） ---------- */
    uint32_t releaseMask = Cy_IPC_Drv_ExtractReleaseMask(shadowIntr);
    if (0UL != releaseMask)
    {
        Cy_IPC_Drv_ClearInterrupt(ipcIntr, releaseMask, CY_IPC_NO_NOTIFICATION);
    }

    /* 与官方 PDL 保持一致：dummy read 确保中断在函数返回前已清除 */
    (void)Cy_IPC_Drv_GetInterruptStatus(ipcIntr);

#if 0
    printf("[WDOG_ISR] Done\r\n");
#endif
}

/*******************************************************************************
 * @fn          static void wdog_hb_callback(uint32_t *msgData)
 * @brief       看门狗心跳回调 — 保持与 v1.0 完全一致的行为
 ******************************************************************************/
static void wdog_hb_callback(uint32_t *msgData)
{
    if (msgData == NULL) return;
    
    /* 立即复制 — v2 关键修复原则，避免硬件改写数据 */
    uint32_t word0 = msgData[0];
    uint32_t word1 = msgData[1];
    
    (void)word0;
    uint8_t cmd = (uint8_t)(word1 & 0xFF);
    
    if (cmd == CORE_MSG_WDOG_HEARTBEAT) {
        /* 设置连接状态（供业务层查询） */
        g_connected = true;
        /* 喂狗 — 直接调用，不触发任务通知，保持 ISR 极简 */
        ipc_wdog_feed();
    }
}

/*******************************************************************************
 * @fn          cy_rslt_t ipc_watchdog_pipe_cm33_init(void)
 * @brief       初始化看门狗 IPC 通道 — 直接配置 NVIC 和中断掩码
 * @details     不再调用 Cy_IPC_Pipe_Config/Cy_IPC_Pipe_Init，完全绕过
 *              PDL Pipe 层的全局单例限制。
 ******************************************************************************/
cy_rslt_t ipc_watchdog_pipe_cm33_init(void)
{
#if 0
    printf("[WDOG_INIT] CM33 CH6/INTR6 init start\r\n");
#endif

    IPC_INTR_STRUCT_Type *ipcIntr = Cy_IPC_Drv_GetIntrBaseAddr(CY_IPC_INTR_WDOG_CM33);

    /* 清除可能残留的 pending 中断，避免初始化后立即误触发 ISR */
    Cy_IPC_Drv_ClearInterrupt(ipcIntr, 0xFFu, 0xFFu);
#if 0
    printf("[WDOG_INIT] Pending cleared\r\n");
#endif

    /* 
     * 设置中断掩码：仅允许 CH6 的 notify 中断。
     * release 中断不需要（LockRelease 传 CY_IPC_NO_NOTIFICATION）。
     * CY_IPC_CH_MASK(ch) = (1u << ch)
     */
    uint32_t chMask = CY_IPC_CH_MASK(CY_IPC_CHAN_WDOG_CM33);
    Cy_IPC_Drv_SetInterruptMask(ipcIntr, 0UL, chMask);

    /* 配置 NVIC 中断 — 使用与业务 Pipe 相同的 Cy_SysInt_Init + NVIC_EnableIRQ 模式 */
    cy_stc_sysint_t ipc_intr_config = {
        .intrSrc = (IRQn_Type)CY_IPC_WDOG_INTR_MUX_CM33,
        .intrPriority = CY_IPC_WDOG_INTR_PRIORITY
    };

    (void)Cy_SysInt_Init(&ipc_intr_config, &Cy_SysIpcPipeIsrWdogCm33);
    NVIC_EnableIRQ(ipc_intr_config.intrSrc);
    NVIC_SetPriority(ipc_intr_config.intrSrc, CY_IPC_WDOG_INTR_PRIORITY);
#if 0
    printf("[WDOG_INIT] NVIC enabled\r\n");
#endif

    printf("[WDOG_INIT] CM33 CH6/INTR6 init OK\r\n");
    printf("[CM33] IPC WDOG Pipe init OK (CH%d/INTR%d, Drv direct)\r\n", 
           (int)CY_IPC_CHAN_WDOG_CM33, (int)CY_IPC_INTR_WDOG_CM33);

    return CY_RSLT_SUCCESS;
}

#endif /* ENABLE_IPC_WATCHDOG_cm33ns */
