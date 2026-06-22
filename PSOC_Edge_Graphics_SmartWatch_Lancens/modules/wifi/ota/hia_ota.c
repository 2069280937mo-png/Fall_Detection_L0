#include "hia_ota.h"
#include "wifi_service.h"
#include "cJSON.h"
#include "publisher_task.h"
#include "stdio.h"
#include <string.h>
#include "hia_nv.h"
#include "hia_nv_key.h"
// #include "hia_time.h"
#include "mqtt_task.h"
#include "hia_register.h"
// #include "wifi_interface.h"
#include "hia_log.h"
#include "wifi_manager.h"
#include "wifi_ui.h"
#include "bq27426.h"
#include "bq25188.h"


HIA_OTA hia_ota;

static void hia_ota_download_again(void);

static void hia_ota_url_sanitize(const char *raw, char *out, size_t out_size)
{
    if (out == NULL || out_size == 0)
    {
        return;
    }
    out[0] = '\0';
    if (raw == NULL) return;

    size_t n = strlen(raw);
    size_t start = 0;
    size_t end = n;
    while (start < n && (raw[start] == ' ' || raw[start] == '\t' || raw[start] == '\r' || raw[start] == '\n' || raw[start] == '`' || raw[start] == '\"' || raw[start] == '\'')) start++;
    while (end > start && (raw[end - 1] == ' ' || raw[end - 1] == '\t' || raw[end - 1] == '\r' || raw[end - 1] == '\n' || raw[end - 1] == '`' || raw[end - 1] == '\"' || raw[end - 1] == '\'')) end--;
    size_t len = end > start ? (end - start) : 0;
    if (len >= out_size) len = out_size - 1;
    memcpy(out, raw + start, len);
    out[len] = '\0';
}

static void hia_ota_wifi_event_handler(wifi_manager_event_t event, void *arg)
{
    HIA_OTA_T pdata = &hia_ota;
    switch (event)
    {
        case WIFI_MANAGER_EVENT_CONNECTED:
            HIA_LOG_DEBUG("[OTA] WiFi Connected event received.\n");

            //如果之前下载失败，尝试重新下载
            if(pdata->download_fail_status){
                //hia_ota_download_again();
            }
            break;
        case WIFI_MANAGER_EVENT_DISCONNECTED:
            HIA_LOG_DEBUG("[OTA] WiFi Disconnected event received.\n");
            break;
        default:
            break;
    }
}

void hia_ota_init(void)
{
    HIA_OTA_T pdata = &hia_ota;
     HIA_LOG_INFO("[OTA] start\n");

    pdata->download_fail_status = false;
    pdata->download_fail_cnt = 0;
    strcpy(pdata->ota_file_url, "");
    //设置OTA状态为未开始
    pdata->status = HIA_OTA_STATUS_IDLE;
    //设置升级模式为强制升级
    pdata->update_mode = HIA_OTA_UPDATE_MODE_NORMAL;
    
    wifi_manager_register_callback(hia_ota_wifi_event_handler, NULL);

    HIA_LOG_DEBUG("[OTA] end\n");
}



