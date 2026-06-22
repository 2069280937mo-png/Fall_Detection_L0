/*******************************************************************************
 * @file        include/health_data_writer_cm55.h
 * @brief       CM55 健康数据写入模块头文件
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-04-08
 *
 * @details     该模块运行在 CM55 上，负责在 hibernate/关机前将 SRAM 中的
 *              健康历史数据写入 Flash。
 *              
 *              - 原 CM33-NS 的写入功能被禁用
 *              - CM55 在关机前直接写入 Flash，避免 IPC 卡顿问题
 * 
 * @note        与 CM33-NS 的 health_data_flash_cm33ns.c 共享数据结构
 *              结构体定义在 health_data_flash_types.h 中
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/

#ifndef HEALTH_DATA_WRITER_CM55_H_
#define HEALTH_DATA_WRITER_CM55_H_

#include "cy_result.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * 配置宏
 ******************************************************************************/

/* 写入重试次数 */
#define HEALTH_DATA_WRITE_RETRY_COUNT   3

/* 启用 CM55 健康数据保存 */
#define ENABLE_HEALTH_DATA_SAVE_CM55    1

/*******************************************************************************
 * Function Prototypes
 ******************************************************************************/

/*******************************************************************************
 * @fn          cy_rslt_t health_data_save_to_flash_from_sram(void)
 *******************************************************************************
 * @brief       将 SRAM 中的健康历史数据保存到 Flash
 * @details     在 hibernate/关机前调用，直接写入 Flash：
 *              1. 从 SRAM 读取心率/血氧/计步数据
 *              2. 构造 Flash 数据结构
 *              3. 停止看门狗（CM55 直接操作寄存器）
 *              4. 擦除并写入 Flash
 *              5. 恢复看门狗（如果写入后系统不立即关机）
 * 
 *              【注意】写入后暂不校验，后续可添加验证读取
 *              TODO: [2026-04-08] 添加写入后校验功能
 * 
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : 写入成功
 *              - 其他值 : 写入失败（已重试后仍失败）
 * @note        此函数可能耗时 10-15 秒（Flash 擦除时间）
 * @warning     必须在关机前调用，确保数据持久化
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-04-08
 * @copyright   SPDX-License-Identifier: Apache-2.0
 ******************************************************************************/
cy_rslt_t health_data_save_to_flash_from_sram(void);

/*******************************************************************************
 * @fn          cy_rslt_t health_data_save_hr_to_flash(void)
 *******************************************************************************
 * @brief       仅保存心率历史数据到 Flash
 * @details     内部函数，由 health_data_save_to_flash_from_sram() 调用
 * @return      cy_rslt_t
 * @since       v1.0.0
 ******************************************************************************/
cy_rslt_t health_data_save_hr_to_flash(void);

/*******************************************************************************
 * @fn          cy_rslt_t health_data_save_spo2_to_flash(void)
 *******************************************************************************
 * @brief       仅保存血氧历史数据到 Flash
 * @details     内部函数，由 health_data_save_to_flash_from_sram() 调用
 * @return      cy_rslt_t
 * @since       v1.0.0
 ******************************************************************************/
cy_rslt_t health_data_save_spo2_to_flash(void);

/*******************************************************************************
 * @fn          cy_rslt_t health_data_save_steps_to_flash(void)
 *******************************************************************************
 * @brief       仅保存计步历史数据到 Flash
 * @details     内部函数，由 health_data_save_to_flash_from_sram() 调用
 * @return      cy_rslt_t
 * @since       v1.0.0
 ******************************************************************************/
cy_rslt_t health_data_save_steps_to_flash(void);

#ifdef __cplusplus
}
#endif

#endif /* HEALTH_DATA_WRITER_CM55_H_ */
