/*******************************************************************************
* File Name        : lv_port_indev.c
*
* Description      : This file provides implementation of low level input device
*                    driver for LVGL.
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

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "lv_port_indev.h"
#include "lv_indev.h"
#include "lv_indev_private.h"
#include "smartwatch_app.h"
#include "app_state_manager.h"
#include "rtos.h"           /* For rtos_app_state_manager_task_handle */
#include "cy_utils.h"
#include "lv_port_disp.h"
#include "app_logger.h"
#if 1  //defined(MTB_CTP_CST820)
#include "mtb_ctp_cst820.h"
#elif defined(MTB_CTP_FT6146)
#include "mtb_ctp_ft6146.h"
#elif defined(MTB_CTP_FT5406)
#include "mtb_ctp_ft5406.h"
#endif 
#include "cybsp.h"
#include "app_state_manager.h"
#include "log_control.h"

/*******************************************************************************
* Global Variables
*******************************************************************************/
lv_indev_t* indev_touchpad;
volatile int tp_int_counter = 0;

#if defined(MTB_DISPLAY_CO5300)
volatile bool touch_activity = false;
#endif /* MTB_DISPLAY_CO5300 */

#if 1  //defined(MTB_CTP_CST820)
mtb_ctp_cst820_config_t ctp_cst820_cfg =
{
    .scb_inst    = CYBSP_TP_I2C_CONTROL_HW,
    .i2c_context = &i2c_context,          // 使用专用I²C上下文
    .rst_port    = CYBSP_TP_RST_PORT,               // P21[1] - RST引脚
    .int_port    = CYBSP_TP_INT_PORT,               // P21[2] - INT引脚
    .rst_pin     = CYBSP_TP_RST_PIN,                       // P21[1]
    .int_pin     = CYBSP_TP_INT_PIN,                       // P21[2]
    .int_num     = CYBSP_TP_INT_IRQ,   // P21[2] 中断
    .touch_event = false
};
#endif /* MTB_CTP_CST820 */

#if defined(MTB_CTP_FT6146)
mtb_ctp_ft6146_config_t ctp_ft6146_cfg =
{
    .scb_inst    = CYBSP_I2C_CONTROLLER_HW,
    .i2c_context = &i2c_context,
    .rst_port    = CYBSP_DISP_TP_RST_PORT,
    .int_port    = CYBSP_DISP_TP_INT_PORT,
    .rst_pin     = CYBSP_DISP_TP_RST_PIN,
    .int_pin     = CYBSP_DISP_TP_INT_PIN,
    .int_num     = CYBSP_DISP_TP_INT_IRQ,
    .touch_event = false
};
#endif /* MTB_CTP_FT6146 */

#if defined(MTB_CTP_FT5406)
mtb_ctp_ft5406_config_t ctp_ft5406_cfg = {
    .i2c_base    = CYBSP_I2C_CONTROLLER_HW,
    .i2c_context = &i2c_context,

};
#endif  // MTB_CTP_FT5406

void clear_touch_event(void)
{
	ctp_cst820_cfg.touch_event = false;
}