//远程升级——服务下发
bool hia_update_remote_upgrade(cJSON *msg){
    if(msg == NULL){
        HIA_LOG_WARNING("[OTA] msg is NULL\n");
        return false;
    }

    cJSON *cmd = cJSON_GetObjectItem(msg, "cmd");
    cJSON *data = cJSON_GetObjectItem(msg, "data");
    if(!(cmd && cmd->type == cJSON_String && cmd->valuestring != NULL)){
        HIA_LOG_WARNING("[OTA] cmd invalid\n");
        return false;
    }
    if(!(data && data->type == cJSON_Object)){
        HIA_LOG_WARNING("[OTA] data invalid\n");
        return false;
    }

    HIA_LOG_INFO("[OTA] cmd: %s\n", cmd->valuestring);

    cJSON *fw_module = cJSON_GetObjectItem(data, "fw_module");
    cJSON *fw_version = cJSON_GetObjectItem(data, "fw_version");
    cJSON *fw_size   = cJSON_GetObjectItem(data, "fw_size");
    cJSON *fw_url    = cJSON_GetObjectItem(data, "fw_url");

    if(fw_module && fw_module->type == cJSON_String && fw_module->valuestring){
        HIA_LOG_INFO("[OTA] fw_module: %s\n", fw_module->valuestring);
    } else {
        HIA_LOG_WARNING("[OTA] fw_module missing\n");
    }

    if(fw_version && fw_version->type == cJSON_String && fw_version->valuestring){
        HIA_LOG_INFO("[OTA] fw_version: %s\n", fw_version->valuestring);
    } else {
        HIA_LOG_WARNING("[OTA] fw_version missing\n");
    }

    if(fw_size && fw_size->type == cJSON_Number){
        HIA_LOG_INFO("[OTA] fw_size: %d\n", fw_size->valueint);
    } else {
        HIA_LOG_WARNING("[OTA] fw_size missing\n");
    }


    if(fw_url && fw_url->type == cJSON_String && fw_url->valuestring){
        char cleaned[HIA_OTA_URL_MAX_LEN] = {0};
        hia_ota_url_sanitize(fw_url->valuestring, cleaned, sizeof(cleaned));
        if (cleaned[0] == '\0')
        {
            HIA_LOG_WARNING("[OTA] fw_url invalid\n");
            return false;
        }

        HIA_LOG_INFO("[OTA] fw_url len=%d: %s\n", (int)strlen(cleaned), cleaned);
        
        /* 设置OTA文件URL */
        hia_ota_set_ota_file_url(cleaned);
        //设置升级模式为常规升级
        hia_ota_set_update_mode(HIA_OTA_UPDATE_MODE_NORMAL);

        HIA_LOG_INFO("[OTA] starting OTA...\n");
        /* 开始从解析URL并下载固件 */
        //HIA_LOG_DEBUG("[HeapSize] hia_update_remote_upgrade: %u\n", xPortGetFreeHeapSize());
        cy_rslt_t r = hia_ota_start_full(cleaned);
        if(r != CY_RSLT_SUCCESS){
            HIA_LOG_ERROR("[OTA] start ota failed: 0x%lx\n", r);
            //设置OTA状态为下载失败
            hia_ota_set_status(HIA_OTA_STATUS_DOWNLOADFAIL);
            hia_ota_set_download_fail_status(true);
            hia_ota_set_download_fail_cnt(hia_ota_get_download_fail_cnt() + 1);
            HIA_LOG_DEBUG("[OTA] download fail cnt: %d\n", hia_ota_get_download_fail_cnt());
        }
        else{//启动下载成功
            HIA_LOG_INFO("[OTA] OTA Agent started, waiting for download...\n");
            //hia_ota_set_download_fail_status(false);
            hia_ota_set_download_fail_cnt(0);
        }
    } else {
        HIA_LOG_WARNING("[OTA] fw_url missing\n");
    }

    return true;
}

bool hia_ota_force_prepare_url(const char *raw_url, char *out_url, size_t out_size, HIA_OTA_FORCE_RESULT *out_result)
{
    if (out_result) *out_result = HIA_OTA_FORCE_FAIL_URL_INVALID;
    if (out_url == NULL || out_size == 0) return false;
    out_url[0] = '\0';

    if (hia_ota_get_status() != HIA_OTA_STATUS_IDLE)
    {
        if (out_result) *out_result = HIA_OTA_FORCE_FAIL_BUSY;
        return false;
    }

    hia_ota_url_sanitize(raw_url, out_url, out_size);
    if (out_url[0] == '\0' || strncmp(out_url, "http", 4) != 0)
    {
        if (out_result) *out_result = HIA_OTA_FORCE_FAIL_URL_INVALID;
        return false;
    }

    uint16_t soc = bq27426_get_soc();
    if (soc < 50)
    {
        if (out_result) *out_result = HIA_OTA_FORCE_FAIL_LOW_BATTERY;
        return false;
    }

    bq25188_status_t st;
    memset(&st, 0, sizeof(st));
    if (!bq25188_get_status_info(&st))
    {
        if (out_result) *out_result = HIA_OTA_FORCE_FAIL_CHARGER_UNKNOWN;
        return false;
    }
    if (st.raw_stat0.vin_pgood_stat == 0)
    {
        if (out_result) *out_result = HIA_OTA_FORCE_FAIL_NOT_ON_DOCK;
        return false;
    }

    if (out_result) *out_result = HIA_OTA_FORCE_OK;
    return true;
}

cy_rslt_t hia_ota_force_start_full(const char *url)
{
    if (url == NULL || url[0] == '\0')
    {
        return CY_RSLT_TYPE_ERROR;
    }

    hia_ota_set_ota_file_url(url);
    hia_ota_set_update_mode(HIA_OTA_UPDATE_MODE_FORCE);
    return hia_ota_start_full(url);
}

