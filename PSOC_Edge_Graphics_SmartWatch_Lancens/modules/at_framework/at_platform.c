/*******************************************************************************
 * @file        at_platform.c
 * @brief       AT指令平台适配层实现（PSOC Edge E84）
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2025-10-07
 *
 * @details     实现PSOC Edge E84平台的AT指令底层接口：
 *              - UART通过retarget-io发送
 *              - 使用Cy_SysLib延时
 *              - NVIC系统复位
 *              - GPIO控制（P8端口）
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-10-07    liangxiaohu     1.0.0     从example移植并规范化
 * @endverbatim
 ******************************************************************************/

#include "at_platform.h"
#include "cy_retarget_io.h"
#include "cy_syslib.h"
#include "cy_gpio.h"
#include <stdio.h>

/*******************************************************************************
 * @fn          int at_uart_send(const uint8_t* data, int length)
 *******************************************************************************
 * @brief       通过UART发送数据
 * @details     使用retarget-io的printf机制发送数据
 *              逐字节输出到调试UART
 * @param[in]   data    数据指针
 * @param[in]   length  数据长度
 * @return      int 实际发送的字节数
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int at_uart_send(const uint8_t* data, int length)
{
    for (int i = 0; i < length; i++) {
        putchar(data[i]);
    }
    fflush(stdout);
    return length;
}

/*******************************************************************************
 * @fn          void at_platform_delay_ms(uint32_t ms)
 *******************************************************************************
 * @brief       延时函数
 * @details     使用PSoC库的Cy_SysLib_Delay延时
 * @param[in]   ms  延时毫秒数
 * @return      无
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void at_platform_delay_ms(uint32_t ms)
{
    Cy_SysLib_Delay(ms);
}

/*******************************************************************************
 * @fn          void at_platform_system_reset(void)
 *******************************************************************************
 * @brief       系统复位
 * @details     调用NVIC_SystemReset执行芯片复位
 * @return      无（不会返回）
 * @warning     此函数会立即复位系统
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void at_platform_system_reset(void)
{
    NVIC_SystemReset();
}

/*******************************************************************************
 * @fn          int at_platform_gpio_set(int pin, int value)
 *******************************************************************************
 * @brief       GPIO控制
 * @details     设置GPIO引脚输出电平
 *              当前实现：使用P8端口，pin 0-7有效
 * @param[in]   pin    GPIO引脚号（0-7）
 * @param[in]   value  输出值（0或1）
 * @return      int
 *              - 0  : 成功
 *              - -1 : 失败（无效引脚）
 * @note        可根据需要扩展到其他GPIO端口
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int at_platform_gpio_set(int pin, int value)
{
    /* 使用P8端口作为示例 */
    if (pin >= 0 && pin <= 7) {
        Cy_GPIO_Write(GPIO_PRT8, pin, value ? 1U : 0U);
        return 0;
    }
    return -1; /* 无效引脚 */
}

/*******************************************************************************
 * @fn          int at_platform_gpio_get(int pin)
 *******************************************************************************
 * @brief       GPIO读取
 * @details     读取GPIO引脚电平
 *              当前实现：使用P8端口，pin 0-7有效
 * @param[in]   pin  GPIO引脚号（0-7）
 * @return      int
 *              - 0/1 : GPIO状态
 *              - -1  : 失败（无效引脚）
 * @note        可根据需要扩展到其他GPIO端口
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int at_platform_gpio_get(int pin)
{
    /* 使用P8端口作为示例 */
    if (pin >= 0 && pin <= 7) {
        return Cy_GPIO_Read(GPIO_PRT8, pin) ? 1 : 0;
    }
    return -1; /* 无效引脚 */
}

/*******************************************************************************
 * @fn          bool at_platform_init(void)
 *******************************************************************************
 * @brief       初始化AT平台
 * @details     初始化AT指令系统所需的平台资源
 *              当前版本：无需特殊初始化（UART已通过retarget-io初始化）
 * @return      bool
 *              - true  : 初始化成功
 *              - false : 初始化失败
 * @note        UART中断接收在 at_uart_task.c 中实现
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-07
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool at_platform_init(void)
{
    /* retarget-io已在main.c中初始化，这里无需额外操作 */
    printf("[AT Platform] Platform initialized for PSOC Edge E84\r\n");
    return true;
}
