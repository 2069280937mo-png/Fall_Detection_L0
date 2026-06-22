#include "mqtt_app.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "cJSON.h"
#include "aws.h"
#include "hia_nv.h"
#include "wifi_service.h"
#include "subscriber_task.h"
#include "mqtt_task.h"
#include "hia_ota.h"
#include "wifi_task.h"
#include "hia_time.h"
#include "hia_register.h"
#include "hia_activate.h"
#include "hia_aes.h"
#include "hia_log.h"
#include "bq27426.h"
#include "hia_ota_report.h"
#include "mqtt_report.h"
#include "wifi_prov.h"
#include "cycfg_gatt_db.h"
#include "app_bt_event_handler.h"
// #include "core_data_exchange_cm55.h"


static bool mqtt_topic_has_prefix(const char *topic, int topic_len, const char *prefix)
{
    size_t prefix_len;
    if (topic == NULL || prefix == NULL || topic_len <= 0) {
        return false;
    }
    prefix_len = strlen(prefix);
    if ((size_t)topic_len < prefix_len) {
        return false;
    }
    return (strncmp(topic, prefix, prefix_len) == 0);
}

static bool mqtt_is_company_private_topic(const char *topic, int topic_len)
{
    return mqtt_topic_has_prefix(topic, topic_len, "life/");
}

static char *mqtt_dup_payload(const char *payload, int payload_len)
{
    char *buf;
    if (payload == NULL || payload_len <= 0) {
        return NULL;
    }
    buf = (char *)malloc((size_t)payload_len + 1U);
    if (buf == NULL) {
        return NULL;
    }
    memcpy(buf, payload, (size_t)payload_len);
    buf[payload_len] = '\0';
    return buf;
}

