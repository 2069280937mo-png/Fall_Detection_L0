#pragma once


// c
#include <stdbool.h>
#include <stdint.h>


//============================================================================
// Public functions
//============================================================================
bool        pxi_stm32f4_time_init(void);
uint64_t    pxi_stm32f4_get_timestamp(void);
void        pxi_stm32f4_delay_ms(uint32_t ms);