#if 1 //defined(MTB_CTP_CST820)
/*******************************************************************************
* Function Name: mtb_ctp_cst820_interrupt_handler
********************************************************************************
* Summary:
*  Touch panel GPIO interrupt handler to detect touch events on the sensor.
*  When a finger touches on the sensor surface, the INT pin will be pulled high
*  by CST820 and we set the touch_event flag true. This driver function is 
*  overriden to cater application requirements.
*
* Parameters:
*  void
*
* Return:
*  void
*
*******************************************************************************/
void LV_ATTRIBUTE_FAST_MEM mtb_ctp_cst820_interrupt_handler(void)
{
	#if 0  //Empty interrupt_handler, no crash happens
	Cy_GPIO_ClearInterrupt(ctp_cst820_cfg.int_port, ctp_cst820_cfg.int_pin);//brz
	ctp_cst820_cfg.touch_event = true;
    //touch_activity = true;
	#endif
	#if 1
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if (Cy_GPIO_GetInterruptStatus(ctp_cst820_cfg.int_port, ctp_cst820_cfg.int_pin))
    {
		tp_int_counter++;
		//if (tp_int_counter == 1)
		{
			/* ========================================================
			 * DeepSleep 触摸唤醒处理
			 * 当系统处于 DeepSleep 状态时，触摸中断需要唤醒系统
			 * ======================================================== */
			if (active_state == DEEP_SLEEP_STATE)
			{
				// 清除 GPIO 中断标志
				Cy_GPIO_ClearInterrupt(ctp_cst820_cfg.int_port, ctp_cst820_cfg.int_pin);
				
				// 设置触摸事件标志
				ctp_cst820_cfg.touch_event = true;
				touch_activity = true;
				
				// 切换到 HP 模式，触发系统唤醒
				active_state = HIGH_PERFORMANCE_STATE;
				display_active_timeout = true;
				
				// 通知状态管理任务进行状态切换
				extern TaskHandle_t rtos_app_state_manager_task_handle;
				if (rtos_app_state_manager_task_handle != NULL) {
					xTaskNotifyFromISR(rtos_app_state_manager_task_handle, 0, eNoAction, &xHigherPriorityTaskWoken);
				}
				
				//printf("[TOUCH_WAKEUP] DeepSleep touched, waking up to HP mode\n");
				//portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
				return;
			}

#if defined(POWER_MODE_HP_SCREEN_OFF)
			/* ========================================================
			 * HP_SCREEN_OFF 模式触摸亮屏处理
			 * 仅屏幕关闭时，触摸直接亮屏，不切换功耗状态
			 * ======================================================== */
			extern volatile bool screen_off_only;
			extern TimerHandle_t input_inactivity_timer;
			if (screen_off_only && (active_state == HIGH_PERFORMANCE_STATE))
			{
				// 清除 GPIO 中断标志
				Cy_GPIO_ClearInterrupt(ctp_cst820_cfg.int_port, ctp_cst820_cfg.int_pin);
				
				// 设置触摸事件标志
				ctp_cst820_cfg.touch_event = true;
				touch_activity = true;
				
				// 清除屏幕关闭标志
				screen_off_only = false;
				
				// 重置30秒定时器
				if (input_inactivity_timer != NULL) {
					xTimerResetFromISR(input_inactivity_timer, &xHigherPriorityTaskWoken);
				}
				
				// 通知状态管理任务亮屏
				extern TaskHandle_t rtos_app_state_manager_task_handle;
				if (rtos_app_state_manager_task_handle != NULL) {
					xTaskNotifyFromISR(rtos_app_state_manager_task_handle, 0, eNoAction, &xHigherPriorityTaskWoken);
				}
				
				//printf("[SCREEN_ON] HP_SCREEN_OFF mode: touch to turn on screen\n");
				portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
				return;
			}
#endif /* POWER_MODE_HP_SCREEN_OFF */

			ctp_cst820_cfg.touch_event = true;
	        touch_activity = true;

	        #if 0
	        LOG_INFO("interrupt No. %d\n", tp_int_counter);

	        /*Recover from LPM/ULPM, there will be no response to the touch event*/
			if ((ULTRA_LOW_POWER_STATE == active_state)
			                      || (LOW_POWER_STATE == active_state))//brz 20251010
	        {
				LOG_INFO("lp/ulp mode\n");
				//ctp_cst820_cfg.touch_event = false;
				is_no_response_touch = true;
	  		}
			else
			{
				LOG_INFO("hp mode\n");
				is_no_response_touch = false;
			}
	  		#endif
	        xTaskNotifyFromISR(rtos_app_task_handle, 0, eNoAction, &xHigherPriorityTaskWoken);
	        Cy_GPIO_ClearInterrupt(ctp_cst820_cfg.int_port, ctp_cst820_cfg.int_pin);
	        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
	   }

    }
	#endif

}
#endif /* MTB_CTP_CST820 */


#if defined(MTB_CTP_FT6146)
/*******************************************************************************
* Function Name: mtb_ctp_ft6146_interrupt_handler
********************************************************************************
* Summary:
*  Touch panel GPIO interrupt handler to detect touch events on the sensor.
*  When a finger touches on the sensor surface, the INT pin will be pulled high
*  by FT6146 and we set the touch_event flag true. This driver function is 
*  overriden to cater application requirements.
*
* Parameters:
*  void
*
* Return:
*  void
*
*******************************************************************************/
void mtb_ctp_ft6146_interrupt_handler(void)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if (Cy_GPIO_GetInterruptStatus(ctp_ft6146_cfg.int_port, ctp_ft6146_cfg.int_pin))
    {
        ctp_ft6146_cfg.touch_event = true;
        touch_activity = true;

        xTaskNotifyFromISR(rtos_app_task_handle, 0, eNoAction, &xHigherPriorityTaskWoken);
        Cy_GPIO_ClearInterrupt(ctp_ft6146_cfg.int_port, ctp_ft6146_cfg.int_pin);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}
#endif /* MTB_CTP_FT6146 */


