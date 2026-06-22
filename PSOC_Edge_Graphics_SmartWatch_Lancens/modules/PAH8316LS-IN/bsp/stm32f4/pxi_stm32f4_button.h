#pragma once


// c
#include <stdint.h>
#include <stdbool.h>


//============================================================================
// Definitions
//============================================================================
typedef enum
{
    // B1(PA0), blue button
    PXI_NRF_BUTTON_PIN_1,
    
} pxi_stm32f4_button_pin;

typedef enum
{
    PXI_STM32F4_BUTTON_STATE_PUSH,
    PXI_STM32F4_BUTTON_STATE_RELEASE,
} pxi_stm32f4_button_state;


typedef void (*pxi_stm32f4_button_on_click_handle)(pxi_stm32f4_button_pin button_pin, pxi_stm32f4_button_state button_state);


//============================================================================
// Public functions
//============================================================================
bool    pxi_stm32f4_button_init(pxi_stm32f4_button_on_click_handle handler);

