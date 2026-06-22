#include "wifi_Provision.h"
#include "wifi_service.h"
#include "stdio.h"
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#include "cJSON.h"
#include "hia_nv.h"
#include "hia_nv_key.h"
#include "wifi_task.h"
#include "scan_task.h"
#include "cy_wcm.h"
#include "lwip/netif.h"
#include "semphr.h"
#include "hia_log.h"
#include "log_control.h"
#define WIFI_LIST_BUF_SIZE 1024
#define WIFI_LIST_MAX_LEN (WIFI_LIST_BUF_SIZE - 1)
#define WIFI_LIST_MAX_ENTRIES 10  //最大支持10个配网网络

static int wifi_stricmp_char(int a, int b)
{
    if (a >= 'A' && a <= 'Z')
    {
        a = a - 'A' + 'a';
    }
    if (b >= 'A' && b <= 'Z')
    {
        b = b - 'A' + 'a';
    }
    return a - b;
}

static int wifi_stricmp(const char* s1, const char* s2)
{
    if (s1 == NULL && s2 == NULL)
    {
        return 0;
    }
    if (s1 == NULL)
    {
        return -1;
    }
    if (s2 == NULL)
    {
        return 1;
    }
    while (*s1 != '\0' && *s2 != '\0')
    {
        int diff = wifi_stricmp_char((unsigned char)*s1, (unsigned char)*s2);
        if (diff != 0)
        {
            return diff;
        }
        s1++;
        s2++;
    }
    return wifi_stricmp_char((unsigned char)*s1, (unsigned char)*s2);
}

static const char* wifi_security_to_string(cy_wcm_security_t sec)
{
    switch (sec)
    {
        case CY_WCM_SECURITY_OPEN:
            return "OPEN";
        case CY_WCM_SECURITY_WEP_PSK:
            return "WEP-PSK";
        case CY_WCM_SECURITY_WPA_AES_PSK:
            return "WPA-PSK";
        case CY_WCM_SECURITY_WPA2_AES_PSK:
            return "WPA2-PSK";
        case CY_WCM_SECURITY_WPA2_MIXED_PSK:
            return "WPA2-MIXED-PSK";
        case CY_WCM_SECURITY_WPA3_SAE:
            return "WPA3-SAE";
        case CY_WCM_SECURITY_WPA3_WPA2_PSK:
            return "WPA3-WPA2-PSK";
        default:
            return "WPA2-PSK";
    }
}

static cy_wcm_security_t wifi_security_from_string(const char* s)
{
    if (s == NULL)
    {
        return CY_WCM_SECURITY_WPA2_AES_PSK;
    }
    if (wifi_stricmp(s, "OPEN") == 0)
    {
        return CY_WCM_SECURITY_OPEN;
    }
    if (wifi_stricmp(s, "WEP-PSK") == 0 || wifi_stricmp(s, "WEP") == 0 || wifi_stricmp(s, "WEP-TKIP-PSK") == 0)
    {
        return CY_WCM_SECURITY_WEP_PSK;
    }
    if (wifi_stricmp(s, "WPA-PSK") == 0 || wifi_stricmp(s, "WPA-AES-PSK") == 0)
    {
        return CY_WCM_SECURITY_WPA_AES_PSK;
    }
    if (wifi_stricmp(s, "WPA2-PSK") == 0 || wifi_stricmp(s, "WPA2-AES-PSK") == 0)
    {
        return CY_WCM_SECURITY_WPA2_AES_PSK;
    }
    if (wifi_stricmp(s, "WPA2-MIXED-PSK") == 0)
    {
        return CY_WCM_SECURITY_WPA2_MIXED_PSK;
    }
    if (wifi_stricmp(s, "WPA3-SAE") == 0)
    {
        return CY_WCM_SECURITY_WPA3_SAE;
    }
    if (wifi_stricmp(s, "WPA3-WPA2-PSK") == 0)
    {
        return CY_WCM_SECURITY_WPA3_WPA2_PSK;
    }
    return CY_WCM_SECURITY_WPA2_AES_PSK;
}

