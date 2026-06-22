/*******************************************************************************
* File Name        : app_logger.h
*
* Description      : This file provides declaration of the functions used to 
*                    derive and publish application statistics.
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
#ifndef __APP_LOGGER_H__
#define __APP_LOGGER_H__

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */


/*******************************************************************************
* Header Files
*******************************************************************************/
#include "retarget_io_init.h"
#include "cyabs_rtos.h"


/*******************************************************************************
* Macros
*******************************************************************************/
#ifdef APP_LOG_PRINT_EN
#define app_log_print(format,...)           printf(format "",##__VA_ARGS__);
#else 
#define app_log_print(format,...)
#endif /* APP_LOG_PRINT_EN */


/*******************************************************************************
* Global Variables
*******************************************************************************/
#if defined(USE_PERFORMANCE_MONITOR)
extern volatile uint32_t frame_count;
#endif /* USE_PERFORMANCE_MONITOR */


/*******************************************************************************
* Functions Prototypes
*******************************************************************************/
#if defined (__GNUC__) && !defined(__ARMCC_VERSION)
void app_print_mem_information(void);
#endif /* #if defined (__GNUC__) && !defined(__ARMCC_VERSION) */

void app_print_sys_information(unsigned int core_number);

#if defined(USE_PERFORMANCE_MONITOR)
void performance_monitor_init(void);
#endif /* USE_PERFORMANCE_MONITOR */

void process_error(cy_rslt_t status, char *message);


#if defined(__cplusplus)
}
#endif /* __cplusplus */

#endif /* __APP_LOGGER_H__ */

/* [] END OF FILE */
