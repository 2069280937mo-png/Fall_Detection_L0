/*******************************************************************************
* File Name        : lv_port_indev.h
*
* Description      : This file provides constants and function prototypes
*                    used for configuring low level input device drivers
*                    (touchpad, mousepad, keypad etc.) in LVGL.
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

#ifndef LV_PORT_INDEV_H
#define LV_PORT_INDEV_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */


/*******************************************************************************
* Header Files
*******************************************************************************/
#include "lvgl.h"


/*******************************************************************************
* Macros
*******************************************************************************/
#if defined(W4P3INCH_DISP)
/* To emulate smartwatch UI at the centre of the 7 inch Rpi display */
#define OVERLAY_LAYER_POS_X           (275U)
#define OVERLAY_LAYER_POS_Y           (63U)
#endif /* W4P3INCH_DISP */


/*******************************************************************************
* Function Prototypes
*******************************************************************************/
void lv_port_indev_init(void);
void clear_touch_event(void);
#if defined(MTB_DISPLAY_CO5300)
extern volatile bool touch_activity;

#endif /* MTB_DISPLAY_CO5300 */
extern volatile bool is_no_response_touch;
extern volatile int tp_int_counter;


#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* LV_PORT_INDEV_H */

/* [] END OF FILE */
