/*******************************************************************************
 * @file        lsm6ds3tr_step_counter.h
 * @brief       LSM6DS3TR步数计数功能扩展头文件
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-01-11
 *
 * @details     该文件提供LSM6DS3TR步数计数功能扩展的函数声明，包括启用、禁用、重置
 *              和读取步数计数值。
 * @note        该模块扩展了基本LSM6DS3TR驱动程序的计步器功能。
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         修改日志
 * @verbatim
 *  日期          作者          版本      描述
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-11  liangxiaohu     1.0.0     初始创建
 * @endverbatim
 ******************************************************************************/

#ifndef LSM6DS3TR_STEP_COUNTER_H
#define LSM6DS3TR_STEP_COUNTER_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lsm6ds3tr-c_reg.h"
#include <stdint.h>

/*******************************************************************************
 * @fn          int32_t lsm6ds3tr_step_counter_enable_impl(stmdev_ctx_t *ctx)
 *******************************************************************************
 * @brief       启用步数计数功能（内部实现）
 * @details     启用LSM6DS3TR传感器中的嵌入式计步器功能
 * @param[in]   ctx     读/写函数指针
 * @return      int32_t 接口状态 (0: 无错误, 否则: 错误)
 * @note        必须在正确配置步数参数后调用
 * @see         lsm6ds3tr_configure_step_counter()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int32_t lsm6ds3tr_step_counter_enable_impl(stmdev_ctx_t *ctx);

/*******************************************************************************
 * @fn          int32_t lsm6ds3tr_step_counter_disable_impl(stmdev_ctx_t *ctx)
 *******************************************************************************
 * @brief       禁用步数计数功能（内部实现）
 * @details     禁用LSM6DS3TR传感器中的嵌入式计步器功能
 * @param[in]   ctx     读/写函数指针
 * @return      int32_t 接口状态 (0: 无错误, 否则: 错误)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int32_t lsm6ds3tr_step_counter_disable_impl(stmdev_ctx_t *ctx);

/*******************************************************************************
 * @fn          int32_t lsm6ds3tr_step_counter_reset_impl(stmdev_ctx_t *ctx)
 *******************************************************************************
 * @brief       将步数计数器重置为零（内部实现）
 * @details     将累计的步数计数重置为零
 * @param[in]   ctx     读/写函数指针
 * @return      int32_t 接口状态 (0: 无错误, 否则: 错误)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int32_t lsm6ds3tr_step_counter_reset_impl(stmdev_ctx_t *ctx);

/*******************************************************************************
 * @fn          int32_t lsm6ds3tr_read_step_counter_impl(stmdev_ctx_t *ctx, uint16_t *steps)
 *******************************************************************************
 * @brief       读取步数计数值（内部实现）
 * @details     从传感器读取当前累计的步数计数
 * @param[in]   ctx     读/写函数指针
 * @param[out]  steps   存储步数计数的指针 (16位值)
 * @return      int32_t 接口状态 (0: 无错误, 否则: 错误)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int32_t lsm6ds3tr_read_step_counter_impl(stmdev_ctx_t *ctx, uint16_t *steps);

/*******************************************************************************
 * @fn          int32_t lsm6ds3tr_configure_step_counter_impl(stmdev_ctx_t *ctx,
 *                                                           uint8_t threshold,
 *                                                           uint8_t min_threshold,
 *                                                           uint8_t min_step,
 *                                                           uint8_t latency)
 *******************************************************************************
 * @brief       配置步数计数器参数（内部实现）
 * @details     设置步数检测算法的参数
 * @param[in]   ctx             读/写函数指针
 * @param[in]   threshold       步数检测阈值 (0-31, 典型值0x17对应156mg)
 * @param[in]   min_threshold   步数识别的最小阈值 (0-31)
 * @param[in]   min_step        最小步数持续时间 (ODR计数, 0-7)
 * @param[in]   latency         步数识别延迟 (ODR计数, 0-31)
 * @return      int32_t 接口状态 (0: 无错误, 否则: 错误)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int32_t lsm6ds3tr_configure_step_counter_impl(stmdev_ctx_t *ctx,
                                             uint8_t threshold,
                                             uint8_t min_threshold,
                                             uint8_t min_step,
                                             uint8_t latency);

/*******************************************************************************
 * @fn          int32_t lsm6ds3tr_get_step_status(stmdev_ctx_t *ctx,
 *                                               lsm6ds3tr_c_func_src1_t *step_status)
 *******************************************************************************
 * @brief       获取步数计数器状态
 * @details     获取步数计数器功能的当前状态
 * @param[in]   ctx           读/写函数指针
 * @param[out]  step_status   指向lsm6ds3tr_c_func_src1_t结构的指针
 * @return      int32_t 接口状态 (0: 无错误, 否则: 错误)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int32_t lsm6ds3tr_get_step_status(stmdev_ctx_t *ctx,
                                 lsm6ds3tr_c_func_src1_t *step_status);

#ifdef __cplusplus
}
#endif

#endif /* LSM6DS3TR_STEP_COUNTER_H */