static char *mqtt_company_try_decrypt(const char *ciphertext, int ciphertext_len)
{
    size_t b64_len;
    size_t plain_max;
    char *plain;
    const char *p;
    int ret;

    if (ciphertext == NULL || ciphertext_len <= 0) {
        return NULL;
    }

    b64_len = strlen(ciphertext);
    if (b64_len == 0U || (b64_len % 4U) != 0U) {
        return mqtt_dup_payload(ciphertext, ciphertext_len);
    }

    plain_max = ((b64_len / 4U) * 3U) + 3U;
    plain = (char *)malloc(plain_max);
    if (plain == NULL) {
        return NULL;
    }
    memset(plain, 0, plain_max);

    ret = hia_aes_decrypt_cbc(ciphertext, plain, plain_max);
    if (ret != 0) {
        free(plain);
        return mqtt_dup_payload(ciphertext, ciphertext_len);
    }

    p = plain;
    while (*p == ' ' || *p == '\r' || *p == '\n' || *p == '\t') {
        p++;
    }
    if (*p != '{' && *p != '[') {
        free(plain);
        return mqtt_dup_payload(ciphertext, ciphertext_len);
    }

    return plain;
}
static void mqtt_report_power(void)
{
    HIA_LOG_DEBUG("[mqtt_report]mqtt_report power\n");
    char uid[HIA_UID_BUF_LEN];
    // char mac[18];
    // int powerNum = 0; // 剩余电量

    cJSON *root = cJSON_CreateObject();
    if(root == NULL)
    {
        HIA_LOG_ERROR("cJSON_CreateObject failed\n");
        return;
    }

    hia_service_get_uid(uid);
   
    
    cJSON_AddStringToObject(root, "cmd", "0x07");
    cJSON_AddStringToObject(root, "devId", uid);
    cJSON_AddNumberToObject(root, "power", bq27426_get_soc());
    cJSON_AddNumberToObject(root, "time", (double)hia_get_current_time_s());
    cJSON_AddNumberToObject(root, "active", 0);

    if (aws_is_connected())
    {
        char topic[160];
        int n = snprintf(topic, sizeof(topic), "life/%s/%s/property/post", WIFI_REGISTER_PROD_KEY, uid);
        if (n > 0 && (size_t)n < sizeof(topic))
        {
            (void)aws_publish_json(topic, root, CY_MQTT_QOS0);
        }
        cJSON_Delete(root);
        return;
    }
    cJSON_Delete(root);

    HIA_LOG_DEBUG("mqtt_report_power end\n");
}
//订阅绑定结果
void hia_mqttApp_bind_result(cJSON *json)
{
     cJSON *pair = cJSON_GetObjectItem(json, "pair");
        if (pair != NULL && pair->type == cJSON_Number)
        {
            int result = pair->valueint;
            HIA_LOG_INFO("[mqttApp] bind result: pair=%d\n", result);

            // 通过BLE通知App绑定结果
            uint8_t buf[3];
            buf[0] = WIFI_PROV_OPCODE_BIND_RESULT;
            buf[1] = (result == 1) ? 0x00 : 0x01;
            buf[2] = (uint8_t)result;  // 直接透传 pair 值作为 reason

            wiced_bt_gatt_server_send_notification(
                hello_sensor_state.conn_id,
                HDLC_WIFI_PROVISIONING_SERVICE_PROVISIONING_DATA_CHARACTERISTIC_VALUE,
                sizeof(buf), buf, NULL);

            hia_bind_set_pending(false);
        }
}
//订阅解绑结果
void hia_mqttApp_unbind_result(cJSON *json)
{ 
     cJSON *unbinding = cJSON_GetObjectItem(json, "unbinding");
        if (unbinding != NULL && unbinding->type == cJSON_Number)
        {
            int result = unbinding->valueint;
            HIA_LOG_INFO("[mqttApp] unbind result: %d\n", result);

            if (result == 1)
            {
                hia_bind_set_userid("");
            }
            hia_bind_set_pending(false);

            // 通过BLE通知App解绑结果
            uint8_t buf[3];
            buf[0] = WIFI_PROV_OPCODE_UNBIND;
            buf[1] = (result == 1) ? 0x00 : 0x01;
            buf[2] = 0x00;
            wiced_bt_gatt_server_send_notification(
                hello_sensor_state.conn_id,
                HDLC_WIFI_PROVISIONING_SERVICE_PROVISIONING_DATA_CHARACTERISTIC_VALUE,
                sizeof(buf), buf, NULL);
        }
}
void hia_mqttApp_debug(cJSON *json)
{
     if (!json) {
        //HIA_LOG_INFO("[MQTT][hia_mqttApp_debug] Invalid parameters: json is NULL\n");
        return;
    }

    // char *json_str_to_free = cJSON_Print(json);
    // if (json_str_to_free) {
    //     //HIA_LOG_INFO("[MQTT][hia_mqttApp_debug] JSON payload: %s\n", json_str_to_free);
    //     free(json_str_to_free);
    // }
    //HIA_LOG_INFO("[MQTT][hia_mqttApp_debug]network is connected: %d\n", hia_get_network_is_connected());
    // char ip[16];
    // if (hia_get_ip_to_network(ip)) {
    //     //HIA_LOG_INFO("[MQTT][hia_mqttApp_debug]ip: %s\n", ip);
    // } else {
    //     //HIA_LOG_INFO("[MQTT][hia_mqttApp_debug]get ip failed\n");
    // }

    // long long ts = 0;
    // if (!hia_time_fetch_network_epoch_ms(&ts))
    // {
    //     ts = hia_get_current_time_ms();
    // }
    // unsigned long sec = (unsigned long)(ts / 1000LL);
    // unsigned long ms = (unsigned long)(ts % 1000LL);
    // //HIA_LOG_INFO("[MQTT][hia_mqttApp_debug]time_ms: %lu%03lu\n", sec, ms);

    //hia_service_set_uid("00000000000000000000000000000000000000");

}

