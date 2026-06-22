#include "pxi_stm32f4_gpio.h"

// bsp
#include <stm32f4xx_hal.h>

// c
#include <stddef.h>
#include <string.h>


//============================================================================
// Definitions
//============================================================================
typedef enum {
    STM32F4_GPIO_PORT_A,
    STM32F4_GPIO_PORT_B,
    STM32F4_GPIO_PORT_C,
    STM32F4_GPIO_PORT_D,
    STM32F4_GPIO_PORT_E,
} stm32f4_gpio_port;


typedef enum {
    STM32F4_GPIO_PIN_0,
    STM32F4_GPIO_PIN_1,
    STM32F4_GPIO_PIN_2,
    STM32F4_GPIO_PIN_3,
    STM32F4_GPIO_PIN_4,
} stm32f4_gpio_pin;


typedef struct {
    
    bool                has_registered;
    
    stm32f4_gpio_port   port;
    stm32f4_gpio_pin    pin;
    
    uint32_t            mode;
    uint32_t            pull;
    
} gpio_state;


//============================================================================
// Private variables
//============================================================================
static GPIO_TypeDef* GPIO_PORT_LIST[] = {
    GPIOA,
    GPIOB,
    GPIOC,
    GPIOD,
    GPIOE,
};

static const uint16_t GPIO_PIN_LIST[] = {
    GPIO_PIN_0,
    GPIO_PIN_1,
    GPIO_PIN_2,
    GPIO_PIN_3,
    GPIO_PIN_4,
};

static const IRQn_Type IRQn_LIST[] = {
    EXTI0_IRQn,
    EXTI1_IRQn,
    EXTI2_IRQn,
    EXTI3_IRQn,
    EXTI4_IRQn,
};

static gpio_state   _gpio_state_list[PXI_STM32F4_GPIO_PIN_NUM];
static pxi_stm32f4_gpio_interrupt_handle    _interrupt_handler = NULL;


//============================================================================
// Private functions
//============================================================================
static void gpio_port_clk_enable(stm32f4_gpio_port gpio_port)
{
    switch (gpio_port)
    {
        case STM32F4_GPIO_PORT_A:
            __HAL_RCC_GPIOA_CLK_ENABLE();
            break;
        
        case STM32F4_GPIO_PORT_B:
            __HAL_RCC_GPIOB_CLK_ENABLE();
            break;
        
        case STM32F4_GPIO_PORT_C:
            __HAL_RCC_GPIOC_CLK_ENABLE();
            break;
        
        case STM32F4_GPIO_PORT_D:
            __HAL_RCC_GPIOD_CLK_ENABLE();
            break;
        
        case STM32F4_GPIO_PORT_E:
            __HAL_RCC_GPIOE_CLK_ENABLE();
            break;
        
        default:
            break;
    }
}

static void hal_gpio_init(const gpio_state *gpio_state)
{
    GPIO_InitTypeDef   GPIO_InitStructure;
    
    memset(&GPIO_InitStructure, 0, sizeof(GPIO_InitStructure));
    
    /* Enable clock */
    gpio_port_clk_enable(gpio_state->port);
    
	GPIO_InitStructure.Mode     = gpio_state->mode;
    GPIO_InitStructure.Pull     = gpio_state->pull;
	GPIO_InitStructure.Pin      = GPIO_PIN_LIST[gpio_state->pin];
	HAL_GPIO_Init(GPIO_PORT_LIST[gpio_state->port], &GPIO_InitStructure);
}


//============================================================================
// Public functions
//============================================================================
bool pxi_stm32f4_gpio_init(void)
{
    memset(&_gpio_state_list, 0, sizeof(_gpio_state_list));
    _interrupt_handler = 0;
    
    return true;
}

void pxi_stm32f4_gpio_set_interrupt_handle(pxi_stm32f4_gpio_interrupt_handle handler)
{
    _interrupt_handler = handler;
}

bool pxi_stm32f4_gpio_register(const pxi_stm32f4_gpio_config *gpio_config)
{
    gpio_state *gpio_state = &_gpio_state_list[gpio_config->pin];
    
    if (gpio_state->has_registered)
        return false;
    
    switch (gpio_config->pin)
    {
        case PXI_STM32F4_GPIO_PIN_PA1:
            gpio_state->port    = STM32F4_GPIO_PORT_A;
            gpio_state->pin     = STM32F4_GPIO_PIN_1;
            break;
        
        case PXI_STM32F4_GPIO_PIN_PB2:
            gpio_state->port    = STM32F4_GPIO_PORT_B;
            gpio_state->pin     = STM32F4_GPIO_PIN_2;
            break;
        
        case PXI_STM32F4_GPIO_PIN_PC4:
            gpio_state->port    = STM32F4_GPIO_PORT_C;
            gpio_state->pin     = STM32F4_GPIO_PIN_4;
            break;
        
        case PXI_STM32F4_GPIO_PIN_PD3:
            gpio_state->port    = STM32F4_GPIO_PORT_D;
            gpio_state->pin     = STM32F4_GPIO_PIN_3;
            break;
        
        default:
            return false;
    }
    
    switch (gpio_config->pull_type)
    {
        case PXI_STM32F4_GPIO_PULL_TYPE_NO_PULL:
            gpio_state->pull    = GPIO_NOPULL;
            break;
        
        case PXI_STM32F4_GPIO_PULL_TYPE_PULL_DOWN:
            gpio_state->pull    = GPIO_PULLDOWN;
            break;
        
        case PXI_STM32F4_GPIO_PULL_TYPE_PULL_UP:
            gpio_state->pull    = GPIO_PULLUP;
            break;
        
        default:
            return false;
    }
    
    if (gpio_config->mode == PXI_STM32F4_GPIO_MODE_INTERRUPT)
    {
        switch (gpio_config->trigger_type)
        {
            case PXI_STM32F4_GPIO_TRIGGER_TYPE_RISING:
                gpio_state->mode = GPIO_MODE_IT_RISING;
                break;
            
            case PXI_STM32F4_GPIO_TRIGGER_TYPE_FALLING:
                gpio_state->mode = GPIO_MODE_IT_FALLING;
                break;
            
            case PXI_STM32F4_GPIO_TRIGGER_TYPE_DUAL_EDGE:
                gpio_state->mode = GPIO_MODE_IT_RISING_FALLING;
                break;
            
            default:
                return false;
        }
    }
    else
    {
        gpio_state->mode = GPIO_MODE_OUTPUT_PP;
    }
    
    hal_gpio_init(gpio_state);
    
    if (gpio_config->mode == PXI_STM32F4_GPIO_MODE_INTERRUPT)
    {
        /* Enable and set EXTI Interrupt to the lowest priority */
        HAL_NVIC_SetPriority(IRQn_LIST[gpio_state->pin], 2, 0);
        HAL_NVIC_EnableIRQ(IRQn_LIST[gpio_state->pin]);
    }
    
    gpio_state->has_registered = true;
    
    return true;
}

