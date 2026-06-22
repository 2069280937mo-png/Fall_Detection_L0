/*============================================================================
* To enable system clock
*
* 1. Open "nrf_drv_config.h"
*  // TIMER
*  #define TIMER0_ENABLED 1
*
* 2. Add header search path
*  \components\drivers_nrf\timer
*
* 3. Add bsp source files
*  \components\drivers_nrf\timer\nrf_drv_timer.c
*
============================================================================*/

#include "pxi_nrf_system_clock.h"

// bsp
#include <nrf_drv_timer.h>
#include <nrf_delay.h>


//============================================================================
// Private global variables
//============================================================================
static const nrf_drv_timer_t timer_handle = NRF_DRV_TIMER_INSTANCE(0);
static volatile uint64_t tick_count = 0;


//============================================================================
// Private functions
//============================================================================
static void timer_led_event_handler(nrf_timer_event_t event_type, void* p_context)
{
    switch(event_type)
    {
        case NRF_TIMER_EVENT_COMPARE0:
            ++tick_count;
            break;
        
        default:
            //Do nothing.
            break;
    }    
}


//============================================================================
// Public functions
//============================================================================
bool pxi_nrf_system_clock_init(void)
{
    uint32_t time_ms = 1; //Time(in miliseconds) between consecutive compare events.
    uint32_t time_ticks;
    uint32_t err_code = NRF_SUCCESS;
    
    //Configure timer_handle for generating simple light effect - leds on board will invert his state one after the other.
    err_code = nrf_drv_timer_init(&timer_handle, NULL, timer_led_event_handler);
    APP_ERROR_CHECK(err_code);
    
    time_ticks = nrf_drv_timer_ms_to_ticks(&timer_handle, time_ms);
    
    nrf_drv_timer_extended_compare(&timer_handle, NRF_TIMER_CC_CHANNEL0, time_ticks, NRF_TIMER_SHORT_COMPARE0_CLEAR_MASK, true);
    
    nrf_drv_timer_enable(&timer_handle);
    
	return true;
}

uint64_t pxi_nrf_get_tick_count(void)
{
    return tick_count;
}

void pxi_nrf_delay_ms(uint32_t ms)
{
    uint32_t start_cnt = tick_count;
	while((tick_count - start_cnt) < ms)
    {
    }
    
    //// Another implementation. 0.05% error. nrf_delay_ms(1000) but tick_count increase 950, 
	//nrf_delay_ms(ms);
}

