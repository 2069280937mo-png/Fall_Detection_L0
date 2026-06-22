#include "hia_register.h"
#include "wifi_service.h"
#include "cJSON.h"
#include "cy_mqtt_api.h"
#include "publisher_task.h"
#include "hia_time.h"
#include "hia_log.h"
#include "log_control.h"
#include "user_data_storage.h"
#include "mqtt_client_config.h"
#include "mqtt_task.h"
#include "hia_aes.h"

#define MQTT_USERDATA_PLAINTEXT_LOG 0

// char tsetServer[8192] = {0};
// // char prodServer[8192] = {0};
// if (mqtt_userdata_read_json(MQTT_USERDATA_OFFSET_TEST_SERVER, tsetServer, sizeof(tsetServer))) {
//         HIA_LOG_INFO("catset_str: %s\n", tsetServer);
//     } else {
//         HIA_LOG_INFO("catset_str read failed\n");
//     }

//     if (mqtt_userdata_read_json(MQTT_USERDATA_OFFSET_PROD_SERVER, prodServer, sizeof(prodServer))) {
//         HIA_LOG_INFO("prodServer: %s\n", prodServer);
//     } else {
//         HIA_LOG_INFO("prodServer read failed\n");
//     }
static bool mqtt_userdata_read_json(uint32_t base_offset, char *out, size_t out_size)
{
    if (out == NULL || out_size == 0) {
        return false;
    }

    out[0] = '\0';

    uint32_t stored_len = 0;
    cy_rslt_t rslt = user_data_read(base_offset, (uint8_t *)&stored_len, sizeof(stored_len));
    if (rslt != CY_RSLT_SUCCESS) {
        return false;
    }

    if (stored_len == 0 || stored_len == 0xFFFFFFFFu) {
        return false;
    }

    if (stored_len > (MQTT_USERDATA_SECTOR_SIZE_BYTES - sizeof(uint32_t))) {
        return false;
    }

    if (stored_len > out_size) {
        return false;
    }

    rslt = user_data_read(base_offset + sizeof(uint32_t), (uint8_t *)out, stored_len);
    if (rslt != CY_RSLT_SUCCESS) {
        out[0] = '\0';
        return false;
    }

    out[out_size - 1] = '\0';
    out[stored_len - 1] = '\0';
    return true;
}

static bool mqtt_userdata_write_json(uint32_t base_offset, cJSON *item)
{
    if (item == NULL) {
        return false;
    }

    char *json_str = cJSON_PrintUnformatted(item);
    if (json_str == NULL) {
        return false;
    }

    size_t json_len = strlen(json_str) + 1;
    if (json_len > (size_t)(MQTT_USERDATA_SECTOR_SIZE_BYTES - sizeof(uint32_t))) {
        free(json_str);
        return false;
    }

#if MQTT_USERDATA_PLAINTEXT_LOG
    HIA_LOG_INFO("[MQTT_USERDATA][WRITE] offset=0x%08lx json=%s\n",
                 (unsigned long)base_offset,
                 json_str);
#endif

    size_t blob_len = sizeof(uint32_t) + json_len;
    uint8_t *blob = (uint8_t *)malloc(blob_len);
    if (blob == NULL) {
        free(json_str);
        return false;
    }

    uint32_t stored_len = (uint32_t)json_len;
    memcpy(blob, &stored_len, sizeof(stored_len));
    memcpy(blob + sizeof(stored_len), json_str, json_len);

    cy_rslt_t rslt = user_data_write(base_offset, blob, blob_len);
    free(blob);
    if (rslt != CY_RSLT_SUCCESS)
    {
        free(json_str);
        return false;
    }

#if MQTT_USERDATA_PLAINTEXT_LOG
    uint32_t rb_len = 0;
    cy_rslt_t rb_rslt = user_data_read(base_offset, (uint8_t *)&rb_len, sizeof(rb_len));
    if (rb_rslt == CY_RSLT_SUCCESS && rb_len > 0 && rb_len != 0xFFFFFFFFu &&
        rb_len <= (MQTT_USERDATA_SECTOR_SIZE_BYTES - sizeof(uint32_t)))
    {
        char *rb = (char *)malloc(rb_len);
        if (rb != NULL)
        {
            rb_rslt = user_data_read(base_offset + sizeof(uint32_t), (uint8_t *)rb, rb_len);
            if (rb_rslt == CY_RSLT_SUCCESS)
            {
                rb[rb_len - 1] = '\0';
                HIA_LOG_INFO("[MQTT_USERDATA][READBACK] offset=0x%08lx json=%s\n",
                             (unsigned long)base_offset,
                             rb);
            }
            else
            {
                HIA_LOG_INFO("[MQTT_USERDATA][READBACK] offset=0x%08lx failed rslt=0x%08lx\n",
                             (unsigned long)base_offset,
                             (unsigned long)rb_rslt);
            }
            free(rb);
        }
    }
    else
    {
        HIA_LOG_INFO("[MQTT_USERDATA][READBACK] offset=0x%08lx failed rslt=0x%08lx\n",
                     (unsigned long)base_offset,
                     (unsigned long)rb_rslt);
    }
#endif

    free(json_str);
    return true;
}

