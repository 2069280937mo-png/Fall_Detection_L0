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

#ifndef ___pah_ppg_raw_h__
#define ___pah_ppg_raw_h__


#include <stdbool.h>
#include <stdint.h>
#include <string.h>

bool  report_ppg_fifo_data(
uint32_t ppg_timestamp, 	
uint32_t time_period, 
uint32_t *ppg_data,
uint8_t *dac_data,
uint32_t ppg_size,
uint8_t ch_num,
int16_t *acc_data,
uint8_t acc_size, 
uint8_t is_touched  
);
void raw_ppg_init(void);
void raw_ppg_close(void);

#endif  // header guard

