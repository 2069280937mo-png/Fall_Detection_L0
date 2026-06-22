#include "pxi_stm32f4_button.h"

// bsp
#include <stm32f4xx_hal.h>

// c
#include <stddef.h>


//============================================================================
// Private variables
//============================================================================
static pxi_stm32f4_button_on_click_handle   _on_click_handler = NULL;


//============================================================================
// Private functions
//============================================================================
static void config_pa0_as_exti(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    
    /* Enable the BUTTON Clock */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    
    /* Configure Button pin as input with External interrupt */
    GPIO_InitStruct.Pin     = GPIO_PIN_0;
    GPIO_InitStruct.Pull    = GPIO_NOPULL;
    GPIO_InitStruct.Mode    = GPIO_MODE_IT_RISING_FALLING; 
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    
    /* Enable and set Button EXTI Interrupt to the lowest priority */
    HAL_NVIC_SetPriority(EXTI0_IRQn, 0x0F, 0x00);
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);
}


//============================================================================
// Public functions
//============================================================================
bool pxi_stm32f4_button_init(pxi_stm32f4_button_on_click_handle handler)
{
    _on_click_handler = handler;
    
    config_pa0_as_exti();
    
    return true;
}


//============================================================================
// Private MSP functions
//============================================================================
/**
  * @brief  This function handles External line 0 interrupt request.
  * @param  None
  * @retval None
  */
void EXTI0_IRQHandler(void)
{
    GPIO_PinState               pin_state = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0);
    pxi_stm32f4_button_state    button_state = (pin_state == GPIO_PIN_SET) ? PXI_STM32F4_BUTTON_STATE_PUSH : PXI_STM32F4_BUTTON_STATE_RELEASE;
    
    if (_on_click_handler != NULL)
        _on_click_handler(PXI_NRF_BUTTON_PIN_1, button_state);
    
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_0);
}

