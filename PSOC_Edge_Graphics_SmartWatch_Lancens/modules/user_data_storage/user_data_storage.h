/*******************************************************************************
 * @file        user_data_storage.h
 * @brief       用户数据存储模块头文件，提供对外部Flash用户数据区的操作接口
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-01-09
 *
 * @details     该文件定义了用户数据存储模块的接口函数原型
 *              用于在外部Flash的指定分区中存储用户数据
 * @note        依赖mtb_serial_memory库
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-09  liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#ifndef USER_DATA_STORAGE_H_
#define USER_DATA_STORAGE_H_

#include "cy_result.h"
#include "../flash_manager/flash_manager.h"
#include "user_data_layout.h"
#include <stdint.h>
#include <stddef.h>

/*******************************************************************************
 * Function Prototypes
 ******************************************************************************/

/*******************************************************************************
 * @fn          cy_rslt_t user_data_init(void)
 *******************************************************************************
 * @brief       初始化用户数据存储系统
 * @details     初始化用户数据存储系统，验证Flash分区配置
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - 其他值 : 初始化失败
 * @note        需要在使用其他用户数据存储函数前调用
 * @warning     调用失败可能影响用户数据存储功能
 * @see         user_data_write(), user_data_read()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-09
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t user_data_init(void);

/*******************************************************************************
 * @fn          cy_rslt_t user_data_write(uint32_t offset, const uint8_t* data, size_t length)
 *******************************************************************************
 * @brief       向Flash指定偏移地址写入用户数据
 * @details     在用户数据区域的指定偏移处写入数据
 *              1. 验证参数有效性
 *              2. 计算需要擦除的扇区
 *              3. 执行扇区擦除操作
 *              4. 执行数据写入操作
 * @param[in]   offset  相对于用户数据基地址的偏移量
 * @param[in]   data    指向待写入数据的指针
 * @param[in]   length  待写入数据的长度
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 写入成功
 *              - 其他值 : 写入失败
 * @note        写入前会自动擦除相关扇区
 * @warning     数据写入前需要先擦除扇区
 * @see         user_data_read(), user_data_erase()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-09
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t user_data_write(uint32_t offset, const uint8_t* data, size_t length);

/*******************************************************************************
 * @fn          cy_rslt_t user_data_read(uint32_t offset, uint8_t* data, size_t length)
 *******************************************************************************
 * @brief       从Flash指定偏移地址读取用户数据
 * @details     从用户数据区域的指定偏移处读取数据
 * @param[in]   offset  相对于用户数据基地址的偏移量
 * @param[out]  data    指向存储读取数据的缓冲区指针
 * @param[in]   length  待读取数据的长度
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 读取成功
 *              - 其他值 : 读取失败
 * @see         user_data_write()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-09
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t user_data_read(uint32_t offset, uint8_t* data, size_t length);

/*******************************************************************************
 * @fn          cy_rslt_t user_data_erase(uint32_t offset, size_t length)
 *******************************************************************************
 * @brief       擦除用户数据区域的指定部分
 * @details     擦除用户数据区域中指定偏移和长度的数据
 * @param[in]   offset  相对于用户数据基地址的偏移量
 * @param[in]   length  待擦除数据的长度（必须扇区对齐）
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 擦除成功
 *              - 其他值 : 擦除失败
 * @note        长度和地址必须为扇区大小的整数倍
 * @warning     擦除操作不可逆，请谨慎使用
 * @see         user_data_format()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-09
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t user_data_erase(uint32_t offset, size_t length);

/*******************************************************************************
 * @fn          cy_rslt_t user_data_format(void)
 *******************************************************************************
 * @brief       格式化整个用户数据区域（擦除所有扇区）
 * @details     擦除整个用户数据区域的所有扇区
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 格式化成功
 *              - 其他值 : 格式化失败
 * @warning     此操作会清除所有用户数据，请谨慎使用
 * @see         user_data_erase()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-09
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t user_data_format(void);

/*******************************************************************************
 * @fn          void user_data_print_hex(const uint8_t* data, size_t length)
 *******************************************************************************
 * @brief       以十六进制格式打印数据的辅助函数
 * @details     将指定数据以十六进制格式输出到串口，便于调试
 * @param[in]   data    指向待打印数据的指针
 * @param[in]   length  待打印数据的长度
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-09
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void user_data_print_hex(const uint8_t* data, size_t length);

#endif /* USER_DATA_STORAGE_H_ */