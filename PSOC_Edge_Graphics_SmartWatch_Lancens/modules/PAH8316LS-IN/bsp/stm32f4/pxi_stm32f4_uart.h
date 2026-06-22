#pragma once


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
//                    PB6     PB7                                               PA7     PA6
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
//                    PA14    PA13                                              PB11    PB10
//                    PA12    PA11                                              PB13    PB12
//       UART1_RX --- PA10    PA9  --- UART1_TX                                 PB15    PB14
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
//#define PXI_STM32F4_UART_BUADRATE_110       (110ul)     // X
//#define PXI_STM32F4_UART_BUADRATE_300       (300ul)     // X
//#define PXI_STM32F4_UART_BUADRATE_600       (600ul)     // X
//#define PXI_STM32F4_UART_BUADRATE_1200      (1200ul)    // X
#define PXI_STM32F4_UART_BUADRATE_2400      (2400ul)
#define PXI_STM32F4_UART_BUADRATE_4800      (4800ul)
#define PXI_STM32F4_UART_BUADRATE_9600      (9600ul)
#define PXI_STM32F4_UART_BUADRATE_14400     (14400ul)
#define PXI_STM32F4_UART_BUADRATE_19200     (19200ul)
#define PXI_STM32F4_UART_BUADRATE_38400     (38400ul)
#define PXI_STM32F4_UART_BUADRATE_57600     (57600ul)
#define PXI_STM32F4_UART_BUADRATE_115200    (115200ul)
#define PXI_STM32F4_UART_BUADRATE_230400    (230400ul)
#define PXI_STM32F4_UART_BUADRATE_460800    (460800ul)
#define PXI_STM32F4_UART_BUADRATE_921600    (921600ul)


typedef struct
{
    uint32_t    buadrate;
    
} pxi_stm32f4_uart_setting;


//============================================================================
// Public functions
//============================================================================
bool pxi_stm32f4_uart_init(const pxi_stm32f4_uart_setting *uart_setting);

bool pxi_stm32f4_uart_transmit(const uint8_t *data, uint16_t tx_size, uint32_t timeout_ms);
bool pxi_stm32f4_uart_receive(uint8_t *data, uint16_t rx_size, uint32_t timeout_ms);

