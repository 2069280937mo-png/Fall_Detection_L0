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
//       CSN_PC14 --- PC14    PC15 --- CSN_PC15                                 PH1     PH0
//      SPI4_MOSI --- PE6     PC13 --- CSN_PC13                                 GND     NRST
//                    PE4     PE5  --- SPI4_MISO                                PC1     PC0
//       SPI4_SCK --- PE2     PE3                                 SPI2_MOSI --- PC3     PC2  --- SPI2_MISO
//                    PE0     PE1                                               PA1     PA0
//                    PB8     PB9                                               PA3     PA2
//                    BOOT0   VDD                                  SPI1_SCK --- PA5     PA4
//                    PB6     PB7                                 SPI1_MOSI --- PA7     PA6  --- SPI1_MISO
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
//                    PA14    PA13                                              PB11    PB10 --- SPI2_SCK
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
#define PXI_STM32F4_SPI_MAX_SIZE    UINT16_MAX


typedef enum
{
    // MOSI(PA7), MISO(PA6), SCK(PA5)
    // 90 MHz
    PXI_STM32F4_SPI_INSTANCE_1,
    
    // MOSI(PC3), MISO(PC2), SCK(PB10)
    // 45 MHz
    PXI_STM32F4_SPI_INSTANCE_2,
    
    // MOSI(PB5), MISO(PB4), SCK(PB3)
    // 45 MHz
    //PXI_STM32F4_SPI_INSTANCE_3,
    
    // (Recommended)
    // MOSI(PE6), MISO(PE5), SCK(PE2)
    // 90 MHz
    PXI_STM32F4_SPI_INSTANCE_4,

} pxi_stm32f4_spi_instance;


typedef enum
{
    // PC13
    PXI_STM32F4_SPI_CSN_PC13,
    
    // (Recommended)
    // PC14
    PXI_STM32F4_SPI_CSN_PC14,
    
    // PC15
    PXI_STM32F4_SPI_CSN_PC15,

} pxi_stm32f4_spi_csn;


typedef struct
{
    pxi_stm32f4_spi_instance    instance;
    
} pxi_stm32f4_spi_setting;


typedef struct
{
    pxi_stm32f4_spi_csn     csn;
    
    // true: Read/Write operations Set/Clear addr bit7
    bool                    addr_contains_rw_bit7;
    
} pxi_stm32f4_spi_config;


typedef struct
{
    pxi_stm32f4_spi_config  config;
    
} pxi_stm32f4_spi;


//============================================================================
// Public functions
//============================================================================
bool                pxi_stm32f4_spi_init(const pxi_stm32f4_spi_setting *spi_setting);
void                pxi_stm32f4_spi_deinit(void);

void                pxi_stm32f4_spi_default_config(pxi_stm32f4_spi_config *spi_config);
bool                pxi_stm32f4_spi_register(pxi_stm32f4_spi *spi, const pxi_stm32f4_spi_config *spi_config);

HAL_StatusTypeDef   pxi_stm32f4_spi_write(pxi_stm32f4_spi *spi, uint8_t addr, const uint8_t *data, size_t write_size);
HAL_StatusTypeDef   pxi_stm32f4_spi_read(pxi_stm32f4_spi *spi, uint8_t addr, uint8_t *data, size_t read_size);