static bool hia_provision_set_wifiList_to_NV(const char *wifi_list)
{
    if (wifi_list == NULL || wifi_list[0] == '\0')
    {
        HIA_LOG_WARNING(" invalid wifi_list buffer\n");
        return false;
    }

    size_t len = strlen(wifi_list);
    if (len >= WIFI_LIST_MAX_LEN)
    {
        HIA_LOG_WARNING("wifi_list too long: %lu\n", (unsigned long)len);
        return false;
    }

    bool ret = hia_nv_set_config(HIA_WIFI_LIST_NV_KEY, wifi_list, (uint32_t)(len + 1));
    if (!ret)
    {
        HIA_LOG_ERROR("save wifi_list to NVS failed\n");
        return false;
    }

    HIA_LOG_INFO("wifi_list %s saved to NVS\n", wifi_list);
    return true;
}

static bool hia_provision_get_wifiList(char *wifi_list)
{
    if (wifi_list == NULL) {
        HIA_LOG_INFO("invalid wifi_list buffer\n");
        return false;
    }

    uint32_t cap = WIFI_LIST_MAX_LEN;
    bool ok = hia_nv_get_config(HIA_WIFI_LIST_NV_KEY, wifi_list, &cap);
    if (!ok) {
        HIA_LOG_ERROR("get wifi_list from NVS failed\n");
        return false;
    }

    if (cap > WIFI_LIST_MAX_LEN) {
        cap = WIFI_LIST_MAX_LEN;
    }
    wifi_list[cap] = '\0';
    HIA_LOG_INFO("wifi_list %s loaded from NVS\n", wifi_list);
    return true;
}

static bool hia_delete_wifiInfo_to_List(const char* ssid)
{
    if (ssid == NULL || ssid[0] == '\0')
    {
        HIA_LOG_WARNING("ssid is NULL or empty\n");
        return false;
    }

    char wifi_list_str[WIFI_LIST_BUF_SIZE] = {0};
    if (!hia_provision_get_wifiList(wifi_list_str) || wifi_list_str[0] == '\0')
    {
        HIA_LOG_WARNING("list empty or not found\n");
        return true;
    }

    cJSON* root = cJSON_Parse(wifi_list_str);
    if (root == NULL || root->type != cJSON_Array)
    {
        HIA_LOG_ERROR("parse wifi_list from NVS failed\n");
        if (root) cJSON_Delete(root);
        return false;
    }

    int count = cJSON_GetArraySize(root);
    bool changed = false;

    for (int i = 0; i < count; )
    {
        cJSON* item = cJSON_GetArrayItem(root, i);
        cJSON* item_ssid = cJSON_GetObjectItem(item, "ssid");

        if (item_ssid && item_ssid->type == cJSON_String &&
            strcmp(item_ssid->valuestring, ssid) == 0)
        {
            cJSON_DeleteItemFromArray(root, i);
            count--;
            changed = true;
        }
        else
        {
            i++;
        }
    }

    if (!changed)
    {
        HIA_LOG_WARNING("ssid '%s' not found\n", ssid);
        cJSON_Delete(root);
        return true;
    }

    char* new_str = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);

    if (new_str == NULL)
    {
        HIA_LOG_ERROR("print wifi_list to string failed\n");
        return false;
    }

    bool res = hia_provision_set_wifiList_to_NV(new_str);
    if (!res)
    {
        HIA_LOG_ERROR("save wifi_list to NVS failed\n");
    }
    free(new_str);
    return res;
}


