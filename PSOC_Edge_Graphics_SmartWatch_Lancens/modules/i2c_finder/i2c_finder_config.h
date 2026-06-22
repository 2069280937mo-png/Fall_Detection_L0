/*******************************************************************************
 * @file        i2c_finder_config.h
 * @brief       I2C设备查找器模块配置文件
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-01-18
 *
 * @details     该文件定义了I2C Finder模块的配置选项
 *              用户可以通过这些宏来自定义模块行为
 * @note        此文件应在项目级别包含以覆盖默认设置
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-18    liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#ifndef I2C_FINDER_CONFIG_H_
#define I2C_FINDER_CONFIG_H_

/* 是否启用I2C Finder调试输出 */
#ifndef I2C_FINDER_DEBUG_ENABLED
#define I2C_FINDER_DEBUG_ENABLED        (0)     /* 1=启用调试输出, 0=禁用 */
#endif

/* 扫描间隔时间（毫秒）- 仅在周期模式下使用 */
#ifndef I2C_FINDER_SCAN_INTERVAL_MS
#define I2C_FINDER_SCAN_INTERVAL_MS     (5000)  /* 5秒默认间隔 */
#endif

/* 扫描时每次地址检测之间的延迟（毫秒）*/
#ifndef I2C_FINDER_ADDR_DELAY_MS
#define I2C_FINDER_ADDR_DELAY_MS        (1)     /* 1ms延迟 */
#endif

/* 扫描时单个事务的超时时间 */
#ifndef I2C_FINDER_TRANSACTION_TIMEOUT
#define I2C_FINDER_TRANSACTION_TIMEOUT  (10)    /* 10ms超时 */
#endif

/* 最大重试次数（对于失败的I2C事务）*/
#ifndef I2C_FINDER_MAX_RETRIES
#define I2C_FINDER_MAX_RETRIES          (2)     /* 最多重试2次 */
#endif

#endif /* I2C_FINDER_CONFIG_H_ */

/* [] END OF FILE */