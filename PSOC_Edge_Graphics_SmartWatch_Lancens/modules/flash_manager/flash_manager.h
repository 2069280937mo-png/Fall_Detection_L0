/*******************************************************************************
 * @file        flash_manager.h
 * @brief       串行Flash存储管理器头文件，提供对外部Flash的操作接口
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-01-09
 *
 * @details     该文件定义了串行Flash存储管理器的接口函数原型和全局变量
 * @note        依赖mtb_serial_memory库
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-09  liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#ifndef FLASH_MANAGER_H_
#define FLASH_MANAGER_H_

#include "cy_result.h"
#include "mtb_serial_memory.h"
#include <stdbool.h>

/*******************************************************************************
 * Function Prototypes
 ******************************************************************************/
mtb_serial_memory_t* get_flash_serial_memory_obj(void);

/*******************************************************************************
 * Function Prototypes
 ******************************************************************************/

/*******************************************************************************
 * @fn          cy_rslt_t flash_manager_init(void)
 *******************************************************************************
 * @brief       初始化串行Flash存储接口
 * @details     初始化S25FS128S Flash芯片的SMIF接口，配置相关参数
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - 其他值 : 初始化失败
 * @note        需要在系统初始化阶段调用
 * @warning     调用失败可能影响用户数据存储功能
 * @see         flash_manager_deinit()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-09
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t flash_manager_init(void);

/*******************************************************************************
 * @fn          cy_rslt_t flash_manager_deinit(void)
 *******************************************************************************
 * @brief       去初始化串行Flash存储接口
 * @details     释放串行Flash存储接口占用的资源
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 去初始化成功
 *              - 其他值 : 去初始化失败
 * @note        当前版本未实现具体去初始化功能
 * @see         flash_manager_init()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-09
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t flash_manager_deinit(void);

/*******************************************************************************
 * @fn          bool flash_manager_is_initialized(void)
 *******************************************************************************
 * @brief       检查串行Flash存储接口是否已初始化
 * @details     返回Flash管理器的初始化状态
 * @return      bool
 *              - true : 已初始化
 *              - false : 未初始化
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-09
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
bool flash_manager_is_initialized(void);

#endif /* FLASH_MANAGER_H_ */