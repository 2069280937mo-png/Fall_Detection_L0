/*******************************************************************************
* File Name        : rtos.h
*
* Description      : This file contains all the declarations/definitions of
*                    freeRTOS task names, handles, priorities, semaphore,
*                    mutexes etc. for the application.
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

#ifndef RTOS_H
#define RTOS_H

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include "semphr.h"


/*******************************************************************************
* Macros
*******************************************************************************/
#define APP_TASK_PRIORITY                   (configMAX_PRIORITIES * 3 / 7)
#define APP_STATE_MANAGER_TASK_PRIORITY     (configMAX_PRIORITIES * 3 / 7)
#define CLOCK_TASK_PRIORITY                 (configMAX_PRIORITIES * 3 / 7)
#define STEP_COUNT_TASK_PRIORITY            (configMAX_PRIORITIES * 3 / 7)

#define GPU_INT_PRIORITY                    (3U)

#define APP_TASK_NAME                       ("Smartwatch App Task")
#define APP_STATE_MANAGER_TASK_NAME         ("App State Manager Task")
#define CLOCK_TASK_NAME                     ("Clock Task")
#define STEP_COUNT_TASK_NAME                ("Step Count Task")

/* stack size in words */
#define APP_TASK_STACK_SIZE                 ((configMINIMAL_STACK_SIZE) * 3)
#define APP_STATE_MANAGER_TASK_STACK_SIZE   (configMINIMAL_STACK_SIZE * 2)
#define CLOCK_TASK_STACK_SIZE               (configMINIMAL_STACK_SIZE)
#define STEP_COUNT_TASK_STACK_SIZE          (configMINIMAL_STACK_SIZE)

#if defined(MTB_DISPLAY_CO5300)
#define INPUT_INACTIVITY_TIMER_NAME         ("Input Inactivity Timer")
#define FRAME_TX_TASK_PRIORITY              (configMAX_PRIORITIES * 3 / 7)
#define FRAME_TX_TASK_NAME                  ("Frame Tx Task")
#define FRAME_TX_TASK_STACK_SIZE            ((configMINIMAL_STACK_SIZE) / 2)
#endif /* MTB_DISPLAY_CO5300 */

#if defined(W4P3INCH_DISP)
#define DC_INT_PRIORITY                     (3U)
#endif /* W4P3INCH_DISP */


/*******************************************************************************
* Global Variables
*******************************************************************************/
/* Task Handlers */
extern TaskHandle_t clock_task_handle;
extern TaskHandle_t rtos_app_task_handle;
extern TaskHandle_t rtos_app_state_manager_task_handle;

#if defined(MTB_DISPLAY_CO5300)
extern TaskHandle_t rtos_frame_tx_task_handle;
#endif /* MTB_DISPLAY_CO5300 */

extern SemaphoreHandle_t lvgl_mutex;

#if defined(MTB_DISPLAY_CO5300)
extern TimerHandle_t input_inactivity_timer;

#if defined(POWER_MODE_HP_SCREEN_OFF)
/* 屏幕关闭倒计时定时器控制（用于OTA等场景） */
void screen_timeout_timer_stop(void);   /* 停止倒计时 */
void screen_timeout_timer_start(void);  /* 恢复倒计时 */
#endif /* POWER_MODE_HP_SCREEN_OFF */

#endif /* MTB_DISPLAY_CO5300 */


#if defined(__cplusplus)
}
#endif /* __cplusplus */

#endif /* RTOS_H */

/* [] END OF FILE */