static void mqtt_common_handle_json(cJSON *json)
{
    cJSON *cmd;
    if (json == NULL) {
        return;
    }

    HIA_LOG_DEBUG("JSON payload: %s\n", cJSON_Print(json));

    cmd = cJSON_GetObjectItem(json, "cmd");
    if (cmd == NULL || cmd->type != cJSON_String) {
        cJSON *devId_item = cJSON_GetObjectItem(json, "devId");
        if (devId_item && devId_item->type == cJSON_String && (devId_item->valuestring != NULL)) {
            HIA_LOG_INFO("[mqttApp_msg_handle] devId only payload detected\n");
            hia_mqttApp_register(json);
            return;
        }
        HIA_LOG_INFO("\n[mqttApp_msg_handle] cmd is not a string or does not exist!");
        return;
    }
    HIA_LOG_INFO("[mqttApp_msg_handle] cmd: %s\n", cmd->valuestring);
 
    if (strcmp(cmd->valuestring, "0x00") == 0) {
        HIA_LOG_INFO("[mqttApp_msg_handle] DEBUG cmd: %s\n", cmd->valuestring);
        hia_mqttApp_debug(json);
    } else if (strcmp(cmd->valuestring, "0x2E") == 0) {
        hia_mqttApp_register(json);
    } else if (strcmp(cmd->valuestring, "0x2D") == 0) {
        hia_mqttApp_unregister(json);
    } else if (strcmp(cmd->valuestring, "0x2F") == 0) {
        hia_activate_response(json);
    } else if (strcmp(cmd->valuestring, "0x1E") == 0) {
        bool res = hia_update_remote_upgrade(json);
        if(!res)
        {
            hia_ota_send_event_ui(OTA_UI_EVENT_CHECK_FAILED, 0);
        }
    } else if (strcmp(cmd->valuestring, "0x07") == 0) {//电量
        mqtt_report_power();
    } else if (strcmp(cmd->valuestring, "0xAA") == 0) {//绑定结果
        hia_mqttApp_bind_result(json);
    } else if (strcmp(cmd->valuestring, "0xC5") == 0) {//解绑结果
        //领导说暂时不需要设备处理这个
        // hia_mqttApp_unbind_result(json);
    }
    // else if (strcmp(cmd->valuestring, "0x60") == 0) {
    //     HIA_LOG_INFO("[mqttApp_msg_handle] cmd=0x60 request HR measurement\n");
    //     if (!core_data_exchange_cm55_is_connected())
    //     {
    //         HIA_LOG_WARNING("[mqttApp_msg_handle] IPC not connected, cannot start HR measurement\n");
    //         return;
    //     }
    //     cy_rslt_t r = core_data_exchange_cm55_send_ppg_control(PPG_CMD_START_HR);
    //     HIA_LOG_INFO("[mqttApp_msg_handle] send PPG_CMD_START_HR rslt=0x%08lx\n", (unsigned long)r);
    // } 
    // else if (strcmp(cmd->valuestring, "0x61") == 0) {//App触发血氧采集
    //     HIA_LOG_INFO("[mqttApp_msg_handle] cmd=0x61 request SpO2 measurement\n");
    //     if (!core_data_exchange_cm55_is_connected())
    //     {
    //         HIA_LOG_WARNING("[mqttApp_msg_handle] IPC not connected, cannot start SpO2 measurement\n");
    //         return;
    //     }
    //     cy_rslt_t r = core_data_exchange_cm55_send_ppg_control(PPG_CMD_START_SPO2);
    //     HIA_LOG_INFO("[mqttApp_msg_handle] send PPG_CMD_START_SPO2 rslt=0x%08lx\n", (unsigned long)r);
    // } else if (strcmp(cmd->valuestring, "0x62") == 0) {//App召测当天步数
    //     HIA_LOG_INFO("[mqttApp_msg_handle] cmd=0x62 request today's steps\n");
    //     HIA_LOG_INFO("[mqttApp_msg_handle] TODO(sensor): call step sensor measure/sync API provided by sensor team\n");
    // } else if (strcmp(cmd->valuestring, "0x63") == 0) {//App召测当天睡眠
    //     HIA_LOG_INFO("[mqttApp_msg_handle] cmd=0x63 request today's sleep data\n");
    //     HIA_LOG_INFO("[mqttApp_msg_handle] TODO(sensor): call sleep sensor measure/sync API provided by sensor team\n");
    // } 
    else {
        HIA_LOG_ERROR("[mqttApp_msg_handle] Unknown cmd: %s\n", cmd->valuestring);
    }
}

