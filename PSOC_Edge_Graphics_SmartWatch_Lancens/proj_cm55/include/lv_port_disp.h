/*******************************************************************************
* File Name        : lv_port_disp.h
*
* Description      : This file provides constants and function prototypes
*                    for configuring low level display driver in LVGL.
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

#ifndef LV_PORT_DISP_H
#define LV_PORT_DISP_H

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
#if defined(MTB_DISPLAY_CO5300)
#define MY_DISP_HOR_RES                 (384U) /* pixels */
#define MY_DISP_VER_RES                 (512U)  /*pixels */
#elif defined(W4P3INCH_DISP)
#define MY_DISP_HOR_RES                 (832U) /* pixels - 4.3 inch display */
#define MY_DISP_VER_RES                 (480U) /* pixels - 4.3 inch display */
#endif /* MTB_DISPLAY_CO5300 */

/* Default tessellation window width and height, in pixels */
#define DEFAULT_VG_LITE_TW_WIDTH        (256U) /* pixels */
#define DEFAULT_VG_LITE_TW_HEIGHT       (256U) /* pixels */

#define RESET_VALUE                     (0U)
#define SET_VALUE                       (1U)


/*******************************************************************************
* Global Variables
*******************************************************************************/
extern lv_display_t * disp_gpu;
extern lv_display_t * disp_cpu;

#if defined(MTB_DISPLAY_CO5300)
extern volatile bool frame_tx_done;
#elif defined(W4P3INCH_DISP)
extern volatile bool fb_pending;
#endif
extern void *frame_buffer1;
extern void *frame_buffer2;

/*******************************************************************************
* Function Prototypes
*******************************************************************************/
/* Initialize low level display driver */
void lv_port_disp_init(void);
void reset_frame_buffer(void);


#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /*LV_PORT_DISP_H*/

/* [] END OF FILE */
