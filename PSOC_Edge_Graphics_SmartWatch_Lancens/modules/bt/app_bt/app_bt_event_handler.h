/*******************************************************************************
* File Name: app_bt_event_handler.h
*
* Description: This file is the public interface of app_bt_event_handler.c
*
* Related Document: See README.md
*
********************************************************************************
* (c) 2023-2025, Infineon Technologies AG, or an affiliate of Infineon Technologies AG. All rights reserved.
* This software, associated documentation and materials ("Software") is owned by
* Infineon Technologies AG or one of its affiliates ("Infineon") and is protected
* by and subject to worldwide patent protection, worldwide copyright laws, and
* international treaty provisions. Therefore, you may use this Software only as
* provided in the license agreement accompanying the software package from which
* you obtained this Software. If no license agreement applies, then any use,
* reproduction, modification, translation, or compilation of this Software is
* prohibited without the express written permission of Infineon.
* Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE
* IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING,
* BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF THIRD-PARTY RIGHTS AND
* IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A SPECIFIC USE/PURPOSE OR
* MERCHANTABILITY. Infineon reserves the right to make changes to the Software
* without notice. You are responsible for properly designing, programming, and
* testing the functionality and safety of your intended application of the
* Software, as well as complying with any legal requirements related to its
* use. Infineon does not guarantee that the Software will be free from intrusion,
* data theft or loss, or other breaches ("Security Breaches"), and Infineon
* shall have no liability arising out of any Security Breaches. Unless otherwise
* explicitly approved by Infineon, the Software may not be used in any application
* where a failure of the Product or any consequences of the use thereof can
* reasonably be expected to result in personal injury.
*******************************************************************************/

#ifndef SOURCE_APP_BT_APP_BT_EVENT_HANDLER_H_
#define SOURCE_APP_BT_APP_BT_EVENT_HANDLER_H_

#include <stdint.h>
#include <stdbool.h>
#include <FreeRTOS.h>
#include <timers.h>
#include "wiced_bt_types.h"
#include "wiced_bt_dev.h"
#include "wiced_bt_stack.h"

/*******************************************************************************
 * Structures
 *******************************************************************************/
typedef struct
{
    wiced_bt_device_address_t remote_addr;  /* remote peer device address */
    uint32_t  timer_count_s;                /* count of sec since the start
                                             * of seconds timer */
    uint32_t  timer_count_ms;               /* count of ms since the start of
                                             * ms timer */
    uint16_t  conn_id;                      /* connection ID of the peer */
    uint16_t  peer_mtu;                     /* peer MTU */
    uint8_t   flag_indication_sent;         /* to store the state of indication
                                             * confirmation */
    uint8_t   num_to_send;                  /* number of messages to send.
                                             * Incremented on each button
                                             * interrupt */
    TimerHandle_t heart_rate_timer;         /* Timer for heart rate reporting */
    uint8_t   heart_rate_interval;          /* Heart rate reporting interval in seconds */

    TimerHandle_t spo2_timer;               /* Timer for SpO2 reporting */
    uint8_t   spo2_interval;                /* SpO2 reporting interval in seconds */

    TimerHandle_t step_count_timer;         /* Timer for Step Count reporting */
    uint8_t   step_count_interval;          /* Step Count reporting interval in seconds */
} hello_sensor_state_t;

/*******************************************************************************
 * Variable Definitions
 ******************************************************************************/
/* Holds the global state of the hello sensor application */
extern hello_sensor_state_t hello_sensor_state;
extern uint8_t bondindex;

/* Flag to indicate if application initialization has been called */
extern bool app_init_called;

/*******************************************************************************
 * Function Prototypes
 ******************************************************************************/
wiced_result_t app_bt_management_callback(wiced_bt_management_evt_t event,
                           wiced_bt_management_evt_data_t *p_event_data);
void app_bt_application_init(void);
void app_bt_update_adv_binding_status(void);
void app_bt_perform_unbind(void);

#endif /* SOURCE_APP_BT_APP_BT_EVENT_HANDLER_H_ */
