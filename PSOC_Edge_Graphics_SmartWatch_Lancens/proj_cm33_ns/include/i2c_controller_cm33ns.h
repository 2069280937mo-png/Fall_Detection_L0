/*******************************************************************************
 * @file        i2c_controller_cm33ns.h
 * @brief       I2C控制器头文件 (CM33-NS 专用版，包含PPG I2C)
 * @author      liangxiaohu
 * @version     1.1.0
 * @date        2026-03-12
 *
 * @details     该头文件定义了I2C控制器的接口 (CM33-NS 专用版)
 *              包括LSM6DS3TR和PPG心率传感器等设备的I2C通信接口
 * @note        该I2C总线被多个外设共享
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-02-15    liangxiaohu     1.0.0     为 CM33-NS 定制
 *  2026-03-12    liangxiaohu     1.1.0     添加PPG I2C硬件支持
 * @endverbatim
 ******************************************************************************/

#ifndef I2C_CONTROLLER_CM33NS_H_
#define I2C_CONTROLLER_CM33NS_H_

#include "cy_pdl.h"
#include "cy_result.h"

#if defined(__cplusplus)
extern "C" {
#endif

/*******************************************************************************
 *                          全局变量声明
 ******************************************************************************/

/* I2C 上下文变量 - 用于LSM6DS3TR等设备 */
extern cy_stc_scb_i2c_context_t disp_sensor_i2c_context;

/* PPG I2C 上下文变量 - 用于心率传感器 */
extern cy_stc_scb_i2c_context_t ppg_i2c_context;

/*******************************************************************************
 *                          接口函数声明
 ******************************************************************************/

/**
 * @brief       初始化I2C总线控制器 (CM33-NS 专用版，包含PPG I2C)
 * @details     初始化PSOC I2C硬件模块，用于以下外设通信：
 *              - CYBSP_I2C_CONTROLLER_HW: LSM6DS3TR 六轴传感器
 *              - PPG_I2C_CONTROLLER_HW: PPG心率传感器
 *              配置流程：
 *              1. 调用 Cy_SCB_I2C_Init() 初始化I2C硬件为I2C主模式
 *              2. 配置I2C中断优先级为3
 *              3. 注册中断回调函数
 *              4. 使能I2C模块
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - 其他值 : 失败错误码
 * @note        仅在 ENABLE_I2C_PERIPHERALS_cm33ns=1 时执行
 *              使用共享上下文 disp_sensor_i2c_context 和 ppg_i2c_context
 * @since       v1.1.0
 * @author      liangxiaohu
 * @date        2026-03-12
 */
cy_rslt_t init_i2c_controller(void);

#if defined(__cplusplus)
}
#endif

#endif /* I2C_CONTROLLER_CM33NS_H_ */

/* [] END OF FILE */