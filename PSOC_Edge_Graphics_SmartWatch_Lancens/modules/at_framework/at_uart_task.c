/*******************************************************************************
 * @file        at_uart_task.c
 * @brief       AT指令UART接收任务实现
 * @author      liangxiaohu
 * @version     1.1.0
 * @date        2025-10-07
 *
 * @details     实现UART字符接收和AT指令处理流程：
 *              - FreeRTOS任务轮询读取UART RX FIFO
 *              - 缓冲字符直到接收到换行符
 *              - 调用at_core处理完整命令
 *              - 使用Cy_SCB_UART_GetNumInRxFifo非阻塞读取
 *
 * @note        使用轮询方式而非中断，避免与retarget-io冲突
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-10-07    liangxiaohu     1.0.0     从example移植并规范化
 *  2025-10-07    liangxiaohu     1.1.0     改用轮询方式读取UART FIFO
 * @endverbatim
 ******************************************************************************/

#include "at_uart_task.h"
#include "at_core.h"
#include "FreeRTOS.h"
#include "task.h"
#include "cy_scb_uart.h"
#include "cybsp.h"
#include "cy_retarget_io.h"
#include <string.h>
#include <stdio.h>

/*******************************************************************************
 * 本地宏定义
 ******************************************************************************/

#define AT_CMD_BUFFER_SIZE      256     /**< 命令缓冲区大小 */
#define AT_UART_TASK_DELAY_MS   10      /**< 任务延时（毫秒） */

/*******************************************************************************
 * 本地变量
 ******************************************************************************/

static bool g_at_enabled = true;                       /* AT指令处理使能标志 */
static char g_command_buffer[AT_CMD_BUFFER_SIZE];      /* 命令缓冲区 */
static volatile int g_command_index = 0;               /* 缓冲区索引 */
static volatile bool g_command_ready = false;          /* 命令就绪标志 */

/*******************************************************************************
 * @fn          bool at_uart_task_init(void)
 *******************************************************************************
 * @brief       初始化AT UART任务
 * @details     初始化缓冲区和状态变量
 * @return      bool
 *              - true  : 初始化成功
 *              - false : 初始化失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool at_uart_task_init(void)
{
    memset(g_command_buffer, 0, sizeof(g_command_buffer));
    g_command_index = 0;
    g_command_ready = false;
    g_at_enabled = true;

    printf("[AT UART] Task initialized\r\n");
    return true;
}

/*******************************************************************************
 * @fn          void at_uart_char_received(uint8_t ch)
 *******************************************************************************
 * @brief       UART字符接收回调
 * @details     在UART中断中调用，处理接收到的字符：
 *              - 回车/换行：标记命令就绪
 *              - 退格键：删除字符
 *              - 普通字符：添加到缓冲区并回显
 *              - 缓冲区溢出：重置缓冲区
 * @param[in]   ch  接收到的字符
 * @return      无
 * @note        此函数在中断上下文中执行，需快速返回
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void at_uart_char_received(uint8_t ch)
{
    if (!g_at_enabled) {
        return;
    }
    

    /* 处理回车或换行 */
    if (ch == '\r' || ch == '\n') {
        if (g_command_index > 0) {
            g_command_buffer[g_command_index] = '\0';
            g_command_ready = true;
        }
    }
    /* 处理退格键 */
    else if (ch == '\b' || ch == 0x7F) {
        if (g_command_index > 0) {
            g_command_index--;
            /* 回显退格 */
            printf("\b \b");
        }
    }
    /* 普通字符 */
    else if (g_command_index < sizeof(g_command_buffer) - 1) {
        g_command_buffer[g_command_index++] = ch;
        /* 回显字符 */
        printf("%c", ch);
    }
    /* 缓冲区溢出 */
    else {
        g_command_index = 0;
        printf("\r\n[AT UART] Buffer overflow! Command too long.\r\n");
        printf(">\r\n");
    }
}

/*******************************************************************************
 * @fn          void at_uart_task(void* pvParameters)
 *******************************************************************************
 * @brief       AT UART接收任务
 * @details     FreeRTOS任务，周期性轮询UART并处理命令：
 *              1. 轮询检查UART RX FIFO是否有数据
 *              2. 读取字符并调用at_uart_char_received()缓冲
 *              3. 检查是否有完整命令（以\r或\n结尾）
 *              4. 调用at_core_process处理命令
 *              5. 显示提示符并重置缓冲区
 * @param[in]   pvParameters  任务参数（未使用）
 * @return      无（任务永不退出）
 * @note        任务优先级：AT_UART_TASK_PRIORITY (tskIDLE_PRIORITY + 3)
 *              任务栈大小：AT_UART_TASK_STACK_SIZE (1024字)
 *              轮询周期：10ms
 * @warning     使用轮询方式，不占用UART中断
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void at_uart_task(void* pvParameters)
{
    (void)pvParameters;

    const TickType_t xDelay = pdMS_TO_TICKS(AT_UART_TASK_DELAY_MS);

    printf("[AT UART] Task started\r\n");
    printf("========================================\r\n");
    printf("  AT Command System Ready\r\n");
    printf("  Type AT+HELP for command list\r\n");
    printf("========================================\r\n");
    printf(">\r\n");

    for (;;) {
        /* 轮询读取UART字符（非阻塞） */
        /* 检查UART RX FIFO是否有数据 */
        if (Cy_SCB_UART_GetNumInRxFifo(CYBSP_DEBUG_UART_HW) > 0) {
            uint32_t ch = Cy_SCB_UART_Get(CYBSP_DEBUG_UART_HW);
            at_uart_char_received((uint8_t)ch);
        }

        /* 检查是否有完整的命令需要处理 */
        if (g_command_ready && g_at_enabled) {
            printf("\r\n");

            /* 处理AT指令 */
            int result = at_core_process(g_command_buffer);

            if (result != AT_ERROR_OK) {
                printf("[AT UART] Command processing failed with error: %d\r\n", result);
            }

            /* 显示提示符 */
            const char* mode_str = (at_get_mode() == AT_MODE_PRODUCTION_TEST) ? "TEST" : "NORMAL";
            printf("%s>\r\n", mode_str);

            /* 重置缓冲区 */
            memset(g_command_buffer, 0, sizeof(g_command_buffer));
            g_command_index = 0;
            g_command_ready = false;
        }

        vTaskDelay(xDelay);
    }
}

/*******************************************************************************
 * @fn          void at_uart_enable(bool enable)
 *******************************************************************************
 * @brief       启用/禁用AT指令处理
 * @param[in]   enable  true启用, false禁用
 * @return      无
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void at_uart_enable(bool enable)
{
    g_at_enabled = enable;

    if (enable) {
        printf("[AT UART] AT command processing enabled\r\n");
    } else {
        printf("[AT UART] AT command processing disabled\r\n");
    }
}