static bool hia_add_wifiInfo_to_List(cJSON *wifiInfo)
{
    if (wifiInfo == NULL)
    {
        HIA_LOG_WARNING("wifiInfo is NULL\n");
        return false;
    }

    cJSON* ssid_obj = cJSON_GetObjectItem(wifiInfo, "ssid");
    cJSON* psk_obj = cJSON_GetObjectItem(wifiInfo, "psk");
    cJSON* sec_obj = cJSON_GetObjectItem(wifiInfo, "security");

    if (ssid_obj == NULL || psk_obj == NULL || sec_obj == NULL ||
        ssid_obj->type != cJSON_String ||
        psk_obj->type != cJSON_String ||
        sec_obj->type != cJSON_String)
    {
        HIA_LOG_WARNING("invalid wifiInfo fields\n");
        return false;
    }

    const char* ssid = ssid_obj->valuestring;
    const char* psk = psk_obj->valuestring;
    const char* sec_str = sec_obj->valuestring;

    HIA_LOG_DEBUG("ssid: %s\n", ssid);
    HIA_LOG_INFO("ssid: %s, psk: %s, security: %s\n", ssid, psk, sec_str);

    char wifi_list_str[WIFI_LIST_BUF_SIZE] = {0};
    cJSON* root = NULL;

    if (!hia_provision_get_wifiList(wifi_list_str) || wifi_list_str[0] == '\0')
    {
        root = cJSON_CreateArray();
    }
    else
    {
        root = cJSON_Parse(wifi_list_str);
        if (root == NULL || root->type != cJSON_Array)
        {
            if (root)
            {
                cJSON_Delete(root);
            }
            root = cJSON_CreateArray();
        }
    }

    if (root == NULL)
    {
        HIA_LOG_ERROR("create wifi_list array failed\n");
        return false;
    }

    int count = cJSON_GetArraySize(root);
    int same_index = -1;
    int max_id = 0;

    // 检查是否已存在相同的ssid和security
    for (int i = 0; i < count; ++i)
    {
        cJSON* item = cJSON_GetArrayItem(root, i);
        if (item == NULL || item->type != cJSON_Object)
        {
            continue;
        }

        cJSON* id_obj = cJSON_GetObjectItem(item, "id");
        if (id_obj && id_obj->type == cJSON_Number)
        {
            if (id_obj->valueint > max_id)
            {
                max_id = id_obj->valueint;
            }
        }

        cJSON* item_ssid = cJSON_GetObjectItem(item, "ssid");
        cJSON* item_sec = cJSON_GetObjectItem(item, "security");
        if (item_ssid && item_ssid->type == cJSON_String &&
            item_sec && item_sec->type == cJSON_String)
        {
            if (strcmp(item_ssid->valuestring, ssid) == 0 &&
                wifi_stricmp(item_sec->valuestring, sec_str) == 0)
            {
                same_index = i;
            }
        }
    }

    // 如果已存在相同的ssid和security，更新id并移到末尾（作为最新使用的）
    cJSON* new_id_obj = cJSON_GetObjectItem(wifiInfo, "id");
    if (same_index >= 0)
    {
        cJSON* old_item = cJSON_GetArrayItem(root, same_index);
        cJSON* old_id_obj = old_item ? cJSON_GetObjectItem(old_item, "id") : NULL;
        int id_val = 0;
        if (old_id_obj && old_id_obj->type == cJSON_Number)
        {
            id_val = old_id_obj->valueint;
        }
        else
        {
            id_val = max_id + 1;
            max_id = id_val;
        }

        if (new_id_obj == NULL)
        {
            cJSON_AddNumberToObject(wifiInfo, "id", id_val);
        }
        else
        {
            new_id_obj->valueint = id_val;
        }

        // 先删除旧的，再添加到末尾，确保它是“最新的”
        cJSON_DeleteItemFromArray(root, same_index);
        cJSON_AddItemToArray(root, wifiInfo);
    }
    else
    {
        int id_val = max_id + 1;
        if (new_id_obj == NULL)
        {
            cJSON_AddNumberToObject(wifiInfo, "id", id_val);
        }
        else
        {
            new_id_obj->valueint = id_val;
        }

        if (count >= WIFI_LIST_MAX_ENTRIES)
        {
            cJSON_DeleteItemFromArray(root, 0);
        }

        cJSON_AddItemToArray(root, wifiInfo);
    }

    // 转换为json字符串
    char* new_str = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);

    if (new_str == NULL)
    {
        HIA_LOG_ERROR("print wifi_list to string failed\n");
        return false;
    }

    // 存储到NVS
    bool ok = hia_provision_set_wifiList_to_NV(new_str);
    if (!ok)
    {
        HIA_LOG_ERROR("save wifi_list to NVS failed\n");
    }
    free(new_str);
    return ok;
}

