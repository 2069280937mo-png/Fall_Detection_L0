/*******************************************************************************
 * @file        lsm6ds3tr_step_counter_test.h
 * @brief       LSM6DS3TR步数计数功能测试头文件
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-01-11
 *
 * @details     该文件提供LSM6DS3TR步数计数功能测试的函数声明。
 * @note        该模块提供用于验证步数计数器功能的测试函数。
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         修改日志
 * @verbatim
 *  日期          作者          版本      描述
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-11  liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#ifndef LSM6DS3TR_STEP_COUNTER_TEST_H
#define LSM6DS3TR_STEP_COUNTER_TEST_H

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * @fn          int test_lsm6ds3tr_step_counter(void)
 *******************************************************************************
 * @brief       LSM6DS3TR步数计数功能测试函数
 * @details     行步数计数器功能的综合测试
 * @return      int 0 成功, 非零 错误
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int test_lsm6ds3tr_step_counter(void);

#ifdef __cplusplus
}
#endif

#endif /* LSM6DS3TR_STEP_COUNTER_TEST_H */