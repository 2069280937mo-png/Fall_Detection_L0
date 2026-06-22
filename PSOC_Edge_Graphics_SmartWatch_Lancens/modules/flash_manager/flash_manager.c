/*******************************************************************************
 * @file        flash_manager.c
 * @brief       串行Flash存储管理器源文件，实现对外部Flash的操作接口
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-01-09
 *
 * @details     该文件实现了串行Flash存储管理器的功能函数
 *              包括Flash初始化、去初始化和状态查询功能
 * @note        依赖mtb_serial_memory库
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-09  liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#include "flash_manager.h"
#include "mtb_serial_memory.h"
#include "cybsp.h"
#include "cy_smif.h"
#include "cycfg_qspi_memslot.h"
#include <stdio.h>
#include <string.h>

/* 简单时间戳获取：使用 DWT CYCCNT */
#define DWT_CTRL_REG    (*(volatile uint32_t *)0xE0001000)
#define DWT_CYCCNT_REG  (*(volatile uint32_t *)0xE0001004)
#define DCB_DEMCR_REG   (*(volatile uint32_t *)0xE000EDFC)
#define DWT_CYCCNTENA   (1UL << 0)
#define DCB_TRCENA      (1UL << 24)

#include "dwt_timestamp.h"

/*******************************************************************************
 * Local Variables
 ******************************************************************************/
static mtb_serial_memory_t serial_memory_obj;
static cy_stc_smif_mem_context_t context;
static cy_stc_smif_mem_info_t smif_mem_info;

/*******************************************************************************
 * Static Variables
 ******************************************************************************/
static bool flash_initialized = false;

/*******************************************************************************
 * Function Definitions
 ******************************************************************************/

/*******************************************************************************
 * @fn          cy_rslt_t flash_manager_init(void)
 *******************************************************************************
 * @brief       初始化串行Flash存储接口
 * @details     初始化S25FS128S Flash芯片的SMIF接口，配置相关参数
 *              1. 检查是否已初始化
 *              2. 调用mtb_serial_memory_setup配置SMIF接口
 *              3. 输出Flash相关信息（大小、页大小、扇区大小）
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
cy_rslt_t flash_manager_init(void)
{
    cy_rslt_t result;

    if (flash_initialized)
    {
        printf("[FLASH] Serial memory already initialized\r\n");
        return CY_RSLT_SUCCESS;
    }

    uint32_t flash_init_start_tick = get_timestamp_ms();
    printf("[FLASH] Initializing serial flash memory interface... start_tick=%lu\r\n", flash_init_start_tick);
    printf("[FLASH] About to call mtb_serial_memory_setup...\r\n");

    // Setup the serial memory device
    // Using SMIF slot 1 for the S25FS128S flash chip (following OTA implementation)
    printf("[FLASH] Calling mtb_serial_memory_setup with parameters:\r\n");
    printf("[FLASH]   Chip Select: %d\r\n", MTB_SERIAL_MEMORY_CHIP_SELECT_1);
    printf("[FLASH]   Base Address: 0x%p\r\n", (void*)CYBSP_SMIF_CORE_0_XSPI_FLASH_hal_config.base);
    printf("[FLASH]   Clock: %lu Hz\r\n", (unsigned long)CYBSP_SMIF_CORE_0_XSPI_FLASH_hal_config.clock);
    printf("[FLASH]   Memory Config: 0x%p\r\n", (void*)&smif_mem_info);
    printf("[FLASH]   Block Config: 0x%p\r\n", (void*)&smif0BlockConfig);

    uint32_t setup_start_tick = get_timestamp_ms();
    result = mtb_serial_memory_setup(&serial_memory_obj,
                                    MTB_SERIAL_MEMORY_CHIP_SELECT_1,  // Changed from 0 to 1 to match OTA implementation
                                    CYBSP_SMIF_CORE_0_XSPI_FLASH_hal_config.base,
                                    CYBSP_SMIF_CORE_0_XSPI_FLASH_hal_config.clock,
                                    &context,
                                    &smif_mem_info,  // Changed to use local variable instead of array element
                                    &smif0BlockConfig);

    uint32_t setup_end_tick = get_timestamp_ms();
    printf("[FLASH] mtb_serial_memory_setup returned: 0x%08lX, setup_cost=%lu ms\r\n", (unsigned long)result, setup_end_tick - setup_start_tick);

    if (CY_RSLT_SUCCESS != result)
    {
        printf("[FLASH] ERROR: Failed to setup serial memory: 0x%08lX\r\n", (unsigned long)result);
        return result;
    }

    uint32_t flash_init_end_tick = get_timestamp_ms();
    printf("[FLASH] Serial flash memory interface initialized successfully, total_cost=%lu ms\r\n", flash_init_end_tick - flash_init_start_tick);
    printf("[FLASH] Flash size: %lu bytes\r\n", (unsigned long)mtb_serial_memory_get_size(&serial_memory_obj));
    printf("[FLASH] Program page size: %lu bytes\r\n", (unsigned long)mtb_serial_memory_get_prog_size(&serial_memory_obj, 0));
    printf("[FLASH] Erase sector size: %lu bytes\r\n", (unsigned long)mtb_serial_memory_get_erase_size(&serial_memory_obj, 0));

    flash_initialized = true;
    return CY_RSLT_SUCCESS;
}

/*******************************************************************************
 * @fn          mtb_serial_memory_t* get_flash_serial_memory_obj(void)
 *******************************************************************************
 * @brief       获取Flash串行内存对象指针
 * @details     提供对Flash串行内存对象的访问接口
 * @return      mtb_serial_memory_t* - 指向串行内存对象的指针
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-09
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
mtb_serial_memory_t* get_flash_serial_memory_obj(void)
{
    return &serial_memory_obj;
}

/*******************************************************************************
 * @fn          cy_rslt_t flash_manager_deinit(void)
 *******************************************************************************
 * @brief       去初始化串行Flash存储接口
 * @details     重置Flash管理器的状态，标记为未初始化
 *              当前版本未实现具体去初始化功能，仅重置内部状态
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 去初始化成功
 * @note        当前版本未实现具体去初始化功能
 * @see         flash_manager_init()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-09
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t flash_manager_deinit(void)
{
    if (!flash_initialized)
    {
        return CY_RSLT_SUCCESS;
    }

    printf("[FLASH] Deinitializing serial flash memory interface...\r\n");

    // Currently, mtb_serial_memory does not have a dedicated deinit function
    // The resources are typically freed when the program exits or resets
    flash_initialized = false;

    printf("[FLASH] Serial flash memory interface deinitialized\r\n");
    return CY_RSLT_SUCCESS;
}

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
bool flash_manager_is_initialized(void)
{
    return flash_initialized;
}