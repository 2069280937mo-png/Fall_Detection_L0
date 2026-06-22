/*******************************************************************************
 * @file        motor_vibrator_app_cm33ns.c
 * @brief       Motor vibrator application implementation (CM33-NS dedicated version)
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-03-11
 *
 * @details     This file implements the motor vibrator application functions
 *              for CM33-NS core. It provides initialization and startup vibration
 *              functionality for the vibration motor control.
 * @note        This module is controlled by ENABLE_MOTOR_VIBRATOR_cm33ns macro in main.h
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-03-11    liangxiaohu     1.0.0     Initial creation, separated from main.c
 * @endverbatim
 ******************************************************************************/

/*******************************************************************************
 * Header Files
 ******************************************************************************/
#include <stdio.h>
#include "main.h"
#include "motor_vibrator_app_cm33ns.h"
#include "log_control_cm33ns.h"

#if ENABLE_MOTOR_VIBRATOR_cm33ns
#include "motor_vibrator.h"
#endif

/*******************************************************************************
 * Function Definitions
 ******************************************************************************/

/**
 * @fn          cy_rslt_t motor_vibrator_app_init(void)
 *******************************************************************************
 * @brief       Initialize motor vibrator module and perform startup vibration
 * @details     This function performs the following operations:
 *              1. Initialize motor vibrator GPIO using motor_vibrator_init()
 *              2. Print initialization status message
 *              3. Start vibration with auto-stop using motor_vibrator_start_with_auto_stop()
 *              The vibration will automatically stop after MOTOR_VIBRATOR_AUTO_STOP_DELAY_MS
 *              (default 500ms as defined in main.h)
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : Initialization and startup vibration successful
 *              - CY_RSLT_TYPE_ERROR : Initialization or startup vibration failed
 * @note        Only compiled when ENABLE_MOTOR_VIBRATOR_cm33ns=1
 *              This is a non-blocking function that returns immediately after
 *              starting the vibration (the auto-stop is handled by timer)
 * @see         motor_vibrator.h, motor_vibrator_init(), motor_vibrator_start_with_auto_stop()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-11
 *******************************************************************************/
cy_rslt_t motor_vibrator_app_init(void)
{
#if ENABLE_MOTOR_VIBRATOR_cm33ns
    motor_vibrator_result_t result;

    /* Initialize motor vibrator GPIO */
    result = motor_vibrator_init();
    if (MOTOR_VIBRATOR_SUCCESS != result)
    {
        LOG_ERROR_CM33NS("[CM33-NS][MOTOR] Init fail:%d\r\n", result);
        return CY_RSLT_TYPE_ERROR;
    }

    LOG_INFO_CM33NS("[CM33-NS][MOTOR] OK, vibe %dms\r\n", MOTOR_VIBRATOR_AUTO_STOP_DELAY_MS);

    /* Start vibration with auto-stop */
    result = motor_vibrator_start_with_auto_stop();
    if (MOTOR_VIBRATOR_SUCCESS != result)
    {
        LOG_ERROR_CM33NS("[CM33-NS][MOTOR] Start fail:%d\r\n", result);
        return CY_RSLT_TYPE_ERROR;
    }

    return CY_RSLT_SUCCESS;
#else
    return CY_RSLT_SUCCESS;
#endif /* ENABLE_MOTOR_VIBRATOR_cm33ns */
}

/* [] END OF FILE */