void hia_add_provision_network(const char* ssid, const char* password, cy_wcm_security_t security)
{
    HIA_LOG_INFO("ssid: %s, password: %s, security: %d\n", ssid, password, security);

    // 检查ssid和password是否为空
    if (strlen(ssid) == 0 || strlen(password) == 0)
    {
        HIA_LOG_ERROR("ssid or password is empty\n");
        return;
    }

    // 如果是默认wifi，不保存到wifi列表
    if (strcmp(ssid, HIA_WIFI_SSID) == 0)
    {
        HIA_LOG_INFO("[Provision] Skip saving default WiFi to NV: %s\n", ssid);
        return;
    }

    //创建wifiInfo对象，用来存储ssid、password、security
    cJSON *wifiInfo = cJSON_CreateObject();
    if (wifiInfo == NULL) {
        HIA_LOG_ERROR("failed to create wifiInfo object\n");
        return;
    }
    cJSON_AddStringToObject(wifiInfo, "ssid", ssid);
    cJSON_AddStringToObject(wifiInfo, "psk", password);
    cJSON_AddStringToObject(wifiInfo, "security", wifi_security_to_string(security));

    // 调用hia_add_wifiInfo_to_List添加到wifi列表
    hia_add_wifiInfo_to_List(wifiInfo);
    HIA_LOG_INFO("add ssid: %s to wifi list success\n", ssid);

}

void hia_remove_provision_network(const char* ssid)
{
    if (ssid == NULL || strlen(ssid) == 0)
    {
        return;
    }
    HIA_LOG_INFO("removing ssid: %s\n", ssid);
    bool ok = hia_delete_wifiInfo_to_List(ssid);
    if (ok)
    {
        HIA_LOG_INFO("ssid: %s removed successfully\n", ssid);
    }
    else
    {
        HIA_LOG_ERROR("failed to remove ssid: %s\n", ssid);
    }
}

//删除所有配网网络
bool hia_remove_provision_all_network(void)
{

    HIA_LOG_INFO("removing all ssid\n");

    bool ret = hia_nv_set_config(HIA_WIFI_LIST_NV_KEY, "", 1);
    if (!ret)
    {
        HIA_LOG_ERROR("removing all ssid failed\n");
        return false;
    }
    HIA_LOG_INFO("removing all ssid success\n");

    return true;
}

