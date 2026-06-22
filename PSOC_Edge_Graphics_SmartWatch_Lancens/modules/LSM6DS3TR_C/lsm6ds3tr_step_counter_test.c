/*******************************************************************************
 * @file        lsm6ds3tr_step_counter_test.c
 * @brief       LSM6DS3TR步数计数功能测试文件
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-01-11
 *
 * @details     该文件提供LSM6DS3TR步数计数功能的测试函数，包括配置、启用、读取和
 *              重置步数计数值。
 * @note        该测试函数验证步数计数器的基本功能。
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         修改日志
 * @verbatim
 *  日期          作者          版本      描述
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-11  liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#include "lsm6ds3tr_step_counter.h"
#include "lsm6ds3tr-c_reg.h"
#include "lsm6ds3tr_adapter.h"
#include <stdio.h>
#include "log_control.h"

/*******************************************************************************
 * @fn          int test_lsm6ds3tr_step_counter(void)
 *******************************************************************************
 * @brief       LSM6DS3TR步数计数功能测试函数
 * @details     执行步数计数器功能的综合测试:
 *              1. 使用默认参数配置步数计数器
 *              2. 启用步数计数器
 *              3. 读取初始步数
 *              4. 重置步数计数器
 *              5. 重置后读取步数
 *              6. 禁用步数计数器
 * @return      int 0 成功, 非零 错误
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int test_lsm6ds3tr_step_counter(void)
{
    int32_t ret;
    uint16_t step_count = 0;

    LOG_INFO("Testing LSM6DS3TR Step Counter Functionality...\r\n");

    // 使用默认参数配置步数计数器
    ret = lsm6ds3tr_configure_step_counter(
        0x1E,  // threshold (ths_min): 峰值检测阈值 = 30，写入 CONFIG_PEDO_THS_MIN
        0x1E,  // min_threshold: 无独立寄存器，与 threshold 同值作为辅助校验
        0x06,  // min_step (deb_step): 恢复 ST 出厂默认值 6
        0x0D   // latency (deb_time): 恢复 ST 出厂默认值 13 (1040ms)
    );

    if (ret != 0) {
        LOG_ERROR("Failed to configure step counter (error: %ld)\r\n", ret);
        return ret;
    }

    LOG_INFO("Step counter configured successfully\r\n");

    // 启用步数计数器
    ret = lsm6ds3tr_step_counter_enable();
    if (ret != 0) {
        LOG_ERROR("Failed to enable step counter (error: %ld)\r\n", ret);
        return ret;
    }

    LOG_INFO("Step counter enabled successfully\r\n");

    // 读取初始步数
    ret = lsm6ds3tr_read_step_counter(&step_count);
    if (ret != 0) {
        LOG_ERROR("Failed to read step counter (error: %ld)\r\n", ret);
        return ret;
    }

    LOG_INFO("Initial step count: %u\r\n", step_count);

    // 测试重置步数计数器
    ret = lsm6ds3tr_step_counter_reset();
    if (ret != 0) {
        LOG_ERROR("Failed to reset step counter (error: %ld)\r\n", ret);
        return ret;
    }

    LOG_INFO("Step counter reset successfully\r\n");

    // 重置后读取步数
    ret = lsm6ds3tr_read_step_counter(&step_count);
    if (ret != 0) {
        LOG_ERROR("Failed to read step counter after reset (error: %ld)\r\n", ret);
        return ret;
    }

    LOG_INFO("Step count after reset: %u\r\n", step_count);

    // 禁用步数计数器
    ret = lsm6ds3tr_step_counter_disable();
    if (ret != 0) {
        LOG_ERROR("Failed to disable step counter (error: %ld)\r\n", ret);
        return ret;
    }

    LOG_INFO("Step counter disabled successfully\r\n");

    LOG_INFO("LSM6DS3TR Step Counter Test Completed Successfully!\r\n");

    return 0;
}