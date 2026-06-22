/*******************************************************************************
 * @file        motor_vibrator_app_cm33ns.h
 * @brief       Motor vibrator application header file (CM33-NS dedicated version)
 * @author      liangxiaohu
 * @version     1.0.0
 * @date        2026-03-11
 *
 * @details     This header file defines the motor vibrator application interface
 *              for CM33-NS core. It provides initialization and control functions
 *              for the vibration motor.
 * @note        This module is controlled by ENABLE_MOTOR_VIBRATOR_cm33ns macro
 * @copyright   SPDX-License-Identifier: Apache-2.0
 * @par         Change Log
 * @verbatim
 *  Date          Author          Version   Description
 * ------------- --------------- --------- -------------------------------------
 *  2026-03-11    liangxiaohu     1.0.0     Initial creation for CM33-NS
 * @endverbatim
 ******************************************************************************/

#ifndef MOTOR_VIBRATOR_APP_CM33NS_H_
#define MOTOR_VIBRATOR_APP_CM33NS_H_

#include "cy_result.h"
#include "main.h"

#if defined(__cplusplus)
extern "C" {
#endif

/*******************************************************************************
 *                          Function Prototypes
 ******************************************************************************/

/**
 * @brief       Initialize motor vibrator module (CM33-NS dedicated version)
 * @details     This function initializes the motor vibrator GPIO and performs
 *              a startup vibration with auto-stop after MOTOR_VIBRATOR_AUTO_STOP_DELAY_MS.
 *              The vibration duration is defined in main.h (default 500ms).
 * @return      cy_rslt_t
 *              - CY_RSLT_SUCCESS : Initialization successful
 *              - CY_RSLT_TYPE_ERROR : Initialization failed
 * @note        Only compiled when ENABLE_MOTOR_VIBRATOR_cm33ns=1
 *              The motor vibrator module must be initialized before use
 * @see         motor_vibrator.h, motor_vibrator_init(), motor_vibrator_start_with_auto_stop()
 * @since       v1.0.0
 * @author      liangxiaohu
 * @date        2026-03-11
 */
cy_rslt_t motor_vibrator_app_init(void);

#if defined(__cplusplus)
}
#endif

#endif /* MOTOR_VIBRATOR_APP_CM33NS_H_ */

/* [] END OF FILE */