static char *hia_register_encrypt_payload(const char *plaintext)
{
    size_t n;
    size_t blocks;
    size_t out_bin_len;
    size_t out_b64_len;
    char *cipher_b64;
    int ret;

    if (plaintext == NULL) {
        return NULL;
    }
    n = strlen(plaintext);
    blocks = (n / 16U) + 1U;
    out_bin_len = (blocks * 16U);
    out_b64_len = ((out_bin_len + 2U) / 3U) * 4U;

    cipher_b64 = (char *)malloc(out_b64_len + 1U);
    if (cipher_b64 == NULL) {
        return NULL;
    }
    memset(cipher_b64, 0, out_b64_len + 1U);

    ret = hia_aes_encrypt_cbc(plaintext, cipher_b64, out_b64_len + 1U);
    if (ret != 0) {
        free(cipher_b64);
        return NULL;
    }
    return cipher_b64;
}

void hia_register_request(void)
{
    HIA_LOG_INFO("[hia_register_init]: User not registered, requesting registration in progress");

    cJSON *root = cJSON_CreateObject();
    char mac[18];
    hia_service_get_mac(mac);

    cJSON_AddStringToObject(root, "mac", mac);
    cJSON_AddStringToObject(root, "prodKey", WIFI_REGISTER_PROD_KEY);
    cJSON_AddStringToObject(root, "prodSecret", WIFI_REGISTER_PROD_SECRET);

    char *payload = cJSON_PrintUnformatted(root);
    if(payload != NULL)
    {
        HIA_LOG_DEBUG("[hia_register_init] json: %s\n", payload);
        char topic[128];
        snprintf(topic, sizeof(topic), "life/%s/%s/register/report", WIFI_REGISTER_PROD_KEY, mac);
        // cy_rslt_t res = mqtt_publish_message("life/watch/wb3d373763f44ea8a348c10556d04dbb/property/post", payload, CY_MQTT_QOS0, false);
        char *cipher_b64 = hia_register_encrypt_payload(payload);
        if (cipher_b64 != NULL) {
            HIA_LOG_DEBUG("[register_report] topic: %s\n", topic);
            HIA_LOG_DEBUG("[register_report] ciphertext(base64): %s\n", cipher_b64);
            cy_rslt_t res = mqtt_publish_message(topic, cipher_b64, CY_MQTT_QOS0, false);
            (void)res;
            free(cipher_b64);
        } else {
            HIA_LOG_WARNING("[hia_register_init] aes encrypt failed, fallback plaintext publish\n");
            cy_rslt_t res = mqtt_publish_message(topic, payload, CY_MQTT_QOS0, false);
            (void)res;
        }
        free(payload);
    }
    cJSON_Delete(root);

}


