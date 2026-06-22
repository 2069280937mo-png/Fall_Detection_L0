/*******************************************************************************
 * @file        i2c_finder_app.c
 * @brief       I2C Finder应用层实现
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-02-15
 *
 * @details     该文件实现I2C Finder应用层功能，包括任务创建等。
 *              从 main.c 分离出来以保持主文件简洁。
 * @note        依赖i2c_finder.h提供的底层接口
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         修改日志
 * @verbatim
 *  日期          作者          版本      描述
 * ------------- --------------- --------- -------------------------------------
 *  2026-02-15  liangxiaohu     1.0.0     初始创建，从 main.c 分离
 * @endverbatim
 ******************************************************************************/

/*******************************************************************************
 * Header Files
 ******************************************************************************/
#include <stdio.h>
#include <FreeRTOS.h>
#include <task.h>
#include "i2c_finder_app_cm33ns.h"
#include "i2c_finder_cm33ns.h"
#include "main.h"
#include "log_control_cm33ns.h"

#if ENABLE_I2C_FINDER_TASK_cm33ns

/*******************************************************************************
 * Function Definitions
 ******************************************************************************/

/**
 * @fn          void Create_I2C_Finder_Task(void)
 *******************************************************************************
 * @brief       创建I2C Finder任务
 * @details     创建I2C设备查找任务，用于扫描I2C总线上的设备地址
 * @return      无返回值
 * @note        仅在 ENABLE_I2C_FINDER_TASK_cm33ns=1 时创建任务
 * @see         I2C_Finder_Task_cm33ns()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-02-15
 *******************************************************************************/
void Create_I2C_Finder_Task(void)
{
    BaseType_t task_result;

    LOG_INFO_CM33NS("Creating I2C Finder task...\r\n");

    /* 创建I2C Finder任务 */
    task_result = xTaskCreate(
        I2C_Finder_Task_cm33ns,
        "I2CFinder",
        1024,  // 使用与CM55相同的堆栈大小
        NULL,
        tskIDLE_PRIORITY + 1,  // 使用与CM55相同的优先级
        NULL
    );

    if (pdPASS != task_result)
    {
        LOG_ERROR_CM33NS("Failed to create I2C Finder task\r\n");
    }
    else
    {
        LOG_INFO_CM33NS("I2C Finder task created successfully\r\n");
    }
}

#endif /* ENABLE_I2C_FINDER_TASK_cm33ns */

/* [] END OF FILE */