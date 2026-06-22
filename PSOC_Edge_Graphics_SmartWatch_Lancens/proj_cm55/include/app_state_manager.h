/*******************************************************************************
* File Name        : app_state_manager.h
*
* Description      : This file provides constants, parameter values, and
*                    function prototypes for the application state machine.
*
* Related Document : See README.md
*
********************************************************************************
* Copyright 2024-2025, Cypress Semiconductor Corporation (an Infineon company) or
* an affiliate of Cypress Semiconductor Corporation.  All rights reserved.
*
* This software, including source code, documentation and related
* materials ("Software") is owned by Cypress Semiconductor Corporation
* or one of its affiliates ("Cypress") and is protected by and subject to
* worldwide patent protection (United States and foreign),
* United States copyright laws and international treaty provisions.
* Therefore, you may use this Software only as provided in the license
* agreement accompanying the software package from which you
* obtained this Software ("EULA").
* If no EULA applies, Cypress hereby grants you a personal, non-exclusive,
* non-transferable license to copy, modify, and compile the Software
* source code solely for use in connection with Cypress's
* integrated circuit products.  Any reproduction, modification, translation,
* compilation, or representation of this Software except as specified
* above is prohibited without the express written permission of Cypress.
*
* Disclaimer: THIS SOFTWARE IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND,
* EXPRESS OR IMPLIED, INCLUDING, BUT NOT LIMITED TO, NONINFRINGEMENT, IMPLIED
* WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE. Cypress
* reserves the right to make changes to the Software without notice. Cypress
* does not assume any liability arising out of the application or use of the
* Software or any product or circuit described in the Software. Cypress does
* not authorize its products for use in any products where a malfunction or
* failure of the Cypress product may reasonably be expected to result in
* significant property damage, injury or death ("High Risk Product"). By
* including Cypress's product in a High Risk Product, the manufacturer
* of such system or application assumes all risk of such use and in doing
* so agrees to indemnify Cypress against all liability.
*******************************************************************************/

#ifndef INCLUDE_APP_STATE_MANAGER_H
#define INCLUDE_APP_STATE_MANAGER_H

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "rtos.h"
#include "main.h"


/*******************************************************************************
* Data Types
*******************************************************************************/
typedef enum
{
    HIGH_PERFORMANCE_STATE = 0x00, /* High performance graphics powered by GPU in HP mode. CM55 @400 MHz */
    LOW_POWER_STATE,               /* Low power always-on graphics powered by CPU in LP/ULP mode. CM55 @140/50 MHz */
    ULTRA_LOW_POWER_STATE,          /* System ULP */
    DEEP_SLEEP_STATE,               /* System DeepSleep mode */
    HIBERNATE_STATE          /* System hibernate */
} application_states_t;


/*******************************************************************************
* Global Variables
*******************************************************************************/
extern volatile application_states_t active_state;
extern volatile bool state_change_complete;
extern volatile bool is_no_response_touch;
extern void turn_off_screen(void);
#if defined(MTB_DISPLAY_CO5300)
extern volatile bool display_active_timeout;
#endif /* MTB_DISPLAY_CO5300 */


/*******************************************************************************
* Function Prototypes
*******************************************************************************/
void dpll_lp0_set_freq(uint32_t freq);
void dpll_lp1_set_freq(uint32_t freq);
void dpll_hp_set_freq(uint32_t freq);

#if defined(MTB_DISPLAY_CO5300)
BaseType_t input_inactivity_timer_start(void);
//#else
void user_button_1_interrupt_handler(void);
#endif

void app_state_manager_task(void *arg);
void deep_sleep_preparation(void);


#if defined(__cplusplus)
}
#endif /* __cplusplus */

#endif /* INCLUDE_APP_STATE_MANAGER_H */

/* [] END OF FILE */
