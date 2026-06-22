/*******************************************************************************
 * @file        tps628438.h
 * @brief       TPS628438 LDO 驱动接口，提供 3.3V 电源管理
 * @author      liangxiaohu
 * @version     1.0.2
 * @date        2025-10-03
 *
 * @details     TPS628438 是德州仪器 3A 降压转换器，通过 P5[0] (CYBSP_3V3_EN)
 *              控制 EN 引脚实现 3.3V 输出使能/禁用。
 *              - 输入电压：2.4V ~ 5.5V
 *              - 输出电压：3.3V（由硬件电阻分压设置）
 *              - 最大输出电流：3A
 *              - 使能逻辑：EN = 高电平输出 3.3V，EN = 低电平关闭输出
 *              - 稳定时间：上电后约 100ms
 * @note        本驱动用于智能手表项目，为 CO5300 显示屏、CST820 触控、
 *              传感器等外设提供统一 3.3V 供电
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-10-02    liangxiaohu     1.0.0     初始创建
 *  2025-10-03    liangxiaohu     1.0.1     添加企业级 Doxygen 注释
 *  2025-10-03    liangxiaohu     1.0.2     重命名为 tps628438.h
 * @endverbatim
 ******************************************************************************/

#ifndef TPS628438_H
#define TPS628438_H

#include "cy_pdl.h"
#include "cy_result.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * @fn          cy_rslt_t TPS628438_Init(void)
 *******************************************************************************
 * @brief       初始化 TPS628438 LDO 并使能 3.3V 输出
 * @details     执行步骤：
 *              1. 配置 P5[0] (CYBSP_3V3_EN) 为推挽输出模式
 *              2. 拉高 EN 引脚至高电平，使能 LDO 输出
 *              3. 延时 100ms 等待 3.3V 电源稳定
 *              4. 更新内部使能状态标志
 *              5. 打印初始化成功日志
 * @return      cy_rslt_t - CY_RSLT_SUCCESS（固定返回成功）
 * @note        必须在 smartwatch_app_init() 开始时调用，确保后续外设
 *              （I2C、显示、触摸）初始化前 3.3V 电源已稳定
 * @warning     多次调用会重复配置 GPIO 并延时 100ms
 * @see         TPS628438_Enable(), TPS628438_Disable()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-03
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t TPS628438_Init(void);

/*******************************************************************************
 * @fn          cy_rslt_t TPS628438_Enable(void)
 *******************************************************************************
 * @brief       使能 TPS628438 LDO 输出
 * @details     执行步骤：
 *              1. 拉高 P5[0] (CYBSP_3V3_EN) 至高电平
 *              2. 更新内部使能状态标志为 true
 *              3. 打印使能成功日志
 * @return      cy_rslt_t - CY_RSLT_SUCCESS（固定返回成功）
 * @note        调用后建议延时 100ms 等待 3.3V 电源稳定，再初始化外设
 *              典型场景：从休眠模式唤醒后恢复外设供电
 * @warning     若外设正在工作时调用，可能导致电源波动
 * @see         TPS628438_Disable(), TPS628438_Init()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-03
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t TPS628438_Enable(void);

/*******************************************************************************
 * @fn          cy_rslt_t TPS628438_Disable(void)
 *******************************************************************************
 * @brief       禁用 TPS628438 LDO 输出
 * @details     执行步骤：
 *              1. 拉低 P5[0] (CYBSP_3V3_EN) 至低电平
 *              2. TPS628438 关闭 3.3V 输出，进入省电模式
 *              3. 更新内部使能状态标志为 false
 *              4. 打印禁用成功日志
 * @return      cy_rslt_t - CY_RSLT_SUCCESS（固定返回成功）
 * @note        典型场景：进入休眠前关闭外设供电以降低功耗
 *              调用前需确保所有依赖 3.3V 的外设（显示、触摸、I2C）已停止
 * @warning     调用后立即断电，外设将丢失状态，唤醒后需重新初始化
 * @see         TPS628438_Enable(), enter_sleep()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-10-03
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t TPS628438_Disable(void);

/*******************************************************************************
 * @fn          bool TPS628438_IsEnabled(void)
 *******************************************************************************
 * @brief       查询 TPS628438 LDO 当前使能状态
 * @details     返回内部状态标志 gLdoEnabled 的值，该标志由
 *              TPS628438_Init/Enable/Disable 函数维护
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
bool TPS628438_IsEnabled(void);

#ifdef __cplusplus
}
#endif

#endif /* TPS628438_H */
