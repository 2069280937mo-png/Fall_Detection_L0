#pragma once


// c
#include <stdint.h>
#include <stdbool.h>


//============================================================================
//
// GPIO as Interrupt
//
// IMPORTANT: You can not use two pins on one line simultaneously:
//
// PA0 and PB0 and PC0 and so on, are connected to Line0, so you can use only one pin at one time to handle interrupt from there.
// PA0 and PA5 are connected to different lines, they can be used at the same time.
//
//============================================================================

//============================================================================
// Hardware pin location
//
// === STM32F4-discovery ===
//
//                    Left Header                                               Right Header
//  -----------------------------------------------         -----------------------------------------------
//                    5V      5V                                                3V      3V
//                    PF4     PF5                                               PF6     NC
//                    PF2     PF3                                               PF8     PF7
//                    PF0     PF1                                               PF10    PF9
//                    PC14    PC15                                              PH1     PH0
//                    PE6     PC13                                              GND     NRST
//                    PE4     PE5                                               PC1     PC0
//                    PE2     PE3                                               PC3     PC2
//                    PE0     PE1                                               PA1     PA0
//                    PB8     PB9                                               PA3     PA2
//                    BOOT0   VDD                                               PA5     PA4
//                    PB6     PB7                                               PA7     PA6
//                    PB4     PB5                                               PC5     PC4  --- OUTPUT
//                    PG15    PB3                                               PB1     PB0
//                    PG13    PG14                                              GND     PB2  --- INT, OUTPUT
//                    PG11    PG12                                              PF12    PF11
//                    PG9     PG10                                              PF14    PF13
//                    PD7     PD6                                               PG0     PF15
//                    PD5     PD4                                               PE7     PG1
//    INT, OUTPUT --- PD3     PD2                                               PE9     PE8
//                    PD1     PD0                                               PE11    PE10
//                    PC12    PC11                                              PE13    PE12
//                    PC10    PA15                                              PE15    PE14
//                    PA14    PA13                                              PB11    PB10
//                    PA12    PA11                                              PB13    PB12
//                    PA10    PA9                                               PB15    PB14
//                    PA8     PC9                                               PD9     PD8
//                    PC8     PC7                                               PD11    PD10
//                    PC6     PG8                                               PD13    PD12
//                    PC7     PG6                                               PD15    PD14
//                    PG5     PG4                                               PG3     PG2
//                    GND     GND                                               GND     GND
//
//============================================================================

//============================================================================
// Definitions
//============================================================================
typedef enum {
    
    // (Recommended for INTERRUPT)
    // PB2, support interrupt, output
    PXI_STM32F4_GPIO_PIN_PB2,
    
    // PD3, support interrupt, output
    PXI_STM32F4_GPIO_PIN_PD3,
    
    // PB2, support output only
    PXI_STM32F4_GPIO_PIN_PC4,
    
    // PB1, support interrupt only
    // Note: Cannot use? Sensor cannot pull to 3V
    PXI_STM32F4_GPIO_PIN_PA1,
    
    PXI_STM32F4_GPIO_PIN_NUM,
    
} pxi_stm32f4_gpio_pin;


typedef enum {
    PXI_STM32F4_GPIO_MODE_INTERRUPT,
    PXI_STM32F4_GPIO_MODE_OUTPUT,
} pxi_stm32f4_gpio_mode;


typedef enum {
    PXI_STM32F4_GPIO_PULL_TYPE_NO_PULL,
    PXI_STM32F4_GPIO_PULL_TYPE_PULL_DOWN,
    PXI_STM32F4_GPIO_PULL_TYPE_PULL_UP,
} pxi_stm32f4_gpio_pull_type;


typedef enum {
    PXI_STM32F4_GPIO_TRIGGER_TYPE_UNUSED,
    PXI_STM32F4_GPIO_TRIGGER_TYPE_RISING,
    PXI_STM32F4_GPIO_TRIGGER_TYPE_FALLING,
    PXI_STM32F4_GPIO_TRIGGER_TYPE_DUAL_EDGE,
} pxi_stm32f4_gpio_trigger_type;


typedef enum {
    PXI_STM32F4_GPIO_OUTPUT_PUSH_PULL,
    PXI_STM32F4_GPIO_OUTPUT_OPEN_DRAIN,
} pxi_stm32f4_gpio_output;


typedef enum {
    PXI_STM32F4_GPIO_STATUS_LOW,
    PXI_STM32F4_GPIO_STATUS_HIGH,
} pxi_stm32f4_gpio_status;


typedef void (*pxi_stm32f4_gpio_interrupt_handle)(pxi_stm32f4_gpio_pin gpio_pin, pxi_stm32f4_gpio_status gpio_status);


typedef struct {
    pxi_stm32f4_gpio_pin            pin;
    pxi_stm32f4_gpio_mode           mode;
    pxi_stm32f4_gpio_pull_type      pull_type;
    
    // Used only if mode == PXI_STM32F4_GPIO_MODE_INTERRUPT
    pxi_stm32f4_gpio_trigger_type   trigger_type;
} pxi_stm32f4_gpio_config;


//============================================================================
// Public functions
//============================================================================
bool    pxi_stm32f4_gpio_init(void);
void    pxi_stm32f4_gpio_set_interrupt_handle(pxi_stm32f4_gpio_interrupt_handle handler);
bool    pxi_stm32f4_gpio_register(const pxi_stm32f4_gpio_config *gpio_config);

bool    pxi_stm32f4_gpio_write(
    pxi_stm32f4_gpio_pin    gpio_pin,
    pxi_stm32f4_gpio_status gpio_status);

bool    pxi_stm32f4_gpio_read(
    pxi_stm32f4_gpio_pin    gpio_pin,
    pxi_stm32f4_gpio_status *gpio_status);