void hia_mqttApp_register(cJSON *json)
{
    if (!json) {
        HIA_LOG_WARNING("Invalid parameters: json is NULL\n");
        return;
    }

    char *json_str_to_free = cJSON_Print(json);
    if (json_str_to_free) {
        HIA_LOG_WARNING("JSON payload: %s\n", json_str_to_free);
        free(json_str_to_free);
    }

    cJSON *devId_item = cJSON_GetObjectItem(json, "devId");
 
    char *devId_value = NULL;
    // char time_str[32]; // 
    // time_str[0] = '\0';

    if (devId_item && devId_item->type == cJSON_String && (devId_item->valuestring != NULL)) {
        devId_value = devId_item->valuestring;
        HIA_LOG_INFO(" devId: %s\n", devId_value);
    } else {
        HIA_LOG_WARNING(" 'devId' not found or not a string\n");
    }

    // if (cJSON_IsNumber(time_item)) {
    //     long long time_value = (long long)cJSON_GetNumberValue(time_item);
    //     snprintf(time_str, sizeof(time_str), "%lld", time_value);
    //     os_printf(LM_APP, LL_INFO, "[MQTT][hia_mqttApp_register] time: %s", time_str);
    // } else {
    //     os_printf(LM_APP, LL_ERR, "[MQTT][hia_mqttApp_register] 'time' not found or not a number");
    // }
    if (!devId_value) {
        HIA_LOG_WARNING("'devId' is NULL\n");
        return;
    }
    //д��uid
    bool ret = hia_service_set_uid(devId_value);
    if (!ret) {
        HIA_LOG_ERROR("[MQTT][hia_mqttApp_register] set uid failed\n");
        return;
    }

    HIA_LOG_INFO("[MQTT] hia_mqttApp_register -04\n");
    /*bool stored_test = mqtt_userdata_write_json(MQTT_USERDATA_OFFSET_TEST_SERVER, json);
    bool stored_prod = mqtt_userdata_write_json(MQTT_USERDATA_OFFSET_PROD_SERVER, json);
    if (!stored_test && !stored_prod) {
        HIA_LOG_ERROR("[MQTT][hia_mqttApp_register] store register payload to flash failed\n");
        return;
    }
    if (!stored_test || !stored_prod) {
        HIA_LOG_WARNING("[MQTT][hia_mqttApp_register] store register payload partial: test=%d prod=%d\n",
                        stored_test ? 1 : 0, stored_prod ? 1 : 0);
    }*/
   bool res = mqtt_userdata_write_json(MQTT_USERDATA_OFFSET_SERVER, json);
   if (!res) {
        HIA_LOG_ERROR("[MQTT][hia_mqttApp_register] store register payload to flash failed\n");
        return;
    }

    uint32_t stored_len = 0;
    cy_rslt_t rslt = user_data_read(MQTT_USERDATA_OFFSET_SERVER, (uint8_t *)&stored_len, sizeof(stored_len));
    if (rslt != CY_RSLT_SUCCESS) {
        HIA_LOG_ERROR("[MQTT][hia_mqttApp_register] read register payload header from flash failed\n");
        return;
    }
    if (stored_len == 0 || stored_len == 0xFFFFFFFFu ||
        stored_len > (MQTT_USERDATA_SECTOR_SIZE_BYTES - sizeof(uint32_t))) {
        HIA_LOG_ERROR("[MQTT][hia_mqttApp_register] invalid register payload length=%lu\n", (unsigned long)stored_len);
        return;
    }
    HIA_LOG_INFO("[MQTT][hia_mqttApp_register] register payload stored_len=%lu\n", (unsigned long)stored_len);

//     printf("read_json_buf: %s\n", read_json_buf);
    char uid[39];
    if (hia_service_get_uid_to_NVS(uid)) {
        char topic[64];
        //HIA_LOG_INFO("[MQTT][hia_mqttApp_register] uid: %s\n", uid);
        //HIA_LOG_INFO("[MQTT][hia_mqttApp_register] switching MQTT server to registered config...\n");
        int tlen = snprintf(topic, sizeof(topic), "life/%s/%s/set", WIFI_REGISTER_PROD_KEY, uid);
        if (tlen < 0) tlen = 0;
        if ((size_t)tlen >= sizeof(topic)) tlen = (int)sizeof(topic) - 1;
#if HIA_REGISTER_DISABLE_SWITCH_TO_REGISTERED_SERVER
        HIA_LOG_INFO("[MQTT][hia_mqttApp_register] skip switch to registered server (debug)\n");
#else
        mqtt_request_switch_server(MQTT_BROKER_ADDRESS, (uint16_t)(sizeof(MQTT_BROKER_ADDRESS) - 1),
                                   MQTT_PORT,
                                   MQTT_USERNAME, (uint16_t)(sizeof(MQTT_USERNAME) - 1),
                                   MQTT_PASSWORD, (uint16_t)(sizeof(MQTT_PASSWORD) - 1),
                                   topic, (uint16_t)tlen);
        HIA_LOG_INFO("[MQTT][hia_mqttApp_register] switch request enqueued\n");
#endif
    } else {
        HIA_LOG_ERROR("[MQTT][hia_mqttApp_register] read uid failed\n");
    }

}

void hia_mqttApp_unregister(cJSON *json)
{

    if (!json) {
        //HIA_LOG_INFO("[MQTT][hia_mqttApp_unregister] Invalid parameters: json is NULL\n");
    }

    char *json_str_to_free = cJSON_Print(json);
    if (json_str_to_free) {
        //HIA_LOG_INFO("[MQTT][hia_mqttApp_unregister] JSON payload: %s\n", json_str_to_free);
        free(json_str_to_free);
    }

    bool ret = hia_service_set_uid("00000000000000000000000000000000000000");
    if (!ret) {
        //HIA_LOG_INFO("[MQTT][hia_mqttApp_unregister] set uid failed\n");
        return;
    }
}

