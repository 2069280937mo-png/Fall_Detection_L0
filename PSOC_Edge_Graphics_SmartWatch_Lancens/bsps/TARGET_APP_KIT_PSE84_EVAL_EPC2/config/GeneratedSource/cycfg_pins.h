/*******************************************************************************
 * File Name: cycfg_pins.h
 *
 * Description:
 * Pin configuration
 * This file was automatically generated and should not be modified.
 * Configurator Backend 3.70.0
 * device-db 4.37.0.10260
 * ifx-mcuboot-pse84 1.1.0.349
 * mtb-dsl-pse8xxgp 1.5.0.1072
 *
 *******************************************************************************
 * Copyright 2026 Cypress Semiconductor Corporation (an Infineon company) or
 * an affiliate of Cypress Semiconductor Corporation.
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 ******************************************************************************/

#if !defined(CYCFG_PINS_H)
#define CYCFG_PINS_H

#include "cycfg_notices.h"
#include "cy_gpio.h"
#include "cycfg_routing.h"

#if defined(__cplusplus)
extern "C" {
#endif /* defined(__cplusplus) */

#define CYBSP_OSPI_D0_ENABLED 1U
#define CYBSP_QSPI_D0_ENABLED CYBSP_OSPI_D0_ENABLED
#define CYBSP_OSPI_D0_PORT (GPIO_PRT_Type*)SMIF0_CORE_SMIF_GPIO_SMIF_PRT0
#define CYBSP_QSPI_D0_PORT CYBSP_OSPI_D0_PORT
#define CYBSP_OSPI_D0_SMIF_PORT (GPIO_PRT_Type*)SMIF0_CORE_SMIF_GPIO_SMIF_PRT0
#define CYBSP_QSPI_D0_SMIF_PORT CYBSP_OSPI_D0_SMIF_PORT
#define CYBSP_OSPI_D0_IOSS_PORT GPIO_PRT1
#define CYBSP_QSPI_D0_IOSS_PORT CYBSP_OSPI_D0_IOSS_PORT
#define CYBSP_OSPI_D0_PORT_NUM 1U
#define CYBSP_QSPI_D0_PORT_NUM CYBSP_OSPI_D0_PORT_NUM
#define CYBSP_OSPI_D0_PIN 0U
#define CYBSP_QSPI_D0_PIN CYBSP_OSPI_D0_PIN
#define CYBSP_OSPI_D0_NUM 0U
#define CYBSP_QSPI_D0_NUM CYBSP_OSPI_D0_NUM
#define CYBSP_OSPI_D0_DRIVEMODE CY_GPIO_DM_STRONG
#define CYBSP_QSPI_D0_DRIVEMODE CYBSP_OSPI_D0_DRIVEMODE
#define CYBSP_OSPI_D0_INIT_DRIVESTATE 1
#define CYBSP_QSPI_D0_INIT_DRIVESTATE CYBSP_OSPI_D0_INIT_DRIVESTATE
#ifndef ioss_0_port_1_pin_0_HSIOM
    #define ioss_0_port_1_pin_0_HSIOM HSIOM_SEL_ACT_15
#endif
#define CYBSP_OSPI_D0_HSIOM ioss_0_port_1_pin_0_HSIOM
#define CYBSP_QSPI_D0_HSIOM CYBSP_OSPI_D0_HSIOM
#define CYBSP_OSPI_D0_IRQ ioss_interrupts_gpio_1_IRQn
#define CYBSP_QSPI_D0_IRQ CYBSP_OSPI_D0_IRQ
#define CYBSP_OSPI_D1_ENABLED 1U
#define CYBSP_QSPI_D1_ENABLED CYBSP_OSPI_D1_ENABLED
#define CYBSP_OSPI_D1_PORT (GPIO_PRT_Type*)SMIF0_CORE_SMIF_GPIO_SMIF_PRT0
#define CYBSP_QSPI_D1_PORT CYBSP_OSPI_D1_PORT
#define CYBSP_OSPI_D1_SMIF_PORT (GPIO_PRT_Type*)SMIF0_CORE_SMIF_GPIO_SMIF_PRT0
#define CYBSP_QSPI_D1_SMIF_PORT CYBSP_OSPI_D1_SMIF_PORT
#define CYBSP_OSPI_D1_IOSS_PORT GPIO_PRT1
#define CYBSP_QSPI_D1_IOSS_PORT CYBSP_OSPI_D1_IOSS_PORT
#define CYBSP_OSPI_D1_PORT_NUM 1U
#define CYBSP_QSPI_D1_PORT_NUM CYBSP_OSPI_D1_PORT_NUM
#define CYBSP_OSPI_D1_PIN 1U
#define CYBSP_QSPI_D1_PIN CYBSP_OSPI_D1_PIN
#define CYBSP_OSPI_D1_NUM 1U
#define CYBSP_QSPI_D1_NUM CYBSP_OSPI_D1_NUM
#define CYBSP_OSPI_D1_DRIVEMODE CY_GPIO_DM_STRONG
#define CYBSP_QSPI_D1_DRIVEMODE CYBSP_OSPI_D1_DRIVEMODE
#define CYBSP_OSPI_D1_INIT_DRIVESTATE 1
#define CYBSP_QSPI_D1_INIT_DRIVESTATE CYBSP_OSPI_D1_INIT_DRIVESTATE
#ifndef ioss_0_port_1_pin_1_HSIOM
    #define ioss_0_port_1_pin_1_HSIOM HSIOM_SEL_ACT_15
#endif
#define CYBSP_OSPI_D1_HSIOM ioss_0_port_1_pin_1_HSIOM
#define CYBSP_QSPI_D1_HSIOM CYBSP_OSPI_D1_HSIOM
#define CYBSP_OSPI_D1_IRQ ioss_interrupts_gpio_1_IRQn
#define CYBSP_QSPI_D1_IRQ CYBSP_OSPI_D1_IRQ
#define CYBSP_OSPI_D2_ENABLED 1U
#define CYBSP_QSPI_D2_ENABLED CYBSP_OSPI_D2_ENABLED
#define CYBSP_OSPI_D2_PORT (GPIO_PRT_Type*)SMIF0_CORE_SMIF_GPIO_SMIF_PRT0
#define CYBSP_QSPI_D2_PORT CYBSP_OSPI_D2_PORT
#define CYBSP_OSPI_D2_SMIF_PORT (GPIO_PRT_Type*)SMIF0_CORE_SMIF_GPIO_SMIF_PRT0
#define CYBSP_QSPI_D2_SMIF_PORT CYBSP_OSPI_D2_SMIF_PORT
#define CYBSP_OSPI_D2_IOSS_PORT GPIO_PRT1
#define CYBSP_QSPI_D2_IOSS_PORT CYBSP_OSPI_D2_IOSS_PORT
#define CYBSP_OSPI_D2_PORT_NUM 1U
#define CYBSP_QSPI_D2_PORT_NUM CYBSP_OSPI_D2_PORT_NUM
#define CYBSP_OSPI_D2_PIN 2U
#define CYBSP_QSPI_D2_PIN CYBSP_OSPI_D2_PIN
#define CYBSP_OSPI_D2_NUM 2U
#define CYBSP_QSPI_D2_NUM CYBSP_OSPI_D2_NUM
#define CYBSP_OSPI_D2_DRIVEMODE CY_GPIO_DM_STRONG
#define CYBSP_QSPI_D2_DRIVEMODE CYBSP_OSPI_D2_DRIVEMODE
#define CYBSP_OSPI_D2_INIT_DRIVESTATE 1
#define CYBSP_QSPI_D2_INIT_DRIVESTATE CYBSP_OSPI_D2_INIT_DRIVESTATE
#ifndef ioss_0_port_1_pin_2_HSIOM
    #define ioss_0_port_1_pin_2_HSIOM HSIOM_SEL_ACT_15
#endif
#define CYBSP_OSPI_D2_HSIOM ioss_0_port_1_pin_2_HSIOM
#define CYBSP_QSPI_D2_HSIOM CYBSP_OSPI_D2_HSIOM
#define CYBSP_OSPI_D2_IRQ ioss_interrupts_gpio_1_IRQn
#define CYBSP_QSPI_D2_IRQ CYBSP_OSPI_D2_IRQ
#define CYBSP_OSPI_D3_ENABLED 1U
#define CYBSP_QSPI_D3_ENABLED CYBSP_OSPI_D3_ENABLED
#define CYBSP_OSPI_D3_PORT (GPIO_PRT_Type*)SMIF0_CORE_SMIF_GPIO_SMIF_PRT0
#define CYBSP_QSPI_D3_PORT CYBSP_OSPI_D3_PORT
#define CYBSP_OSPI_D3_SMIF_PORT (GPIO_PRT_Type*)SMIF0_CORE_SMIF_GPIO_SMIF_PRT0
#define CYBSP_QSPI_D3_SMIF_PORT CYBSP_OSPI_D3_SMIF_PORT
#define CYBSP_OSPI_D3_IOSS_PORT GPIO_PRT1
#define CYBSP_QSPI_D3_IOSS_PORT CYBSP_OSPI_D3_IOSS_PORT
#define CYBSP_OSPI_D3_PORT_NUM 1U
#define CYBSP_QSPI_D3_PORT_NUM CYBSP_OSPI_D3_PORT_NUM
#define CYBSP_OSPI_D3_PIN 3U
#define CYBSP_QSPI_D3_PIN CYBSP_OSPI_D3_PIN
#define CYBSP_OSPI_D3_NUM 3U
#define CYBSP_QSPI_D3_NUM CYBSP_OSPI_D3_NUM
#define CYBSP_OSPI_D3_DRIVEMODE CY_GPIO_DM_STRONG
#define CYBSP_QSPI_D3_DRIVEMODE CYBSP_OSPI_D3_DRIVEMODE
#define CYBSP_OSPI_D3_INIT_DRIVESTATE 1
#define CYBSP_QSPI_D3_INIT_DRIVESTATE CYBSP_OSPI_D3_INIT_DRIVESTATE
#ifndef ioss_0_port_1_pin_3_HSIOM
    #define ioss_0_port_1_pin_3_HSIOM HSIOM_SEL_ACT_15
#endif
#define CYBSP_OSPI_D3_HSIOM ioss_0_port_1_pin_3_HSIOM
#define CYBSP_QSPI_D3_HSIOM CYBSP_OSPI_D3_HSIOM
#define CYBSP_OSPI_D3_IRQ ioss_interrupts_gpio_1_IRQn
#define CYBSP_QSPI_D3_IRQ CYBSP_OSPI_D3_IRQ
#define CYBSP_QSPI_SS_ENABLED 1U
#define CYBSP_QSPI_SS_PORT GPIO_PRT2
#define CYBSP_QSPI_SS_PORT_NUM 2U
#define CYBSP_QSPI_SS_PIN 0U
#define CYBSP_QSPI_SS_NUM 0U
#define CYBSP_QSPI_SS_DRIVEMODE CY_GPIO_DM_STRONG_IN_OFF
#define CYBSP_QSPI_SS_INIT_DRIVESTATE 1
#ifndef ioss_0_port_2_pin_0_HSIOM
    #define ioss_0_port_2_pin_0_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_QSPI_SS_HSIOM ioss_0_port_2_pin_0_HSIOM
#define CYBSP_QSPI_SS_IRQ ioss_interrupts_gpio_2_IRQn
#define CYBSP_3V3_EN_ENABLED 1U
#define CYBSP_3V3_EN_PORT GPIO_PRT5
#define CYBSP_3V3_EN_PORT_NUM 5U
#define CYBSP_3V3_EN_PIN 0U
#define CYBSP_3V3_EN_NUM 0U
#define CYBSP_3V3_EN_DRIVEMODE CY_GPIO_DM_STRONG_IN_OFF
#define CYBSP_3V3_EN_INIT_DRIVESTATE 1
#ifndef ioss_0_port_5_pin_0_HSIOM
    #define ioss_0_port_5_pin_0_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_3V3_EN_HSIOM ioss_0_port_5_pin_0_HSIOM
#define CYBSP_3V3_EN_IRQ ioss_interrupts_gpio_5_IRQn
#define CYBSP_BT_UART_CTS_ENABLED 1U
#define CYBSP_BT_UART_CTS_PORT GPIO_PRT6
#define CYBSP_BT_UART_CTS_PORT_NUM 6U
#define CYBSP_BT_UART_CTS_PIN 4U
#define CYBSP_BT_UART_CTS_NUM 4U
#define CYBSP_BT_UART_CTS_DRIVEMODE CY_GPIO_DM_HIGHZ
#define CYBSP_BT_UART_CTS_INIT_DRIVESTATE 0
#ifndef ioss_0_port_6_pin_4_HSIOM
    #define ioss_0_port_6_pin_4_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_BT_UART_CTS_HSIOM ioss_0_port_6_pin_4_HSIOM
#define CYBSP_BT_UART_CTS_IRQ ioss_interrupts_gpio_6_IRQn
#define CYBSP_BT_UART_TX_ENABLED 1U
#define CYBSP_BT_UART_TX_PORT GPIO_PRT6
#define CYBSP_BT_UART_TX_PORT_NUM 6U
#define CYBSP_BT_UART_TX_PIN 5U
#define CYBSP_BT_UART_TX_NUM 5U
#define CYBSP_BT_UART_TX_DRIVEMODE CY_GPIO_DM_HIGHZ
#define CYBSP_BT_UART_TX_INIT_DRIVESTATE 1
#ifndef ioss_0_port_6_pin_5_HSIOM
    #define ioss_0_port_6_pin_5_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_BT_UART_TX_HSIOM ioss_0_port_6_pin_5_HSIOM
#define CYBSP_BT_UART_TX_IRQ ioss_interrupts_gpio_6_IRQn
#define CYBSP_BT_UART_RTS_ENABLED 1U
#define CYBSP_BT_UART_RTS_PORT GPIO_PRT6
#define CYBSP_BT_UART_RTS_PORT_NUM 6U
#define CYBSP_BT_UART_RTS_PIN 6U
#define CYBSP_BT_UART_RTS_NUM 6U
#define CYBSP_BT_UART_RTS_DRIVEMODE CY_GPIO_DM_STRONG_IN_OFF
#define CYBSP_BT_UART_RTS_INIT_DRIVESTATE 0
#ifndef ioss_0_port_6_pin_6_HSIOM
    #define ioss_0_port_6_pin_6_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_BT_UART_RTS_HSIOM ioss_0_port_6_pin_6_HSIOM
#define CYBSP_BT_UART_RTS_IRQ ioss_interrupts_gpio_6_IRQn
#define CYBSP_BT_UART_RX_ENABLED 1U
#define CYBSP_BT_UART_RX_PORT GPIO_PRT6
#define CYBSP_BT_UART_RX_PORT_NUM 6U
#define CYBSP_BT_UART_RX_PIN 7U
#define CYBSP_BT_UART_RX_NUM 7U
#define CYBSP_BT_UART_RX_DRIVEMODE CY_GPIO_DM_STRONG_IN_OFF
#define CYBSP_BT_UART_RX_INIT_DRIVESTATE 1
#ifndef ioss_0_port_6_pin_7_HSIOM
    #define ioss_0_port_6_pin_7_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_BT_UART_RX_HSIOM ioss_0_port_6_pin_7_HSIOM
#define CYBSP_BT_UART_RX_IRQ ioss_interrupts_gpio_6_IRQn
#define CYBSP_SDHC_CMD_ENABLED 1U
#define CYBSP_SDHC_CMD_PORT GPIO_PRT7
#define CYBSP_SDHC_CMD_PORT_NUM 7U
#define CYBSP_SDHC_CMD_PIN 0U
#define CYBSP_SDHC_CMD_NUM 0U
#define CYBSP_SDHC_CMD_DRIVEMODE CY_GPIO_DM_STRONG
#define CYBSP_SDHC_CMD_INIT_DRIVESTATE 1
#ifndef ioss_0_port_7_pin_0_HSIOM
    #define ioss_0_port_7_pin_0_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_SDHC_CMD_HSIOM ioss_0_port_7_pin_0_HSIOM
#define CYBSP_SDHC_CMD_IRQ ioss_interrupts_gpio_7_IRQn
#define CYBSP_SDHC_CLK_ENABLED 1U
#define CYBSP_SDHC_CLK_PORT GPIO_PRT7
#define CYBSP_SDHC_CLK_PORT_NUM 7U
#define CYBSP_SDHC_CLK_PIN 1U
#define CYBSP_SDHC_CLK_NUM 1U
#define CYBSP_SDHC_CLK_DRIVEMODE CY_GPIO_DM_STRONG
#define CYBSP_SDHC_CLK_INIT_DRIVESTATE 1
#ifndef ioss_0_port_7_pin_1_HSIOM
    #define ioss_0_port_7_pin_1_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_SDHC_CLK_HSIOM ioss_0_port_7_pin_1_HSIOM
#define CYBSP_SDHC_CLK_IRQ ioss_interrupts_gpio_7_IRQn
#define CYBSP_SDHC_IO0_ENABLED 1U
#define CYBSP_SDHC_IO0_PORT GPIO_PRT7
#define CYBSP_SDHC_IO0_PORT_NUM 7U
#define CYBSP_SDHC_IO0_PIN 3U
#define CYBSP_SDHC_IO0_NUM 3U
#define CYBSP_SDHC_IO0_DRIVEMODE CY_GPIO_DM_STRONG
#define CYBSP_SDHC_IO0_INIT_DRIVESTATE 1
#ifndef ioss_0_port_7_pin_3_HSIOM
    #define ioss_0_port_7_pin_3_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_SDHC_IO0_HSIOM ioss_0_port_7_pin_3_HSIOM
#define CYBSP_SDHC_IO0_IRQ ioss_interrupts_gpio_7_IRQn
#define CYBSP_EXT_CLK_ENABLED 1U
#define CYBSP_EXT_CLK_PORT GPIO_PRT7
#define CYBSP_EXT_CLK_PORT_NUM 7U
#define CYBSP_EXT_CLK_PIN 4U
#define CYBSP_EXT_CLK_NUM 4U
#define CYBSP_EXT_CLK_DRIVEMODE CY_GPIO_DM_ANALOG
#define CYBSP_EXT_CLK_INIT_DRIVESTATE 1
#ifndef ioss_0_port_7_pin_4_HSIOM
    #define ioss_0_port_7_pin_4_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_EXT_CLK_HSIOM ioss_0_port_7_pin_4_HSIOM
#define CYBSP_EXT_CLK_IRQ ioss_interrupts_gpio_7_IRQn
#define CYBSP_SDHC_IO1_ENABLED 1U
#define CYBSP_SDHC_IO1_PORT GPIO_PRT7
#define CYBSP_SDHC_IO1_PORT_NUM 7U
#define CYBSP_SDHC_IO1_PIN 5U
#define CYBSP_SDHC_IO1_NUM 5U
#define CYBSP_SDHC_IO1_DRIVEMODE CY_GPIO_DM_STRONG
#define CYBSP_SDHC_IO1_INIT_DRIVESTATE 1
#ifndef ioss_0_port_7_pin_5_HSIOM
    #define ioss_0_port_7_pin_5_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_SDHC_IO1_HSIOM ioss_0_port_7_pin_5_HSIOM
#define CYBSP_SDHC_IO1_IRQ ioss_interrupts_gpio_7_IRQn
#define CYBSP_SDHC_IO2_ENABLED 1U
#define CYBSP_SDHC_IO2_PORT GPIO_PRT7
#define CYBSP_SDHC_IO2_PORT_NUM 7U
#define CYBSP_SDHC_IO2_PIN 6U
#define CYBSP_SDHC_IO2_NUM 6U
#define CYBSP_SDHC_IO2_DRIVEMODE CY_GPIO_DM_STRONG
#define CYBSP_SDHC_IO2_INIT_DRIVESTATE 1
#ifndef ioss_0_port_7_pin_6_HSIOM
    #define ioss_0_port_7_pin_6_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_SDHC_IO2_HSIOM ioss_0_port_7_pin_6_HSIOM
#define CYBSP_SDHC_IO2_IRQ ioss_interrupts_gpio_7_IRQn
#define CYBSP_SDHC_IO3_ENABLED 1U
#define CYBSP_SDHC_IO3_PORT GPIO_PRT7
#define CYBSP_SDHC_IO3_PORT_NUM 7U
#define CYBSP_SDHC_IO3_PIN 7U
#define CYBSP_SDHC_IO3_NUM 7U
#define CYBSP_SDHC_IO3_DRIVEMODE CY_GPIO_DM_STRONG
#define CYBSP_SDHC_IO3_INIT_DRIVESTATE 1
#ifndef ioss_0_port_7_pin_7_HSIOM
    #define ioss_0_port_7_pin_7_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_SDHC_IO3_HSIOM ioss_0_port_7_pin_7_HSIOM
#define CYBSP_SDHC_IO3_IRQ ioss_interrupts_gpio_7_IRQn
#define CYBSP_I2C_SCL_ENABLED 1U
#define CYBSP_I2C_SCL_PORT GPIO_PRT8
#define CYBSP_I2C_SCL_PORT_NUM 8U
#define CYBSP_I2C_SCL_PIN 0U
#define CYBSP_I2C_SCL_NUM 0U
#define CYBSP_I2C_SCL_DRIVEMODE CY_GPIO_DM_OD_DRIVESLOW
#define CYBSP_I2C_SCL_INIT_DRIVESTATE 1
#ifndef ioss_0_port_8_pin_0_HSIOM
    #define ioss_0_port_8_pin_0_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_I2C_SCL_HSIOM ioss_0_port_8_pin_0_HSIOM
#define CYBSP_I2C_SCL_IRQ ioss_interrupts_gpio_8_IRQn
#define CYBSP_I2C_SDA_ENABLED 1U
#define CYBSP_I2C_SDA_PORT GPIO_PRT8
#define CYBSP_I2C_SDA_PORT_NUM 8U
#define CYBSP_I2C_SDA_PIN 1U
#define CYBSP_I2C_SDA_NUM 1U
#define CYBSP_I2C_SDA_DRIVEMODE CY_GPIO_DM_OD_DRIVESLOW
#define CYBSP_I2C_SDA_INIT_DRIVESTATE 1
#ifndef ioss_0_port_8_pin_1_HSIOM
    #define ioss_0_port_8_pin_1_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_I2C_SDA_HSIOM ioss_0_port_8_pin_1_HSIOM
#define CYBSP_I2C_SDA_IRQ ioss_interrupts_gpio_8_IRQn
#define CYBSP_MOTOR_CTL_GPIO_0_ENABLED 1U
#define CYBSP_MOTOR_CTL_GPIO_0_PORT GPIO_PRT8
#define CYBSP_MOTOR_CTL_GPIO_0_PORT_NUM 8U
#define CYBSP_MOTOR_CTL_GPIO_0_PIN 2U
#define CYBSP_MOTOR_CTL_GPIO_0_NUM 2U
#define CYBSP_MOTOR_CTL_GPIO_0_DRIVEMODE CY_GPIO_DM_STRONG_IN_OFF
#define CYBSP_MOTOR_CTL_GPIO_0_INIT_DRIVESTATE 0
#ifndef ioss_0_port_8_pin_2_HSIOM
    #define ioss_0_port_8_pin_2_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_MOTOR_CTL_GPIO_0_HSIOM ioss_0_port_8_pin_2_HSIOM
#define CYBSP_MOTOR_CTL_GPIO_0_IRQ ioss_interrupts_gpio_8_IRQn
#define CYBSP_SW1_ENABLED 1U
#define CYBSP_SW1_PORT GPIO_PRT8
#define CYBSP_SW1_PORT_NUM 8U
#define CYBSP_SW1_PIN 3U
#define CYBSP_SW1_NUM 3U
#define CYBSP_SW1_DRIVEMODE CY_GPIO_DM_HIGHZ
#define CYBSP_SW1_INIT_DRIVESTATE 1
#ifndef ioss_0_port_8_pin_3_HSIOM
    #define ioss_0_port_8_pin_3_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_SW1_HSIOM ioss_0_port_8_pin_3_HSIOM
#define CYBSP_SW1_IRQ ioss_interrupts_gpio_8_IRQn
#define CYBSP_SW2_ENABLED 1U
#define CYBSP_SW2_PORT GPIO_PRT8
#define CYBSP_SW2_PORT_NUM 8U
#define CYBSP_SW2_PIN 4U
#define CYBSP_SW2_NUM 4U
#define CYBSP_SW2_DRIVEMODE CY_GPIO_DM_HIGHZ
#define CYBSP_SW2_INIT_DRIVESTATE 1
#ifndef ioss_0_port_8_pin_4_HSIOM
    #define ioss_0_port_8_pin_4_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_SW2_HSIOM ioss_0_port_8_pin_4_HSIOM
#define CYBSP_SW2_IRQ ioss_interrupts_gpio_8_IRQn
#define PPG_INT_ENABLED 1U
#define PPG_INT_PORT GPIO_PRT9
#define PPG_INT_PORT_NUM 9U
#define PPG_INT_PIN 0U
#define PPG_INT_NUM 0U
#define PPG_INT_DRIVEMODE CY_GPIO_DM_HIGHZ
#define PPG_INT_INIT_DRIVESTATE 1
#ifndef ioss_0_port_9_pin_0_HSIOM
    #define ioss_0_port_9_pin_0_HSIOM HSIOM_SEL_GPIO
#endif
#define PPG_INT_HSIOM ioss_0_port_9_pin_0_HSIOM
#define PPG_INT_IRQ ioss_interrupts_gpio_9_IRQn
#define LSM6DS3TR_I2C_INT2_ENABLED 1U
#define LSM6DS3TR_I2C_INT2_PORT GPIO_PRT9
#define LSM6DS3TR_I2C_INT2_PORT_NUM 9U
#define LSM6DS3TR_I2C_INT2_PIN 1U
#define LSM6DS3TR_I2C_INT2_NUM 1U
#define LSM6DS3TR_I2C_INT2_DRIVEMODE CY_GPIO_DM_HIGHZ
#define LSM6DS3TR_I2C_INT2_INIT_DRIVESTATE 1
#ifndef ioss_0_port_9_pin_1_HSIOM
    #define ioss_0_port_9_pin_1_HSIOM HSIOM_SEL_GPIO
#endif
#define LSM6DS3TR_I2C_INT2_HSIOM ioss_0_port_9_pin_1_HSIOM
#define LSM6DS3TR_I2C_INT2_IRQ ioss_interrupts_gpio_9_IRQn
#define PPG_I2C_SDA_ENABLED 1U
#define PPG_I2C_SDA_PORT GPIO_PRT9
#define PPG_I2C_SDA_PORT_NUM 9U
#define PPG_I2C_SDA_PIN 2U
#define PPG_I2C_SDA_NUM 2U
#define PPG_I2C_SDA_DRIVEMODE CY_GPIO_DM_OD_DRIVESLOW
#define PPG_I2C_SDA_INIT_DRIVESTATE 1
#ifndef ioss_0_port_9_pin_2_HSIOM
    #define ioss_0_port_9_pin_2_HSIOM HSIOM_SEL_GPIO
#endif
#define PPG_I2C_SDA_HSIOM ioss_0_port_9_pin_2_HSIOM
#define PPG_I2C_SDA_IRQ ioss_interrupts_gpio_9_IRQn
#define PPG_I2C_SCL_ENABLED 1U
#define PPG_I2C_SCL_PORT GPIO_PRT9
#define PPG_I2C_SCL_PORT_NUM 9U
#define PPG_I2C_SCL_PIN 3U
#define PPG_I2C_SCL_NUM 3U
#define PPG_I2C_SCL_DRIVEMODE CY_GPIO_DM_OD_DRIVESLOW
#define PPG_I2C_SCL_INIT_DRIVESTATE 1
#ifndef ioss_0_port_9_pin_3_HSIOM
    #define ioss_0_port_9_pin_3_HSIOM HSIOM_SEL_GPIO
#endif
#define PPG_I2C_SCL_HSIOM ioss_0_port_9_pin_3_HSIOM
#define PPG_I2C_SCL_IRQ ioss_interrupts_gpio_9_IRQn
#define CYBSP_WIFI_SDIO_CLK_ENABLED 1U
#define CYBSP_WIFI_SDIO_CLK_PORT GPIO_PRT12
#define CYBSP_WIFI_SDIO_CLK_PORT_NUM 12U
#define CYBSP_WIFI_SDIO_CLK_PIN 0U
#define CYBSP_WIFI_SDIO_CLK_NUM 0U
#define CYBSP_WIFI_SDIO_CLK_DRIVEMODE CY_GPIO_DM_STRONG
#define CYBSP_WIFI_SDIO_CLK_INIT_DRIVESTATE 1
#ifndef ioss_0_port_12_pin_0_HSIOM
    #define ioss_0_port_12_pin_0_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_WIFI_SDIO_CLK_HSIOM ioss_0_port_12_pin_0_HSIOM
#define CYBSP_WIFI_SDIO_CLK_IRQ ioss_interrupts_gpio_12_IRQn
#define CYBSP_WIFI_SDIO_D0_ENABLED 1U
#define CYBSP_WIFI_SDIO_D0_PORT GPIO_PRT12
#define CYBSP_WIFI_SDIO_D0_PORT_NUM 12U
#define CYBSP_WIFI_SDIO_D0_PIN 1U
#define CYBSP_WIFI_SDIO_D0_NUM 1U
#define CYBSP_WIFI_SDIO_D0_DRIVEMODE CY_GPIO_DM_STRONG
#define CYBSP_WIFI_SDIO_D0_INIT_DRIVESTATE 1
#ifndef ioss_0_port_12_pin_1_HSIOM
    #define ioss_0_port_12_pin_1_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_WIFI_SDIO_D0_HSIOM ioss_0_port_12_pin_1_HSIOM
#define CYBSP_WIFI_SDIO_D0_IRQ ioss_interrupts_gpio_12_IRQn
#define CYBSP_WIFI_SDIO_D1_ENABLED 1U
#define CYBSP_WIFI_SDIO_D1_PORT GPIO_PRT12
#define CYBSP_WIFI_SDIO_D1_PORT_NUM 12U
#define CYBSP_WIFI_SDIO_D1_PIN 2U
#define CYBSP_WIFI_SDIO_D1_NUM 2U
#define CYBSP_WIFI_SDIO_D1_DRIVEMODE CY_GPIO_DM_STRONG
#define CYBSP_WIFI_SDIO_D1_INIT_DRIVESTATE 1
#ifndef ioss_0_port_12_pin_2_HSIOM
    #define ioss_0_port_12_pin_2_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_WIFI_SDIO_D1_HSIOM ioss_0_port_12_pin_2_HSIOM
#define CYBSP_WIFI_SDIO_D1_IRQ ioss_interrupts_gpio_12_IRQn
#define CYBSP_I2S_TX_FSYNC_ENABLED 1U
#define CYBSP_I2S_TX_FSYNC_PORT GPIO_PRT12
#define CYBSP_I2S_TX_FSYNC_PORT_NUM 12U
#define CYBSP_I2S_TX_FSYNC_PIN 3U
#define CYBSP_I2S_TX_FSYNC_NUM 3U
#define CYBSP_I2S_TX_FSYNC_DRIVEMODE CY_GPIO_DM_STRONG_IN_OFF
#define CYBSP_I2S_TX_FSYNC_INIT_DRIVESTATE 1
#ifndef ioss_0_port_12_pin_3_HSIOM
    #define ioss_0_port_12_pin_3_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_I2S_TX_FSYNC_HSIOM ioss_0_port_12_pin_3_HSIOM
#define CYBSP_I2S_TX_FSYNC_IRQ ioss_interrupts_gpio_12_IRQn
#define CYBSP_WIFI_SDIO_D2_ENABLED 1U
#define CYBSP_WIFI_SDIO_D2_PORT GPIO_PRT12
#define CYBSP_WIFI_SDIO_D2_PORT_NUM 12U
#define CYBSP_WIFI_SDIO_D2_PIN 4U
#define CYBSP_WIFI_SDIO_D2_NUM 4U
#define CYBSP_WIFI_SDIO_D2_DRIVEMODE CY_GPIO_DM_STRONG
#define CYBSP_WIFI_SDIO_D2_INIT_DRIVESTATE 1
#ifndef ioss_0_port_12_pin_4_HSIOM
    #define ioss_0_port_12_pin_4_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_WIFI_SDIO_D2_HSIOM ioss_0_port_12_pin_4_HSIOM
#define CYBSP_WIFI_SDIO_D2_IRQ ioss_interrupts_gpio_12_IRQn
#define CYBSP_WIFI_SDIO_D3_ENABLED 1U
#define CYBSP_WIFI_SDIO_D3_PORT GPIO_PRT12
#define CYBSP_WIFI_SDIO_D3_PORT_NUM 12U
#define CYBSP_WIFI_SDIO_D3_PIN 5U
#define CYBSP_WIFI_SDIO_D3_NUM 5U
#define CYBSP_WIFI_SDIO_D3_DRIVEMODE CY_GPIO_DM_STRONG
#define CYBSP_WIFI_SDIO_D3_INIT_DRIVESTATE 1
#ifndef ioss_0_port_12_pin_5_HSIOM
    #define ioss_0_port_12_pin_5_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_WIFI_SDIO_D3_HSIOM ioss_0_port_12_pin_5_HSIOM
#define CYBSP_WIFI_SDIO_D3_IRQ ioss_interrupts_gpio_12_IRQn
#define ioss_0_port_13_pin_0_ENABLED 1U
#define ioss_0_port_13_pin_0_PORT GPIO_PRT13
#define ioss_0_port_13_pin_0_PORT_NUM 13U
#define ioss_0_port_13_pin_0_PIN 0U
#define ioss_0_port_13_pin_0_NUM 0U
#define ioss_0_port_13_pin_0_DRIVEMODE CY_GPIO_DM_ANALOG
#define ioss_0_port_13_pin_0_INIT_DRIVESTATE 1
#ifndef ioss_0_port_13_pin_0_HSIOM
    #define ioss_0_port_13_pin_0_HSIOM HSIOM_SEL_GPIO
#endif
#define ioss_0_port_13_pin_0_IRQ ioss_interrupts_gpio_13_IRQn
#define ioss_0_port_13_pin_1_ENABLED 1U
#define ioss_0_port_13_pin_1_PORT GPIO_PRT13
#define ioss_0_port_13_pin_1_PORT_NUM 13U
#define ioss_0_port_13_pin_1_PIN 1U
#define ioss_0_port_13_pin_1_NUM 1U
#define ioss_0_port_13_pin_1_DRIVEMODE CY_GPIO_DM_ANALOG
#define ioss_0_port_13_pin_1_INIT_DRIVESTATE 1
#ifndef ioss_0_port_13_pin_1_HSIOM
    #define ioss_0_port_13_pin_1_HSIOM HSIOM_SEL_GPIO
#endif
#define ioss_0_port_13_pin_1_IRQ ioss_interrupts_gpio_13_IRQn
#define ioss_0_port_13_pin_2_ENABLED 1U
#define ioss_0_port_13_pin_2_PORT GPIO_PRT13
#define ioss_0_port_13_pin_2_PORT_NUM 13U
#define ioss_0_port_13_pin_2_PIN 2U
#define ioss_0_port_13_pin_2_NUM 2U
#define ioss_0_port_13_pin_2_DRIVEMODE CY_GPIO_DM_ANALOG
#define ioss_0_port_13_pin_2_INIT_DRIVESTATE 1
#ifndef ioss_0_port_13_pin_2_HSIOM
    #define ioss_0_port_13_pin_2_HSIOM HSIOM_SEL_GPIO
#endif
#define ioss_0_port_13_pin_2_IRQ ioss_interrupts_gpio_13_IRQn
#define ioss_0_port_13_pin_3_ENABLED 1U
#define ioss_0_port_13_pin_3_PORT GPIO_PRT13
#define ioss_0_port_13_pin_3_PORT_NUM 13U
#define ioss_0_port_13_pin_3_PIN 3U
#define ioss_0_port_13_pin_3_NUM 3U
#define ioss_0_port_13_pin_3_DRIVEMODE CY_GPIO_DM_ANALOG
#define ioss_0_port_13_pin_3_INIT_DRIVESTATE 1
#ifndef ioss_0_port_13_pin_3_HSIOM
    #define ioss_0_port_13_pin_3_HSIOM HSIOM_SEL_GPIO
#endif
#define ioss_0_port_13_pin_3_IRQ ioss_interrupts_gpio_13_IRQn
#define CYBSP_BT_DEVICE_WAKE_ENABLED 1U
#define CYBSP_BT_DEVICE_WAKE_PORT GPIO_PRT13
#define CYBSP_BT_DEVICE_WAKE_PORT_NUM 13U
#define CYBSP_BT_DEVICE_WAKE_PIN 4U
#define CYBSP_BT_DEVICE_WAKE_NUM 4U
#define CYBSP_BT_DEVICE_WAKE_DRIVEMODE CY_GPIO_DM_STRONG
#define CYBSP_BT_DEVICE_WAKE_INIT_DRIVESTATE 0
#ifndef ioss_0_port_13_pin_4_HSIOM
    #define ioss_0_port_13_pin_4_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_BT_DEVICE_WAKE_HSIOM ioss_0_port_13_pin_4_HSIOM
#define CYBSP_BT_DEVICE_WAKE_IRQ ioss_interrupts_gpio_13_IRQn
#define CYBSP_AMIC_2_OUT_ENABLED 1U
#define CYBSP_AMIC_2_OUT_PORT GPIO_PRT14
#define CYBSP_AMIC_2_OUT_PORT_NUM 14U
#define CYBSP_AMIC_2_OUT_PIN 3U
#define CYBSP_AMIC_2_OUT_NUM 3U
#define CYBSP_AMIC_2_OUT_DRIVEMODE CY_GPIO_DM_STRONG
#define CYBSP_AMIC_2_OUT_INIT_DRIVESTATE 1
#ifndef ioss_0_port_14_pin_3_HSIOM
    #define ioss_0_port_14_pin_3_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_AMIC_2_OUT_HSIOM ioss_0_port_14_pin_3_HSIOM
#define CYBSP_AMIC_2_OUT_IRQ ioss_interrupts_gpio_14_IRQn
#define CYBSP_AMIC_2_INP_ENABLED 1U
#define CYBSP_AMIC_2_INP_PORT GPIO_PRT14
#define CYBSP_AMIC_2_INP_PORT_NUM 14U
#define CYBSP_AMIC_2_INP_PIN 4U
#define CYBSP_AMIC_2_INP_NUM 4U
#define CYBSP_AMIC_2_INP_DRIVEMODE CY_GPIO_DM_ANALOG
#define CYBSP_AMIC_2_INP_INIT_DRIVESTATE 1
#ifndef ioss_0_port_14_pin_4_HSIOM
    #define ioss_0_port_14_pin_4_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_AMIC_2_INP_HSIOM ioss_0_port_14_pin_4_HSIOM
#define CYBSP_AMIC_2_INP_IRQ ioss_interrupts_gpio_14_IRQn
#define CYBSP_DEBUG_UART_RX_ENABLED 1U
#define CYBSP_DEBUG_UART_RX_PORT GPIO_PRT15
#define CYBSP_DEBUG_UART_RX_PORT_NUM 15U
#define CYBSP_DEBUG_UART_RX_PIN 0U
#define CYBSP_DEBUG_UART_RX_NUM 0U
#define CYBSP_DEBUG_UART_RX_DRIVEMODE CY_GPIO_DM_HIGHZ
#define CYBSP_DEBUG_UART_RX_INIT_DRIVESTATE 1
#ifndef ioss_0_port_15_pin_0_HSIOM
    #define ioss_0_port_15_pin_0_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_DEBUG_UART_RX_HSIOM ioss_0_port_15_pin_0_HSIOM
#define CYBSP_DEBUG_UART_RX_IRQ ioss_interrupts_gpio_15_IRQn
#define CYBSP_DEBUG_UART_TX_ENABLED 1U
#define CYBSP_DEBUG_UART_TX_PORT GPIO_PRT15
#define CYBSP_DEBUG_UART_TX_PORT_NUM 15U
#define CYBSP_DEBUG_UART_TX_PIN 1U
#define CYBSP_DEBUG_UART_TX_NUM 1U
#define CYBSP_DEBUG_UART_TX_DRIVEMODE CY_GPIO_DM_STRONG_IN_OFF
#define CYBSP_DEBUG_UART_TX_INIT_DRIVESTATE 1
#ifndef ioss_0_port_15_pin_1_HSIOM
    #define ioss_0_port_15_pin_1_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_DEBUG_UART_TX_HSIOM ioss_0_port_15_pin_1_HSIOM
#define CYBSP_DEBUG_UART_TX_IRQ ioss_interrupts_gpio_15_IRQn
#define CYBSP_BT_POWER_ENABLED 1U
#define CYBSP_BT_POWER_PORT GPIO_PRT15
#define CYBSP_BT_POWER_PORT_NUM 15U
#define CYBSP_BT_POWER_PIN 2U
#define CYBSP_BT_POWER_NUM 2U
#define CYBSP_BT_POWER_DRIVEMODE CY_GPIO_DM_PULLUP
#define CYBSP_BT_POWER_INIT_DRIVESTATE 0
#ifndef ioss_0_port_15_pin_2_HSIOM
    #define ioss_0_port_15_pin_2_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_BT_POWER_HSIOM ioss_0_port_15_pin_2_HSIOM
#define CYBSP_BT_POWER_IRQ ioss_interrupts_gpio_15_IRQn
#define CYBSP_BT_HOST_WAKE_ENABLED 1U
#define CYBSP_BT_HOST_WAKE_PORT GPIO_PRT16
#define CYBSP_BT_HOST_WAKE_PORT_NUM 16U
#define CYBSP_BT_HOST_WAKE_PIN 0U
#define CYBSP_BT_HOST_WAKE_NUM 0U
#define CYBSP_BT_HOST_WAKE_DRIVEMODE CY_GPIO_DM_HIGHZ
#define CYBSP_BT_HOST_WAKE_INIT_DRIVESTATE 0
#ifndef ioss_0_port_16_pin_0_HSIOM
    #define ioss_0_port_16_pin_0_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_BT_HOST_WAKE_HSIOM ioss_0_port_16_pin_0_HSIOM
#define CYBSP_BT_HOST_WAKE_IRQ ioss_interrupts_gpio_16_IRQn
#define CYBSP_WIFI_WL_REG_ON_ENABLED 1U
#define CYBSP_WIFI_WL_REG_ON_PORT GPIO_PRT16
#define CYBSP_WIFI_WL_REG_ON_PORT_NUM 16U
#define CYBSP_WIFI_WL_REG_ON_PIN 1U
#define CYBSP_WIFI_WL_REG_ON_NUM 1U
#define CYBSP_WIFI_WL_REG_ON_DRIVEMODE CY_GPIO_DM_STRONG
#define CYBSP_WIFI_WL_REG_ON_INIT_DRIVESTATE 0
#ifndef ioss_0_port_16_pin_1_HSIOM
    #define ioss_0_port_16_pin_1_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_WIFI_WL_REG_ON_HSIOM ioss_0_port_16_pin_1_HSIOM
#define CYBSP_WIFI_WL_REG_ON_IRQ ioss_interrupts_gpio_16_IRQn
#define CYBSP_WIFI_DEVICE_WAKE_ENABLED 1U
#define CYBSP_WIFI_DEVICE_WAKE_PORT GPIO_PRT16
#define CYBSP_WIFI_DEVICE_WAKE_PORT_NUM 16U
#define CYBSP_WIFI_DEVICE_WAKE_PIN 2U
#define CYBSP_WIFI_DEVICE_WAKE_NUM 2U
#define CYBSP_WIFI_DEVICE_WAKE_DRIVEMODE CY_GPIO_DM_ANALOG
#define CYBSP_WIFI_DEVICE_WAKE_INIT_DRIVESTATE 1
#ifndef ioss_0_port_16_pin_2_HSIOM
    #define ioss_0_port_16_pin_2_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_WIFI_DEVICE_WAKE_HSIOM ioss_0_port_16_pin_2_HSIOM
#define CYBSP_WIFI_DEVICE_WAKE_IRQ ioss_interrupts_gpio_16_IRQn
#define CYBSP_WIFI_HOST_WAKE_ENABLED 1U
#define CYBSP_WIFI_HOST_WAKE_PORT GPIO_PRT16
#define CYBSP_WIFI_HOST_WAKE_PORT_NUM 16U
#define CYBSP_WIFI_HOST_WAKE_PIN 3U
#define CYBSP_WIFI_HOST_WAKE_NUM 3U
#define CYBSP_WIFI_HOST_WAKE_DRIVEMODE CY_GPIO_DM_OD_DRIVESLOW
#define CYBSP_WIFI_HOST_WAKE_INIT_DRIVESTATE 1
#ifndef ioss_0_port_16_pin_3_HSIOM
    #define ioss_0_port_16_pin_3_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_WIFI_HOST_WAKE_HSIOM ioss_0_port_16_pin_3_HSIOM
#define CYBSP_WIFI_HOST_WAKE_IRQ ioss_interrupts_gpio_16_IRQn
#define CYBSP_DISP_RST_ENABLED 1U
#define CYBSP_DISP_RST_PORT GPIO_PRT16
#define CYBSP_DISP_RST_PORT_NUM 16U
#define CYBSP_DISP_RST_PIN 5U
#define CYBSP_DISP_RST_NUM 5U
#define CYBSP_DISP_RST_DRIVEMODE CY_GPIO_DM_STRONG_IN_OFF
#define CYBSP_DISP_RST_INIT_DRIVESTATE 1
#ifndef ioss_0_port_16_pin_5_HSIOM
    #define ioss_0_port_16_pin_5_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_DISP_RST_HSIOM ioss_0_port_16_pin_5_HSIOM
#define CYBSP_DISP_RST_IRQ ioss_interrupts_gpio_16_IRQn
#define CYBSP_WATCH_POWER_CTRL_ENABLED 1U
#define CYBSP_WATCH_POWER_CTRL_PORT GPIO_PRT16
#define CYBSP_WATCH_POWER_CTRL_PORT_NUM 16U
#define CYBSP_WATCH_POWER_CTRL_PIN 6U
#define CYBSP_WATCH_POWER_CTRL_NUM 6U
#define CYBSP_WATCH_POWER_CTRL_DRIVEMODE CY_GPIO_DM_STRONG_IN_OFF
#define CYBSP_WATCH_POWER_CTRL_INIT_DRIVESTATE 0
#ifndef ioss_0_port_16_pin_6_HSIOM
    #define ioss_0_port_16_pin_6_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_WATCH_POWER_CTRL_HSIOM ioss_0_port_16_pin_6_HSIOM
#define CYBSP_WATCH_POWER_CTRL_IRQ ioss_interrupts_gpio_16_IRQn
#define CYBSP_DISP_VCI_EN_ENABLED 1U
#define CYBSP_DISP_VCI_EN_PORT GPIO_PRT16
#define CYBSP_DISP_VCI_EN_PORT_NUM 16U
#define CYBSP_DISP_VCI_EN_PIN 7U
#define CYBSP_DISP_VCI_EN_NUM 7U
#define CYBSP_DISP_VCI_EN_DRIVEMODE CY_GPIO_DM_STRONG_IN_OFF
#define CYBSP_DISP_VCI_EN_INIT_DRIVESTATE 1
#ifndef ioss_0_port_16_pin_7_HSIOM
    #define ioss_0_port_16_pin_7_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_DISP_VCI_EN_HSIOM ioss_0_port_16_pin_7_HSIOM
#define CYBSP_DISP_VCI_EN_IRQ ioss_interrupts_gpio_16_IRQn
#define CYBSP_TP_I2C_CONTROL_SCL_ENABLED 1U
#define CYBSP_TP_I2C_CONTROL_SCL_PORT GPIO_PRT17
#define CYBSP_TP_I2C_CONTROL_SCL_PORT_NUM 17U
#define CYBSP_TP_I2C_CONTROL_SCL_PIN 0U
#define CYBSP_TP_I2C_CONTROL_SCL_NUM 0U
#define CYBSP_TP_I2C_CONTROL_SCL_DRIVEMODE CY_GPIO_DM_OD_DRIVESLOW
#define CYBSP_TP_I2C_CONTROL_SCL_INIT_DRIVESTATE 1
#ifndef ioss_0_port_17_pin_0_HSIOM
    #define ioss_0_port_17_pin_0_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_TP_I2C_CONTROL_SCL_HSIOM ioss_0_port_17_pin_0_HSIOM
#define CYBSP_TP_I2C_CONTROL_SCL_IRQ ioss_interrupts_gpio_17_IRQn
#define CYBSP_TP_I2C_CONTROL_SDA_ENABLED 1U
#define CYBSP_TP_I2C_CONTROL_SDA_PORT GPIO_PRT17
#define CYBSP_TP_I2C_CONTROL_SDA_PORT_NUM 17U
#define CYBSP_TP_I2C_CONTROL_SDA_PIN 1U
#define CYBSP_TP_I2C_CONTROL_SDA_NUM 1U
#define CYBSP_TP_I2C_CONTROL_SDA_DRIVEMODE CY_GPIO_DM_OD_DRIVESLOW
#define CYBSP_TP_I2C_CONTROL_SDA_INIT_DRIVESTATE 1
#ifndef ioss_0_port_17_pin_1_HSIOM
    #define ioss_0_port_17_pin_1_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_TP_I2C_CONTROL_SDA_HSIOM ioss_0_port_17_pin_1_HSIOM
#define CYBSP_TP_I2C_CONTROL_SDA_IRQ ioss_interrupts_gpio_17_IRQn
#define CYBSP_DISP_TP_INT_ENABLED 1U
#define CYBSP_DISP_TP_INT_PORT GPIO_PRT17
#define CYBSP_DISP_TP_INT_PORT_NUM 17U
#define CYBSP_DISP_TP_INT_PIN 2U
#define CYBSP_DISP_TP_INT_NUM 2U
#define CYBSP_DISP_TP_INT_DRIVEMODE CY_GPIO_DM_PULLDOWN
#define CYBSP_DISP_TP_INT_INIT_DRIVESTATE 0
#ifndef ioss_0_port_17_pin_2_HSIOM
    #define ioss_0_port_17_pin_2_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_DISP_TP_INT_HSIOM ioss_0_port_17_pin_2_HSIOM
#define CYBSP_DISP_TP_INT_IRQ ioss_interrupts_gpio_17_IRQn
#define CYBSP_DISP_TP_RST_ENABLED 1U
#define CYBSP_DISP_TP_RST_PORT GPIO_PRT17
#define CYBSP_DISP_TP_RST_PORT_NUM 17U
#define CYBSP_DISP_TP_RST_PIN 3U
#define CYBSP_DISP_TP_RST_NUM 3U
#define CYBSP_DISP_TP_RST_DRIVEMODE CY_GPIO_DM_STRONG_IN_OFF
#define CYBSP_DISP_TP_RST_INIT_DRIVESTATE 1
#ifndef ioss_0_port_17_pin_3_HSIOM
    #define ioss_0_port_17_pin_3_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_DISP_TP_RST_HSIOM ioss_0_port_17_pin_3_HSIOM
#define CYBSP_DISP_TP_RST_IRQ ioss_interrupts_gpio_17_IRQn
#define CYBSP_WCO_OUT_ENABLED 1U
#define CYBSP_WCO_OUT_PORT GPIO_PRT18
#define CYBSP_WCO_OUT_PORT_NUM 18U
#define CYBSP_WCO_OUT_PIN 0U
#define CYBSP_WCO_OUT_NUM 0U
#define CYBSP_WCO_OUT_DRIVEMODE CY_GPIO_DM_ANALOG
#define CYBSP_WCO_OUT_INIT_DRIVESTATE 1
#ifndef ioss_0_port_18_pin_0_HSIOM
    #define ioss_0_port_18_pin_0_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_WCO_OUT_HSIOM ioss_0_port_18_pin_0_HSIOM
#define CYBSP_WCO_OUT_IRQ ioss_interrupts_gpio_18_IRQn
#define CYBSP_WCO_IN_ENABLED 1U
#define CYBSP_WCO_IN_PORT GPIO_PRT18
#define CYBSP_WCO_IN_PORT_NUM 18U
#define CYBSP_WCO_IN_PIN 1U
#define CYBSP_WCO_IN_NUM 1U
#define CYBSP_WCO_IN_DRIVEMODE CY_GPIO_DM_ANALOG
#define CYBSP_WCO_IN_INIT_DRIVESTATE 1
#ifndef ioss_0_port_18_pin_1_HSIOM
    #define ioss_0_port_18_pin_1_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_WCO_IN_HSIOM ioss_0_port_18_pin_1_HSIOM
#define CYBSP_WCO_IN_IRQ ioss_interrupts_gpio_18_IRQn
#define CYBSP_ECO_IN_ENABLED 1U
#define CYBSP_ECO_IN_PORT GPIO_PRT19
#define CYBSP_ECO_IN_PORT_NUM 19U
#define CYBSP_ECO_IN_PIN 0U
#define CYBSP_ECO_IN_NUM 0U
#define CYBSP_ECO_IN_DRIVEMODE CY_GPIO_DM_ANALOG
#define CYBSP_ECO_IN_INIT_DRIVESTATE 1
#ifndef ioss_0_port_19_pin_0_HSIOM
    #define ioss_0_port_19_pin_0_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_ECO_IN_HSIOM ioss_0_port_19_pin_0_HSIOM
#define CYBSP_ECO_IN_IRQ ioss_interrupts_gpio_19_IRQn
#define CYBSP_ECO_OUT_ENABLED 1U
#define CYBSP_ECO_OUT_PORT GPIO_PRT19
#define CYBSP_ECO_OUT_PORT_NUM 19U
#define CYBSP_ECO_OUT_PIN 1U
#define CYBSP_ECO_OUT_NUM 1U
#define CYBSP_ECO_OUT_DRIVEMODE CY_GPIO_DM_ANALOG
#define CYBSP_ECO_OUT_INIT_DRIVESTATE 1
#ifndef ioss_0_port_19_pin_1_HSIOM
    #define ioss_0_port_19_pin_1_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_ECO_OUT_HSIOM ioss_0_port_19_pin_1_HSIOM
#define CYBSP_ECO_OUT_IRQ ioss_interrupts_gpio_19_IRQn
#define CYBSP_WIFI_SDIO_CMD_ENABLED 1U
#define CYBSP_WIFI_SDIO_CMD_PORT GPIO_PRT21
#define CYBSP_WIFI_SDIO_CMD_PORT_NUM 21U
#define CYBSP_WIFI_SDIO_CMD_PIN 0U
#define CYBSP_WIFI_SDIO_CMD_NUM 0U
#define CYBSP_WIFI_SDIO_CMD_DRIVEMODE CY_GPIO_DM_STRONG
#define CYBSP_WIFI_SDIO_CMD_INIT_DRIVESTATE 1
#ifndef ioss_0_port_21_pin_0_HSIOM
    #define ioss_0_port_21_pin_0_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_WIFI_SDIO_CMD_HSIOM ioss_0_port_21_pin_0_HSIOM
#define CYBSP_WIFI_SDIO_CMD_IRQ ioss_interrupts_gpio_21_IRQn
#define CYBSP_TP_RST_ENABLED 1U
#define CYBSP_TP_RST_PORT GPIO_PRT21
#define CYBSP_TP_RST_PORT_NUM 21U
#define CYBSP_TP_RST_PIN 1U
#define CYBSP_TP_RST_NUM 1U
#define CYBSP_TP_RST_DRIVEMODE CY_GPIO_DM_STRONG_IN_OFF
#define CYBSP_TP_RST_INIT_DRIVESTATE 1
#ifndef ioss_0_port_21_pin_1_HSIOM
    #define ioss_0_port_21_pin_1_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_TP_RST_HSIOM ioss_0_port_21_pin_1_HSIOM
#define CYBSP_TP_RST_IRQ ioss_interrupts_gpio_21_IRQn
#define CYBSP_TP_INT_ENABLED 1U
#define CYBSP_TP_INT_PORT GPIO_PRT21
#define CYBSP_TP_INT_PORT_NUM 21U
#define CYBSP_TP_INT_PIN 2U
#define CYBSP_TP_INT_NUM 2U
#define CYBSP_TP_INT_DRIVEMODE CY_GPIO_DM_HIGHZ
#define CYBSP_TP_INT_INIT_DRIVESTATE 1
#ifndef ioss_0_port_21_pin_2_HSIOM
    #define ioss_0_port_21_pin_2_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_TP_INT_HSIOM ioss_0_port_21_pin_2_HSIOM
#define CYBSP_TP_INT_IRQ ioss_interrupts_gpio_21_IRQn
#define BQ25175_CH_INT_ENABLED 1U
#define BQ25175_CH_INT_PORT GPIO_PRT21
#define BQ25175_CH_INT_PORT_NUM 21U
#define BQ25175_CH_INT_PIN 3U
#define BQ25175_CH_INT_NUM 3U
#define BQ25175_CH_INT_DRIVEMODE CY_GPIO_DM_ANALOG
#define BQ25175_CH_INT_INIT_DRIVESTATE 1
#ifndef ioss_0_port_21_pin_3_HSIOM
    #define ioss_0_port_21_pin_3_HSIOM HSIOM_SEL_GPIO
#endif
#define BQ25175_CH_INT_HSIOM ioss_0_port_21_pin_3_HSIOM
#define BQ25175_CH_INT_IRQ ioss_interrupts_gpio_21_IRQn
#define CYBSP_BQ27426_I2C_INT1_ENABLED 1U
#define CYBSP_BQ27426_I2C_INT1_PORT GPIO_PRT21
#define CYBSP_BQ27426_I2C_INT1_PORT_NUM 21U
#define CYBSP_BQ27426_I2C_INT1_PIN 7U
#define CYBSP_BQ27426_I2C_INT1_NUM 7U
#define CYBSP_BQ27426_I2C_INT1_DRIVEMODE CY_GPIO_DM_HIGHZ
#define CYBSP_BQ27426_I2C_INT1_INIT_DRIVESTATE 1
#ifndef ioss_0_port_21_pin_7_HSIOM
    #define ioss_0_port_21_pin_7_HSIOM HSIOM_SEL_GPIO
#endif
#define CYBSP_BQ27426_I2C_INT1_HSIOM ioss_0_port_21_pin_7_HSIOM
#define CYBSP_BQ27426_I2C_INT1_IRQ ioss_interrupts_gpio_21_IRQn

extern const cy_stc_gpio_pin_config_t CYBSP_OSPI_D0_config;

#define CYBSP_QSPI_D0_config CYBSP_OSPI_D0_config

extern const cy_stc_gpio_pin_config_t CYBSP_OSPI_D1_config;

#define CYBSP_QSPI_D1_config CYBSP_OSPI_D1_config

extern const cy_stc_gpio_pin_config_t CYBSP_OSPI_D2_config;

#define CYBSP_QSPI_D2_config CYBSP_OSPI_D2_config

extern const cy_stc_gpio_pin_config_t CYBSP_OSPI_D3_config;

#define CYBSP_QSPI_D3_config CYBSP_OSPI_D3_config

extern const cy_stc_gpio_pin_config_t CYBSP_QSPI_SS_config;
extern const cy_stc_gpio_pin_config_t CYBSP_3V3_EN_config;
extern const cy_stc_gpio_pin_config_t CYBSP_BT_UART_CTS_config;
extern const cy_stc_gpio_pin_config_t CYBSP_BT_UART_TX_config;
extern const cy_stc_gpio_pin_config_t CYBSP_BT_UART_RTS_config;
extern const cy_stc_gpio_pin_config_t CYBSP_BT_UART_RX_config;
extern const cy_stc_gpio_pin_config_t CYBSP_SDHC_CMD_config;
extern const cy_stc_gpio_pin_config_t CYBSP_SDHC_CLK_config;
extern const cy_stc_gpio_pin_config_t CYBSP_SDHC_IO0_config;
extern const cy_stc_gpio_pin_config_t CYBSP_EXT_CLK_config;
extern const cy_stc_gpio_pin_config_t CYBSP_SDHC_IO1_config;
extern const cy_stc_gpio_pin_config_t CYBSP_SDHC_IO2_config;
extern const cy_stc_gpio_pin_config_t CYBSP_SDHC_IO3_config;
extern const cy_stc_gpio_pin_config_t CYBSP_I2C_SCL_config;
extern const cy_stc_gpio_pin_config_t CYBSP_I2C_SDA_config;
extern const cy_stc_gpio_pin_config_t CYBSP_MOTOR_CTL_GPIO_0_config;
extern const cy_stc_gpio_pin_config_t CYBSP_SW1_config;
extern const cy_stc_gpio_pin_config_t CYBSP_SW2_config;
extern const cy_stc_gpio_pin_config_t PPG_INT_config;
extern const cy_stc_gpio_pin_config_t LSM6DS3TR_I2C_INT2_config;
extern const cy_stc_gpio_pin_config_t PPG_I2C_SDA_config;
extern const cy_stc_gpio_pin_config_t PPG_I2C_SCL_config;
extern const cy_stc_gpio_pin_config_t CYBSP_WIFI_SDIO_CLK_config;
extern const cy_stc_gpio_pin_config_t CYBSP_WIFI_SDIO_D0_config;
extern const cy_stc_gpio_pin_config_t CYBSP_WIFI_SDIO_D1_config;
extern const cy_stc_gpio_pin_config_t CYBSP_I2S_TX_FSYNC_config;
extern const cy_stc_gpio_pin_config_t CYBSP_WIFI_SDIO_D2_config;
extern const cy_stc_gpio_pin_config_t CYBSP_WIFI_SDIO_D3_config;
extern const cy_stc_gpio_pin_config_t ioss_0_port_13_pin_0_config;
extern const cy_stc_gpio_pin_config_t ioss_0_port_13_pin_1_config;
extern const cy_stc_gpio_pin_config_t ioss_0_port_13_pin_2_config;
extern const cy_stc_gpio_pin_config_t ioss_0_port_13_pin_3_config;
extern const cy_stc_gpio_pin_config_t CYBSP_BT_DEVICE_WAKE_config;
extern const cy_stc_gpio_pin_config_t CYBSP_AMIC_2_OUT_config;
extern const cy_stc_gpio_pin_config_t CYBSP_AMIC_2_INP_config;
extern const cy_stc_gpio_pin_config_t CYBSP_DEBUG_UART_RX_config;
extern const cy_stc_gpio_pin_config_t CYBSP_DEBUG_UART_TX_config;
extern const cy_stc_gpio_pin_config_t CYBSP_BT_POWER_config;
extern const cy_stc_gpio_pin_config_t CYBSP_BT_HOST_WAKE_config;
extern const cy_stc_gpio_pin_config_t CYBSP_WIFI_WL_REG_ON_config;
extern const cy_stc_gpio_pin_config_t CYBSP_WIFI_DEVICE_WAKE_config;
extern const cy_stc_gpio_pin_config_t CYBSP_WIFI_HOST_WAKE_config;
extern const cy_stc_gpio_pin_config_t CYBSP_DISP_RST_config;
extern const cy_stc_gpio_pin_config_t CYBSP_WATCH_POWER_CTRL_config;
extern const cy_stc_gpio_pin_config_t CYBSP_DISP_VCI_EN_config;
extern const cy_stc_gpio_pin_config_t CYBSP_TP_I2C_CONTROL_SCL_config;
extern const cy_stc_gpio_pin_config_t CYBSP_TP_I2C_CONTROL_SDA_config;
extern const cy_stc_gpio_pin_config_t CYBSP_DISP_TP_INT_config;
extern const cy_stc_gpio_pin_config_t CYBSP_DISP_TP_RST_config;
extern const cy_stc_gpio_pin_config_t CYBSP_WCO_OUT_config;
extern const cy_stc_gpio_pin_config_t CYBSP_WCO_IN_config;
extern const cy_stc_gpio_pin_config_t CYBSP_ECO_IN_config;
extern const cy_stc_gpio_pin_config_t CYBSP_ECO_OUT_config;
extern const cy_stc_gpio_pin_config_t CYBSP_WIFI_SDIO_CMD_config;
extern const cy_stc_gpio_pin_config_t CYBSP_TP_RST_config;
extern const cy_stc_gpio_pin_config_t CYBSP_TP_INT_config;
extern const cy_stc_gpio_pin_config_t BQ25175_CH_INT_config;
extern const cy_stc_gpio_pin_config_t CYBSP_BQ27426_I2C_INT1_config;

void init_cycfg_pins(void);

#if defined(__cplusplus)
}
#endif /* defined(__cplusplus) */

#endif /* CYCFG_PINS_H */
