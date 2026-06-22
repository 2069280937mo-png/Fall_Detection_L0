/*******************************************************************************
 * @file        lsm6ds3tr_step_counter.c
 * @brief       LSM6DS3TR步数计数功能扩展源文件
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-01-11
 *
 * @details     该文件提供LSM6DS3TR步数计数功能扩展的函数实现，包括启用、禁用、重置
 *              和读取步数计数值。
 * @note        该模块扩展了基本LSM6DS3TR驱动程序的计步器功能。
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         修改日志
 * @verbatim
 *  日期          作者          版本      描述
 * ------------- --------------- --------- -------------------------------------
 *  2026-01-11  liangxiaohu     1.0.0     初始创建
 *  2026-04-02  liangxiaohu     1.1.0     修复函数命名，添加 _impl 后缀
 * @endverbatim
 ******************************************************************************/

#include "lsm6ds3tr_step_counter.h"
#include "lsm6ds3tr-c_reg.h"
#include <stdint.h>

/*******************************************************************************
 * @fn          int32_t lsm6ds3tr_step_counter_enable_impl(stmdev_ctx_t *ctx)
 *******************************************************************************
 * @brief       启用步数计数功能
 * @details     启用LSM6DS3TR传感器中的嵌入式计步器功能
 * @param[in]   ctx     读/写函数指针
 * @return      int32_t 接口状态 (0: 无错误, 否则: 错误)
 * @note        必须在正确配置步数参数后调用
 * @see         lsm6ds3tr_configure_step_counter_impl()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int32_t lsm6ds3tr_step_counter_enable_impl(stmdev_ctx_t *ctx)
{
    lsm6ds3tr_c_ctrl10_c_t ctrl10_c;
    lsm6ds3tr_c_func_cfg_access_t func_cfg_access;
    int32_t ret;

    // 解锁嵌入式功能寄存器访问
    ret = lsm6ds3tr_c_read_reg(ctx, LSM6DS3TR_C_FUNC_CFG_ACCESS,
                               (uint8_t *)&func_cfg_access, 1);
    if (ret != 0) return ret;

    func_cfg_access.func_cfg_en = PROPERTY_ENABLE;
    ret = lsm6ds3tr_c_write_reg(ctx, LSM6DS3TR_C_FUNC_CFG_ACCESS,
                                (uint8_t *)&func_cfg_access, 1);
    if (ret != 0) return ret;

    // 启用计步器
    ret = lsm6ds3tr_c_read_reg(ctx, LSM6DS3TR_C_CTRL10_C,
                               (uint8_t *)&ctrl10_c, 1);
    if (ret != 0) return ret;

    ctrl10_c.pedo_en = PROPERTY_ENABLE;
    ctrl10_c.func_en = PROPERTY_ENABLE;  // 启用嵌入式功能

    ret = lsm6ds3tr_c_write_reg(ctx, LSM6DS3TR_C_CTRL10_C,
                                (uint8_t *)&ctrl10_c, 1);
    if (ret != 0) return ret;

    // 返回用户银行
    lsm6ds3tr_c_mem_bank_set(ctx, LSM6DS3TR_C_USER_BANK);

    return ret;
}

/*******************************************************************************
 * @fn          int32_t lsm6ds3tr_step_counter_disable_impl(stmdev_ctx_t *ctx)
 *******************************************************************************
 * @brief       禁用步数计数功能
 * @details     禁用LSM6DS3TR传感器中的嵌入式计步器功能
 * @param[in]   ctx     读/写函数指针
 * @return      int32_t 接口状态 (0: 无错误, 否则: 错误)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int32_t lsm6ds3tr_step_counter_disable_impl(stmdev_ctx_t *ctx)
{
    lsm6ds3tr_c_ctrl10_c_t ctrl10_c;
    int32_t ret;

    ret = lsm6ds3tr_c_read_reg(ctx, LSM6DS3TR_C_CTRL10_C,
                               (uint8_t *)&ctrl10_c, 1);
    if (ret != 0) return ret;

    ctrl10_c.pedo_en = PROPERTY_DISABLE;

    ret = lsm6ds3tr_c_write_reg(ctx, LSM6DS3TR_C_CTRL10_C,
                                (uint8_t *)&ctrl10_c, 1);

    return ret;
}

/*******************************************************************************
 * @fn          int32_t lsm6ds3tr_step_counter_reset_impl(stmdev_ctx_t *ctx)
 *******************************************************************************
 * @brief       将步数计数器重置为零
 * @details     将累计的步数计数重置为零
 * @param[in]   ctx     读/写函数指针
 * @return      int32_t 接口状态 (0: 无错误, 否则: 错误)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int32_t lsm6ds3tr_step_counter_reset_impl(stmdev_ctx_t *ctx)
{
    lsm6ds3tr_c_ctrl10_c_t ctrl10_c;
    int32_t ret;

    // 读取当前寄存器值
    ret = lsm6ds3tr_c_read_reg(ctx, LSM6DS3TR_C_CTRL10_C,
                               (uint8_t *)&ctrl10_c, 1);
    if (ret != 0) return ret;

    // 设置重置位
    ctrl10_c.pedo_rst_step = PROPERTY_ENABLE;

    ret = lsm6ds3tr_c_write_reg(ctx, LSM6DS3TR_C_CTRL10_C,
                                (uint8_t *)&ctrl10_c, 1);
    if (ret != 0) return ret;

    // 清除重置位
    ctrl10_c.pedo_rst_step = PROPERTY_DISABLE;

    ret = lsm6ds3tr_c_write_reg(ctx, LSM6DS3TR_C_CTRL10_C,
                                (uint8_t *)&ctrl10_c, 1);

    return ret;
}

/*******************************************************************************
 * @fn          int32_t lsm6ds3tr_read_step_counter_impl(stmdev_ctx_t *ctx, uint16_t *steps)
 *******************************************************************************
 * @brief       读取步数计数值
 * @details     从传感器读取当前累计的步数计数
 * @param[in]   ctx     读/写函数指针
 * @param[out]  steps   存储步数计数的指针 (16位值)
 * @return      int32_t 接口状态 (0: 无错误, 否则: 错误)
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-01-11
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
int32_t lsm6ds3tr_read_step_counter_impl(stmdev_ctx_t *ctx, uint16_t *steps)
{
    uint8_t buffer[2];
    int32_t ret;

    ret = lsm6ds3tr_c_read_reg(ctx, LSM6DS3TR_C_STEP_COUNTER_L, buffer, 2);
    if (ret != 0) return ret;

    *steps = (uint16_t)(buffer[1] << 8) | buffer[0];

    return 0;
}

/*******************************************************************************
 * @fn          int32_t lsm6ds3tr_configure_step_counter_impl(stmdev_ctx_t *ctx,
 *                                                      uint8_t threshold,
 *                                                      uint8_t min_threshold,
 *                                                      uint8_t min_step,
 *                                                      uint8_t latency)
 *******************************************************************************
 * @brief       配置步数计数器参数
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
                                        uint8_t latency)
{
    lsm6ds3tr_c_func_cfg_access_t func_cfg_access;
    lsm6ds3tr_c_config_pedo_ths_min_t config_pedo_ths_min;
    lsm6ds3tr_c_pedo_deb_reg_t pedo_deb_reg;
    int32_t ret;

    // 解锁嵌入式功能寄存器访问
    ret = lsm6ds3tr_c_read_reg(ctx, LSM6DS3TR_C_FUNC_CFG_ACCESS,
                               (uint8_t *)&func_cfg_access, 1);
    if (ret != 0) return ret;

    func_cfg_access.func_cfg_en = PROPERTY_ENABLE;
    ret = lsm6ds3tr_c_write_reg(ctx, LSM6DS3TR_C_FUNC_CFG_ACCESS,
                                (uint8_t *)&func_cfg_access, 1);
    if (ret != 0) return ret;

    // 配置步数阈值和最小阈值
    ret = lsm6ds3tr_c_mem_bank_set(ctx, LSM6DS3TR_C_BANK_A);
    if (ret != 0) return ret;

    // 读取当前配置
    ret = lsm6ds3tr_c_read_reg(ctx, LSM6DS3TR_C_CONFIG_PEDO_THS_MIN,
                               (uint8_t *)&config_pedo_ths_min, 1);
    if (ret != 0) {
        lsm6ds3tr_c_mem_bank_set(ctx, LSM6DS3TR_C_USER_BANK);
        return ret;
    }

    // 设置新值：用 threshold 配置 ths_min（真正的计步阈值）
    // LSM6DS3TR-C 硬件只有一个 ths_min 阈值，无独立 min_threshold 寄存器
    config_pedo_ths_min.ths_min = threshold & 0x1F;  // 5位
    // 注意: 保持pedo_fs不变，假设我们希望保持当前的满量程

    ret = lsm6ds3tr_c_write_reg(ctx, LSM6DS3TR_C_CONFIG_PEDO_THS_MIN,
                                (uint8_t *)&config_pedo_ths_min, 1);
    if (ret != 0) {
        lsm6ds3tr_c_mem_bank_set(ctx, LSM6DS3TR_C_USER_BANK);
        return ret;
    }

    // 配置去抖参数
    ret = lsm6ds3tr_c_read_reg(ctx, LSM6DS3TR_C_PEDO_DEB_REG,
                               (uint8_t *)&pedo_deb_reg, 1);
    if (ret != 0) {
        lsm6ds3tr_c_mem_bank_set(ctx, LSM6DS3TR_C_USER_BANK);
        return ret;
    }

    pedo_deb_reg.deb_step = min_step & 0x07;      // 3位
    pedo_deb_reg.deb_time = latency & 0x1F;       // 5位

    ret = lsm6ds3tr_c_write_reg(ctx, LSM6DS3TR_C_PEDO_DEB_REG,
                                (uint8_t *)&pedo_deb_reg, 1);
    if (ret != 0) {
        lsm6ds3tr_c_mem_bank_set(ctx, LSM6DS3TR_C_USER_BANK);
        return ret;
    }

    // 返回用户银行
    lsm6ds3tr_c_mem_bank_set(ctx, LSM6DS3TR_C_USER_BANK);

    return ret;
}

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
                                 lsm6ds3tr_c_func_src1_t *step_status)
{
    int32_t ret;

    ret = lsm6ds3tr_c_read_reg(ctx, LSM6DS3TR_C_FUNC_SRC1,
                               (uint8_t *)step_status, 1);

    return ret;
}