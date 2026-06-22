/*******************************************************************************
 * @file        i2c_finder_cm33ns.h
 * @brief       I2C设备查找器模块头文件 (CM33-NS 专用版)
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-02-15
 *
 * @details     该头文件定义了I2C设备查找器模块的接口 (CM33-NS 专用版)
 *              包括设备扫描、地址判断等功能的函数声明
 *              专为 CM33-NS 核心定制，只扫描传感器I2C总线
 * @note        依赖cy_scb_i2c.h和cy_pdl.h库
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-02-15    liangxiaohu     1.0.0     为 CM33-NS 定制，仅扫描传感器I2C总线
 * @endverbatim
 ******************************************************************************/

#ifndef I2C_FINDER_CM33NS_H_
#define I2C_FINDER_CM33NS_H_

#include "i2c_finder_cm33ns_config.h"
#include "cy_scb_i2c.h"
#include "cy_pdl.h"


#if defined(__cplusplus)
extern "C" {
#endif

/**
 * @brief I2C总线类型枚举，用于指定扫描的总线 (CM33-NS 专用版)
 */
typedef enum
{
    I2C_FINDER_SENSOR_BUS_cm33ns = 0,    /**< 传感器I2C总线 (LSM6DS3TR, MMC5603NJ等) */
} i2c_finder_bus_t_cm33ns;

/**
 * @brief 判断I2C地址是否有设备响应 (CM33-NS 专用版)
 *
 * @param[in]   context  I2C上下文结构体指针，可为NULL（使用主项目上下文）
 * @param[in]   hw       硬件寄存器基地址
 * @param[in]   address  要测试的7位I2C地址
 * @return      CY_SCB_I2C_ACK表示设备存在，CY_SCB_I2C_NAK表示设备不存在
 */
cy_en_scb_i2c_command_t I2C_Finder_AddressJudge_cm33ns(cy_stc_scb_i2c_context_t *context,
                                                 CySCB_Type *hw,
                                                 uint8_t address);

/**
 * @brief 扫描I2C总线上的连接设备并将结果打印到控制台 (CM33-NS 专用版)
 *
 * @param[in]   bus_type  要扫描的I2C总线类型
 */
void I2C_Finder_ScanBus_cm33ns(i2c_finder_bus_t_cm33ns bus_type);

/**
 * @brief I2C查找器FreeRTOS任务 (CM33-NS 专用版)
 *
 * @param[in]   pvParameters  任务参数（未使用）
 */
void I2C_Finder_Task_cm33ns(void *pvParameters);

#if defined(__cplusplus)
}
#endif

#endif /* I2C_FINDER_CM33NS_H_ */

/* [] END OF FILE */