static void mqtt_company_msg_handle(const char *topic, int topic_len, const char *payload, int payload_len)
{
    char *cipher_in;
    char *plain;
    cJSON *json;

    cipher_in = mqtt_dup_payload(payload, payload_len);
    if (cipher_in == NULL) {
        return;
    }

    if (topic != NULL && topic_len >= 8) {
        if (strncmp(topic + (size_t)topic_len - 8U, "register", 8U) == 0) {
            HIA_LOG_INFO("[register] received payload: %.*s\n", payload_len, payload);
        }
    }

    plain = mqtt_company_try_decrypt(cipher_in, (int)strlen(cipher_in));
    free(cipher_in);
    if (plain == NULL) {
        return;
    }

    if (topic != NULL && topic_len >= 8) {
        if (strncmp(topic + (size_t)topic_len - 8U, "register", 8U) == 0) {
            HIA_LOG_DEBUG("[register] decrypted payload: %s\n", plain);
        }
    }

    json = cJSON_Parse(plain);
    if (json == NULL) {
        const char *ep = cJSON_GetErrorPtr();
        if (ep != NULL) {
            HIA_LOG_INFO("[mqttApp_msg_handle]: JSON parse error near: %s\n", ep);
        } else {
            HIA_LOG_INFO("[mqttApp_msg_handle]: JSON parse failed\n");
        }
        free(plain);
        return;
    }

    mqtt_common_handle_json(json);

    cJSON_Delete(json);
    free(plain);
}

static void mqtt_aws_msg_handle(const char *topic, int topic_len, const char *payload, int payload_len)
{
    char *buf;
    cJSON *json;

    (void)topic;
    (void)topic_len;

    buf = mqtt_dup_payload(payload, payload_len);
    if (buf == NULL) {
        return;
    }

    json = cJSON_Parse(buf);
    if (json == NULL) {
        const char *ep = cJSON_GetErrorPtr();
        if (ep != NULL) {
            HIA_LOG_INFO("[mqttApp_msg_handle]: JSON parse error near: %s\n", ep);
        } else {
            HIA_LOG_INFO("[mqttApp_msg_handle]: JSON parse failed\n");
        }
        free(buf);
        return;
    }

    mqtt_common_handle_json(json);

    cJSON_Delete(json);
    free(buf);
}


// void hia_mqttApp_register(cJSON *json)
// {
//     if (!json) {
//         //HIA_LOG_INFO("[MQTT][hia_mqttApp_register] Invalid parameters: json is NULL\n");
//         return;
//     }

//     char *json_str_to_free = cJSON_Print(json);
//     if (json_str_to_free) {
//         //HIA_LOG_INFO("[MQTT][hia_mqttApp_register] JSON payload: %s\n", json_str_to_free);
//         free(json_str_to_free);
//     }

//     cJSON *devId_item = cJSON_GetObjectItem(json, "devId");
 
//     char *devId_value = NULL;
//     // char time_str[32]; // 足够存储一个64位整数的字符串表示
//     // time_str[0] = '\0';

//     if (devId_item && devId_item->type == cJSON_String && (devId_item->valuestring != NULL)) {
//         devId_value = devId_item->valuestring;
//         //HIA_LOG_INFO("[MQTT][hia_mqttApp_register] devId: %s\n", devId_value);
//     } else {
//         //HIA_LOG_INFO("[MQTT][hia_mqttApp_register] 'devId' not found or not a string\n");
//     }