bool hia_provision_get_last_network(char *ssid, char *password, cy_wcm_security_t *security)
{
    char *wifi_list_str = (char *)pvPortMalloc(WIFI_LIST_BUF_SIZE);
    if (wifi_list_str == NULL)
    {
        HIA_LOG_ERROR("[Provision] Failed to allocate memory for wifi_list_str\n");
        return false;
    }
    memset(wifi_list_str, 0, WIFI_LIST_BUF_SIZE);

    if (!hia_provision_get_wifiList(wifi_list_str) || wifi_list_str[0] == '\0')
    {
        HIA_LOG_ERROR("[Provision] No WiFi list in NV or empty\n");
        vPortFree(wifi_list_str);
        return false;
    }
    HIA_LOG_INFO("[Provision] WiFi List from NV: %s\n", wifi_list_str);

    cJSON* root = cJSON_Parse(wifi_list_str);
    vPortFree(wifi_list_str); // Free string after parsing

    if (root == NULL || root->type != cJSON_Array)
    {
        if (root) cJSON_Delete(root);
        return false;
    }

    int count = cJSON_GetArraySize(root);
    if (count <= 0)
    {
        cJSON_Delete(root);
        return false;
    }

    // Get the last item (most recently added)
    cJSON* item = cJSON_GetArrayItem(root, count - 1);
    if (item == NULL)
    {
        cJSON_Delete(root);
        return false;
    }

    cJSON* ssid_obj = cJSON_GetObjectItem(item, "ssid");
    cJSON* psk_obj = cJSON_GetObjectItem(item, "psk");
    cJSON* sec_obj = cJSON_GetObjectItem(item, "security");

    if (ssid_obj && ssid_obj->valuestring && ssid)
    {
        strncpy(ssid, ssid_obj->valuestring, HIA_WIFI_SSID_MAX_LEN);
        ssid[HIA_WIFI_SSID_MAX_LEN] = '\0';
    }
    
    if (psk_obj && psk_obj->valuestring && password)
    {
        strncpy(password, psk_obj->valuestring, HIA_WIFI_PWD_MAX_LEN);
        password[HIA_WIFI_PWD_MAX_LEN] = '\0';
    }

    if (sec_obj && sec_obj->valuestring && security)
    {
        *security = wifi_security_from_string(sec_obj->valuestring);
    }
    else if (security)
    {
        *security = CY_WCM_SECURITY_WPA2_AES_PSK; // Default
    }

    cJSON_Delete(root);
    return true;
}

