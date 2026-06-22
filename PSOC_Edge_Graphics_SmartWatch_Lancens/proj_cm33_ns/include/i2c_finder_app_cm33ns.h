/*******************************************************************************
 * @file        i2c_finder_app_cm33ns.h
 * @brief       I2C Finder应用层头文件 (CM33-NS 专用版)
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-02-15
 *
 * @details     该头文件定义了I2C Finder应用层的接口 (CM33-NS 专用版)
 *              包括任务创建等功能的函数声明
 * @note        依赖i2c_finder_cm33ns.h提供的底层接口
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-02-15    liangxiaohu     1.0.0     为 CM33-NS 定制
 * @endverbatim
 ******************************************************************************/

#ifndef I2C_FINDER_APP_CM33NS_H_
#define I2C_FINDER_APP_CM33NS_H_

#include <stdint.h>
#include "cy_result.h"

#if defined(__cplusplus)
extern "C" {
#endif

#if ENABLE_I2C_FINDER_TASK_cm33ns

/*******************************************************************************
 *                          应用层接口函数
 ******************************************************************************/

/**
 * @brief  创建I2C Finder任务 (CM33-NS 专用版)
 * @details 创建I2C设备查找任务，用于扫描I2C总线上的设备地址
 * @return 无返回值
 * @note   仅在 ENABLE_I2C_FINDER_TASK_cm33ns=1 时创建任务
 */
void Create_I2C_Finder_Task(void);

#endif /* ENABLE_I2C_FINDER_TASK_cm33ns */

#if defined(__cplusplus)
}
#endif

#endif /* I2C_FINDER_APP_CM33NS_H_ */

/* [] END OF FILE */