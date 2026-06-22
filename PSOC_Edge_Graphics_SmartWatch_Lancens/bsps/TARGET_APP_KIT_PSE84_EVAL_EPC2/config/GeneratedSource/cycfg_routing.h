/*******************************************************************************
 * File Name: cycfg_routing.h
 *
 * Description:
 * Establishes all necessary connections between hardware elements.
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

#if !defined(CYCFG_ROUTING_H)
#define CYCFG_ROUTING_H

#include "cycfg_notices.h"

#if defined(__cplusplus)
extern "C" {
#endif /* defined(__cplusplus) */

#define ioss_0_port_2_pin_0_HSIOM P2_0_SMIF0_SMIF0_SPIHB_SELECT1
#define ioss_0_port_6_pin_4_HSIOM P6_4_SCB2_UART_CTS
#define ioss_0_port_6_pin_5_HSIOM P6_5_SCB2_UART_RX
#define ioss_0_port_6_pin_6_HSIOM P6_6_SCB2_UART_RTS
#define ioss_0_port_6_pin_7_HSIOM P6_7_SCB2_UART_TX
#define ioss_0_port_8_pin_0_HSIOM P8_0_SCB0_I2C_SCL
#define ioss_0_port_8_pin_1_HSIOM P8_1_SCB0_I2C_SDA
#define ioss_0_port_9_pin_2_HSIOM P9_2_SCB1_I2C_SDA
#define ioss_0_port_9_pin_3_HSIOM P9_3_SCB1_I2C_SCL
#define ioss_0_port_12_pin_0_HSIOM P12_0_SDHC0_CLK_CARD
#define ioss_0_port_12_pin_1_HSIOM P12_1_SDHC0_CARD_DAT_3TO00
#define ioss_0_port_12_pin_2_HSIOM P12_2_SDHC0_CARD_DAT_3TO01
#define ioss_0_port_12_pin_3_HSIOM P12_3_TDM_TDM_TX_FSYNC0
#define ioss_0_port_12_pin_4_HSIOM P12_4_SDHC0_CARD_DAT_3TO02
#define ioss_0_port_12_pin_5_HSIOM P12_5_SDHC0_CARD_DAT_3TO03
#define ioss_0_port_15_pin_0_HSIOM P15_0_SCB9_UART_RX
#define ioss_0_port_15_pin_1_HSIOM P15_1_SCB9_UART_TX
#define ioss_0_port_17_pin_0_HSIOM P17_0_SCB5_I2C_SCL
#define ioss_0_port_17_pin_1_HSIOM P17_1_SCB5_I2C_SDA
#define ioss_0_port_21_pin_0_HSIOM P21_0_SDHC0_CARD_CMD
#define CYBSP_AUTONOMOUS_ANALOG_tr_lppass_in_0_TRIGGER_OUT PERI_0_TRIG_OUT_MUX_5_PASS_TR_LPPASS_IN0
#define CYBSP_DAC_DMA_0_CH_1_tr_in_0_TRIGGER_OUT PERI_0_TRIG_OUT_MUX_0_PDMA0_TR_IN1
#define CYBSP_TCPWM_0_GRP_0_COUNTER_0_tr_out0_0_TRIGGER_IN PERI_0_TRIG_IN_MUX_5_TCPWM0_TR_OUT00
#define CYBSP_TCPWM_0_GRP_0_COUNTER_0_tr_out1_0_TRIGGER_IN PERI_0_TRIG_IN_MUX_0_TCPWM0_TR_OUT10

void init_cycfg_routing(void);

#if defined(__cplusplus)
}
#endif /* defined(__cplusplus) */

#endif /* CYCFG_ROUTING_H */