bool hia_provision_select_best_network(char *ssid, char *password, cy_wcm_security_t *security)
{

    if (hia_service_GetWorkMode() == HIA_WORK_MODE_FACTORY)
    {
        //如果是厂测模式，则返回默认wifi信息
        HIA_LOG_INFO("[Provision] Factory mode, skip selecting best network, return default wifi info\n");
        hia_service_get_default_wifi_info(ssid, password, security);
        return true;
    }

    // 1. 获取本地WiFi列表
    char *wifi_list_str = (char *)pvPortMalloc(WIFI_LIST_BUF_SIZE);
    if (wifi_list_str == NULL)
    {
        HIA_LOG_ERROR("[Provision] Failed to allocate memory for wifi_list_str\n");
        // // 内存分配失败，返回失败
        return false;
    }
    memset(wifi_list_str, 0, WIFI_LIST_BUF_SIZE);

    if (!hia_provision_get_wifiList(wifi_list_str) || wifi_list_str[0] == '\0')
    {
        vPortFree(wifi_list_str);
        // 如果本地没有列表，尝试返回默认配置
         HIA_LOG_INFO("[Provision] WiFi list is null.\n");
        return false;
    }

    cJSON* root = cJSON_Parse(wifi_list_str);
    vPortFree(wifi_list_str); // Free string after parsing

    if (root == NULL || root->type != cJSON_Array)
    {
        if (root) cJSON_Delete(root);
        HIA_LOG_ERROR("[Provision] Invalid WiFi list\n");
        // wifi列表为空或者无效列表，返回失败
        return false;
    }

    int list_count = cJSON_GetArraySize(root);
    HIA_LOG_INFO("[Provision] WiFi List from NV (Count: %d): ", list_count);
    for (int i = 0; i < list_count; i++)
    {
        cJSON* item = cJSON_GetArrayItem(root, i);
        cJSON* item_ssid = cJSON_GetObjectItem(item, "ssid");
        if (item_ssid && item_ssid->valuestring)
        {
             HIA_LOG_INFO("%s, ", item_ssid->valuestring);
        }
    }
    HIA_LOG_INFO("\n");

    // 2. 扫描周围WiFi网络 (使用scan_task同步接口)
    // Allocate scan results on heap to save stack space
    cy_wcm_scan_result_t *scan_results = (cy_wcm_scan_result_t *)pvPortMalloc(sizeof(cy_wcm_scan_result_t) * 20);
    if (scan_results == NULL)
    {
        cJSON_Delete(root);
        HIA_LOG_ERROR("[Provision]memory error\n");
        // 内存分配失败，返回失败
        return false;
    }
    
    uint32_t num_scan_results = 0;
    // 使用同步接口，超时10秒
    cy_rslt_t rslt = scan_start_sync(scan_results, 20, &num_scan_results, 10000);
    
    if (rslt != CY_RSLT_SUCCESS || num_scan_results == 0)
    {
        HIA_LOG_ERROR("[Provision] Scan failed or no networks found (rslt=0x%lx, count=%lu)\n", rslt, num_scan_results);
        // 扫描失败
        vPortFree(scan_results);
        cJSON_Delete(root);
        HIA_LOG_INFO("[Provision]scan fail.\n");
        // 扫描失败，返回失败
        return false;
    }

    HIA_LOG_INFO("[Provision] Scanned WiFi (Count: %lu): ", num_scan_results);
    for (uint32_t i = 0; i < num_scan_results; i++)
    {
        /*HIA_LOG_INFO("%s, RSSI: %d, Sec: %d\n", 
                     scan_results[i].SSID, 
                     scan_results[i].signal_strength, 
                     scan_results[i].security);*/
        HIA_LOG_INFO("num:%d:[%s],\n", i, scan_results[i].SSID);
    }
    //HIA_LOG_INFO("\n");

    // 3. 匹配逻辑：寻找本地列表中存在，且扫描结果中信号最强的网络
    int best_rssi = -1000; // 初始为极小值
    int best_match_index = -1; // 本地列表中的索引
    
    // int list_count = cJSON_GetArraySize(root); // Already declared above
    
    // 遍历扫描结果（通常扫描结果已经按RSSI排序，但为了保险起见还是遍历找最大）
    for (uint32_t s = 0; s < num_scan_results; s++)
    {
        // 过滤掉信号太差的（可选，例如低于-90dBm）
        if (scan_results[s].signal_strength < -90) continue;

        // 遍历本地列表进行匹配
        for (int l = 0; l < list_count; l++)
        {
            cJSON* item = cJSON_GetArrayItem(root, l);
            cJSON* item_ssid = cJSON_GetObjectItem(item, "ssid");
            cJSON* item_sec = cJSON_GetObjectItem(item, "security");
            
            if (item_ssid && item_ssid->valuestring && 
                strcmp(item_ssid->valuestring, (char*)scan_results[s].SSID) == 0)
            {
                // SSID匹配，还需要检查加密方式是否兼容（简单起见，这里假设SSID相同就是同一个网络）
                // 如果需要严格匹配加密方式，可以在这里加逻辑
                
                // 找到一个匹配项，检查信号强度是否是当前最优
                if (scan_results[s].signal_strength > best_rssi)
                {
                    best_rssi = scan_results[s].signal_strength;
                    best_match_index = l;
                }
            }
        }
    }

    // 4. 如果找到了最佳匹配
    if (best_match_index >= 0)
    {
        cJSON* item = cJSON_GetArrayItem(root, best_match_index);
        cJSON* ssid_obj = cJSON_GetObjectItem(item, "ssid");
        
        if (ssid_obj && ssid_obj->valuestring)
        {
             HIA_LOG_INFO("[Provision] Selected Best Network: %s (RSSI: %d)\n", ssid_obj->valuestring, best_rssi);
        }

        cJSON* psk_obj = cJSON_GetObjectItem(item, "psk");
        cJSON* sec_obj = cJSON_GetObjectItem(item, "security");

        if (ssid_obj && ssid_obj->valuestring && ssid)
        {
            strncpy(ssid, ssid_obj->valuestring, HIA_WIFI_SSID_MAX_LEN);
            ssid[HIA_WIFI_SSID_MAX_LEN] = '\0';
        }
        
        if (psk_obj && psk_obj->valuestring && password)
        {
            strncpy(password, psk_obj->valuestring, HIA_WIFI_PWD_MAX_LEN);
            password[HIA_WIFI_PWD_MAX_LEN] = '\0';
        }

        if (sec_obj && sec_obj->valuestring && security)
        {
            *security = wifi_security_from_string(sec_obj->valuestring);
        }
        else if (security)
        {
            *security = CY_WCM_SECURITY_WPA2_AES_PSK;
        }
        
        HIA_LOG_DEBUG("[Provision] Selected best network: %s (RSSI: %d)\n", ssid, best_rssi);
        vPortFree(scan_results);
        cJSON_Delete(root);
        return true;
    }

    vPortFree(scan_results);
    cJSON_Delete(root);
    // 没有匹配到合适网络，返回失败
    HIA_LOG_INFO("[Provision] No matching network found.\n");
    return false;
}

