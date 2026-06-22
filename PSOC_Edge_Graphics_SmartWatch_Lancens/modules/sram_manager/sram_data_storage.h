/*******************************************************************************
 * @file        sram_data_storage.h
 * @brief       内部 SRAM 数据存储模块头文件，提供对 SRAM 用户数据区的操作接口
 * @author      liangxiaohu
 * @version     2.0.0
 * @date        2026-02-20
 *
 * @details     该文件定义了内部 SRAM 数据存储模块的接口函数原型
 *              用于在内部 SRAM 共享区中存储用户数据
 *              适用于 PSOC Edge E84 智能手表项目中的 CM33-CM55 双核数据交换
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

#ifndef SRAM_DATA_STORAGE_H_
#define SRAM_DATA_STORAGE_H_

#include "cy_result.h"
#include "sram_manager.h"
#include <stdint.h>
#include <stddef.h>

/*******************************************************************************
 * Function Prototypes
 ******************************************************************************/

/*******************************************************************************
 * @fn          cy_rslt_t sram_data_init(void)
 *******************************************************************************
 * @brief       初始化 SRAM 数据存储系统
 * @details     初始化 SRAM 数据存储系统，验证 SRAM 分区配置
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 初始化成功
 *              - 其他值 : 初始化失败
 * @note        需要在使用其他 SRAM 数据存储函数前调用
 * @warning     调用失败可能影响 SRAM 数据存储功能
 * @see         sram_data_write(), sram_data_read()
 * @since       v2.0.0
 * @author      liangxiaohu
 * @date        2026-02-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t sram_data_init(void);

/*******************************************************************************
 * @fn          cy_rslt_t sram_data_write(uint32_t offset, const uint8_t* data, size_t length)
 *******************************************************************************
 * @brief       向 SRAM 指定偏移地址写入用户数据
 * @details     在 SRAM 数据区域的指定偏移处写入数据
 *              1. 验证参数有效性
 *              2. 执行数据写入操作（直接内存复制）
 *              3. 执行数据内存屏障确保数据可见性
 * @param[in]   offset  相对于 SRAM 数据基地址的偏移量
 * @param[in]   data    指向待写入数据的指针
 * @param[in]   length  待写入数据的长度
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 写入成功
 *              - 其他值 : 写入失败
 * @note        SRAM 支持直接读写，无需擦除操作
 *              写入后自动执行内存屏障确保跨核可见性
 * @see         sram_data_read()
 * @since       v2.0.0
 * @author      liangxiaohu
 * @date        2026-02-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t sram_data_write(uint32_t offset, const uint8_t* data, size_t length);

/*******************************************************************************
 * @fn          cy_rslt_t sram_data_read(uint32_t offset, uint8_t* data, size_t length)
 *******************************************************************************
 * @brief       从 SRAM 指定偏移地址读取用户数据
 * @details     从 SRAM 数据区域的指定偏移处读取数据
 *              1. 验证参数有效性
 *              2. 执行数据读取操作（直接内存复制）
 *              3. 执行数据内存屏障确保数据一致性
 * @param[in]   offset  相对于 SRAM 数据基地址的偏移量
 * @param[out]  data    指向存储读取数据的缓冲区指针
 * @param[in]   length  待读取数据的长度
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 读取成功
 *              - 其他值 : 读取失败
 * @see         sram_data_write()
 * @since       v2.0.0
 * @author      liangxiaohu
 * @date        2026-02-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t sram_data_read(uint32_t offset, uint8_t* data, size_t length);

/*******************************************************************************
 * @fn          cy_rslt_t sram_data_clear(uint32_t offset, size_t length)
 *******************************************************************************
 * @brief       清零 SRAM 数据区域的指定部分
 * @details     将 SRAM 数据区域中指定偏移和长度的数据清零
 * @param[in]   offset  相对于 SRAM 数据基地址的偏移量
 * @param[in]   length  待清零数据的长度
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 清零成功
 *              - 其他值 : 清零失败
 * @see         sram_data_format()
 * @since       v2.0.0
 * @author      liangxiaohu
 * @date        2026-02-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t sram_data_clear(uint32_t offset, size_t length);

/*******************************************************************************
 * @fn          cy_rslt_t sram_data_format(void)
 *******************************************************************************
 * @brief       格式化整个 SRAM 数据区域（清零所有数据）
 * @details     将整个 SRAM 数据区域的所有数据清零
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 格式化成功
 *              - 其他值 : 格式化失败
 * @see         sram_data_clear()
 * @since       v2.0.0
 * @author      liangxiaohu
 * @date        2026-02-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t sram_data_format(void);

/*******************************************************************************
 * @fn          void sram_data_print_hex(const uint8_t* data, size_t length)
 *******************************************************************************
 * @brief       以十六进制格式打印数据的辅助函数
 * @details     将指定数据以十六进制格式输出到串口，便于调试
 * @param[in]   data    指向待打印数据的指针
 * @param[in]   length  待打印数据的长度
 * @since       v2.0.0
 * @author      liangxiaohu
 * @date        2026-02-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
void sram_data_print_hex(const uint8_t* data, size_t length);

#endif /* SRAM_DATA_STORAGE_H_ */
