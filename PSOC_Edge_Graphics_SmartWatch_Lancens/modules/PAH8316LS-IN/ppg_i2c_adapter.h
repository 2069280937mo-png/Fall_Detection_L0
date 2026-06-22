/*******************************************************************************
 * @file        ppg_i2c_adapter.h
 * @brief       PPG传感器I2C适配器头文件
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2025-11-06
 *
 * @details     为PAH831X传感器提供I2C通信接口适配器
 * @note        使用PPG I2C总线与传感器通信，兼容PAH831X驱动接口
 * @note        参考CST820驱动实现，使用Cy_SCB_I2C_MasterSendStart系列低级API
 *
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2025-11-06    liangxiaohu     1.0.0     重构I2C通信为低级API实现
 *  2025-11-04    liangxiaohu     0.1.0     初始创建
 * @endverbatim
 ******************************************************************************/

#ifndef PPG_I2C_ADAPTER_H
#define PPG_I2C_ADAPTER_H

#include "cy_result.h"
#include "pah_plat.h"

/** PPG传感器I2C从设备地址 */
#define PPG_I2C_SLAVE_ADDR                  (0x57)      // PAH831X传感器的I2C地址

/** PPG传感器I2C通信参数 */
#define PPG_I2C_TIMEOUT_MS                  (100U)      // I2C操作超时时间
#define PPG_I2C_RETRY_COUNT                 (3U)        // I2C重试次数
#define PPG_I2C_DELAY_MS                    (1U)        // I2C操作间隔

/** PPG传感器硬件引脚分配 */
//#define PPG_I2C_SCL_PIN                     P17_0       // SCL = P17[0] 
//#define PPG_I2C_SDA_PIN                     P17_1       // SDA = P17[1]

/** 调试选项 */
#ifndef PPG_DEBUG_ENABLE
#define PPG_DEBUG_ENABLE                    (1U)        // 启用调试打印
#endif

#if defined(__cplusplus)
extern "C" {
#endif

/*******************************************************************************
 * 函数原型
 ******************************************************************************/

/**
 * @fn          cy_rslt_t ppg_i2c_adapter_init(void)
 *******************************************************************************
 * @brief       PPG I2C适配器初始化
 * @details     初始化PPG传感器I2C通信适配器
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - 其他值 : 初始化失败
 * @note        创建I2C互斥锁，确保线程安全
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-11-06
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t ppg_i2c_adapter_init(void);

/**
 * @fn          cy_rslt_t ppg_i2c_adapter_deinit(void)
 *******************************************************************************
 * @brief       PPG I2C适配器反初始化
 * @details     释放PPG传感器I2C通信适配器占用的资源
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 反初始化成功
 *              - 其他值 : 反初始化失败
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-11-06
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t ppg_i2c_adapter_deinit(void);

/**
 * @fn          pah_plat ppg_create_platform_interface(void)
 *******************************************************************************
 * @brief       创建平台接口
 * @details     创建并返回PAH831X驱动所需的平台接口
 * @return      pah_plat  平台接口结构体
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-11-06
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
#include "FreeRTOS.h"
#include "semphr.h"

// 底层I2C通信函数（用于其他模块直接调用，如pah831x_comm.c）
uint32_t ppg_sensor_i2c_write(uint8_t i2c_addr, uint8_t reg, uint8_t *bufp, uint16_t size, uint16_t timeoutMs);
uint32_t ppg_sensor_i2c_read(uint8_t i2c_addr, uint8_t reg, uint8_t *bufp, uint16_t size, uint16_t timeoutMs);

// 全局互斥锁（用于跨模块同步I2C访问）
extern SemaphoreHandle_t s_ppg_i2c_mutex;

pah_plat ppg_create_platform_interface(void);

/**
 * @fn          void ppg_platform_print(const struct pah_plat_printer *printer, int32_t fileline, 
 *                                      const char *funcname, const char *filename, const char *format, ...)
 *******************************************************************************
 * @brief       PPG平台打印函数
 * @details     打印调试信息
 * @param[in]   printer     打印机结构指针
 * @param[in]   fileline    文件行号
 * @param[in]   funcname    函数名
 * @param[in]   filename    文件名
 * @param[in]   format      格式字符串
 * @param[in]   ...         可变参数
 * @return      无
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2025-11-06
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void ppg_platform_print(const struct pah_plat_printer *printer, int32_t fileline, 
                        const char *funcname, const char *filename, const char *format, ...);

#if defined(__cplusplus)
}
#endif

#endif /* PPG_I2C_ADAPTER_H */