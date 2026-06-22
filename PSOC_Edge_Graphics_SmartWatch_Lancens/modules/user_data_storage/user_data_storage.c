/*******************************************************************************
 * @file        user_data_storage.c
 * @brief       用户数据存储模块源文件，实现对外部Flash用户数据区的操作
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-01-09
 *
 * @details     该文件实现了用户数据存储模块的功能函数
 *              包括数据读写、擦除、格式化等功能
 * @note        依赖mtb_serial_memory库
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-09  liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#include "user_data_storage.h"
#include "mtb_serial_memory.h"
#include "flash_manager.h"
#include <string.h>

/* 简单时间戳获取：使用 DWT CYCCNT */
#define DWT_CTRL_REG    (*(volatile uint32_t *)0xE0001000)
#define DWT_CYCCNT_REG  (*(volatile uint32_t *)0xE0001004)
#define DCB_DEMCR_REG   (*(volatile uint32_t *)0xE000EDFC)
#define DWT_CYCCNTENA   (1UL << 0)
#define DCB_TRCENA      (1UL << 24)

#include "dwt_timestamp.h"

/*******************************************************************************
 * Global Variables
 ******************************************************************************/
extern mtb_serial_memory_t* get_flash_serial_memory_obj(void);

/*******************************************************************************
 * Local Variables
 ******************************************************************************/
// Define a reserved area in flash for user data storage
// Using the specified partition in flash: offset 0x00F00000, size 0x00100000
static uint32_t user_data_base_address = USER_DATA_BASE_ADDRESS;      // start of flash
static const uint32_t user_data_total_size = USER_DATA_TOTAL_SIZE;    // 1MB reserved for user data
static const uint32_t user_data_sector_size = USER_DATA_SECTOR_SIZE;  // 64KB sectors (0x10000 = 64KB)

/*******************************************************************************
 * Function Definitions
 ******************************************************************************/

