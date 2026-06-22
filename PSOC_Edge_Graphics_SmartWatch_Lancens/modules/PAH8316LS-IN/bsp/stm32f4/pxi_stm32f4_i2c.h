#pragma once


// bsp
#include <stm32f4xx_hal.h>

// c
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>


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
//       I2C1_SCL --- PB6     PB7  --- I2C1_SDA                                 PA7     PA6
//                    PB4     PB5                                               PC5     PC4
//                    PG15    PB3                                               PB1     PB0
//                    PG13    PG14                                              GND     PB2
//                    PG11    PG12                                              PF12    PF11
//                    PG9     PG10                                              PF14    PF13
//                    PD7     PD6                                               PG0     PF15
//                    PD5     PD4                                               PE7     PG1
//                    PD3     PD2                                               PE9     PE8
//                    PD1     PD0                                               PE11    PE10
//                    PC12    PC11                                              PE13    PE12
//                    PC10    PA15                                              PE15    PE14
//                    PA14    PA13                                 I2C2_SDA --- PB11    PB10 --- I2C2_SCL
//                    PA12    PA11                                              PB13    PB12
//                    PA10    PA9                                               PB15    PB14
//       I2C3_SCL --- PA8     PC9  --- I2C3_SDA                                 PD9     PD8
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
#define PXI_STM32F4_I2C_MAX_SIZE    (254)

#define PXI_STM32F4_I2C_FREQUENCY_400K  (400 * 1000)


typedef enum
{
    // SCL(PB6), SDA(PB7)
    PXI_STM32F4_I2C_INSTANCE_1,
    
    // SCL(PB10), SDA(PB11)
    PXI_STM32F4_I2C_INSTANCE_2,
    
    // (Recommended)
    // SCL(PA8), SDA(PC9)
    PXI_STM32F4_I2C_INSTANCE_3,
    
} pxi_stm32f4_i2c_instance;


typedef enum {
    
    // (Recommended)
    // Open drain allows there to be multiple masters on the same bus
    PXI_STM32F4_I2C_OUTPUT_OPEN_DRAIN,
    
    PXI_STM32F4_I2C_OUTPUT_PUSH_PULL,
    
} pxi_stm32f4_i2c_output;


typedef struct
{
    pxi_stm32f4_i2c_instance    instance;
    
    pxi_stm32f4_i2c_output      output;
    
    // Check PXI_STM32F4_I2C_FREQUENCY
    // Must be set to a value lower than 400kHz
    uint32_t                    frequency;
    
} pxi_stm32f4_i2c_setting;


typedef struct
{
    uint16_t    slave_addr;
    
} pxi_stm32f4_i2c_config;


typedef struct
{
    pxi_stm32f4_i2c_config  config;
    
} pxi_stm32f4_i2c;


//============================================================================
// Public functions
//============================================================================
void                pxi_stm32f4_i2c_default_setting(pxi_stm32f4_i2c_setting *i2c_setting);

bool                pxi_stm32f4_i2c_init(const pxi_stm32f4_i2c_setting *i2c_setting);
void                pxi_stm32f4_i2c_deinit(void);

bool                pxi_stm32f4_i2c_register(pxi_stm32f4_i2c *i2c, const pxi_stm32f4_i2c_config *i2c_config);

HAL_StatusTypeDef   pxi_stm32f4_i2c_write(pxi_stm32f4_i2c *i2c, uint8_t addr, const uint8_t *data, size_t write_size);
HAL_StatusTypeDef   pxi_stm32f4_i2c_read(pxi_stm32f4_i2c *i2c, uint8_t addr, uint8_t *data, size_t read_size);

