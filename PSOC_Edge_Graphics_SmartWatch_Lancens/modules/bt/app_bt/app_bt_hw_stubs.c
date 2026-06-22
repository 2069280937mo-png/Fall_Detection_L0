/*******************************************************************************
* File Name:   app_bt_hw_stubs.c
*
* Description: Stub implementations for Hello Sensor hardware-specific functions
*              This file provides stub implementations for functions that are
*              hardware-specific to the Hello Sensor board.
*
********************************************************************************
* (c) 2025, SmartWatch Firmware Project
*******************************************************************************/

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "hia_log.h"
#include "log_control.h"
/*******************************************************************************
* Variable Definitions
*******************************************************************************/

/* To check if the device has entered pairing mode to connect and bond with a
 * new device */
bool pairing_mode = false;

/*******************************************************************************
* Function Definitions
*******************************************************************************/

/*******************************************************************************//**
* Function Name: app_bt_led_blink
********************************************************************************
* Summary:
* Stub implementation for LED blink functionality
*
* Parameters:
* uint8_t num_of_blinks: Number of times to blink the LED
*
* Return:
* void
*
*******************************************************************************/
void app_bt_led_blink(uint8_t num_of_blinks)
{
    /* Stub: LED blink functionality not implemented for SmartWatch */
    HIA_LOG_INFO("[BT_HW_STUB] LED blink %d times (not implemented)\r\n", num_of_blinks);
}

/* [] END OF FILE */
