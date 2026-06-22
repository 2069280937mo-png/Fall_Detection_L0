/*==============================================================================
* Edit History
* 
* This section contains comments describing changes made to the module. Notice
* that changes are listed in reverse chronological order. Please use ISO format
* for dates.
* 
* when       who       what, where, why
* ---------- ---       -----------------------------------------------------------
* 2016-04-29 bell      Initial revision.
==============================================================================*/

#ifndef __pah_spo2_alg_h__
#define __pah_spo2_alg_h__


#include <stdbool.h>
#include <stdint.h>
#include <string.h>




bool  report_fifo_data_spo2(
uint32_t ppg_timestamp,     
uint32_t time_period, 
uint32_t *ppg_data,
uint8_t *dac_data,
uint32_t ppg_size,
uint32_t ch_num,
int16_t *acc_data,
uint8_t acc_size, 
uint8_t *got_time_out, 
uint8_t is_touched ,
float hr_inupt,
uint8_t log_data_en 
);






void spo2_algorithm_calculate_run(void);
void spo2_algorithm_init(void);
void spo2_algorithm_close(void);

/*******************************************************************************
 * @fn          float spo2_algorithm_get_spo2_value(void)
 *******************************************************************************
 * @brief       获取最新的血氧值（Opt_SpO2）
 * @details     从算法中获取计算出的最佳血氧值
 * @return      float 血氧值 (0-100%)，0表示无效或未准备好
 *******************************************************************************/
float spo2_algorithm_get_spo2_value(void);

/*******************************************************************************
 * @fn          int spo2_algorithm_get_spo2_opt_flag(void)
 *******************************************************************************
 * @brief       获取最新的血氧算法品质标志（Opt_falg）
 * @details     从算法中获取计算出的最佳血氧值的品质标志
 * @return      int 品质标志 (0=未出值, 1=好信号, 3=信号弱, 4=运动干扰, 5=不出值, 6=复用前值)
 *******************************************************************************/
int spo2_algorithm_get_spo2_opt_flag(void);


#endif  // header guard

