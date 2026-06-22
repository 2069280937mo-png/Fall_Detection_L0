#include "pxi_stm32f4_time.h"

// bsp
#include <stm32f4xx_hal.h>


//============================================================================
// Private global variables
//============================================================================



//============================================================================
// Private functions
//============================================================================
extern HAL_TickFreqTypeDef uwTickFreq;
static __IO uint64_t uwTick = 0ull;


//============================================================================
// Public functions
//============================================================================
bool pxi_stm32f4_time_init(void)
{
    uwTick = 0ull;
	return true;
}

uint64_t pxi_stm32f4_get_timestamp(void)
{
    return uwTick;
}

void pxi_stm32f4_delay_ms(uint32_t ms)
{
    uint64_t delay_duration = (uint64_t)ms;
    uint64_t start_cnt = uwTick;
	while ((uwTick - start_cnt) < delay_duration)
    {
    }
}


//============================================================================
// Private MSP functions
//============================================================================
/**
  * @brief This function is called to increment  a global variable "uwTick"
  *        used as application time base.
  * @note In the default implementation, this variable is incremented each 1ms
  *       in SysTick ISR.
 * @note This function is declared as __weak to be overwritten in case of other 
  *      implementations in user file.
  * @retval None
  */
void HAL_IncTick(void)
{
    uwTick += uwTickFreq;
}

/**
  * @brief Provides a tick value in millisecond.
  * @note This function is declared as __weak to be overwritten in case of other 
  *       implementations in user file.
  * @retval tick value
  */
uint32_t HAL_GetTick(void)
{
    return uwTick;
}



