/*******************************************************************************
 * @file        ipc_watchdog_pipe_cm55.c
 * @brief       CM55 侧 IPC 看门狗心跳专用通道实现（Drv 层直接驱动）
 * @details     绕过 Cy_IPC_Pipe_* 全局单例，直接使用 Cy_IPC_Drv_* API
 *              发送心跳到 CM33 CH6/INTR6。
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
#include "main.h"  /* 获取 ENABLE_IPC_WATCHDOG_cm33ns 宏 */
#include "cy_ipc_drv.h"
#include <stdio.h>

/*******************************************************************************
 * Local Variables
 ******************************************************************************/

/* 
 * 静态消息缓冲区 — 避免栈变量在异步 IPC 中被回收。
 * 使用 CY_SECTION_SHAREDMEM 确保 CM33（非安全侧）可通过别名地址访问。
 */
CY_SECTION_SHAREDMEM static uint32_t wdog_msg_buffer[2];

/*******************************************************************************
 * Function Definitions
 ******************************************************************************/

/*******************************************************************************
 * @fn          cy_rslt_t ipc_watchdog_pipe_cm55_init(void)
 * @brief       CM55 看门狗 IPC 初始化 — 无需中断配置（单向发送）
 * @details     不再调用 Cy_IPC_Pipe_Config/Cy_IPC_Pipe_Init。
 *              CM55 仅作为发送方，不需要接收中断（CH14/INTR7 不启用）。
 ******************************************************************************/
cy_rslt_t ipc_watchdog_pipe_cm55_init(void)
{
    printf("[WDOG_INIT] CM55 CH14->CM33 CH6 init OK\r\n");
    printf("[CM55] IPC WDOG Pipe init OK (CH%d sends to CM33 CH%d, Drv direct)\r\n",
           (int)CY_IPC_CHAN_WDOG_CM55, (int)CY_IPC_CHAN_WDOG_CM33);

    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          cy_rslt_t ipc_watchdog_pipe_cm55_send_hb(uint32_t seq_num)
 * @brief       发送看门狗心跳到 CM33 — 直接操作 IPC 硬件
 * @details     获取 CM33 CH6 的锁 -> 写消息指针 -> Notify CM33 INTR6。
 *              完全绕过 Pipe 层的端点数组和 busy 标志，仅靠硬件锁同步。
 *              如果 CM33 尚未处理完上一条心跳（CH6 仍锁定），本次发送返回错误。
 ******************************************************************************/
cy_rslt_t ipc_watchdog_pipe_cm55_send_hb(uint32_t seq_num)
{
    printf("[WDOG_TX] Sending HB#%u\r\n", (unsigned)seq_num);

    IPC_STRUCT_Type *ipcChan = Cy_IPC_Drv_GetIpcBaseAddress(CY_IPC_CHAN_WDOG_CM33);

    /* 尝试获取 CM33 CH6 的锁 */
    if (CY_IPC_DRV_SUCCESS != Cy_IPC_Drv_LockAcquire(ipcChan))
    {
        /* 通道忙（上一条尚未被 CM33 处理完）— 硬件级流控 */
        printf("[WDOG_TX] Lock busy, skip\r\n");
        return CY_RSLT_TYPE_ERROR;
    }
    printf("[WDOG_TX] Lock acquired\r\n");

    /* 组装消息 — 格式与 v1.0 完全一致，确保 CM33 侧回调无需修改 */
    wdog_msg_buffer[0] = ((uint32_t)CY_IPC_WDOG_CLIENT_ID) | 
                         (((uint32_t)CY_IPC_WDOG_CHAN_MASK_CM55) << 8);
    wdog_msg_buffer[1] = ((seq_num << 8) | (uint32_t)CORE_MSG_WDOG_HEARTBEAT);

#if CY_IPC_DRV_CACHE_PRESENT
    /* Cache clean: 确保 CM33 能看到最新写入的消息数据 */
    SCB_CleanDCache_by_Addr((uint32_t*)wdog_msg_buffer, sizeof(wdog_msg_buffer));
#endif

    /* 写消息指针到 IPC DATA 寄存器 */
    Cy_IPC_Drv_WriteDataValue(ipcChan, (uint32_t)wdog_msg_buffer);

    /* 触发 CM33 INTR6 notify 中断 */
    Cy_IPC_Drv_AcquireNotify(ipcChan, (1u << CY_IPC_INTR_WDOG_CM33));

    printf("[WDOG_TX] HB#%u sent\r\n", (unsigned)seq_num);

    return CY_RSLT_SUCCESS;
}