bool pxi_stm32f4_gpio_write(
    pxi_stm32f4_gpio_pin    gpio_pin,
    pxi_stm32f4_gpio_status gpio_status)
{
    gpio_state  *gpio_state = &_gpio_state_list[gpio_pin];
    
    if (!gpio_state->has_registered)
        return false;
    if (gpio_state->mode != GPIO_MODE_OUTPUT_PP)
        return false;
    
    GPIO_PinState pin_state = (gpio_status == PXI_STM32F4_GPIO_STATUS_HIGH) ? GPIO_PIN_SET : GPIO_PIN_RESET;
    HAL_GPIO_WritePin(GPIO_PORT_LIST[gpio_state->port], GPIO_PIN_LIST[gpio_state->pin], pin_state);
    
    return true;
}

bool pxi_stm32f4_gpio_read(
    pxi_stm32f4_gpio_pin    gpio_pin,
    pxi_stm32f4_gpio_status *gpio_status)
{
    gpio_state  *gpio_state = &_gpio_state_list[gpio_pin];
    
    if (!gpio_state->has_registered)
        return false;
    
    GPIO_PinState pin_state = HAL_GPIO_ReadPin(GPIO_PORT_LIST[gpio_state->port], GPIO_PIN_LIST[gpio_state->pin]);
    *gpio_status = (pin_state == GPIO_PIN_SET) ? PXI_STM32F4_GPIO_STATUS_HIGH : PXI_STM32F4_GPIO_STATUS_LOW;
    
    return true;
}


//============================================================================
// Private MSP functions
//============================================================================
static void irq_handler(pxi_stm32f4_gpio_pin gpio_pin)
{
    gpio_state      *gpio_state = &_gpio_state_list[gpio_pin];
    GPIO_PinState   pin_state   = HAL_GPIO_ReadPin(GPIO_PORT_LIST[gpio_state->port], GPIO_PIN_LIST[gpio_state->pin]);
    
    if (_interrupt_handler != NULL)
    {
        if (pin_state == GPIO_PIN_SET)
        {
            if (gpio_state->mode == GPIO_MODE_IT_RISING
             || gpio_state->mode == GPIO_MODE_IT_RISING_FALLING)
            {
                _interrupt_handler(gpio_pin, PXI_STM32F4_GPIO_STATUS_HIGH);
            }
        }
        else
        {
            if (gpio_state->mode == GPIO_MODE_IT_FALLING
             || gpio_state->mode == GPIO_MODE_IT_RISING_FALLING)
            {
                _interrupt_handler(gpio_pin, PXI_STM32F4_GPIO_STATUS_LOW);
            }
        }
        
    }
}


/**
  * @brief  This function handles External line 1 interrupt request.
  * @param  None
  * @retval None
  */
void EXTI1_IRQHandler(void)
{
    static const pxi_stm32f4_gpio_pin   gpio_pin    = PXI_STM32F4_GPIO_PIN_PA1;
    
    irq_handler(gpio_pin);
    
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_1);
}

/**
  * @brief  This function handles External line 2 interrupt request.
  * @param  None
  * @retval None
  */
void EXTI2_IRQHandler(void)
{
    static const pxi_stm32f4_gpio_pin   gpio_pin    = PXI_STM32F4_GPIO_PIN_PB2;
    
    irq_handler(gpio_pin);
    
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_2);
}

/**
  * @brief  This function handles External line 3 interrupt request.
  * @param  None
  * @retval None
  */
void EXTI3_IRQHandler(void)
{
    static const pxi_stm32f4_gpio_pin   gpio_pin    = PXI_STM32F4_GPIO_PIN_PD3;
    
    irq_handler(gpio_pin);
    
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_3);
}

/**
  * @brief  This function handles External line 4 interrupt request.
  * @param  None
  * @retval None
  */
void EXTI4_IRQHandler(void)
{
    static const pxi_stm32f4_gpio_pin   gpio_pin    = PXI_STM32F4_GPIO_PIN_PC4;
    
    irq_handler(gpio_pin);
    
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_4);
}

