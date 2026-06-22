/*******************************************************************************
 * @file        sram_data_storage_cm33ns.c
 * @brief       CM33-NS 内部 SRAM 数据存储模块源文件
 * @author      liangxiaohu
 * @version     2.0.0
 * @date        2026-02-20
 *
 * @details     该文件实现了 CM33-NS 内部 SRAM 数据存储模块的功能函数
 *              包括数据读写、清零、格式化等功能
 *              适用于 PSOC Edge E84 智能手表项目中的 CM33-CM55 双核数据交换
 * @note        CM33-NS 专用版本，不依赖 mtb_serial_memory 库，使用直接内存访问
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-10  liangxiaohu     1.0.0     初始创建（外部 PSRAM 方案）
 *  2026-02-20  liangxiaohu     2.0.0     改为内部 SRAM 方案（直接内存访问）
 *  2026-03-13  liangxiaohu     2.1.0     分离为 CM33-NS 专用版本
 * @endverbatim
 ******************************************************************************/

#include "sram_data_storage.h"
#include <string.h>
#include <stdio.h>
#include <cmsis_compiler.h>

/*******************************************************************************
 * Local Variables
 ******************************************************************************/
/* SRAM 数据区基地址和大小 - 使用整个共享 SRAM 区域 */
static const uint32_t sram_data_base_address = 0x00000000;  /* 相对于 SRAM_SHARED_BASE_ADDR 的偏移 */
static const uint32_t sram_data_total_size = SRAM_SHARED_SIZE;  /* 256KB */
static const uint32_t sram_data_sector_size = 0x00001000;  /* 4KB 扇区用于对齐 */

/*******************************************************************************
 * Function Definitions
 ******************************************************************************/

