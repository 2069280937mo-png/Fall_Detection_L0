/*******************************************************************************
 * @file        sram_manager_cm55.c
 * @brief       CM55 内部 SRAM 存储管理器源文件
 * @author      liangxiaohu
 * @version     2.0.0
 * @date        2026-02-20
 *
 * @details     该文件实现了 CM55 内部 SRAM 存储管理器的功能函数
 *              包括 SRAM 初始化、去初始化和状态查询功能
 *              适用于 PSOC Edge E84 智能手表项目中的 CM33-CM55 双核数据交换
 * @note        CM55 专用版本，不依赖 mtb_serial_memory 库，使用直接内存访问
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-10  liangxiaohu     1.0.0     初始创建（外部 PSRAM 方案）
 *  2026-02-20  liangxiaohu     2.0.0     改为内部 SRAM 方案（直接内存访问）
 *  2026-03-13  liangxiaohu     2.1.0     分离为 CM55 专用版本
 * @endverbatim
 ******************************************************************************/

#include "sram_manager.h"
#include "factory_test_shared.h"
#include <stdio.h>
#include <string.h>
#include <cmsis_compiler.h>

/*******************************************************************************
 * Local Variables
 ******************************************************************************/
static bool sram_initialized = false;

/*******************************************************************************
 * Function Definitions
 ******************************************************************************/

/*******************************************************************************
 * @fn          cy_rslt_t sram_manager_init(void)
 *******************************************************************************
 * @brief       初始化内部 SRAM 存储接口
 * @details     初始化内部 SRAM 共享区，验证内存区域可用性
 *              1. 验证 SRAM 共享区地址有效性
 *              2. 输出 SRAM 相关信息（基地址、大小）
 *              3. 设置初始化标志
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
cy_rslt_t sram_manager_init(void)
{
    if (sram_initialized)
    {
        printf("[SR] Already init\r\n");
        return CY_RSLT_SUCCESS;
    }

    printf("[SR] Init 0x%08lX %luKB\r\n", 
           (unsigned long)SRAM_SHARED_BASE_ADDR,
           (unsigned long)SRAM_SHARED_SIZE / 1024);
    
    /* 验证 SRAM 共享区可访问性 - 简单读写测试 */
    volatile uint32_t *test_addr = (volatile uint32_t *)SRAM_SHARED_BASE_ADDR;
    uint32_t backup = *test_addr;
    
    *test_addr = 0xDEADBEEF;
    __DMB();  /* 数据内存屏障，确保写入完成 */
    
    if (*test_addr != 0xDEADBEEF)
    {
        printf("[SR] Err: test fail\r\n");
        *test_addr = backup;  /* 恢复原值 */
        return CY_RSLT_TYPE_ERROR;
    }
    
    *test_addr = backup;  /* 恢复原值 */
    __DMB();
    
    /* 清零工厂测试结果 SRAM 区域，防止未测试时读到垃圾值 */
    factory_test_shared_result_t *ft = FACTORY_TEST_RESULT_PTR;
    memset((void *)ft, 0, sizeof(factory_test_shared_result_t));
    __DMB();
    printf("[SR] Factory test SRAM cleared\r\n");
    
    printf("[SR] Init OK\r\n");

    sram_initialized = true;
    return CY_RSLT_SUCCESS;
}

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
uint32_t sram_manager_get_base_addr(void)
{
    return SRAM_SHARED_BASE_ADDR;
}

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
uint32_t sram_manager_get_size(void)
{
    return SRAM_SHARED_SIZE;
}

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
uint8_t* sram_manager_get_history_data_addr(void)
{
    return (uint8_t*)(SRAM_SHARED_BASE_ADDR + HISTORY_DATA_SRAM_OFFSET);
}

/*******************************************************************************
 * @fn          uint8_t* sram_manager_get_auto_monitor_addr(void)
 *******************************************************************************
 * @brief       获取自动监测数据区在 SRAM 中的地址
 ******************************************************************************/
uint8_t* sram_manager_get_auto_monitor_addr(void)
{
    return (uint8_t*)(SRAM_SHARED_BASE_ADDR + SRAM_OFFSET_AUTO_MONITOR);
}

/*******************************************************************************
 * @fn          cy_rslt_t sram_manager_deinit(void)
 *******************************************************************************
 * @brief       去初始化 SRAM 存储接口
 * @details     重置 SRAM 管理器的状态，标记为未初始化
 *              当前版本未实现具体去初始化功能，仅重置内部状态
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 去初始化成功
 * @note        当前版本未实现具体去初始化功能
 * @see         sram_manager_init()
 * @since       v2.0.0
 * @author      liangxiaohu
 * @date        2026-02-20
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t sram_manager_deinit(void)
{
    if (!sram_initialized)
    {
        return CY_RSLT_SUCCESS;
    }

    printf("[SR] Deinit\r\n");

    /* 当前版本无需特殊去初始化操作 */
    sram_initialized = false;

    printf("[SR] Deinit OK\r\n");
    return CY_RSLT_SUCCESS;
}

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
bool sram_manager_is_initialized(void)
{
    return sram_initialized;
}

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
uint8_t* sram_manager_get_step_history_addr(void)
{
    return (uint8_t*)(SRAM_SHARED_BASE_ADDR + SRAM_OFFSET_STEP_HISTORY);
}
