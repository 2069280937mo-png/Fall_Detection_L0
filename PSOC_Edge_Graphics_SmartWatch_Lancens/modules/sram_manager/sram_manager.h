/*******************************************************************************
 * @file        sram_manager.h
 * @brief       内部 SRAM 存储管理器头文件，提供对 SoCMEM 共享区的操作接口
 * @author      liangxiaohu
 * @version     2.0.0
 * @date        2026-02-20
 *
 * @details     该文件定义了内部 SRAM 存储管理器的接口函数原型和全局变量
 *              该模块提供对内部 SRAM（SoCMEM）共享区的初始化、读写和管理功能
 *              适用于 PSOC Edge E84 智能手表项目中的 CM33-CM55 双核数据交换
 *              
 *              内存分区说明：
 *              - 使用 sram_manager_shared 分区：128KB @ 0x26220000
 *              - CM33 和 CM55 均可直接访问（内存映射）
 *              - 无需 SMIF 接口，直接指针读写
 *              - 与 wifi_interface 分区隔离（wifi 使用 m33_m55_shared 前 128KB）
 * @note        不依赖 mtb_serial_memory 库，使用直接内存访问
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-10  liangxiaohu     1.0.0     初始创建（外部 PSRAM 方案）
 *  2026-02-20  liangxiaohu     2.0.0     改为内部 SRAM 方案（直接内存访问）
 * @endverbatim
 ******************************************************************************/

#ifndef SRAM_MANAGER_H_
#define SRAM_MANAGER_H_

#include "cy_result.h"
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

/* SRAM 统一布局定义 */
#include "../../modules/sram_manager/sram_layout.h"

/* 历史数据共享结构定义 */
#include "../../modules/sram_manager/history_data_shared.h"

/* 步数历史数据共享结构定义 */
#include "../../modules/sram_manager/step_history_shared.h"

/*******************************************************************************
 * Macros
 ******************************************************************************/
/* 内部 SRAM（SoCMEM）共享区基地址和大小 */
/* 使用独立的 sram_manager_shared 分区：128KB @ 0x26220000 */
#define SRAM_SHARED_BASE_ADDR       (0x26220000UL)      /**< sram_manager_shared 基地址 */
#define SRAM_SHARED_SIZE            (0x00020000UL)      /**< sram_manager_shared 大小：128KB */

/* 可选：使用 m55_allocatable_shared 分区（4KB） */
/* #define SRAM_SHARED_BASE_ADDR       (0x240FF000UL) */
/* #define SRAM_SHARED_SIZE            (0x00001000UL) */

/*******************************************************************************
 * Function Prototypes
 ******************************************************************************/

/*******************************************************************************
 * @fn          cy_rslt_t sram_manager_init(void)
 *******************************************************************************
 * @brief       初始化内部 SRAM 存储接口
 * @details     初始化内部 SRAM 共享区，验证内存区域可用性
 *              1. 验证 SRAM 共享区地址有效性
 *              2. 设置初始化标志
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - 其他值 : 初始化失败
 * @note        需要在系统初始化阶段调用
 *              CM33 和 CM55 均可调用，但只需初始化一次
 * @warning     调用失败可能影响 SRAM 数据存储功能
 * @see         sram_manager_deinit()
 * @since       v2.0.0
 * @author      liangxiaohu
 * @date        2026-02-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t sram_manager_init(void);

/*******************************************************************************
 * @fn          cy_rslt_t sram_manager_deinit(void)
 *******************************************************************************
 * @brief       去初始化 SRAM 存储接口
 * @details     重置 SRAM 管理器的状态，标记为未初始化
 *              当前版本未实现具体去初始化功能，仅重置内部状态
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 去初始化成功
 *              - 其他值 : 去初始化失败
 * @note        当前版本未实现具体去初始化功能
 * @see         sram_manager_init()
 * @since       v2.0.0
 * @author      liangxiaohu
 * @date        2026-02-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t sram_manager_deinit(void);

/*******************************************************************************
 * @fn          bool sram_manager_is_initialized(void)
 *******************************************************************************
 * @brief       检查 SRAM 存储接口是否已初始化
 * @details     返回 SRAM 管理器的初始化状态
 * @return      bool
 *              - true : 已初始化
 *              - false : 未初始化
 * @since       v2.0.0
 * @author      liangxiaohu
 * @date        2026-02-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool sram_manager_is_initialized(void);

/*******************************************************************************
 * @fn          uint32_t sram_manager_get_base_addr(void)
 *******************************************************************************
 * @brief       获取 SRAM 共享区基地址
 * @details     提供对 SRAM 共享区基地址的访问接口
 * @return      uint32_t - SRAM 共享区基地址
 * @since       v2.0.0
 * @author      liangxiaohu
 * @date        2026-02-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint32_t sram_manager_get_base_addr(void);

/*******************************************************************************
 * @fn          uint32_t sram_manager_get_size(void)
 *******************************************************************************
 * @brief       获取 SRAM 共享区总大小
 * @details     提供对 SRAM 共享区总大小的访问接口
 * @return      uint32_t - SRAM 共享区总大小（字节）
 * @since       v2.0.0
 * @author      liangxiaohu
 * @date        2026-02-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint32_t sram_manager_get_size(void);

/*******************************************************************************
 * @fn          uint8_t* sram_manager_get_history_data_addr(void)
 *******************************************************************************
 * @brief       获取历史数据区在 SRAM 中的地址
 * @details     返回用于存储历史心率/血氧数据的 SRAM 区域地址
 *              该区域位于传感器数据区之后，大小为 HISTORY_DATA_SRAM_SIZE
 * @return      uint8_t* - 历史数据区地址指针
 * @since       v2.1.0
 * @author      liangxiaohu
 * @date        2026-04-08
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint8_t* sram_manager_get_history_data_addr(void);

/*******************************************************************************
 * @fn          uint8_t* sram_manager_get_step_history_addr(void)
 *******************************************************************************
 * @brief       获取步数历史数据区在 SRAM 中的地址
 * @details     返回用于存储步数7天历史数据的 SRAM 区域地址
 *              该区域位于心率/血氧历史数据区之后，大小为 SRAM_SIZE_STEP_HISTORY
 * @return      uint8_t* - 步数历史数据区地址指针
 *              返回 NULL 表示获取失败
 * @since       v2.2.0
 * @author      liangxiaohu
 * @date        2026-04-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint8_t* sram_manager_get_step_history_addr(void);

/*******************************************************************************
 * @fn          uint8_t* sram_manager_get_auto_monitor_addr(void)
 *******************************************************************************
 * @brief       获取自动监测数据区在 SRAM 中的地址
 * @details     返回用于存储自动监测心率/血氧数据的 SRAM 区域地址
 *              该区域位于步数历史数据区之后，大小为 SRAM_SIZE_AUTO_MONITOR (64KB)
 * @return      uint8_t* - 自动监测数据区地址指针
 * @since       v2.3.0
 * @author      liangxiaohu
 * @date        2026-04-21
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
uint8_t* sram_manager_get_auto_monitor_addr(void);

#endif /* SRAM_MANAGER_H_ */
