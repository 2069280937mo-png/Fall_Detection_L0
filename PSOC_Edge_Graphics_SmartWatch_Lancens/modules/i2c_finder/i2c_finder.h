/*******************************************************************************
 * @file        i2c_finder.h
 * @brief       I2C设备查找器模块头文件
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-01-18
 *
 * @details     该头文件定义了I2C设备查找器模块的接口
 *              包括设备扫描、地址判断等功能的函数声明
 * @note        依赖cy_scb_i2c.h和cy_pdl.h库
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-18    liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#ifndef I2C_FINDER_H_
#define I2C_FINDER_H_

#include "i2c_finder_config.h"
#include "cy_scb_i2c.h"
#include "cy_pdl.h"


#if defined(__cplusplus)
extern "C" {
#endif

/**
 * @brief I2C总线类型枚举，用于指定扫描的总线
 */
typedef enum
{
    I2C_FINDER_SENSOR_BUS = 0,    /**< 传感器I2C总线 */
    I2C_FINDER_TP_BUS,            /**< 触摸面板I2C总线 */
    I2C_FINDER_PPG_BUS,           /**< PPG心率传感器I2C总线 */
    I2C_FINDER_ALL_THREE_BUSES,   /**< 三条总线都扫描 */
    I2C_FINDER_BOTH_BUSES = I2C_FINDER_ALL_THREE_BUSES /**< 保持向后兼容性 */
} i2c_finder_bus_t;

/**
 * @brief 判断I2C地址是否有设备响应
 *
 * @param[in]   context  I2C上下文结构体指针，可为NULL（使用主项目上下文）
 * @param[in]   hw       硬件寄存器基地址
 * @param[in]   address  要测试的7位I2C地址
 * @return      CY_SCB_I2C_ACK表示设备存在，CY_SCB_I2C_NAK表示设备不存在
 */
cy_en_scb_i2c_command_t I2C_Finder_AddressJudge(cy_stc_scb_i2c_context_t *context,
                                                 CySCB_Type *hw,
                                                 uint8_t address);

/**
 * @brief 扫描I2C总线上的连接设备并将结果打印到控制台
 *
 * @param[in]   bus_type  要扫描的I2C总线类型
 */
void I2C_Finder_ScanBus(i2c_finder_bus_t bus_type);

/**
 * @brief I2C查找器FreeRTOS任务
 *
 * @param[in]   pvParameters  任务参数（未使用）
 */
void I2C_Finder_Task(void *pvParameters);

#if defined(__cplusplus)
}
#endif

#endif /* I2C_FINDER_H_ */

/* [] END OF FILE */