static void hia_ota_download_again(void)
{
    HIA_OTA_T pdata = &hia_ota;

    HIA_LOG_INFO("[OTA] download again\n");

    //检查之前下载装填是不是下载失败
    if(pdata->download_fail_status == false){
        HIA_LOG_INFO("[OTA] download fail status is false, no need to download again\n");
        return;
    }

    //检查之前下载状态是不是下载失败,如果超过三次，则不再下载，等下次重新开关机再重新请求升级
    if(pdata->download_fail_cnt > 3){
        HIA_LOG_INFO("[OTA] download fail cnt is %d, no need to download again\n", pdata->download_fail_cnt);

        //恢复初始化数据
        hia_ota_set_status(HIA_OTA_STATUS_IDLE);
        hia_ota_set_download_fail_status(false);
        hia_ota_set_download_fail_cnt(0);

        return;
    }

    hia_ota_set_download_fail_cnt(hia_ota_get_download_fail_cnt() + 1);
    HIA_LOG_DEBUG("[OTA] download fail cnt: %d\n", hia_ota_get_download_fail_cnt());

   
    //检查OTA文件URL是否为空 ,并判断是否是http或https协议
    if(pdata->ota_file_url[0] == '\0' || (strncmp(pdata->ota_file_url, "http", 4) != 0)){
        HIA_LOG_ERROR("[OTA] url: %s , no need to download again\n", pdata->ota_file_url);
        return;
    }

    HIA_LOG_DEBUG("[OTA] download again, url: %s\n", pdata->ota_file_url);

    HIA_LOG_INFO("[OTA] starting OTA again...\n");
    cy_rslt_t r = hia_ota_start_full(pdata->ota_file_url);
    if(r != CY_RSLT_SUCCESS){
        HIA_LOG_ERROR("[OTA] start ota failed: 0x%lx\n", r);
        //设置OTA状态为下载失败
        hia_ota_set_status(HIA_OTA_STATUS_DOWNLOADFAIL);
        hia_ota_set_download_fail_status(true);
    }
    else{//启动下载成功
        HIA_LOG_INFO("[OTA] OTA Agent started, waiting for download...\n");
    }

    HIA_LOG_DEBUG("[OTA] download again done\n");
}

void hia_ota_set_download_fail_status(bool status)
{
    HIA_OTA_T pdata = &hia_ota;
    
    HIA_LOG_DEBUG("[OTA]set download fail status: %d\n", status);
    pdata->download_fail_status = status;
}

bool hia_ota_get_download_fail_status(void)
{
    HIA_OTA_T pdata = &hia_ota;

    return pdata->download_fail_status;
}

void hia_ota_set_ota_file_url(const char *url)
{
    HIA_OTA_T pdata = &hia_ota;

    size_t url_len = (url != NULL) ? strlen(url) : 0;
    HIA_LOG_INFO("[OTA] set_ota_file_url len=%d, buf_max=%d\n", (int)url_len, (int)sizeof(pdata->ota_file_url));
    if (url_len >= sizeof(pdata->ota_file_url))
    {
        HIA_LOG_WARNING("[OTA] URL truncated! need=%d, max=%d\n", (int)url_len, (int)sizeof(pdata->ota_file_url) - 1);
    }
    strncpy(pdata->ota_file_url, url, sizeof(pdata->ota_file_url) - 1);
    pdata->ota_file_url[sizeof(pdata->ota_file_url) - 1] = '\0';
}

void hia_ota_get_ota_file_url(char *url, size_t size)
{
    HIA_OTA_T pdata = &hia_ota;

    strncpy(url, pdata->ota_file_url, size - 1);
    url[size - 1] = '\0';
}

void hia_ota_set_download_fail_cnt(int cnt)
{
    HIA_OTA_T pdata = &hia_ota;

    HIA_LOG_DEBUG("[OTA]set download fail cnt: %d\n", cnt);
    pdata->download_fail_cnt = cnt;
}

int hia_ota_get_download_fail_cnt(void)
{
    HIA_OTA_T pdata = &hia_ota;

    return pdata->download_fail_cnt;
}

//写两个函数，一个是设置OTA状态，一个是获取OTA状态
void hia_ota_set_status(HIA_OTA_STATUS status)
{
    HIA_OTA_T pdata = &hia_ota;
    
    HIA_LOG_DEBUG("[OTA]set status: %d\n", status);
    hia_interface_set_ota_status(status); 
    pdata->status = status;
}

HIA_OTA_STATUS hia_ota_get_status(void)
{
    HIA_OTA_T pdata = &hia_ota;

    return pdata->status;
}

void hia_ota_set_update_mode(HIA_OTA_UPDATE_MODE mode)
{
    HIA_OTA_T pdata = &hia_ota;
    
    HIA_LOG_DEBUG("[OTA]set update mode: %d\n", mode);
    pdata->update_mode = mode;
}

HIA_OTA_UPDATE_MODE hia_ota_get_update_mode(void)
{
    HIA_OTA_T pdata = &hia_ota;

    return pdata->update_mode;
}