/*******************************************************************************
 * @fn          cy_rslt_t user_data_init(void)
 *******************************************************************************
 * @brief       初始化用户数据存储系统
 * @details     初始化用户数据存储系统，验证Flash分区配置
 *              1. 获取Flash总大小
 *              2. 验证用户数据分区是否在Flash范围内
 *              3. 输出分区信息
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
cy_rslt_t user_data_init(void)
{
    uint32_t uds_start_tick = get_timestamp_ms();
    printf("[USER_DATA] Starting user data storage initialization... start_tick=%lu\r\n", uds_start_tick);

    // Check if flash manager is initialized
    if (!flash_manager_is_initialized()) {
        printf("[USER_DATA] ERROR: Flash manager is not initialized!\r\n");
        return MTB_RSLT_SERIAL_MEMORY_ERR_BAD_PARAM;
    }

    // Calculate the user data area based on the actual flash size
    mtb_serial_memory_t* flash_obj = get_flash_serial_memory_obj();
    if (flash_obj == NULL) {
        printf("[USER_DATA] ERROR: Flash serial memory object is NULL!\r\n");
        return MTB_RSLT_SERIAL_MEMORY_ERR_BAD_PARAM;
    }

    uint32_t getsize_start_tick = get_timestamp_ms();
    size_t total_flash_size = mtb_serial_memory_get_size(flash_obj);
    uint32_t getsize_end_tick = get_timestamp_ms();
    printf("[USER_DATA] Retrieved flash size: %lu bytes, get_size_cost=%lu ms\r\n", (unsigned long)total_flash_size, getsize_end_tick - getsize_start_tick);

    // Use the predefined partition for user data
    // The base address is fixed at 0x00F00000 as per the project configuration
    if (total_flash_size < (user_data_base_address + user_data_total_size))
    {
        printf("[USER_DATA] ERROR: Flash size too small for user data partition!\r\n");
        printf("[USER_DATA] Required: 0x%08lX bytes, Available: 0x%08lX bytes\r\n",
               (unsigned long)(user_data_base_address + user_data_total_size),
               (unsigned long)total_flash_size);
        return MTB_RSLT_SERIAL_MEMORY_ERR_BAD_PARAM;
    }

    uint32_t uds_end_tick = get_timestamp_ms();
    printf("[USER_DATA] User data storage initialized, total_cost=%lu ms\r\n", uds_end_tick - uds_start_tick);
    printf("[USER_DATA] User data storage config:\r\n");
    printf("[USER_DATA] Base address: 0x%08lX\r\n", (unsigned long)user_data_base_address);
    printf("[USER_DATA] Total size: %lu bytes\r\n", (unsigned long)user_data_total_size);
    printf("[USER_DATA] Sector size: %lu bytes\r\n", (unsigned long)user_data_sector_size);

    return CY_RSLT_SUCCESS;
}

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
cy_rslt_t user_data_write(uint32_t offset, const uint8_t* data, size_t length)
{
    cy_rslt_t result;

    // Check if flash manager is initialized
    if (!flash_manager_is_initialized()) {
        printf("[USER_DATA_WRITE] ERROR: Flash manager is not initialized!\r\n");
        return MTB_RSLT_SERIAL_MEMORY_ERR_BAD_PARAM;
    }

    mtb_serial_memory_t* flash_obj = get_flash_serial_memory_obj();
    if (flash_obj == NULL) {
        printf("[USER_DATA_WRITE] ERROR: Flash serial memory object is NULL!\r\n");
        return MTB_RSLT_SERIAL_MEMORY_ERR_BAD_PARAM;
    }

    uint32_t absolute_address = user_data_base_address + offset;
    size_t total_flash_size = mtb_serial_memory_get_size(flash_obj);

    // Validate parameters
    if (NULL == data)
    {
        return MTB_RSLT_SERIAL_MEMORY_ERR_BAD_PARAM;
    }

    if ((length > user_data_total_size) || (offset > user_data_total_size - length))
    {
        printf("[USER_DATA_WRITE] ERROR: Attempting to write beyond user data area!\r\n");
        printf("[USER_DATA_WRITE] Max size: %lu, Requested end: %lu\r\n",
               (unsigned long)user_data_total_size,
               (unsigned long)(offset + length));
        return MTB_RSLT_SERIAL_MEMORY_ERR_BAD_PARAM;
    }

    if ((length > total_flash_size) || (absolute_address > total_flash_size - length))
    {
        printf("[USER_DATA_WRITE] ERROR: Attempting to write beyond flash size!\r\n");
        return MTB_RSLT_SERIAL_MEMORY_ERR_BAD_PARAM;
    }

    // Calculate sector boundaries for the write operation
    uint32_t sector_start = mtb_serial_memory_get_sector_start_address(flash_obj, absolute_address);
    uint32_t sector_end = mtb_serial_memory_get_sector_start_address(flash_obj,
                                                                     absolute_address + length - 1);

    // Check if we need to erase sectors before writing
    // For simplicity, we'll erase the sectors that need to be written to
    if (sector_start != sector_end)
    {
        // Multiple sectors involved
        printf("Erasing sectors from 0x%08lX to 0x%08lX for write operation\r\n",
               (unsigned long)sector_start, (unsigned long)(sector_end + user_data_sector_size - 1));

        // Erase the affected sectors
        result = mtb_serial_memory_erase(flash_obj,
                                        sector_start,
                                        sector_end - sector_start + user_data_sector_size);
        if (CY_RSLT_SUCCESS != result)
        {
            printf("ERROR: Failed to erase sectors for write operation\r\n");
            return result;
        }
    }
    else
    {
        // Single sector involved
        printf("Erasing sector at 0x%08lX for write operation\r\n", (unsigned long)sector_start);

        // Get the sector size for this specific address
        size_t sector_size = mtb_serial_memory_get_erase_size(flash_obj, sector_start);

        result = mtb_serial_memory_erase(flash_obj,
                                        sector_start,
                                        sector_size);
        if (CY_RSLT_SUCCESS != result)
        {
            printf("ERROR: Failed to erase sector for write operation\r\n");
            return result;
        }
    }

    // Perform the write operation
    printf("[USER_DATA_WRITE] Writing %lu bytes to address 0x%08lX\r\n", (unsigned long)length, (unsigned long)absolute_address);
    result = mtb_serial_memory_write(flash_obj, absolute_address, length, data);

    if (CY_RSLT_SUCCESS != result)
    {
        printf("ERROR: Write operation failed\r\n");
        return result;
    }

    printf("Write operation completed successfully\r\n");
    return CY_RSLT_SUCCESS;
}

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
cy_rslt_t user_data_read(uint32_t offset, uint8_t* data, size_t length)
{
    cy_rslt_t result;

    // Check if flash manager is initialized
    if (!flash_manager_is_initialized()) {
        printf("[USER_DATA_READ] ERROR: Flash manager is not initialized!\r\n");
        return MTB_RSLT_SERIAL_MEMORY_ERR_BAD_PARAM;
    }

    mtb_serial_memory_t* flash_obj = get_flash_serial_memory_obj();
    if (flash_obj == NULL) {
        printf("[USER_DATA_READ] ERROR: Flash serial memory object is NULL!\r\n");
        return MTB_RSLT_SERIAL_MEMORY_ERR_BAD_PARAM;
    }

    uint32_t absolute_address = user_data_base_address + offset;
    size_t total_flash_size = mtb_serial_memory_get_size(flash_obj);

    // Validate parameters
    if (NULL == data)
    {
        return MTB_RSLT_SERIAL_MEMORY_ERR_BAD_PARAM;
    }

    if ((length > user_data_total_size) || (offset > user_data_total_size - length))
    {
        printf("[USER_DATA_READ] ERROR: Attempting to read beyond user data area!\r\n");
        printf("[USER_DATA_READ] Max size: %lu, Requested end: %lu\r\n",
               (unsigned long)user_data_total_size,
               (unsigned long)(offset + length));
        return MTB_RSLT_SERIAL_MEMORY_ERR_BAD_PARAM;
    }

    if ((length > total_flash_size) || (absolute_address > total_flash_size - length))
    {
        printf("[USER_DATA_READ] ERROR: Attempting to read beyond flash size!\r\n");
        return MTB_RSLT_SERIAL_MEMORY_ERR_BAD_PARAM;
    }

    // Perform the read operation
    printf("[USER_DATA_READ] Reading %lu bytes from address 0x%08lX\r\n", (unsigned long)length, (unsigned long)absolute_address);
    result = mtb_serial_memory_read(flash_obj, absolute_address, length, data);

    if (CY_RSLT_SUCCESS != result)
    {
        printf("ERROR: Read operation failed\r\n");
        return result;
    }

    printf("Read operation completed successfully\r\n");
    return CY_RSLT_SUCCESS;
}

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
cy_rslt_t user_data_erase(uint32_t offset, size_t length)
{
    cy_rslt_t result;

    // Check if flash manager is initialized
    if (!flash_manager_is_initialized()) {
        printf("[USER_DATA_ERASE] ERROR: Flash manager is not initialized!\r\n");
        return MTB_RSLT_SERIAL_MEMORY_ERR_BAD_PARAM;
    }

    mtb_serial_memory_t* flash_obj = get_flash_serial_memory_obj();
    if (flash_obj == NULL) {
        printf("[USER_DATA_ERASE] ERROR: Flash serial memory object is NULL!\r\n");
        return MTB_RSLT_SERIAL_MEMORY_ERR_BAD_PARAM;
    }

    uint32_t absolute_address = user_data_base_address + offset;
    size_t total_flash_size = mtb_serial_memory_get_size(flash_obj);

    // Validate parameters
    if ((length > user_data_total_size) || (offset > user_data_total_size - length))
    {
        printf("[USER_DATA_ERASE] ERROR: Attempting to erase beyond user data area!\r\n");
        printf("[USER_DATA_ERASE] Max size: %lu, Requested end: %lu\r\n",
               (unsigned long)user_data_total_size,
               (unsigned long)(offset + length));
        return MTB_RSLT_SERIAL_MEMORY_ERR_BAD_PARAM;
    }

    if ((length > total_flash_size) || (absolute_address > total_flash_size - length))
    {
        printf("[USER_DATA_ERASE] ERROR: Attempting to erase beyond flash size!\r\n");
        return MTB_RSLT_SERIAL_MEMORY_ERR_BAD_PARAM;
    }

    // Check if the address and length are sector-aligned
    size_t sector_size = mtb_serial_memory_get_erase_size(flash_obj, absolute_address);
    if ((absolute_address % sector_size) != 0 || (length % sector_size) != 0)
    {
        printf("ERROR: Address and length must be sector-aligned (sector size: %lu)\r\n", (unsigned long)sector_size);
        printf("Address alignment: %lu, Length alignment: %lu\r\n",
               (unsigned long)(absolute_address % sector_size),
               (unsigned long)(length % sector_size));
        return MTB_RSLT_SERIAL_MEMORY_ERR_BAD_PARAM;
    }

    // Perform the erase operation
    printf("[USER_DATA_ERASE] Erasing %lu bytes from address 0x%08lX\r\n", (unsigned long)length, (unsigned long)absolute_address);
    result = mtb_serial_memory_erase(flash_obj, absolute_address, length);

    if (CY_RSLT_SUCCESS != result)
    {
        printf("ERROR: Erase operation failed\r\n");
        return result;
    }

    printf("Erase operation completed successfully\r\n");
    return CY_RSLT_SUCCESS;
}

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
cy_rslt_t user_data_format(void)
{
    cy_rslt_t result;

    // Check if flash manager is initialized
    if (!flash_manager_is_initialized()) {
        printf("[USER_DATA_FORMAT] ERROR: Flash manager is not initialized!\r\n");
        return MTB_RSLT_SERIAL_MEMORY_ERR_BAD_PARAM;
    }

    mtb_serial_memory_t* flash_obj = get_flash_serial_memory_obj();
    if (flash_obj == NULL) {
        printf("[USER_DATA_FORMAT] ERROR: Flash serial memory object is NULL!\r\n");
        return MTB_RSLT_SERIAL_MEMORY_ERR_BAD_PARAM;
    }

    printf("[USER_DATA_FORMAT] Formatting entire user data area (erasing %lu bytes starting at 0x%08lX)\r\n",
           (unsigned long)user_data_total_size, (unsigned long)user_data_base_address);

    result = mtb_serial_memory_erase(flash_obj,
                                   user_data_base_address,
                                   user_data_total_size);

    if (CY_RSLT_SUCCESS != result)
    {
        printf("ERROR: Format operation failed\r\n");
        return result;
    }

    printf("Format operation completed successfully\r\n");
    return CY_RSLT_SUCCESS;
}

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
void user_data_print_hex(const uint8_t* data, size_t length)
{
    printf("Data (%lu bytes):\r\n", (unsigned long)length);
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