/*******************************************************************************
* Function Name: touchpad_init
********************************************************************************
* Summary:
*  Initialization function for touchpad supported by LVGL.
*
* Parameters:
*  void
*
* Return:
*  void
*
*******************************************************************************/
int touchpad_init_ok;
static void touchpad_init(void)
{
	touchpad_init_ok = 0;
    cy_rslt_t result = CY_RSLT_SUCCESS;

#if 1 //defined(MTB_CTP_CST820)
    /* Initialize CST820 touch driver */
    result = cst820_init(&ctp_cst820_cfg);
#elif defined(MTB_CTP_FT6146)
    /* Initialize FT6146-00 touch driver */
    result = mtb_ctp_ft6146_init(&ctp_ft6146_cfg);
#elif defined(MTB_CTP_FT5406)
    result = (cy_rslt_t)mtb_ctp_ft5406_init(&ctp_ft5406_cfg);
#endif
    if (CY_RSLT_SUCCESS != result)
    {
        process_error(result, "Touch driver initialization failed. STOP.");
    }
    else
    {
		touchpad_init_ok = 1;
		LOG_INFO("Touch driver initialization passed.\n");
	}
}


/*******************************************************************************
* Function Name: touchpad_read
********************************************************************************
* Summary:
*  Touchpad read function called by the LVGL library.
*  Here you will find example implementation of input devices supported by
*  LVGL:
*   - Touchpad
*
*   The `..._read()` function are only examples.
*   You should shape them according to your hardware.
*
*
* Parameters:
*  *indev_drv: Pointer to the input driver structure to be registered by LVGL.
*  *data: Pointer to the data buffer holding touch coordinates.
*
* Return:
*  void
*
*******************************************************************************/
LV_ATTRIBUTE_FAST_MEM void touchpad_read(lv_indev_t *indev_drv, lv_indev_data_t *data)
{
	#if 1
    static int touch_x = 0;
    static int touch_y = 0;

    CY_UNUSED_PARAMETER(indev_drv);

    data->state = LV_INDEV_STATE_REL;


#if 1  //defined(MTB_CTP_CST820)
    if (ctp_cst820_cfg.touch_event)
    {
		
		//printf("(CY_RSLT_SUCCESS == cst820_read_xy(&touch_x, &touch_y))\n");
		///////////////////////
        /* Pointer to x and y reversed to align touch screen data to UI. */
        if (CY_RSLT_SUCCESS == cst820_read_xy(&touch_x, &touch_y))
#elif defined(MTB_CTP_FT6146)
    if (ctp_ft6146_cfg.touch_event)
    {
        /* Pointer to x and y reversed to align touch screen data to UI. */
        if (CY_SCB_I2C_SUCCESS == mtb_ctp_ft6146_get_single_touch(&touch_y, &touch_x))
#elif defined(MTB_CTP_FT5406)
        cy_rslt_t result = CY_RSLT_SUCCESS;
        mtb_ctp_touch_event_t touch_event;
        result = (cy_rslt_t)mtb_ctp_ft5406_get_single_touch(&touch_event, &touch_x, &touch_y);
        if ((CY_RSLT_SUCCESS == result) && ((touch_event == MTB_CTP_TOUCH_DOWN) || (touch_event == MTB_CTP_TOUCH_CONTACT)))
#endif
        {
            data->state = LV_INDEV_STATE_PRESSED; //LV_INDEV_STATE_PR;
        }
        
   
#if 1  //defined(MTB_CTP_CST820)    
        ctp_cst820_cfg.touch_event = false;
    }
#elif defined(MTB_CTP_FT6146)
        ctp_ft6146_cfg.touch_event = false;
    }
#endif

    /* Set the last pressed coordinates */
#if 1  //defined(MTB_CTP_CST820)  
    data->point.x = touch_x;  /* X Coordinates subtracted to align touch screen data to UI. */
    data->point.y = touch_y;
    //CST820_INFO(">>> Touch point Postion: X=%d, Y=%d <<<", data->point.x, data->point.y);
#elif defined(MTB_CTP_FT6146)
    data->point.x = MY_DISP_HOR_RES - touch_x;  /* X Coordinates subtracted to align touch screen data to UI. */
    data->point.y = touch_y;
#elif defined(MTB_CTP_FT5406)
    data->point.x = (MY_DISP_HOR_RES - 32 - 1) - touch_x;
    data->point.y = (MY_DISP_VER_RES - 1) - touch_y;
#endif
#else
    data->point.x = 20;  /* X Coordinates subtracted to align touch screen data to UI. */
    data->point.y = 30;
#endif
	
}


/*******************************************************************************
* Function Name: lv_port_indev_init
********************************************************************************
* Summary:
*  Initialization function for input devices supported by LVGL.
*
* Parameters:
*  void
*
* Return:
*  void
*  
*******************************************************************************/
void lv_port_indev_init(void)
{
    /* Initialize your touchpad if you have. */
    touchpad_init();

    /* Register a touchpad input device */
    lv_indev_t * indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, touchpad_read);
    /* Bind input to our display */
    lv_indev_set_display(indev, disp_gpu);
}

/* [] END OF FILE */