//     // if (cJSON_IsNumber(time_item)) {
//     //     long long time_value = (long long)cJSON_GetNumberValue(time_item);
//     //     snprintf(time_str, sizeof(time_str), "%lld", time_value);
//     //     os_printf(LM_APP, LL_INFO, "[MQTT][hia_mqttApp_register] time: %s", time_str);
//     // } else {
//     //     os_printf(LM_APP, LL_ERR, "[MQTT][hia_mqttApp_register] 'time' not found or not a number");
//     // }

//     if (!devId_value) {
//         //HIA_LOG_INFO("[MQTT][hia_mqttApp_register] 'devId' is NULL\n");
//         return;
//     }

//     bool ret = hia_service_set_uid(devId_value);
//     if (!ret) {
//         //HIA_LOG_INFO("[MQTT][hia_mqttApp_register] set uid failed\n");
//         return;
//     }

//     char uid[39];
//     if (hia_service_get_uid_to_NVS(uid)) {
//         //HIA_LOG_INFO("[MQTT][hia_mqttApp_register] uid: %s\n", uid);
//         //HIA_LOG_INFO("[MQTT][hia_mqttApp_register] switching MQTT server to registered config...\n");
//         char topic[64];
//         int tlen = snprintf(topic, sizeof(topic), "life/%s/%s/set", WIFI_REGISTER_PROD_KEY, uid);
//         if (tlen < 0) tlen = 0;
//         if ((size_t)tlen >= sizeof(topic)) tlen = (int)sizeof(topic) - 1;
//         mqtt_request_switch_server(MQTT_BROKER_ADDRESS, (uint16_t)(sizeof(MQTT_BROKER_ADDRESS) - 1),
//                                    MQTT_PORT,
//                                    MQTT_USERNAME, (uint16_t)(sizeof(MQTT_USERNAME) - 1),
//                                    MQTT_PASSWORD, (uint16_t)(sizeof(MQTT_PASSWORD) - 1),
//                                    topic, (uint16_t)tlen);
//         //HIA_LOG_INFO("[MQTT][hia_mqttApp_register] switch request enqueued\n");
//     } else {
//         //HIA_LOG_INFO("[MQTT][hia_mqttApp_register] read uid failed\n");
//     }

// }

// void hia_mqttApp_unregister(cJSON *json)
// {

//     if (!json) {
//         //HIA_LOG_INFO("[MQTT][hia_mqttApp_unregister] Invalid parameters: json is NULL\n");
//         return;
//     }

//     char *json_str_to_free = cJSON_Print(json);
//     if (json_str_to_free) {
//         //HIA_LOG_INFO("[MQTT][hia_mqttApp_unregister] JSON payload: %s\n", json_str_to_free);
//         free(json_str_to_free);
//     }

//     bool ret = hia_service_set_uid("00000000000000000000000000000000000000");
//     if (!ret) {
//         //HIA_LOG_INFO("[MQTT][hia_mqttApp_unregister] set uid failed\n");
//         return;
//     }
// }

void mqttApp_msg_handle(const char *topic, int topic_len, const char *payload, int payload_len)
{
    if (topic == NULL) {
        HIA_LOG_INFO("[mqttApp_msg_handle]: topic is NULL\n");
        return;
    }
    if (payload == NULL || payload_len <= 0) {
        HIA_LOG_INFO("[mqttApp_msg_handle]: payload is NULL\n");
        return;
    }

    HIA_LOG_DEBUG("payload_len=%d payload=%.*s\n", payload_len, payload_len, payload);

    if (mqtt_is_company_private_topic(topic, topic_len)) {
        mqtt_company_msg_handle(topic, topic_len, payload, payload_len);
    } else {
        mqtt_aws_msg_handle(topic, topic_len, payload, payload_len);
    }
}
