/*============================================================================
*
* 1. Open "sdk_config.h"
*  #ifndef SIMPLE_TIMER_ENABLED
*  #define SIMPLE_TIMER_ENABLED 1
*  #endif
*  
*  #ifndef SIMPLE_TIMER_CONFIG_FREQUENCY
*  #define SIMPLE_TIMER_CONFIG_FREQUENCY 4
*  #endif
*  
*  #ifndef SIMPLE_TIMER_CONFIG_INSTANCE
*  #define SIMPLE_TIMER_CONFIG_INSTANCE 1
*  #endif
*
* 2. Add header search path
*  \components\drivers_nrf\timer
*  \components\libraries\simple_timer
*
* 3. Add bsp source files
*  \components\drivers_nrf\timer\nrf_drv_timer.c
*  \components\libraries\simple_timer\app_simple_timer.c
*
============================================================================*/

#include "pxi_nrf_system_clock.h"
#include "nrf_delay.h"
// bsp
#include <app_simple_timer.h>
#include <app_error.h>

//============================================================================
// Private global variables
//============================================================================
static volatile uint64_t tick_count = 0;

//============================================================================
// Private functions
//============================================================================
static void timeout_handler(void *p_context);

//============================================================================
// Public functions
//============================================================================
bool pxi_nrf_system_clock_init(void)
{
    uint32_t err_code;
    
    err_code = app_simple_timer_init();
    APP_ERROR_CHECK(err_code);
    
    err_code = app_simple_timer_start(APP_SIMPLE_TIMER_MODE_REPEATED, timeout_handler, 1000, NULL);
    APP_ERROR_CHECK(err_code);
    
	return true;
}

uint64_t pxi_nrf_get_tick_count(void)
{
    return tick_count;
}

void pxi_nrf_delay_ms(uint32_t ms)
{
//    uint32_t start_cnt = tick_count;
//	while((tick_count - start_cnt) < ms)
//    {
//    }
    
    //// Another implementation. But 18% error, nrf_delay_ms(1000) and then tick_count increase 1180.
	nrf_delay_ms(ms);
}


static void timeout_handler(void *p_context)
{
    ++tick_count;
}