static char g_conf_ssid[HIA_WIFI_SSID_MAX_LEN + 1] = {0};
static char g_conf_pwd[HIA_WIFI_PWD_MAX_LEN + 1] = {0};
static cy_wcm_security_t g_conf_sec = CY_WCM_SECURITY_WPA2_AES_PSK;
static SemaphoreHandle_t g_conf_mutex = NULL;

void hia_wifi_provision_init(void)
{
    HIA_LOG_INFO("init wifi provision\n");
    if (g_conf_mutex == NULL)
    {
        g_conf_mutex = xSemaphoreCreateMutex();
    }
    if (g_conf_mutex)
    {
        if (xSemaphoreTake(g_conf_mutex, portMAX_DELAY) == pdTRUE)
        {
            cy_wcm_security_t sec;
            char ssid[HIA_WIFI_SSID_MAX_LEN + 1];
            char pwd[HIA_WIFI_PWD_MAX_LEN + 1];
            ssid[0] = '\0';
            pwd[0] = '\0';
            /*if (hia_service_get_default_wifi_info(ssid, pwd, &sec))
            {
                strncpy(g_conf_ssid, ssid, HIA_WIFI_SSID_MAX_LEN);
                g_conf_ssid[HIA_WIFI_SSID_MAX_LEN] = '\0';
                strncpy(g_conf_pwd, pwd, HIA_WIFI_PWD_MAX_LEN);
                g_conf_pwd[HIA_WIFI_PWD_MAX_LEN] = '\0';
                g_conf_sec = sec;
            }*/
            xSemaphoreGive(g_conf_mutex);
        }
    }
}

void hia_wifi_provision_set(const char* ssid, const char* pwd, cy_wcm_security_t sec)
{
    if (g_conf_mutex == NULL)
    {
        hia_wifi_provision_init();
    }
    if (xSemaphoreTake(g_conf_mutex, portMAX_DELAY) == pdTRUE)
    {
        if (ssid)
        {
            strncpy(g_conf_ssid, ssid, HIA_WIFI_SSID_MAX_LEN);
            g_conf_ssid[HIA_WIFI_SSID_MAX_LEN] = '\0';
        }
        if (pwd)
        {
            strncpy(g_conf_pwd, pwd, HIA_WIFI_PWD_MAX_LEN);
            g_conf_pwd[HIA_WIFI_PWD_MAX_LEN] = '\0';
        }
        g_conf_sec = sec;
        // Note: Do NOT save to wifi_list here. Only save after successful connection.
        xSemaphoreGive(g_conf_mutex);
    }
}

void hia_wifi_provision_get(char* ssid, char* pwd, cy_wcm_security_t* sec)
{
    if (g_conf_mutex == NULL)
    {
        hia_wifi_provision_init();
    }
    if (xSemaphoreTake(g_conf_mutex, portMAX_DELAY) == pdTRUE)
    {
        if (ssid)
        {
            strncpy(ssid, g_conf_ssid, HIA_WIFI_SSID_MAX_LEN);
            ssid[HIA_WIFI_SSID_MAX_LEN] = '\0';
        }
        if (pwd)
        {
            strncpy(pwd, g_conf_pwd, HIA_WIFI_PWD_MAX_LEN);
            pwd[HIA_WIFI_PWD_MAX_LEN] = '\0';
        }
        if (sec)
        {
            *sec = g_conf_sec;
        }
        xSemaphoreGive(g_conf_mutex);
    }
}