/*******************************************************************************
 * @fn          cy_rslt_t sram_data_init(void)
 *******************************************************************************
 * @brief       初始化 SRAM 数据存储系统
 * @details     初始化 SRAM 数据存储系统，验证 SRAM 分区配置
 *              1. 检查 SRAM 管理器是否已初始化
 *              2. 获取 SRAM 总大小
 *              3. 验证 SRAM 数据分区是否在 SRAM 范围内
 *              4. 输出分区信息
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
cy_rslt_t sram_data_init(void)
{
    printf("[SR_DT] Init...\r\n");

    /* 检查 SRAM 管理器是否已初始化 */
    if (!sram_manager_is_initialized()) {
        printf("[SR_DT] Err: not init\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    /* 获取 SRAM 基地址和大小 */
    uint32_t base_addr = sram_manager_get_base_addr();
    uint32_t total_size = sram_manager_get_size();
    
    printf("[SR_DT] Base 0x%08lX %luKB\r\n", 
           (unsigned long)base_addr, (unsigned long)total_size / 1024);

    /* 验证 SRAM 数据分区是否在 SRAM 范围内 */
    if ((sram_data_base_address + sram_data_total_size) > total_size)
    {
        printf("[SR_DT] Err: size exceeded\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    printf("[SR_DT] Init OK 0x%08lX %luKB\r\n", 
           (unsigned long)(base_addr + sram_data_base_address),
           (unsigned long)sram_data_total_size / 1024);

    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          cy_rslt_t sram_data_write(uint32_t offset, const uint8_t* data, size_t length)
 *******************************************************************************
 * @brief       向 SRAM 指定偏移地址写入用户数据
 * @details     在 SRAM 数据区域的指定偏移处写入数据
 *              1. 验证参数有效性
 *              2. 检查 SRAM 管理器是否已初始化
 *              3. 执行数据写入操作（直接内存复制）
 *              4. 执行数据内存屏障确保跨核可见性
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
cy_rslt_t sram_data_write(uint32_t offset, const uint8_t* data, size_t length)
{
    /* 检查 SRAM 管理器是否已初始化 */
    if (!sram_manager_is_initialized()) {
        printf("[SR_DT] Err: not init\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    /* 计算绝对地址 */
    uint32_t absolute_address = sram_manager_get_base_addr() + sram_data_base_address + offset;

    /* 验证参数 */
    if (NULL == data)
    {
        printf("[SR_DT] Err: null ptr\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    if ((offset + length) > sram_data_total_size)
    {
        printf("[SR_DT] Err: write overflow\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    /* 执行写入操作 - 直接内存复制 */
    volatile uint8_t *dest_addr = (volatile uint8_t *)absolute_address;
    
    /* 使用 memcpy 进行高效复制 */
    for (size_t i = 0; i < length; i++)
    {
        dest_addr[i] = data[i];
    }
    
    /* 数据内存屏障，确保写入对另一个核心可见 */
    __DMB();

    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          cy_rslt_t sram_data_read(uint32_t offset, uint8_t* data, size_t length)
 *******************************************************************************
 * @brief       从 SRAM 指定偏移地址读取用户数据
 * @details     从 SRAM 数据区域的指定偏移处读取数据
 *              1. 验证参数有效性
 *              2. 检查 SRAM 管理器是否已初始化
 *              3. 执行数据读取操作（直接内存复制）
 *              4. 执行数据内存屏障确保数据一致性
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
cy_rslt_t sram_data_read(uint32_t offset, uint8_t* data, size_t length)
{
    /* 检查 SRAM 管理器是否已初始化 */
    if (!sram_manager_is_initialized()) {
        printf("[SR_DT] Err: not init\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    /* 计算绝对地址 */
    uint32_t absolute_address = sram_manager_get_base_addr() + sram_data_base_address + offset;

    /* 验证参数 */
    if (NULL == data)
    {
        printf("[SR_DT] Err: null buf\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    if ((offset + length) > sram_data_total_size)
    {
        printf("[SR_DT] Err: read overflow\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    /* 数据内存屏障，确保读到最新数据 */
    __DMB();

    /* 执行读取操作 - 直接内存复制 */
    volatile uint8_t *src_addr = (volatile uint8_t *)absolute_address;
    
    /* 使用 memcpy 进行高效复制 */
    for (size_t i = 0; i < length; i++)
    {
        data[i] = src_addr[i];
    }
    
    /* 再次内存屏障，确保读取完成 */
    __DMB();

    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          cy_rslt_t sram_data_clear(uint32_t offset, size_t length)
 *******************************************************************************
 * @brief       清零 SRAM 数据区域的指定部分
 * @details     将 SRAM 数据区域中指定偏移和长度的数据清零
 *              1. 验证参数有效性
 *              2. 检查 SRAM 管理器是否已初始化
 *              3. 执行数据清零操作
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
cy_rslt_t sram_data_clear(uint32_t offset, size_t length)
{
    /* 检查 SRAM 管理器是否已初始化 */
    if (!sram_manager_is_initialized()) {
        printf("[SR_DT] Err: not init\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    /* 计算绝对地址 */
    uint32_t absolute_address = sram_manager_get_base_addr() + sram_data_base_address + offset;

    /* 验证参数 */
    if ((offset + length) > sram_data_total_size)
    {
        printf("[SR_DT] Err: clear overflow\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    /* 执行清零操作 - 直接内存置零 */
    volatile uint8_t *dest_addr = (volatile uint8_t *)absolute_address;

    for (size_t i = 0; i < length; i++)
    {
        dest_addr[i] = 0;
    }

    /* 数据内存屏障，确保清零对另一个核心可见 */
    __DMB();

    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          cy_rslt_t sram_data_format(void)
 *******************************************************************************
 * @brief       格式化整个 SRAM 数据区域（清零所有数据）
 * @details     将整个 SRAM 数据区域的所有数据清零
 *              1. 检查 SRAM 管理器是否已初始化
 *              2. 执行数据清零操作
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 格式化成功
 *              - 其他值 : 格式化失败
 * @see         sram_data_clear()
 * @since       v2.0.0
 * @author      liangxiaohu
 * @date        2026-02-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t sram_data_format(void)
{
    /* 检查 SRAM 管理器是否已初始化 */
    if (!sram_manager_is_initialized()) {
        printf("[SR_DT] Err: not init\r\n");
        return CY_RSLT_TYPE_ERROR;
    }

    printf("[SR_DT] Format...\r\n");
    
    /* 执行格式化操作 - 直接内存置零 */
    uint32_t base_addr = sram_manager_get_base_addr() + sram_data_base_address;
    volatile uint8_t *dest_addr = (volatile uint8_t *)base_addr;
    
    for (size_t i = 0; i < sram_data_total_size; i++)
    {
        dest_addr[i] = 0;
    }
    
    /* 数据内存屏障，确保清零对另一个核心可见 */
    __DMB();

    printf("[SR_DT] Format OK\r\n");
    return CY_RSLT_SUCCESS;
}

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
void sram_data_print_hex(const uint8_t* data, size_t length)
{
    printf("D[%lu]:\r\n", (unsigned long)length);
    for (size_t i = 0; i < length; i++)
    {
        if (i % 16 == 0)
        {
            printf("\r\n%04lX: ", (unsigned long)i);
        }
        printf("%02X ", data[i]);
    }
    printf("\r\n");
}
