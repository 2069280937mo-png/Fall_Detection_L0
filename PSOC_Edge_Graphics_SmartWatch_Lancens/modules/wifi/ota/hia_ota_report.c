#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "hia_ota_report.h"
#include "cJSON.h"  // JSON解析库
#include "wifi_service.h"
#include "hia_time.h"
#include "hia_register.h"
#include "mqtt_client_config.h"
#include "aws.h"
#include "hia_log.h"
#include "log_control.h"
#include "hia_ota.h"
#include "wifi_ui.h"

void hia_ota_report_init(void)
{
    HIA_LOG_INFO("[hia_ota_report_init] start\n");
    
    // HIA_LOG_INFO("[hia_ota_report_init] end\n");
}

// 发送事件给mqtt服务
bool hia_ota_report_send(OTA_REPORT_NAME event_type, const report_info_t report_info)
{
    //report_t pdata = &reportData;
    // HIA_LOG_DEBUG("[hia_ota_report_send] event_type: %d\n", event_type);
    // 构建JSON字符串
    cJSON* msg = cJSON_CreateObject();

    cJSON_AddNumberToObject(msg, "time", (double)hia_get_current_time_s());

    //uid
    char uid[39] = {0};
    hia_service_get_uid(uid);
    cJSON_AddStringToObject(msg, "devld", uid);

    //mac
    char mac[32] = {0};
    hia_service_get_mac(mac);
    // cJSON_AddStringToObject(msg, "mac", mac);

    //class_name
    cJSON_AddStringToObject(msg, "class_name", "ota");

    switch(event_type)
    {
        case OTA_REPORT_NAME_STRATEGY://下载策略
            cJSON_AddStringToObject(msg, "event_name", "strategy");
            // strategy
            cJSON_AddNumberToObject(msg, "fw_size", report_info->fw_size);
            cJSON_AddStringToObject(msg, "fw_url", report_info->fw_url);
            cJSON_AddStringToObject(msg, "fw_module", report_info->fw_module);
            cJSON_AddStringToObject(msg, "fw_checksum", report_info->fw_checksum);
            cJSON_AddStringToObject(msg, "fw_version", report_info->fw_version);
            cJSON_AddStringToObject(msg, "old_version", "1.0.0");

            //设置event_id,mac+事件结合,确保唯一性
            // char event_id[64] = {0};
            // snprintf(event_id, sizeof(event_id), "%s_%llu", mac, (unsigned long long)time);
            // hia_ota_report_set_event_id(event_id);

            break;
        case OTA_REPORT_NAME_DOWNLOAD_START://下载开始/下载中
            cJSON_AddStringToObject(msg, "event_name", "download_start");
            cJSON_AddNumberToObject(msg, "active", hia_ota_get_update_mode());
            break;
        case OTA_REPORT_NAME_DOWNLOAD_STATUS://下载结果
            cJSON_AddStringToObject(msg, "event_name", "download_status");
            cJSON_AddNumberToObject(msg, "active", hia_ota_get_update_mode());
            cJSON_AddStringToObject(msg, "status", report_info->download_status);
            if(strcmp(report_info->download_status, "failed") == 0)
            {
                cJSON_AddStringToObject(msg, "failed_code", report_info->download_failed_code);
            }
            break;
        case OTA_REPORT_NAME_DOWNLOAD_PROGRESS://下载中（进度上报）
            cJSON_AddStringToObject(msg, "event_name", "download_progress");
            cJSON_AddStringToObject(msg, "progress", report_info->progress);
            break;
        case OTA_REPORT_NAME_INSTALL_START://安装开始/安装中
            cJSON_AddStringToObject(msg, "event_name", "install_start");
            break;
        case OTA_REPORT_NAME_INSTALL_STATUS://安装结果
            cJSON_AddStringToObject(msg, "event_name", "install_status");
            cJSON_AddStringToObject(msg, "status", report_info->install_status);
            if(strcmp(report_info->install_status, "failed") == 0)
            {
                cJSON_AddStringToObject(msg, "failed_code", report_info->install_failed_code);
            }
            break;
        default:
           //cJSON_AddStringToObject(msg, "event_name", "unknown");
            HIA_LOG_WARNING("unknown event");
            return false;
    }

    // 上报事件ID
    if (!aws_is_connected())
    {
        cJSON_Delete(msg);
        return false;
    }

    char topic[128];
    snprintf(topic, sizeof(topic), "life/%s/%s/command/back", WIFI_REGISTER_PROD_KEY, uid);
    (void)aws_publish_json(topic, msg, CY_MQTT_QOS1);
    cJSON_Delete(msg);

    return true;
}


// 发送事件给UI
void hia_ota_send_event_ui(OTA_UI_EVENT event, int progress)
{
    // switch(event)
    // {
    //     case OTA_UI_EVENT_IDLE:
    //         HIA_LOG_DEBUG("[hia_ota_send_event_ui] OTA_UI_EVENT_IDLE\n");
    //         break;
    //     case OTA_UI_EVENT_CHECKING:
    //         HIA_LOG_DEBUG("[hia_ota_send_event_ui] OTA_UI_EVENT_CHECKING\n");
    //         break;
    //     case OTA_UI_EVENT_CHECK_FAILED:
    //         HIA_LOG_DEBUG("[hia_ota_send_event_ui] OTA_UI_EVENT_CHECK_FAILED\n");
    //         break;
    //     case OTA_UI_EVENT_DOWNLOADING:
    //         HIA_LOG_DEBUG("[hia_ota_send_event_ui] OTA_UI_EVENT_DOWNLOADING\n");
    //         HIA_LOG_DEBUG("[hia_ota_send_event_ui] download progress: %d\n", progress);
    //         break;
    //     case OTA_UI_EVENT_DOWNLOAD_FAILED:
    //         HIA_LOG_DEBUG("[hia_ota_send_event_ui] OTA_UI_EVENT_DOWNLOAD_FAILED\n");
    //         break;
    //     case OTA_UI_EVENT_DOWNLOAD_SUCCESS:
    //         HIA_LOG_DEBUG("[hia_ota_send_event_ui] OTA_UI_EVENT_DOWNLOAD_SUCCESS\n");
    //         break;
    //     case OTA_UI_EVENT_INSTALLING:
    //         HIA_LOG_DEBUG("[hia_ota_send_event_ui] OTA_UI_EVENT_INSTALLING\n");
    //         break;
    //     default:
    //         HIA_LOG_WARNING("unknown event");
    //         break;
    // }

    hia_interface_ota_event_callback(event, progress);
}