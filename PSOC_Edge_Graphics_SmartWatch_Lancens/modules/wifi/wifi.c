#include "wifi.h"
#include "cy_result.h"
#include "stdio.h"
#include "mtb_hal_sdio.h"
#include "cy_sd_host.h"
#include "wifi_hardware.h"
#include "mqtt_task.h"
#include "wifi_service.h"
#include "hia_nv.h"
#include "hia_ota.h"
//#include "wifi_monitor.h"
#include "wifi_low_power.h"
#include "wifi_manager.h"
#include "hia_log.h"
#include "log_control.h"
#include "ota_task.h"
#include "scan_task.h"
#include "hia_aes.h"
#include "aws.h"
#include "flash_manager.h"
#include "user_data_storage.h"

/* OTA storage api */
#include "cy_log.h"
#include "wifi_Provision.h"
#define APP_TASK_NAME                       ("OTA HTTP")
#define APP_TASK_STACK_SIZE                 (1024 * 2)
#define APP_TASK_PRIORITY                   (configMAX_PRIORITIES - 4)

void wifi_init(void)
{
    // HIA_LOG_INFO("wifi_init start22222222222\n");
    //HIA_LOG_DEBUG("[HeapSize] Heap after entry: %u\n", xPortGetFreeHeapSize());
    
    // 初始化KV存储，必须在任何硬件初始化之前，防止硬件初始化触发的回调访问NVS导致崩溃
    app_kv_store_init();
    //HIA_LOG_DEBUG("[HeapSize] Heap after app_kv_store_init: %u\n", xPortGetFreeHeapSize());
    
    /*初始化硬件服务，必须先于其他服务初始化********************************************************************* */ 
    wifi_hardware_init();
    //HIA_LOG_DEBUG("[HeapSize] Heap after wifi_hardware_init: %u\n", xPortGetFreeHeapSize());
    





    
    /* 初始化用户数据存储系统********************************************************************* */
    user_data_init();

    /* 公共服务，必须先于其他服务初始化********************************************************************* */
    hia_service_init();
    //HIA_LOG_DEBUG("[HeapSize] Heap after hia_service_init: %u\n", xPortGetFreeHeapSize());
    
    //扫描服务的初始化，必须在wifi_manager_init之前，因为wifi_manager_init会触发扫描
    scan_service_init();
    //HIA_LOG_DEBUG("[HeapSize] Heap after scan_service_init: %u\n", xPortGetFreeHeapSize());
    
    /* 初始化 Wi-Fi Manager（仅初始化，不主动连接） */
    wifi_manager_init();

    aws_init();
    //HIA_LOG_DEBUG("[HeapSize] Heap after wifi_manager_init: %u\n", xPortGetFreeHeapSize());
    
    hia_aes_init();//aes初始化，必须在mqtt初始化之前，因为mqtt服务订阅与发送的消息会依赖aes加解密
    




    /* 应用代码，放在最后加载********************************************************************* */ 
    //mqtt
    mqtt_task_init();
    //HIA_LOG_DEBUG("[HeapSize] Heap after mqtt_task_init: %u\n", xPortGetFreeHeapSize());
  
    Cy_SysLib_Delay(10);
        
    // 初始化OTA应用
    hia_ota_init();
    //HIA_LOG_DEBUG("[HeapSize] Heap after hia_ota_init: %u\n", xPortGetFreeHeapSize());

    // 初始化OTA服务任务
    ota_task_init();
    //HIA_LOG_DEBUG("[HeapSize] Heap after ota_task_init: %u\n", xPortGetFreeHeapSize());

    // 初始化低功耗模式服务
    // wifi_low_power_init();
    //HIA_LOG_DEBUG("[HeapSize] Heap after wifi_low_power_init: %u\n", xPortGetFreeHeapSize());

    HIA_LOG_INFO("wifi_init end\n");

    //hia_aes_demo_run();
}



