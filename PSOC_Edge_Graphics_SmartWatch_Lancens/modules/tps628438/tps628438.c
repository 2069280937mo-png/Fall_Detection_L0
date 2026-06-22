/*******************************************************************************
 * @file        tps628438.c
 * @brief       TPS628438 LDO 驱动实现，提供 3.3V 电源管理
 * @author      liangxiaohu
 * @version     1.0.2
 * @date        2025-10-03
 *
 * @details     TPS628438 3A 降压转换器驱动实现，通过 GPIO 控制 EN 引脚
 *              实现 3.3V 输出的开关控制。驱动特性：
 *              - 硬件接口：P5[0] (CYBSP_3V3_EN) 控制 LDO EN 引脚
 *              - 状态管理：内部维护 gLdoEnabled 标志跟踪使能状态
 *              - 稳定时间：初始化/使能后延时 100ms 确保电源稳定
 *              - 日志输出：所有状态变化通过 printf 输出到串口
 * @note        本驱动为智能手表项目外设（显示、触摸、传感器）提供统一
 *              3.3V 供电，支持休眠时断电以降低功耗
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-10-02    liangxiaohu     1.0.0     初始创建
 *  2025-10-03    liangxiaohu     1.0.1     添加企业级 Doxygen 注释
 *  2025-10-03    liangxiaohu     1.0.2     重命名为 tps628438.c
 * @endverbatim
 ******************************************************************************/

#include "tps628438.h"
#include "cycfg_pins.h"
#include "cy_syslib.h"
#include <stdio.h>

/* 内部状态跟踪 */
static bool gLdoEnabled = false;

/*******************************************************************************
 * @fn          cy_rslt_t TPS628438_Init(void)
 *******************************************************************************
 * @brief       初始化 TPS628438 LDO 并使能 3.3V 输出
 * @details     执行步骤：
 *              1. 调用 Cy_GPIO_Pin_FastInit() 配置 P5[0] (CYBSP_3V3_EN)
 *                 - 驱动模式：CY_GPIO_DM_STRONG（推挽输出）
 *                 - 初始电平：1（高电平，使能 LDO）
 *                 - HSIOM：HSIOM_SEL_GPIO（GPIO 功能）
 *              2. 延时 100ms（Cy_SysLib_Delay）等待 LDO 输出稳定
 *              3. 设置内部状态标志 gLdoEnabled = true
 *              4. 打印初始化成功日志到串口
 * @return      cy_rslt_t - CY_RSLT_SUCCESS（固定返回成功）
 * @note        必须在 smartwatch_app_init() 开始时调用，确保后续外设
 *              （I2C、显示、触摸）初始化前 3.3V 电源已稳定
 * @warning     多次调用会重复配置 GPIO 并延时 100ms，可能影响启动时间
 * @see         TPS628438_Enable(), TPS628438_Disable()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-03
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t TPS628438_Init(void)
{
    /* 配置 EN 管脚为推挽输出，初始化为高电平 */
    Cy_GPIO_Pin_FastInit(CYBSP_3V3_EN_PORT, CYBSP_3V3_EN_PIN,
                         CY_GPIO_DM_STRONG, 1U, HSIOM_SEL_GPIO);

    /* 等待 LDO 输出稳定 */
    Cy_SysLib_Delay(100);

    /* 更新内部状态 */
    gLdoEnabled = true;

    printf("[TPS628438] LDO initialized and enabled (3.3V ON)\r\n");

    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          cy_rslt_t TPS628438_Enable(void)
 *******************************************************************************
 * @brief       使能 TPS628438 LDO 输出
 * @details     执行步骤：
 *              1. 调用 Cy_GPIO_Write() 拉高 P5[0] (CYBSP_3V3_EN) 至高电平
 *              2. TPS628438 EN 引脚收到高电平，开始输出 3.3V
 *              3. 设置内部状态标志 gLdoEnabled = true
 *              4. 打印使能成功日志到串口
 * @return      cy_rslt_t - CY_RSLT_SUCCESS（固定返回成功）
 * @note        调用后建议延时 100ms 等待 3.3V 电源稳定，再初始化外设
 *              典型场景：从休眠模式唤醒后恢复外设供电（在 exit_sleep() 中调用）
 * @warning     若外设正在工作时调用，可能导致电源波动引发复位
 * @see         TPS628438_Disable(), TPS628438_Init()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-03
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t TPS628438_Enable(void)
{
    /* 拉高 EN 管脚 */
    Cy_GPIO_Write(CYBSP_3V3_EN_PORT, CYBSP_3V3_EN_PIN, 1U);

    /* 更新内部状态 */
    gLdoEnabled = true;

    printf("[TPS628438] LDO enabled (3.3V ON)\r\n");

    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          cy_rslt_t TPS628438_Disable(void)
 *******************************************************************************
 * @brief       禁用 TPS628438 LDO 输出
 * @details     执行步骤：
 *              1. 调用 Cy_GPIO_Write() 拉低 P5[0] (CYBSP_3V3_EN) 至低电平
 *              2. TPS628438 EN 引脚收到低电平，关闭 3.3V 输出，进入省电模式
 *              3. 设置内部状态标志 gLdoEnabled = false
 *              4. 打印禁用成功日志到串口
 * @return      cy_rslt_t - CY_RSLT_SUCCESS（固定返回成功）
 * @note        典型场景：进入休眠前关闭外设供电以降低功耗（在 enter_sleep() 中调用）
 *              调用前需确保所有依赖 3.3V 的外设（显示、触摸、I2C）已停止
 * @warning     调用后立即断电，外设将丢失状态，唤醒后需重新初始化
 * @see         TPS628438_Enable(), enter_sleep()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-03
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t TPS628438_Disable(void)
{
    /* 拉低 EN 管脚 */
    Cy_GPIO_Write(CYBSP_3V3_EN_PORT, CYBSP_3V3_EN_PIN, 0U);

    /* 更新内部状态 */
    gLdoEnabled = false;

    printf("[TPS628438] LDO disabled (3.3V OFF)\r\n");

    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          bool TPS628438_IsEnabled(void)
 *******************************************************************************
 * @brief       查询 TPS628438 LDO 当前使能状态
 * @details     直接返回内部静态变量 gLdoEnabled 的值，该变量由以下函数维护：
 *              - TPS628438_Init()：设置为 true
 *              - TPS628438_Enable()：设置为 true
 *              - TPS628438_Disable()：设置为 false
 * @return      bool - true = LDO 已使能（3.3V 输出中）
 *                     false = LDO 已禁用（3.3V 关闭）
 * @note        本函数仅返回软件状态，不读取硬件引脚电平
 *              若外部直接操作 P5[0] 引脚，返回值可能与实际状态不符
 * @see         TPS628438_Enable(), TPS628438_Disable()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-03
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool TPS628438_IsEnabled(void)
{
    return gLdoEnabled;
}
