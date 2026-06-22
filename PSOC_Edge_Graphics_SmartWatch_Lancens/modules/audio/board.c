/*******************************************************************************
* File Name: board.c
*
* Description: This file contains board supported API's.
*
* Related Document: See README.md
*
*******************************************************************************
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

/*******************************************************************************
* Header file includes
*******************************************************************************/
#include "cybsp.h"
#include "cy_retarget_io.h"
//#include <FreeRTOS.h>
//#include <task.h>
#include "board.h"
//#include "app_bt_utils.h"
#include "HFP_driver.h"

/*******************************************************************************
* Macros
********************************************************************************/
#define PWM_DUTY_CYCLE_0                (0U)
#define PWM_DUTY_CYCLE_50               (1000U)
#define PWM_DUTY_CYCLE_100              (2000U)
#define GPIO_INTERRUPT_PRIORITY         (7U)
#define PORT_INTR_MASK                  (0x00000001UL << 8U)
#define BTN_DEBOUNCE_DELAY              (300U)
#define INTERRUPT_MASKED                (1UL)

/*******************************************************************************
* Global Variables
*******************************************************************************/
volatile bool button_status_flag;
/*******************************************************************************
* Function Definition
*******************************************************************************/

/*******************************************************************************
* Function Name: button_interrupt_callback
********************************************************************************
* Summary:
*  GPIO interrupt handler.
*
* Parameters:
*  None
*
* Return:
*  None
*
*******************************************************************************/
static void button_interrupt_callback(void)
{
    /* Get interrupt cause */
    uint32_t intrSrc = Cy_GPIO_GetInterruptCause0();

    /* User Button Debounce Delay */
    Cy_SysLib_Delay(BTN_DEBOUNCE_DELAY);

	printf("button interrupt!\r\n\n");

    /* Check if the interrupt was from the user button's port */
    if(PORT_INTR_MASK == (intrSrc & PORT_INTR_MASK))
    {
        if(INTERRUPT_MASKED == Cy_GPIO_GetInterruptStatusMasked(CYBSP_USER_BTN_PORT,
                                                                   CYBSP_USER_BTN2_PIN))
        {
            /* Clear the interrupt */
            Cy_GPIO_ClearInterrupt(CYBSP_USER_BTN_PORT, CYBSP_USER_BTN2_PIN);
            NVIC_ClearPendingIRQ(CYBSP_USER_BTN2_IRQ);

            button_status_flag = true;
			HFP_driver_start(HFP_AUDIO_DATA_RATE_8K);


        }
    }
}

/*******************************************************************************
* Function Name: board_button_init
********************************************************************************
*
* Summary:
*  Initialize the button with Interrupt
*
* Parameters:
*  None
*
* Return:
*  None
*
*******************************************************************************/
static void board_button_init(void)
{
    /* Interrupt config structure */
    cy_stc_sysint_t intrCfg =
    {
        .intrSrc = CYBSP_USER_BTN_IRQ,
        .intrPriority = GPIO_INTERRUPT_PRIORITY
    };

    /*Clear GPIO and NVIC interrupt before initializing to avoid false
     * triggering.
     */
    Cy_GPIO_ClearInterrupt(CYBSP_USER_BTN_PORT,CYBSP_USER_BTN_PIN);
    Cy_GPIO_ClearInterrupt(CYBSP_USER_BTN_PORT,CYBSP_USER_BTN2_PIN);
    NVIC_ClearPendingIRQ(CYBSP_USER_BTN1_IRQ);

    /* Initialize the interrupt and register interrupt callback */
    Cy_SysInt_Init(&intrCfg, &button_interrupt_callback);

    /* Enable the interrupt in the NVIC */
    NVIC_EnableIRQ(intrCfg.intrSrc);
}

/*******************************************************************************
* Function Name: board_led_init
********************************************************************************
*
* Summary:
*   Initialize the User Led 3 with PWM
*
* Parameters:
*   None
*
* Return:
*   None
*
*******************************************************************************/
static void board_led_init(void)
{
	#if 0
    cy_rslt_t result = CY_TCPWM_SUCCESS;

    /* Initialize the TCPWM block */
    result = Cy_TCPWM_PWM_Init(CYBSP_TCPWM_0_GRP_0_PWM_5_HW,
            CYBSP_TCPWM_0_GRP_0_PWM_5_NUM,
            &CYBSP_TCPWM_0_GRP_0_PWM_5_config);

    /* PWM init failed. Stop program execution */
    if(CY_TCPWM_SUCCESS != result)
    {
        printf("Failed to initialize PWM for LED2.\r\n");
        CY_ASSERT(0U);
    }

    /* Enable the TCPWM block */
    Cy_TCPWM_PWM_Enable(CYBSP_TCPWM_0_GRP_0_PWM_5_HW,
            CYBSP_TCPWM_0_GRP_0_PWM_5_NUM);

    /* Start the PWM */
    Cy_TCPWM_TriggerStart_Single(CYBSP_TCPWM_0_GRP_0_PWM_5_HW,
            CYBSP_TCPWM_0_GRP_0_PWM_5_NUM);
#endif
}

/*******************************************************************************
* Function Name: board_init
********************************************************************************
*
* Summary:
*  Initialize the board with LED's and Buttons
*
* Parameters:
*  None
*
* Return:
*  None
*
*******************************************************************************/
void board_init(void)
{
    /* Initialize the USER LEDs with PWM*/
    board_led_init();

    /* Initialize the USER BUTTON */
    board_button_init();
}

/*******************************************************************************
* Function Name: board_led_set_state
********************************************************************************
*
* Summary:
*  Set the led state over PWM
*
* Parameters:
*  value: ON/OFF state
*
* Return:
*  None
*
*******************************************************************************/
void board_led_set_state(bool value)
{
 //       Cy_TCPWM_PWM_SetCompare0(CYBSP_TCPWM_0_GRP_0_PWM_5_HW,
  //        CYBSP_TCPWM_0_GRP_0_PWM_5_NUM,value?PWM_DUTY_CYCLE_0:PWM_DUTY_CYCLE_100);
}

/*******************************************************************************
* Function Name: board_led_set_blink
********************************************************************************
*
* Summary:
*  Set the User led 3 duty cycle to 50%
*
* Parameters:
*  None
*
* Return:
*  None
*
*******************************************************************************/
void board_led_set_blink(void)
{
 //   Cy_TCPWM_PWM_SetCompare0(CYBSP_TCPWM_0_GRP_0_PWM_5_HW,
  //          CYBSP_TCPWM_0_GRP_0_PWM_5_NUM,PWM_DUTY_CYCLE_50);
}


/* [] END OF FILE */
