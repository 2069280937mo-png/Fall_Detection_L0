// #include "bt.h"
// #include "app_bt_event_handler.h"
// #include "app_bt_gatt_handler.h"
// #include "app_bt_bonding.h"
// #include "app_bt_utils.h"
// // #include "cycfg_bt_settings.h"
// // #include "wiced_bt_dev.h"
// // #include <FreeRTOS.h>
// // #include <task.h>
// // #include "mtb_hal.h"
// // #include "cycfg_peripherals.h"
// // #include "wiced_bt_stack.h"
// // #include "wiced_bt_dev.h"
// // #include "wiced_bt_ble.h"
// // #include "cybsp_bt_config.h"
// // #include "cycfg_bt_settings.h"

#include "cybsp.h"
#include "cy_pdl.h"
#include "cy_time.h"
#include "retarget_io_init.h"
#include "cyabs_rtos.h"
#include "cyabs_rtos_impl.h"
#include "wifi.h"
#include "cy_log.h"
#include "cy_ota_api.h"
#include <FreeRTOS.h>
#include <task.h>
#include <stdio.h>
#include "mqtt_task.h"
#include "cycfg_peripherals.h"
#include "wiced_bt_stack.h"
#include "wiced_bt_dev.h"
#include "wiced_bt_ble.h"
#include "cybsp_bt_config.h"
#include "cycfg_bt_settings.h"
#include "mtb_kvstore.h"
#include "app_bt_event_handler.h"
#include "app_bt_gatt_handler.h"
#include "app_bt_utils.h"
#include "app_bt_bonding.h"
#include "bt.h"

static void handle_app_error_local(void)
{
    /* Disable all interrupts */
    __disable_irq();
    /* Hang forever */
    while(1);
}


void bt_init(){
    wiced_result_t wiced_result;

    /* 蓝牙芯片硬件复位序列 */
    /* 先配置引脚 */
    Cy_GPIO_SetHSIOM(CYBSP_BT_POWER_PORT, CYBSP_BT_POWER_PIN, HSIOM_SEL_GPIO);
    Cy_GPIO_SetDrivemode(CYBSP_BT_POWER_PORT, CYBSP_BT_POWER_PIN, CY_GPIO_DM_STRONG_IN_OFF);

    /* 拉低复位 500ms */
    Cy_GPIO_Write(CYBSP_BT_POWER_PORT, CYBSP_BT_POWER_PIN, 0);
    Cy_SysLib_Delay(500); 

    /* 拉高启动，等待 200ms 让芯片就绪 */
    Cy_GPIO_Write(CYBSP_BT_POWER_PORT, CYBSP_BT_POWER_PIN, 1);
    Cy_SysLib_Delay(200);
    
    mtb_hal_syspm_lock_deepsleep();
    printf("lock_deepsleep\n");
  
    /* Register call back and configuration with stack */
    wiced_result = wiced_bt_stack_init(app_bt_management_callback,
                                       &cy_bt_cfg_settings);
          /* Check if stack initialization was successful */
    if(WICED_BT_SUCCESS == wiced_result)
    {
        printf("Bluetooth Stack Initialization Successful \n");
    }
    else
    {
        printf("Bluetooth Stack Initialization failed!! \n");
        handle_app_error();
    }                      

    
}
