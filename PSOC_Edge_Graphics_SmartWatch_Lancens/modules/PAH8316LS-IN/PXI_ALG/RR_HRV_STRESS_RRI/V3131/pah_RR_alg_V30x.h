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

#ifndef __pah_rr_alg_V30X_h__
#define __pah_rr_alg_V30X_h__


#include <stdbool.h>
#include <stdint.h>
#include <string.h>
//#include "pah831x_data_types.h"

bool  report_fifo_data_rr_2(
uint32_t ppg_timestamp,     
uint32_t time_period, 
uint32_t *ppg_data,
uint8_t *dac_data,
uint8_t ppg_size,
uint8_t ch_num,
int16_t *acc_data,
uint8_t acc_size,
int  *RR_out,
float *RRI,
uint8_t is_touched  , 
uint8_t log_data_en,
uint8_t alg_work_mode
);




void rr_2_algorithm_close(void);



#endif  // header guard
