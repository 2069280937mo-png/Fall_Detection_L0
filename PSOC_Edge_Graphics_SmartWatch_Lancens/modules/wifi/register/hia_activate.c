#include "hia_activate.h"
#include "wifi_service.h"
#include "cJSON.h"  
#include "publisher_task.h"
#include "hia_time.h"
#include "cy_wcm.h"
#include "mqtt_task.h"
#include <stdio.h>
#include "hia_log.h"
#include "log_control.h"
void hia_activate_request(void)
{
    HIA_LOG_INFO("[hia_activate_request] start\n");

    if (cy_wcm_is_connected_to_ap() == 0) {
        // hia_serial_send_command_to_mcu(0x07,CMD_WIFI_ACTIVATE,(uint8_t *)PROTOCOL_STATUS_WIFI_CONNECT_ROUTER_TIMEOUT,1);
        HIA_LOG_INFO("[hia_activate_request] wifi is not connected\n");
        return;
    }

    char uid[39] = {0};
    cJSON *msg = cJSON_CreateObject();
    cJSON *data = cJSON_CreateObject();
    cJSON *eventValue = cJSON_CreateObject();

    hia_service_get_uid(uid);
  
    cJSON_AddStringToObject(msg, "cmd", "0x2F");
    cJSON_AddNumberToObject(msg, "time", (double)hia_get_current_time_s());

    cJSON_AddStringToObject(eventValue, "devId", uid);
    cJSON_AddItemToObject(data, "eventValue", eventValue);
    cJSON_AddItemToObject(msg, "data", data);
    
    mqttApp_publish_json(msg);
    cJSON_Delete(msg);
    HIA_LOG_INFO("[hia_activate_request] end\n");
}


void hia_activate_response(cJSON *msg)
{
    HIA_LOG_INFO("[hia_activate_response] start\n");
    
    cJSON *data_item = NULL; 
    cJSON *event_code_item = NULL; 
 
    if (msg == NULL) { 
        HIA_LOG_INFO("[hia][hia_activate_response] msg is NULL\n"); 
        return; 
    } 
 
    data_item = cJSON_GetObjectItem(msg, "data"); 
    if (data_item == NULL) { 
        HIA_LOG_INFO("[hia][hia_activate_response] 'data' item not found\n"); 
        return; 
    } 
 
    event_code_item = cJSON_GetObjectItem(data_item, "eventCode"); 
    if (event_code_item == NULL || event_code_item->type != cJSON_String) { 
        HIA_LOG_INFO("[hia_activate_response] activate fail\n");
        HIA_LOG_INFO("[hia][hia_activate_response] 'eventCode' item not found or not a string\n"); 
        return; 
    } 
 
    const char *eventCode = event_code_item->valuestring; 
 
    if (strcmp(eventCode, "0x13") != 0) { 
        HIA_LOG_INFO("[hia][hia_activate_response] Unknown eventCode: %s\n", eventCode); 
        return; 
    } 
 
    // 激活服务 
    hia_service_set_activate(true); 
    HIA_LOG_INFO("[hia_activate_response] activate success\n");
}
