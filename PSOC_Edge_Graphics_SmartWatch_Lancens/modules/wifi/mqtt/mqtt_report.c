
#include "mqtt_app.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include "cJSON.h"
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
#include "healthwatch_version.h"
#include "publisher_task.h"

#include "mqtt_report.h"
#include "aws.h"
#include "hia_register.h"
#include "bq27426.h"
#include "hia_ota_report.h"
#include "device_info.h"
#include "health_data_reader_cm55.h"
#include "step_history_reader_cm55.h"


static TimerHandle_t mqtt_report_timer = NULL;

#define MQTT_REPORT_TASK_STACK_SIZE  2048U
#define MQTT_REPORT_TASK_PRIORITY    2U
#define MQTT_REPORT_DELAY_MS         200U
#define REPORT_BATCH_SIZE            30

#define MQTT_REPORT_NOTIFY_RUN       (1U << 0)
#define MQTT_REPORT_NOTIFY_STOP      (1U << 1)

static TaskHandle_t mqtt_report_task_handle = NULL;
//上报恢复出厂设置
void hia_report_factory_reset(void){
    HIA_LOG_DEBUG("[mqtt_report]mqtt_report factoryReset\n");
    char uid[HIA_UID_BUF_LEN];
    // char mac[18];
    // int powerNum = 0; // 剩余电量
    uint64_t time_val = 0; // 时间戳

    cJSON *root = cJSON_CreateObject();
    if(root == NULL)
    {
        HIA_LOG_ERROR("cJSON_CreateObject failed\n");
        return;
    }

    hia_service_get_uid(uid);
    // hia_service_get_mac(mac);
    time_val = (uint64_t)hia_get_current_time_s();

    // 获取电量
    //int powerNum= hia_nv_get_power_num();
    // if(powerNum < 0 || powerNum > 100)
    // {
    //     HIA_LOG_ERROR("powerNum is invalid, powerNum = %d\n", powerNum);
    //     return;
    // }
    
    cJSON_AddStringToObject(root, "cmd", "0xC4");
    cJSON_AddStringToObject(root, "devId", uid);
    cJSON_AddNumberToObject(root, "time", (double)time_val);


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
void hia_update_request(void)
{
    HIA_LOG_INFO("[OTA] ota request start\n");
    if (!aws_is_connected())
    {
        HIA_LOG_WARNING("[OTA] aws not connected, abort ota request\n");
        return;
    }
    cJSON *root = cJSON_CreateObject();
    if (root == NULL)
    {
        HIA_LOG_ERROR("[OTA] cJSON_CreateObject failed\n");
        return;
    }
    char uid[HIA_UID_BUF_LEN];

    hia_ota_send_event_ui(OTA_UI_EVENT_CHECKING, 0);
    hia_service_get_uid(uid);

    cJSON_AddStringToObject(root, "cmd", "0x1E");
    cJSON_AddStringToObject(root, "devId", uid);
    //cJSON_AddStringToObject(root, "time", time_str);
    cJSON_AddNumberToObject(root, "time", (double)hia_get_current_time_s());

    char topic[160];
    int n = snprintf(topic, sizeof(topic), "life/%s/%s/property/post", WIFI_REGISTER_PROD_KEY, uid);
    if (n <= 0 || (size_t)n >= sizeof(topic))
    {
        cJSON_Delete(root);
        HIA_LOG_WARNING("[OTA] topic overflow\n");
        return;
    }
    cy_rslt_t r = aws_publish_json(topic, root, CY_MQTT_QOS1);
    if (r != CY_RSLT_SUCCESS)
    {
        HIA_LOG_WARNING("[OTA] aws_publish_json failed: 0x%08lx\n", (unsigned long)r);
    }
    HIA_LOG_DEBUG("[OTA] ota request end\n");
    cJSON_Delete(root);

}

#define HIA_HR_LAST_REPORT_TS_NV_KEY "hr_last_report_ts"
#define HIA_O2_LAST_REPORT_TS_NV_KEY "o2_last_report_ts"
#define HIA_STEPS_LAST_REPORT_TS_NV_KEY "steps_last_report_ts"

#define HIA_O2_BATCH_MAX_ITEMS 200u
#define HIA_STEPS_BATCH_MAX_ITEMS 200u

static bool hr_nv_get_last_report_ts(uint32_t *out_ts)
{
    if (out_ts == NULL) return false;
    uint32_t v = 0;
    uint32_t cap = (uint32_t)sizeof(v);
    bool ok = hia_nv_get_config(HIA_HR_LAST_REPORT_TS_NV_KEY, &v, &cap);
    if (!ok || cap != sizeof(v))
    {
        *out_ts = 0;
        return false;
    }
    *out_ts = v;
    return true;
}

static bool hr_nv_set_last_report_ts(uint32_t ts)
{
    return hia_nv_set_config(HIA_HR_LAST_REPORT_TS_NV_KEY, &ts, (uint32_t)sizeof(ts));
}

static bool o2_nv_get_last_report_ts(uint32_t *out_ts)
{
    if (out_ts == NULL) return false;
    uint32_t v = 0;
    uint32_t cap = (uint32_t)sizeof(v);
    bool ok = hia_nv_get_config(HIA_O2_LAST_REPORT_TS_NV_KEY, &v, &cap);
    if (!ok || cap != sizeof(v))
    {
        *out_ts = 0;
        return false;
    }
    *out_ts = v;
    return true;
}

static bool o2_nv_set_last_report_ts(uint32_t ts)
{
    return hia_nv_set_config(HIA_O2_LAST_REPORT_TS_NV_KEY, &ts, (uint32_t)sizeof(ts));
}

static bool steps_nv_get_last_report_ts(uint32_t *out_ts)
{
    if (out_ts == NULL) return false;
    uint32_t v = 0;
    uint32_t cap = (uint32_t)sizeof(v);
    bool ok = hia_nv_get_config(HIA_STEPS_LAST_REPORT_TS_NV_KEY, &v, &cap);
    if (!ok || cap != sizeof(v))
    {
        *out_ts = 0;
        return false;
    }
    *out_ts = v;
    return true;
}

static bool steps_nv_set_last_report_ts(uint32_t ts)
{
    return hia_nv_set_config(HIA_STEPS_LAST_REPORT_TS_NV_KEY, &ts, (uint32_t)sizeof(ts));
}

/* UTC epoch 秒直接取自条目，无需转换 */

//上报设备信息
void hia_report_devInfo(void)
{
    HIA_LOG_INFO("[hia_report_devInfo]");
    if (!hia_service_get_registered())
    {
        HIA_LOG_WARNING(" not registered\n");

        char uid[HIA_UID_BUF_LEN];
        hia_service_get_uid(uid);
        HIA_LOG_INFO("uid is %s \n", uid);
        return;
    }

    char uid[HIA_UID_BUF_LEN];
    char mac[18];
    char ip[46];
    char ssid[CY_WCM_MAX_SSID_LEN + 1] = {0};
    char version_str[32];
    char certificate_id[128];
    char bt_mac[18];
    int16_t rssi = 0;
    int16_t socssi = 0;

    HIA_LOG_INFO("bt_mac is %s \n", bt_mac);

    hia_service_get_uid(uid);
    hia_service_get_mac(mac);
    bt_get_mac(bt_mac);
    hia_service_get_ip_to_network(ip);
    (void)hia_service_get_current_ssid(ssid, (uint32_t)sizeof(ssid));
    hia_get_wifi_signal_strength(&rssi);
    socssi = bq27426_get_soc();
    memset(certificate_id, 0, sizeof(certificate_id));
    (void)aws_get_current_certificate_id(certificate_id, (uint32_t)sizeof(certificate_id));

    snprintf(version_str, sizeof(version_str), "%d.%d.%d.%s",
             FW_VERSION_MAJOR, FW_VERSION_MINOR, FW_BUILD_NUMBER, FW_TEMP_VERSION);

    cJSON *root = cJSON_CreateObject();
    if (root == NULL)
    {
        HIA_LOG_ERROR("cJSON_CreateObject failed\n");
        return;
    }

    cJSON_AddStringToObject(root, "devId", uid);
    cJSON_AddStringToObject(root, "mac", mac);
    cJSON_AddStringToObject(root, "ssid", ssid);
    cJSON_AddStringToObject(root, "ip", ip);
    cJSON_AddStringToObject(root, "version", version_str);
    cJSON_AddStringToObject(root, "prodKey", WIFI_REGISTER_PROD_KEY);
    cJSON_AddStringToObject(root, "certificateId", certificate_id);
    cJSON_AddStringToObject(root, "btMac", bt_mac);
    cJSON_AddNumberToObject(root, "power", socssi);
    cJSON_AddNumberToObject(root, "rssi", rssi);

    char topic[128];
    snprintf(topic, sizeof(topic), "life/%s/%s/base/post", WIFI_REGISTER_PROD_KEY, uid);

    // if (!aws_is_connected())
    // {
    //     cJSON_Delete(root);
    //     return;
    // }
    (void)aws_publish_json(topic, root, CY_MQTT_QOS1);
    cJSON_Delete(root);
}

// 上报当前电量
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
    // hia_service_get_mac(mac);

    // 获取电量
    //int powerNum= hia_nv_get_power_num();
    // if(powerNum < 0 || powerNum > 100)
    // {
    //     HIA_LOG_ERROR("powerNum is invalid, powerNum = %d\n", powerNum);
    //     return;
    // }
    
    cJSON_AddStringToObject(root, "cmd", "0x07");
    cJSON_AddStringToObject(root, "devId", uid);
    cJSON_AddNumberToObject(root, "power", bq27426_get_soc());
    cJSON_AddNumberToObject(root, "time", (double)hia_get_current_time_s());
    cJSON_AddNumberToObject(root, "active", 1);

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

static void hia_report_Heartrate(void)
{
    HIA_LOG_DEBUG("[mqtt_report]hia_report_Heartrate\n");
    char uid[HIA_UID_BUF_LEN];
    if (!aws_is_connected())
    {
        HIA_LOG_DEBUG("[mqtt_report][hr] skip: aws not connected\n");
        return;
    }

    cJSON *root = cJSON_CreateObject();
    if (root == NULL)
    {
        HIA_LOG_ERROR("[mqtt_report][hr] cJSON_CreateObject failed\n");
        return;
    }

    hia_service_get_uid(uid);
    HIA_LOG_DEBUG("[mqtt_report][hr] devId=%s\n", uid);

    cJSON_AddNumberToObject(root, "time", (double)(hia_get_current_time_s()));
    cJSON_AddStringToObject(root, "devId", uid);

    cJSON *arr = cJSON_CreateArray();
    if (arr != NULL)
    {
        cJSON_AddItemToObject(root, "data", arr);
    }
    else
    {
        HIA_LOG_ERROR("[mqtt_report][hr] cJSON_CreateArray failed\n");
    }

    uint32_t last_report_ts = 0;
    bool has_last = hr_nv_get_last_report_ts(&last_report_ts);
    HIA_LOG_DEBUG("[mqtt_report][hr] last_report_ts=%lu has_last=%d\n",
                  (unsigned long)last_report_ts, has_last ? 1 : 0);

    uint8_t req = HISTORY_SRAM_HR_ENTRIES;
    sram_hr_entry_t entries[HISTORY_SRAM_HR_ENTRIES];
    // cy_rslt_t get_r = health_data_get_hr_from_sram(entries, &req);
    cy_rslt_t get_r = health_data_get_report_hr_from_sram(entries, &req);
    if (get_r != CY_RSLT_SUCCESS)
    {
        HIA_LOG_WARNING("[mqtt_report][hr] health_data_get_hr_from_sram failed: 0x%08lx\n", (unsigned long)get_r);
        cJSON_Delete(root);
        return;
    }
    HIA_LOG_DEBUG("[mqtt_report][hr] SRAM hr entries=%u (newest first)\n", (unsigned)req);

    uint32_t max_sent_ts = last_report_ts;
    uint32_t sent_count = 0;

    if (arr != NULL && req > 0)
    {
        for (int i = (int)req - 1; i >= 0; i--)
        {
            uint32_t ts = entries[i].utc_sec;
            if (ts == 0)
            {
                HIA_LOG_DEBUG("[mqtt_report][hr] skip invalid ts idx=%d utc=%lu avg=%u minHr=%u maxHr=%u\n",
                              i,
                              (unsigned long)ts,
                              (unsigned)entries[i].avg_hr,
                              (unsigned)entries[i].min_hr,
                              (unsigned)entries[i].max_hr);
                continue;
            }
            if (ts <= last_report_ts)
            {
                HIA_LOG_DEBUG("[mqtt_report][hr] skip already reported idx=%d ts=%lu <= last=%lu\n",
                              i, (unsigned long)ts, (unsigned long)last_report_ts);
                continue;
            }

            cJSON *o = cJSON_CreateObject();
            if (o == NULL)
            {
                HIA_LOG_ERROR("[mqtt_report][hr] cJSON_CreateObject(item) failed idx=%d\n", i);
                continue;
            }
            cJSON_AddNumberToObject(o, "ts", (double)ts);
            cJSON_AddNumberToObject(o, "maxHr", (double)entries[i].max_hr);
            cJSON_AddNumberToObject(o, "minHr", (double)entries[i].min_hr);
            cJSON_AddNumberToObject(o, "avgHr", (double)entries[i].avg_hr);
            cJSON_AddNumberToObject(o, "restHr", (double)entries[i].avg_hr);
            cJSON_AddItemToArray(arr, o);

            if (ts > max_sent_ts) max_sent_ts = ts;
            sent_count++;
        }
    }
    else
    {
        HIA_LOG_DEBUG("[mqtt_report][hr] no build: arr=%p req=%u\n", (void *)arr, (unsigned)req);
    }

    if (sent_count == 0)
    {
        HIA_LOG_DEBUG("[mqtt_report][hr] skip: no new data to report (last=%lu)\n", (unsigned long)last_report_ts);
        cJSON_Delete(root);
        return;
    }
    HIA_LOG_INFO("[mqtt_report][hr] ready: count=%lu max_sent_ts=%lu\n",
                 (unsigned long)sent_count, (unsigned long)max_sent_ts);

    char topic[160];
    int n = snprintf(topic, sizeof(topic), "life/%s/%s/hr/post", WIFI_REGISTER_PROD_KEY, uid);
    if (n <= 0 || (size_t)n >= sizeof(topic))
    {
        HIA_LOG_ERROR("[mqtt_report][hr] topic overflow\n");
        cJSON_Delete(root);
        return;
    }

    HIA_LOG_INFO("[mqtt_report][hr] publish topic=%s\n", topic);
    cy_rslt_t r = aws_publish_json(topic, root, CY_MQTT_QOS1);
    HIA_LOG_INFO("[mqtt_report][hr] publish rslt=0x%08lx\n", (unsigned long)r);
    if (r == CY_RSLT_SUCCESS)
    {
        bool nv_ok = hr_nv_set_last_report_ts(max_sent_ts);
        HIA_LOG_INFO("[mqtt_report][hr] update last_report_ts=%lu nv_ok=%d\n",
                     (unsigned long)max_sent_ts, nv_ok ? 1 : 0);
    }
    cJSON_Delete(root);
}

static void hia_report_SPO2(void)
{
    HIA_LOG_DEBUG("[mqtt_report]hia_report_SPO2\n");
    char uid[HIA_UID_BUF_LEN];
    if (!aws_is_connected())
    {
        HIA_LOG_DEBUG("[mqtt_report][o2] skip: aws not connected\n");
        return;
    }

    cJSON *root = cJSON_CreateObject();
    if (root == NULL)
    {
        HIA_LOG_ERROR("[mqtt_report][o2] cJSON_CreateObject failed\n");
        return;
    }

    hia_service_get_uid(uid);
    cJSON_AddNumberToObject(root, "time", (double)(hia_get_current_time_s()));
    cJSON_AddStringToObject(root, "devId", uid);

    cJSON *arr = cJSON_CreateArray();
    if (arr != NULL)
    {
        cJSON_AddItemToObject(root, "data", arr);
    }
    else
    {
        HIA_LOG_ERROR("[mqtt_report][o2] cJSON_CreateArray failed\n");
    }

    uint32_t last_report_ts = 0;
    bool has_last = o2_nv_get_last_report_ts(&last_report_ts);
    HIA_LOG_DEBUG("[mqtt_report][o2] last_report_ts=%lu has_last=%d\n",
                  (unsigned long)last_report_ts, has_last ? 1 : 0);

    uint8_t req = HISTORY_SRAM_SPO2_ENTRIES;
    sram_spo2_entry_t entries[HISTORY_SRAM_SPO2_ENTRIES];
    // cy_rslt_t get_r = health_data_get_spo2_from_sram(entries, &req);
    cy_rslt_t get_r = health_data_get_report_spo2_from_sram(entries, &req);
    if (get_r != CY_RSLT_SUCCESS)
    {
        HIA_LOG_WARNING("[mqtt_report][o2] health_data_get_spo2_from_sram failed: 0x%08lx\n", (unsigned long)get_r);
        cJSON_Delete(root);
        return;
    }
    HIA_LOG_DEBUG("[mqtt_report][o2] SRAM spo2 entries=%u (newest first)\n", (unsigned)req);

    uint32_t max_sent_ts = last_report_ts;
    uint32_t sent_count = 0;

    if (arr != NULL)
    {
        for (int i = (int)req - 1; i >= 0; i--)
        {
            uint32_t ts = entries[i].utc_sec;
            if (ts == 0)
            {
                HIA_LOG_DEBUG("[mqtt_report][o2] skip invalid ts idx=%d utc=%lu o2=%u\n",
                              i,
                              (unsigned long)ts,
                              (unsigned)entries[i].spo2_value);
                continue;
            }
            if (ts <= last_report_ts)
            {
                HIA_LOG_DEBUG("[mqtt_report][o2] skip already reported idx=%d ts=%lu <= last=%lu\n",
                              i, (unsigned long)ts, (unsigned long)last_report_ts);
                continue;
            }

            cJSON *o = cJSON_CreateObject();
            if (o == NULL)
            {
                HIA_LOG_ERROR("[mqtt_report][o2] cJSON_CreateObject(item) failed idx=%d\n", i);
                continue;
            }
            cJSON_AddNumberToObject(o, "ts", (double)ts);
            cJSON_AddNumberToObject(o, "o2", (double)entries[i].spo2_value);
            cJSON_AddItemToArray(arr, o);

            if (ts > max_sent_ts) max_sent_ts = ts;
            sent_count++;
        }
    }
    else
    {
        HIA_LOG_DEBUG("[mqtt_report][o2] no build: arr=%p req=%u\n", (void *)arr, (unsigned)req);
    }

    if (sent_count == 0)
    {
        HIA_LOG_DEBUG("[mqtt_report][o2] skip: no new data to report (last=%lu)\n", (unsigned long)last_report_ts);
        cJSON_Delete(root);
        return;
    }

    HIA_LOG_INFO("[mqtt_report][o2] ready: count=%lu max_sent_ts=%lu\n",
                 (unsigned long)sent_count, (unsigned long)max_sent_ts);

    char topic[160];
    int n = snprintf(topic, sizeof(topic), "life/%s/%s/o2/post", WIFI_REGISTER_PROD_KEY, uid);
    if (n <= 0 || (size_t)n >= sizeof(topic))
    {
        HIA_LOG_ERROR("[mqtt_report][o2] topic overflow\n");
        cJSON_Delete(root);
        return;
    }

    HIA_LOG_INFO("[mqtt_report][o2] publish topic=%s\n", topic);
    cy_rslt_t r = aws_publish_json(topic, root, CY_MQTT_QOS1);
    HIA_LOG_INFO("[mqtt_report][o2] publish rslt=0x%08lx\n", (unsigned long)r);
    if (r == CY_RSLT_SUCCESS)
    {
        bool nv_ok = o2_nv_set_last_report_ts(max_sent_ts);
        HIA_LOG_INFO("[mqtt_report][o2] update last_report_ts=%lu nv_ok=%d\n",
                     (unsigned long)max_sent_ts, nv_ok ? 1 : 0);
    }
    cJSON_Delete(root);
}

static void hia_report_steps(void)
{
    HIA_LOG_DEBUG("[mqtt_report]hia_report_steps\n");
    char uid[HIA_UID_BUF_LEN];
    if (!aws_is_connected())
    {
        HIA_LOG_DEBUG("[mqtt_report][steps] skip: aws not connected\n");
        return;
    }

    uint32_t now_ts = (uint32_t)hia_get_current_time_s();
    step_history_sram_t *sram = step_history_get_sram_ptr();
    if (sram == NULL || !step_history_is_valid(sram))
    {
        HIA_LOG_DEBUG("[mqtt_report][steps] skip: SRAM not available\n");
        return;
    }

    //打印SRAM中的所有有效条目
    for (int i = 0; i < sram->header.entry_count; i++)
    {
        sram_hourly_step_entry_t *entry = &sram->entries[i];
        if (hourly_step_entry_is_valid(entry))
        {
            HIA_LOG_DEBUG("[mqtt_report][steps] SRAM entry: ts=%lu steps=%u dist=%u cal=%u\n",
                         (unsigned long)entry->start_time_sec,
                         entry->steps, entry->distance_m, entry->calories);
        }
    }

    /* 遍历所有条目，找到当前时间所在的小时条目 */
    sram_hourly_step_entry_t *matched = NULL;
    int matched_idx = -1;
    for (int i = 0; i < sram->header.entry_count; i++)
    {
        sram_hourly_step_entry_t *entry = &sram->entries[i];
        if (!hourly_step_entry_is_valid(entry))
            continue;
        if (now_ts >= entry->start_time_sec && now_ts < entry->start_time_sec + 3600U)
        {
            matched = entry;
            matched_idx = i;
            break;
        }
    }

    if (matched == NULL)
    {
        HIA_LOG_DEBUG("[mqtt_report][steps] skip: no matching entry for current time\n");
        return;
    }

    /* 跨整点补报：当前时间减去上报间隔 < 当前小时起点，说明刚跨整点，补报上一条 */
    sram_hourly_step_entry_t *prev = NULL;
    if (matched_idx > 0)
    {
        uint32_t interval_sec = (MQTT_REPORT_INTERVAL_MS) / 1000U;
        if ((now_ts - interval_sec) < matched->start_time_sec)
        {
            sram_hourly_step_entry_t *prev_entry = &sram->entries[matched_idx - 1];
            if (hourly_step_entry_is_valid(prev_entry))
            {
                prev = prev_entry;
                HIA_LOG_INFO("[mqtt_report][steps] cross-hour: also reporting prev ts=%lu\n",
                             (unsigned long)prev->start_time_sec);
            }
        }
    }

    // HIA_LOG_INFO("[mqtt_report][steps] matched: ts=%lu steps=%u dist=%u cal=%u\n",
    //              (unsigned long)matched->start_time_sec,
    //              matched->steps, matched->distance_m, matched->calories);

    cJSON *root = cJSON_CreateObject();
    if (root == NULL)
    {
        HIA_LOG_ERROR("[mqtt_report][steps] cJSON_CreateObject failed\n");
        return;
    }

    hia_service_get_uid(uid);
    cJSON_AddNumberToObject(root, "time", (double)now_ts);
    cJSON_AddStringToObject(root, "devId", uid);

    cJSON *arr = cJSON_CreateArray();
    if (arr == NULL)
    {
        HIA_LOG_ERROR("[mqtt_report][steps] cJSON_CreateArray failed\n");
        cJSON_Delete(root);
        return;
    }
    cJSON_AddItemToObject(root, "data", arr);

    /* 如有上一条（跨整点补报），先添加 */
    if (prev != NULL)
    {
        cJSON *o = cJSON_CreateObject();
        if (o != NULL)
        {
            cJSON_AddNumberToObject(o, "ts", (double)(prev->start_time_sec));
            cJSON_AddNumberToObject(o, "steps", (double)prev->steps);
            cJSON_AddNumberToObject(o, "calories", (double)prev->calories);
            cJSON_AddNumberToObject(o, "distance", prev->distance_m / 1000.0);
            cJSON_AddItemToArray(arr, o);
        }
    }

    /* 添加当前匹配条目 */
    {
        cJSON *o = cJSON_CreateObject();
        if (o == NULL)
        {
            HIA_LOG_ERROR("[mqtt_report][steps] cJSON_CreateObject(item) failed\n");
            cJSON_Delete(root);
            return;
        }
        cJSON_AddNumberToObject(o, "ts", (double)(matched->start_time_sec));
        cJSON_AddNumberToObject(o, "steps", (double)matched->steps);
        cJSON_AddNumberToObject(o, "calories", (double)matched->calories);
        cJSON_AddNumberToObject(o, "distance", matched->distance_m / 1000.0);
        cJSON_AddItemToArray(arr, o);
    }

    char topic[160];
    int n = snprintf(topic, sizeof(topic), "life/%s/%s/steps/post", WIFI_REGISTER_PROD_KEY, uid);
    if (n <= 0 || (size_t)n >= sizeof(topic))
    {
        HIA_LOG_ERROR("[mqtt_report][steps] topic overflow\n");
        cJSON_Delete(root);
        return;
    }

    HIA_LOG_INFO("[mqtt_report][steps] publish topic=%s\n", topic);
    cy_rslt_t r = aws_publish_json(topic, root, CY_MQTT_QOS1);
    HIA_LOG_INFO("[mqtt_report][steps] publish rslt=0x%08lx\n", (unsigned long)r);

    cJSON_Delete(root);
}

static void mqtt_report_task_fn(void *pvParameters)
{
    (void)pvParameters;
    uint32_t notify_value;

    for (;;)
    {
        if (xTaskNotifyWait(0, MQTT_REPORT_NOTIFY_RUN | MQTT_REPORT_NOTIFY_STOP,
                            &notify_value, portMAX_DELAY) == pdTRUE)
        {
            if (notify_value & MQTT_REPORT_NOTIFY_STOP)
                break;

            if (notify_value & MQTT_REPORT_NOTIFY_RUN)
            {
                aws_wdog_pause_begin();

                mqtt_report_power();
                vTaskDelay(pdMS_TO_TICKS(MQTT_REPORT_DELAY_MS));

                hia_report_Heartrate();
                vTaskDelay(pdMS_TO_TICKS(MQTT_REPORT_DELAY_MS));

                hia_report_SPO2();
                vTaskDelay(pdMS_TO_TICKS(MQTT_REPORT_DELAY_MS));

                hia_report_steps();

                aws_wdog_pause_end();
            }
        }
    }

    mqtt_report_task_handle = NULL;
    vTaskDelete(NULL);
}

static void mqtt_report_timer_callback(TimerHandle_t xTimer)
{
    (void)xTimer;
    HIA_LOG_DEBUG("[mqtt_report]mqtt_report timer callback\n");
    if (mqtt_report_task_handle != NULL)
    {
        xTaskNotify(mqtt_report_task_handle, MQTT_REPORT_NOTIFY_RUN, eSetBits);
    }
}

static void mqtt_report_timer_create(void)
{
    if (mqtt_report_timer == NULL)
    {
        mqtt_report_timer = xTimerCreate("MQTT_REPORT_TIMEOUT",
                                //  pdMS_TO_TICKS(10000U), //debug,10s
                                 pdMS_TO_TICKS(MQTT_REPORT_INTERVAL_MS),
                                 pdTRUE,
                                 NULL,
                                 mqtt_report_timer_callback);
        if (mqtt_report_timer == NULL)
        {
            HIA_LOG_ERROR("[mqtt_report]Failed to create mqtt_report timer\n");
        }
        else
        {
            HIA_LOG_DEBUG("[mqtt_report]mqtt_report timer created\n");
        }
    }
}

static void mqtt_report_timer_start(void)
{
    BaseType_t status;

    if (mqtt_report_timer == NULL)
    {
        mqtt_report_timer_create();
    }
    if (mqtt_report_timer == NULL)
    {
        HIA_LOG_ERROR("[mqtt_report]timer is NULL, start failed\n");
        return;
    }

    if (xTimerIsTimerActive(mqtt_report_timer))
    {
        status = xTimerReset(mqtt_report_timer, 0);
    }
    else
    {
        status = xTimerStart(mqtt_report_timer, 0);
    }
    if (status != pdPASS)
    {
        HIA_LOG_ERROR("[mqtt_report]Failed to start mqtt_report timer\n");
    }
    else
    {
        HIA_LOG_DEBUG("[mqtt_report]mqtt_report timer started\n");
    }
}

void mqtt_report_stop(void)
{
    BaseType_t status;
    if (mqtt_report_timer != NULL)
    {
        status = xTimerStop(mqtt_report_timer, 0);
        if (status != pdPASS)
        {
            HIA_LOG_ERROR("[mqtt_report]Failed to stop mqtt_report timer\n");
        }
        else
        {
            HIA_LOG_DEBUG("[mqtt_report]mqtt_report timer stopped\n");
        }
    }

    if (mqtt_report_task_handle != NULL)
    {
        xTaskNotify(mqtt_report_task_handle, MQTT_REPORT_NOTIFY_STOP, eSetBits);
        mqtt_report_task_handle = NULL;
    }
}

void mqtt_report_init(void)
{
    HIA_LOG_INFO("[mqtt_report]mqtt_report_init\n");
    // 创建 report task
    BaseType_t t = xTaskCreate(mqtt_report_task_fn, "MQTT Report",
                               MQTT_REPORT_TASK_STACK_SIZE, NULL,
                               MQTT_REPORT_TASK_PRIORITY, &mqtt_report_task_handle);
    if (t != pdPASS)
    {
        HIA_LOG_ERROR("[mqtt_report]Failed to create report task\n");
    }

    // 通过 task 触发首次上报
    if (mqtt_report_task_handle != NULL)
    {
        xTaskNotify(mqtt_report_task_handle, MQTT_REPORT_NOTIFY_RUN, eSetBits);
    }

    // 创建定时器定时上报电量
    mqtt_report_timer_create();
    mqtt_report_timer_start();
}

void mqtt_report_pause(void)
{
    if (mqtt_report_timer != NULL)
    {
        xTimerStop(mqtt_report_timer, 0);
    }
    HIA_LOG_INFO("[mqtt_report] paused for OTA\n");
}

void mqtt_report_resume(void)
{
    mqtt_report_timer_start();
    HIA_LOG_INFO("[mqtt_report] resumed after OTA\n");
}

void hia_report_unbind_request(void)
{
    /* 解绑由后台和APP端操作，设备端不主动发起解绑 */
    HIA_LOG_INFO("[mqtt_report] unbind request ignored: device does not handle unbind\n");
}

void hia_report_bind_request(void)
{
    if (!hia_bind_is_pending())
    {
        HIA_LOG_DEBUG("[mqtt_report] bind request skip: not pending\n");
        return;
    }

    HIA_LOG_INFO("[mqtt_report] bind request: pending=true\n");

    char userId[HIA_BIND_USERID_MAX_LEN] = {0};
    if (!hia_bind_get_userid(userId, sizeof(userId)) || strlen(userId) == 0)
    {
        HIA_LOG_WARNING("[mqtt_report] bind pending but userId empty, skip\n");
        hia_bind_set_pending(false);
        return;
    }

    if (!aws_is_connected())
    {
        HIA_LOG_WARNING("[mqtt_report] bind failed: aws not connected\n");
        return;
    }

    char uid[HIA_UID_BUF_LEN];
    hia_service_get_uid(uid);

    cJSON *root = cJSON_CreateObject();
    if (root == NULL)
    {
        HIA_LOG_ERROR("[mqtt_report] bind: cJSON_CreateObject failed\n");
        hia_bind_set_pending(false);
        return;
    }

    cJSON_AddStringToObject(root, "cmd", "0xAA");
    cJSON_AddStringToObject(root, "devId", uid);
    cJSON_AddNumberToObject(root, "time", (double)hia_get_current_time_s());

    cJSON *data = cJSON_CreateObject();
    if (data != NULL)
    {
        cJSON_AddStringToObject(data, "userId", userId);
        cJSON_AddStringToObject(data, "prodKey", WIFI_REGISTER_PROD_KEY);
        cJSON_AddItemToObject(root, "data", data);
    }

    char topic[160];
    snprintf(topic, sizeof(topic),
             "life/%s/%s/property/post", WIFI_REGISTER_PROD_KEY, uid);

    cy_rslt_t r = aws_publish_json(topic, root, CY_MQTT_QOS1);
    cJSON_Delete(root);

    HIA_LOG_INFO("[mqtt_report] bind request sent, userId=%s, rslt=0x%08lx\n",
                 userId, (unsigned long)r);
}
