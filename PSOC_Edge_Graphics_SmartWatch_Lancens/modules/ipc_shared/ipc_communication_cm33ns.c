/*******************************************************************************
 * @file        ipc_communication_cm33ns.c
 * @brief       CM33 NS IPC communication implementation
 * @version     1.0.0
 * @date        2026-02-20
 *
 * @details     Implements IPC communication and handshake for CM33 NS
 *              
 * @note        本实现参考 Infineon 官方 IPC Pipes demo (CE238611)
 *              与官方 demo 的差异：
 *              1. 未初始化 IPC 信号量（Cy_IPC_Sema_Init）
 *                 - 如果后续需要信号量同步，请添加：
 *                   CY_SECTION_SHAREDMEM static uint32_t ipc_sema_array[...]
 *                   Cy_IPC_Sema_Init(IPC0_SEMA_CH_NUM, CY_IPC_SEMA_COUNT, ipc_sema_array);
 *              2. 中断优先级设为 5（官方 demo 为 1）
 *                 - 确保低于 SRF 的优先级，避免冲突
 *              3. 使用 CY_IPC_CH_MASK 配置 epIntrmask
 *                 - 正确的通道掩码配置
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#include "ipc_communication_cm33ns.h"
#include "cy_ipc_pipe.h"
#include "cy_sysint.h"
#include <stdio.h>

/*******************************************************************************
 * Local Variables
 ******************************************************************************/

/* 共享内存中的消息缓冲区 */
CY_SECTION_SHAREDMEM static ipc_cm33_msg_t cm33_msg_buffer;

/* IPC 端点数组 */
static cy_stc_ipc_pipe_ep_t cm33_ep_array[CY_IPC_CM33_MAX_ENDPOINTS];

/* 回调函数数组 */
static cy_ipc_pipe_callback_ptr_t cm33_cb_array[CY_IPC_CM33_CLIENT_CNT];

/* 握手状态 */
static bool g_handshake_complete = false;

/*******************************************************************************
 * Static Function Prototypes
 ******************************************************************************/

static void cm33_msg_callback(uint32_t *msgData);

/*******************************************************************************
 * Function Definitions
 ******************************************************************************/

/*******************************************************************************
 * @fn          void Cy_SysIpcPipeIsrCm33(void)
 ******************************************************************************/
void Cy_SysIpcPipeIsrCm33(void)
{
    Cy_IPC_Pipe_ExecuteCallback(CM33_IPC_EP_ADDR);
}

/*******************************************************************************
 * @fn          static void cm33_msg_callback(...)
 ******************************************************************************/
static void cm33_msg_callback(uint32_t *msgData)
{
    if (msgData != NULL) {
        ipc_cm33_msg_t *msg = (ipc_cm33_msg_t *)msgData;
        
        if (msg->cmd == IPC_CM33_HANDSHAKE_REQUEST) {
            printf("[CM33] HS req recv\r\n");
            
            /* Send ACK to CM55 */
            ipc_handshake_cm33ns_send_ack();
            
            g_handshake_complete = true;
        }
    }
}

/*******************************************************************************
 * @fn          cy_rslt_t ipc_communication_cm33ns_init(void)
 ******************************************************************************/
cy_rslt_t ipc_communication_cm33ns_init(void)
{
    static const cy_stc_ipc_pipe_config_t cm33_config = {
        {
            .ipcNotifierNumber    = CY_IPC_CM33_INTR,
            .ipcNotifierPriority  = CY_IPC_CM33_INTR_PRIORITY,
            .ipcNotifierMuxNumber = CY_IPC_CM33_MUX,
            .epAddress            = CM33_IPC_EP_ADDR,
            {
                .epChannel        = CY_IPC_CM33_CHAN,
                .epIntr           = CY_IPC_CM33_INTR,
                .epIntrmask       = CY_IPC_CYPIPE_INTR_MASK
            }
        },
        {
            .ipcNotifierNumber    = CY_IPC_CM55_INTR,
            .ipcNotifierPriority  = CY_IPC_CM55_INTR_PRIORITY,
            .ipcNotifierMuxNumber = CY_IPC_CM55_MUX,
            .epAddress            = CM55_IPC_EP_ADDR,
            {
                .epChannel        = CY_IPC_CM55_CHAN,
                .epIntr           = CY_IPC_CM55_INTR,
                .epIntrmask       = CY_IPC_CYPIPE_INTR_MASK
            }
        },
        .endpointClientsCount     = CY_IPC_CM33_CLIENT_CNT,
        .endpointsCallbacksArray  = cm33_cb_array,
        .userPipeIsrHandler       = &Cy_SysIpcPipeIsrCm33
    };

    Cy_IPC_Pipe_Config(cm33_ep_array);
    Cy_IPC_Pipe_Init(&cm33_config);

    /* 注意：回调注册由各功能模块自行处理（握手/任务/数据交换） */
    /* 本函数仅初始化 IPC 底层配置，不注册回调 */

    printf("[CM33] IPC init OK\r\n");

    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          cy_rslt_t ipc_handshake_cm33ns_init(void)
 ******************************************************************************/
cy_rslt_t ipc_handshake_cm33ns_init(void)
{
    g_handshake_complete = false;
    
    /* 初始化 IPC 底层配置 */
    ipc_communication_cm33ns_init();
    
    /* 注册握手回调 */
    Cy_IPC_Pipe_RegisterCallback(CM33_IPC_EP_ADDR, cm33_msg_callback, CM33_IPC_CLIENT_ID);

    /* 不需要手动使能 NVIC_EnableIRQ */
    /* Cy_IPC_Pipe_Init() 内部会处理中断使能 */

    printf("[CM33] Wait HS...\r\n");
    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          cy_rslt_t ipc_handshake_cm33ns_send_ack(void)
 ******************************************************************************/
cy_rslt_t ipc_handshake_cm33ns_send_ack(void)
{
    cm33_msg_buffer.client_id = CM55_IPC_CLIENT_ID;
    cm33_msg_buffer.intr_mask = CY_IPC_CM33_INTR;
    cm33_msg_buffer.cmd = IPC_CM33_HANDSHAKE_ACK;
    cm33_msg_buffer.value = 0;
    
    cy_en_ipc_pipe_status_t status = Cy_IPC_Pipe_SendMessage(
        CM55_IPC_EP_ADDR,
        CM33_IPC_EP_ADDR,
        (void *)&cm33_msg_buffer,
        NULL
    );
    
    printf("[CM33] Sent ACK\r\n");
    
    return (status == CY_IPC_PIPE_SUCCESS) ? CY_RSLT_SUCCESS : CY_RSLT_TYPE_ERROR;
}

/*******************************************************************************
 * @fn          bool ipc_handshake_cm33ns_is_complete(void)
 ******************************************************************************/
bool ipc_handshake_cm33ns_is_complete(void)
{
    return g_handshake_complete;
}
