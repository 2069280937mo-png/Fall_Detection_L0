#pragma once


// c
#include <stdint.h>
#include <stdbool.h>


//============================================================================
// Definitions
//============================================================================
typedef enum
{
    // PG13, Green LED
    PXI_STM32F4_LED_3,
    
    // PG14, Red LED
    PXI_STM32F4_LED_4,
    
} pxi_stm32f4_led;


//============================================================================
// Public functions
//============================================================================
bool    pxi_stm32f4_led_init(void);

void    pxi_stm32f4_led_on(pxi_stm32f4_led led);
void    pxi_stm32f4_led_off(pxi_stm32f4_led led);
void    pxi_stm32f4_led_toggle(pxi_stm32f4_led led);

