#include "pxi_stm32f4_led.h"

// bsp
#include <stm32f4xx_hal.h>


//============================================================================
// Macro
//============================================================================
#define ARRAY_SIZE(arr)         (sizeof(arr) / sizeof(arr[0]))


//============================================================================
// Definitions
//============================================================================
typedef struct {
    
    void            (*led_gpio_clk_enable)(void);
    
    GPIO_TypeDef    *gpio_port;
    uint16_t        gpio_pin;
    
} pxi_stm32f4_led_info;


//============================================================================
// Private variables
//============================================================================
static void led_3_gpio_clk_enable(void);
static void led_4_gpio_clk_enable(void);

static const pxi_stm32f4_led_info   LED_INFO_LIST[] = {
    {
        .led_gpio_clk_enable    = led_3_gpio_clk_enable,
        .gpio_port              = GPIOG,
        .gpio_pin               = GPIO_PIN_13,
    },
    { 
        .led_gpio_clk_enable    = led_4_gpio_clk_enable,
        .gpio_port              = GPIOG,
        .gpio_pin               = GPIO_PIN_14,
    },
};


//============================================================================
// Private functions
//============================================================================
static void led_3_gpio_clk_enable(void)
{
    __HAL_RCC_GPIOG_CLK_ENABLE();
}

static void led_4_gpio_clk_enable(void)
{
    __HAL_RCC_GPIOG_CLK_ENABLE();
}


//============================================================================
// Public functions
//============================================================================
bool pxi_stm32f4_led_init(void)
{
    int i = 0;
    
    for (i = 0; i < ARRAY_SIZE(LED_INFO_LIST); ++i)
    {
        const pxi_stm32f4_led_info  *led_info = &LED_INFO_LIST[i];
        GPIO_InitTypeDef  GPIO_InitStruct;
  
        /* Enable the GPIO_LED Clock */
        led_info->led_gpio_clk_enable();
        
        /* Configure the GPIO_LED pin */
        GPIO_InitStruct.Pin     = led_info->gpio_pin;
        GPIO_InitStruct.Mode    = GPIO_MODE_OUTPUT_PP;
        GPIO_InitStruct.Pull    = GPIO_PULLUP;
        GPIO_InitStruct.Speed   = GPIO_SPEED_FAST;
        
        HAL_GPIO_Init(led_info->gpio_port, &GPIO_InitStruct);
        HAL_GPIO_WritePin(led_info->gpio_port, led_info->gpio_pin, GPIO_PIN_RESET); 
    }
    
    return true;
}

void pxi_stm32f4_led_on(pxi_stm32f4_led led)
{
    const pxi_stm32f4_led_info  *led_info = &LED_INFO_LIST[led];
    HAL_GPIO_WritePin(led_info->gpio_port, led_info->gpio_pin, GPIO_PIN_SET);
}

void pxi_stm32f4_led_off(pxi_stm32f4_led led)
{
    const pxi_stm32f4_led_info  *led_info = &LED_INFO_LIST[led];
    HAL_GPIO_WritePin(led_info->gpio_port, led_info->gpio_pin, GPIO_PIN_RESET);
}

void pxi_stm32f4_led_toggle(pxi_stm32f4_led led)
{
    const pxi_stm32f4_led_info  *led_info = &LED_INFO_LIST[led];
    HAL_GPIO_TogglePin(led_info->gpio_port, led_info->gpio_pin);
}
