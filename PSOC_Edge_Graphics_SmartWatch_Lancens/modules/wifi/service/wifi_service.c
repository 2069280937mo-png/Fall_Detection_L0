#include "wifi_service.h"
#include "cy_wcm.h"
#include "lwip/netif.h"
#include "stdio.h"
#include <string.h>
#include "hia_nv.h"
#include "hia_nv_key.h"
#include "hia_time.h"
#include "wifi_task.h"
#include "wifi_Provision.h"
#include "hia_register.h"
#include "hia_activate.h"
#include "hia_string.h"
#include "hia_log.h"
#include "log_control.h"
#include "cy_syslib.h"
#include "hia_crc32.h"
#include <stddef.h>

// ====== 分享绑定状态管理 ======
static bool s_bind_pending = false;

void hia_bind_set_pending(bool pending) { s_bind_pending = pending; }
bool hia_bind_is_pending(void)          { return s_bind_pending; }

bool hia_bind_set_userid(const char *userId)
{
    if (userId == NULL) return false;
    if (strlen(userId) == 0)
    {
        return hia_nv_set_config(HIA_BIND_USERID_NV_KEY, "", 1);
    }
    return hia_nv_set_config(HIA_BIND_USERID_NV_KEY, userId, (uint32_t)(strlen(userId) + 1));
}

bool hia_bind_get_userid(char *userId, uint32_t size)
{
    if (userId == NULL || size == 0) return false;
    return hia_nv_get_config(HIA_BIND_USERID_NV_KEY, userId, &size);
}



static HIA_SERVICE serviceData;


void hia_service_init(void)
{
    HIA_SERVICE_T pdata = &serviceData;
    HIA_LOG_INFO("hia_service_init\n");

    (void)hia_service_set_current_ssid(HIA_WIFI_SSID);

    //work mode
    //pdata->work_mode = hia_service_GetWorkMode_to_NVS();
    pdata->work_mode = hia_service_GetWorkMode();
    if (pdata->work_mode == HIA_WORK_MODE_NORMAL) {
        pdata->work_mode = HIA_WORK_MODE_NORMAL;
    }
    ////printf("[serviceInit]: work mode is %d\n", pdata->work_mode);

    //node
    //pdata->work_mode = hia_service_GetNode_to_NVS();
    pdata->node = hia_service_GetNode_to_NVS();
    ////printf("[serviceInit]: node is %d\n", pdata->node);

    //uid
    // hia_service_set_uid("d5cf383f86874deab8071f83e9db210f");
    // hia_service_set_uid("00000000000000000000000000000000000000");
    // hia_service_set_aws_thingName("");
    // hia_service_set_aws_certificateValidityTs(0);
    // aws_factory_reset_clear_flash();
    hia_service_get_uid_to_NVS(pdata->uid);
    if (strlen(pdata->uid) == 0 || strcmp(pdata->uid, "00000000000000000000000000000000000000") == 0) {
        hia_service_set_uid("");
    }
    HIA_LOG_INFO("[serviceInit]: uid is %s\n", pdata->uid);

    //读一下注册事物
    hia_service_get_aws_thingName_to_NVS(pdata->aws_thingName, sizeof(pdata->aws_thingName));
    HIA_LOG_INFO("[serviceInit]: aws_thingName is %s\n", pdata->aws_thingName);
    //读一下证书生效时间
    hia_service_get_aws_certificateValidityTs_to_NVS(&pdata->aws_certificateValidityTs);
    char cert_ts_str[32];
    hia_i64_to_dec(cert_ts_str, sizeof(cert_ts_str), pdata->aws_certificateValidityTs);
    HIA_LOG_INFO("[serviceInit]: aws_certificateValidityTs is %s\n", cert_ts_str);
//在这里读一下区域信息
    pdata->node = hia_service_GetNode_to_NVS();
    const char *node_name = "unknown";
    switch (pdata->node)
    {
        case HIA_NODE_MODE_CHINA:  node_name = "china";  break;
        case HIA_NODE_MODE_USA:    node_name = "usa";    break;
        case HIA_NODE_MODE_EUROPE: node_name = "europe"; break;
        default:                   node_name = "unknown";break;
    }
    HIA_LOG_INFO("[serviceInit]: node_mode is %d (%s)\n", (int)pdata->node, node_name);
    //mac;设备MAC地址
    // hia_service_get_mac_to_module(pdata->mac);
    // if (strlen(pdata->mac) > 0) {
    //     hia_service_set_mac(pdata->mac);
    // }
    // ////printf("[serviceInit]: mac is %s\n", pdata->mac);

    //mac人工写入
    //hia_service_set_mac_to_NVS("00:A0:50:76:ad:01");
    hia_service_set_mac_to_NVS();
    hia_service_get_mac_to_NVS(pdata->mac);
    if (strlen(pdata->mac) > 0) {
        hia_service_set_mac(pdata->mac);
    }
    //printf("[serviceInit]: mac is %s\n", pdata->mac);

    // 删除所有配网网络
    //hia_remove_provision_all_network();
    
    // Load last WiFi from NV
    /*char ssid[HIA_WIFI_SSID_MAX_LEN + 1] = {0};
    char password[HIA_WIFI_PWD_MAX_LEN + 1] = {0};
    cy_wcm_security_t security = CY_WCM_SECURITY_WPA2_AES_PSK;
    if (hia_provision_get_last_network(ssid, password, &security))
    {
        HIA_LOG_INFO("[serviceInit]: Loaded WiFi from NV: %s\n", ssid);
        hia_wifi_provision_set(ssid, password, security);
    }
    else
    {
        HIA_LOG_INFO("[serviceInit]: No WiFi config in NV, using default HIAwatch.\n");
        // Default credentials
        strncpy(ssid, "HIAwatch", HIA_WIFI_SSID_MAX_LEN);
        ssid[HIA_WIFI_SSID_MAX_LEN] = '\0';
        strncpy(password, "HIA123456", HIA_WIFI_PWD_MAX_LEN);
        password[HIA_WIFI_PWD_MAX_LEN] = '\0';
        security = CY_WCM_SECURITY_WPA2_AES_PSK;

        // Apply configuration
        hia_wifi_provision_set(ssid, password, security);
        
        // Save to NV (hotspot list)
        hia_add_provision_network(ssid, password, security);
    }*/

    //printf("hia_service_init end.\n");
}

void hia_service_SetWorkMode(HIA_WORK_MODE mode)
{
    HIA_SERVICE_T pdata = &serviceData;
    pdata->work_mode = mode;
   ////printf("[SetWorkMode]: set work mode is %d\n", pdata->work_mode);

    char work_mode[16] = {0};
    switch (pdata->work_mode)
    {
    case HIA_WORK_MODE_NORMAL://正常模式
       ////printf("[SetWorkMode]: set work mode is normal\n");
        snprintf(work_mode, sizeof(work_mode), "normal");
        break;
    case HIA_WORK_MODE_FACTORY:
       ////printf("[SetWorkMode]: set work mode is factory\n");
        snprintf(work_mode, sizeof(work_mode), "factory");
        break;
    default:
       ////printf("[SetWorkMode]: set unknown work mode\n");
        snprintf(work_mode, sizeof(work_mode), "normal");
        break;
    }

    // 保存工作模式到NVS
   ////printf("[SetWorkMode]: saving work mode to NVS: %s\n", work_mode);
    // 确保包含字符串结束符，避免内存对齐问题
    //hia_nv_set_config(HIA_WORK_MODE_KEY, work_mode, strlen(work_mode) + 1);
   ////printf("[SetWorkMode]: NVS save completed\n");
}

HIA_WORK_MODE hia_service_GetWorkMode(void)
{
    HIA_SERVICE_T pdata = &serviceData;

    ////printf("[GetWorkMode]: work mode is %d\n", pdata->work_mode);
    return pdata->work_mode;
}

//从NV取工作模式
// HIA_WORK_MODE hia_service_GetWorkMode_to_NVS(void)
// {
//     char work_mode_nvs[16] = {0};
//     bool ret = hia_nv_get_config(HIA_WORK_MODE_KEY, work_mode_nvs, sizeof(work_mode_nvs));
//     if (!ret) {
//         //printf("[GetWorkMode_to_NVS]: get work mode failed\n");
//         return HIA_WORK_MODE_NORMAL;
//     }

//     if (strncmp(work_mode_nvs, "normal", strlen("normal")) == 0) {
//         //printf("[GetWorkMode_to_NVS]: work mode is normal\n");
//         return HIA_WORK_MODE_NORMAL;
//     } else if (strncmp(work_mode_nvs, "factory", strlen("factory")) == 0) {
//         //printf("[GetWorkMode_to_NVS]: work mode is factory\n");
//         return HIA_WORK_MODE_FACTORY;
//     } else {
//         //printf("[GetWorkMode_to_NVS]: unknown work mode %s\n", work_mode_nvs);
//         return HIA_WORK_MODE_NORMAL;
//     }

//     return HIA_WORK_MODE_NORMAL;
// }

void hia_service_SetNode(HIA_NODE node)
{
    HIA_SERVICE_T pdata = &serviceData;
    pdata->node = node;
    ////printf("[hia_service_SetNode]: set node is %d\n", pdata->node);

    char node_str[16] = {0};
    switch (pdata->node)
    {
    case HIA_NODE_MODE_CHINA:
        ////printf("[hia_service_SetNode]: set node is china\n");
        snprintf(node_str, sizeof(node_str), "china");
        break;
    case HIA_NODE_MODE_USA:
        ////printf("[hia_service_SetNode]: set node is usa\n");
        snprintf(node_str, sizeof(node_str), "usa");
        break;
    case HIA_NODE_MODE_EUROPE:
        ////printf("[SetNohia_service_SetNodede]: set node is europe\n");
        snprintf(node_str, sizeof(node_str), "europe");
        break;
    default:
        ////printf("[hia_service_SetNode]: set unknown node\n");
        snprintf(node_str, sizeof(node_str), "unknown");
        break;
    }

    // 保存节点到NVS
    ////printf("[hia_service_SetNode]: saving node to NVS: %s\n", node_str);
    (void)hia_nv_set_config(HIA_NODE_KEY, node_str, (uint32_t)(strlen(node_str) + 1));
    //////printf("[hia_service_SetNode]: NVS save completed\n");
}

HIA_NODE hia_service_GetNode(void)
{
    HIA_SERVICE_T pdata = &serviceData;

    //printf("[hia_service_GetNode]: node is %d\n", pdata->node);
    return pdata->node;
}

HIA_NODE hia_service_GetNode_to_NVS(void)
{
    char node_str_nvs[16] = {0};
    uint32_t cap = (uint32_t)sizeof(node_str_nvs);
    bool ret = hia_nv_get_config(HIA_NODE_KEY, node_str_nvs, &cap);
    if (!ret)
    {
        return HIA_NODE_UNKNOWN;
    }
    node_str_nvs[sizeof(node_str_nvs) - 1] = '\0';

    if (strncmp(node_str_nvs, "china", strlen("china")) == 0)
    {
        return HIA_NODE_MODE_CHINA;
    }
    if (strncmp(node_str_nvs, "usa", strlen("usa")) == 0)
    {
        return HIA_NODE_MODE_USA;
    }
    if (strncmp(node_str_nvs, "europe", strlen("europe")) == 0)
    {
        return HIA_NODE_MODE_EUROPE;
    }
    return HIA_NODE_UNKNOWN;
}

// HIA_NODE hia_service_GetNode_to_NVS(void)
// {
//     char node_str_nvs[16] = {0};
//     bool ret = hia_nv_get_config(HIA_NODE_KEY, node_str_nvs, sizeof(node_str_nvs));
//     if (!ret) {
//         //printf("[hia_service_GetNode_to_NVS]: get node failed\n");
//         return HIA_NODE_UNKNOWN;
//     }

//     if (strncmp(node_str_nvs, "china", strlen("china")) == 0) {
//         //printf("[hia_service_GetNode_to_NVS]: node is china\n");
//         return HIA_NODE_MODE_CHINA;
//     } else if (strncmp(node_str_nvs, "usa", strlen("usa")) == 0) {
//         //printf("[hia_service_GetNode_to_NVS]: node is usa\n");
//         return HIA_NODE_MODE_USA;
//     } else if (strncmp(node_str_nvs, "europe", strlen("europe")) == 0) {
//         //printf("[hia_service_GetNode_to_NVS]: node is europe\n");
//         return HIA_NODE_MODE_EUROPE;
//     } else {
//         //printf("[hia_service_GetNode_to_NVS]: unknown node %s\n", node_str_nvs);
//         return HIA_NODE_UNKNOWN;
//     }
// }


//检查UID是否有效
bool hia_service_check_uid(void)
{
    char uid[HIA_UID_BUF_LEN] = {0};

    //bool ret = hia_service_get_uid_to_NVS(uid);
    bool ret = hia_service_get_uid(uid);
    if (!ret || strlen(uid) == 0) {
        ////printf("[hia_service_check_uid]: uid %s is invalid\n", uid);
        return false;
    }
    ////printf("[hia_service_check_uid]: uid %s is valid\n", uid);
    return true;
}

bool hia_service_set_uid(const char *uid)
{
    HIA_SERVICE_T pdata = &serviceData;
    if (uid == NULL || strlen(uid) >= sizeof(pdata->uid)) { 
        //printf("[hia_service_set_uid]: invalid uid buffer\n");
        return false;
    }

    strncpy(pdata->uid, uid, sizeof(pdata->uid) - 1);
    pdata->uid[sizeof(pdata->uid) - 1] = '\0'; // 确保字符串结束

    bool ret = hia_nv_set_config(HIA_UID_NV_KEY, pdata->uid, strlen(pdata->uid) + 1);
    if (!ret) {
        //printf("[hia_service_set_uid]: save uid to NVS failed\n");
        return false;
    }

    //printf("[hia_service_set_uid]: uid %s saved to NVS\n", pdata->uid);
    return true;
}

bool hia_service_get_uid(char *uid)
{
    HIA_SERVICE_T pdata = &serviceData;
    if (uid == NULL) {
        //printf("[hia_service_get_uid]: invalid uid buffer\n");
        return false;
    }

    strncpy(uid, pdata->uid, sizeof(pdata->uid) - 1);
    uid[sizeof(pdata->uid) - 1] = '\0'; // 确保字符串结束
    ////printf("[hia_service_get_uid]: uid %s\n", uid);
    return true;
}

//判断是否存储了授权码
bool hia_service_get_uid_to_NVS(char *uid)
{
    HIA_SERVICE_T pdata = &serviceData;
    if (uid == NULL) {
        //printf("[hia_service_get_uid_to_NVS]: invalid uid buffer\n");
        return false;
    }

    uint32_t cap = sizeof(pdata->uid);
    bool ret = hia_nv_get_config(HIA_UID_NV_KEY, uid, &cap);
    if (!ret) {
        //printf("[hia_service_get_uid_to_NVS]: get uid failed\n");
        return false;
    }
    uid[sizeof(pdata->uid) - 1] = '\0';

    // 确保字符串结束
    strncpy(pdata->uid, uid, sizeof(pdata->uid) - 1);
    pdata->uid[sizeof(pdata->uid) - 1] = '\0'; // 确保字符串结束
    return true;
}

bool hia_service_set_aws_thingName(const char *thingName)
{
    if (thingName == NULL)
    {
        return false;
    }
    return hia_nv_set_config(HIA_AWS_THINGNAME_NV_KEY, thingName, (uint32_t)(strlen(thingName) + 1));
}

bool hia_service_get_aws_thingName_to_NVS(char *out, uint32_t out_size)
{
    if (out == NULL || out_size == 0)
    {
        return false;
    }
    uint32_t cap = out_size;
    bool ret = hia_nv_get_config(HIA_AWS_THINGNAME_NV_KEY, out, &cap);
    if (!ret)
    {
        out[0] = '\0';
        return false;
    }
    out[out_size - 1] = '\0';
    return true;
}

bool hia_service_set_aws_certificateValidityTs(long long ts_ms)
{
    return hia_nv_set_config(HIA_AWS_CERT_VALIDITY_TS_NV_KEY, &ts_ms, (uint32_t)sizeof(ts_ms));
}

bool hia_service_get_aws_certificateValidityTs_to_NVS(long long *out_ts_ms)
{
    if (out_ts_ms == NULL)
    {
        return false;
    }
    long long v = 0;
    uint32_t cap = (uint32_t)sizeof(v);
    bool ret = hia_nv_get_config(HIA_AWS_CERT_VALIDITY_TS_NV_KEY, &v, &cap);
    if (!ret || cap != sizeof(v))
    {
        *out_ts_ms = 0;
        return false;
    }
    *out_ts_ms = v;
    return true;
}


//判断是否注册
bool hia_service_get_registered(void)
{
    HIA_SERVICE_T pdata = &serviceData;

    // 从NVS获取注册状态
    char uid[HIA_UID_BUF_LEN] = {0};
    pdata->is_registered = hia_service_get_uid(uid);
    if (strlen(uid) == 0 ||
        strcmp(uid, "00000000000000000000000000000000") == 0 ||
        strcmp(uid, "00000000000000000000000000000000000000") == 0) {
        pdata->is_registered = false;
    }
    else {
        pdata->is_registered = true;
    }
    ////printf("[hia_service_get_registered]: is_registered is %d\n", pdata->is_registered);

    return pdata->is_registered;
}

//activate;激活状态
bool hia_service_check_activate(void)
{
    bool activate = false;

    activate = hia_service_get_activate();
    return (activate);
}

//设置激活状态
bool hia_service_set_activate(bool activate)
{
    HIA_SERVICE_T pdata = &serviceData;
    pdata->activate = activate;
    char activate_str[2] = {0};
    snprintf(activate_str, sizeof(activate_str), "%d", pdata->activate);

    bool ret = hia_nv_set_config(HIA_ACTIVATE_NV_KEY, activate_str, strlen(activate_str) + 1);
    if (!ret) {
        //printf("[hia_service_set_activate]: save activate to NVS failed\n");
        return false;
    }

    //printf("[hia_service_set_activate]: activate %d saved to NVS\n", pdata->activate);
    return true;
}

//获取激活状态
bool hia_service_get_activate(void)
{
    HIA_SERVICE_T pdata = &serviceData;

    return pdata->activate;
}

bool hia_service_get_activate_to_NVS(void)
{
    HIA_SERVICE_T pdata = &serviceData;
    char activate_str[2] = {0};
    uint32_t len = sizeof(activate_str);

    bool ret = hia_nv_get_config(HIA_ACTIVATE_NV_KEY, activate_str, &len);
    if (!ret) {
        //printf("[hia_service_get_activate_to_NVS]: get activate failed\n");
        return false;
    }
    int activate_int = 0;
    hia_string_to_Int(activate_str, &activate_int);
    if (activate_int == 0) {
        pdata->activate = false;
    } else if (activate_int == 1) {
        pdata->activate = true;
    } else {
        pdata->activate = false;
    }
    //printf("[hia_service_get_activate_to_NVS]: activate_str %d\n", activate_int);
    //printf("[hia_service_get_activate_to_NVS]: activate %d\n", pdata->activate);
    
    return pdata->activate;
}

bool hia_service_set_mac(const char *mac)
{
    HIA_SERVICE_T pdata = &serviceData;
    if (mac == NULL || strlen(mac) >= sizeof(pdata->mac)) { 
        ////printf("[hia_service_set_mac]: invalid mac buffer\n");
        return false;
    }

    strncpy(pdata->mac, mac, sizeof(pdata->mac) - 1);
    pdata->mac[sizeof(pdata->mac) - 1] = '\0'; // 确保字符串结束
    ////printf("[hia_service_set_mac]: mac %s saved to NVS\n", pdata->mac);
    //printf("[hia_service_set_mac]: mac is %s \n", pdata->mac);
    return true;
}

void hia_service_get_mac(char *mac)
{
    HIA_SERVICE_T pdata = &serviceData;
    strncpy(mac, pdata->mac, sizeof(pdata->mac) - 1);
    mac[sizeof(pdata->mac) - 1] = '\0'; // 确保字符串结束
    //printf("[hia_service_get_mac]: mac is %s \n", pdata->mac);
}

bool hia_service_set_mac_to_NVS(void)
{
    HIA_SERVICE_T pdata = &serviceData;

    uint64_t uniqueId = Cy_SysLib_GetUniqueId();
    HIA_LOG_INFO("Silicon Unique ID: 0x%08lx%08lx\n", (uint32_t)(uniqueId >> 32), (uint32_t)uniqueId);

    uint32_t crc = hia_crc32(&uniqueId, sizeof(uniqueId));
    uint32_t suffix = crc & 0xFFFFFFU;
    HIA_LOG_INFO("MAC CRC32 suffix: 0x%06X\n", suffix);

    char macstr[18] = {0};
    snprintf(macstr, sizeof(macstr), "%02X:%02X:%02X:%02X:%02X:%02X",
             0xC0, 0x00, 0x00,
             (uint8_t)(suffix >> 16), (uint8_t)(suffix >> 8), (uint8_t)suffix);

    if (macstr == NULL || strlen(macstr) >= sizeof(pdata->mac)) {
        HIA_LOG_ERROR("[hia_service_set_mac_to_NVS]: invalid mac buffer\n");
        return false;
    }
    bool ret = hia_nv_set_config(HIA_MAC_NV_KEY, macstr, strlen(macstr) + 1);
    if (!ret) {
        HIA_LOG_WARNING("save mac to NVS failed\n");
        return false;
    }
    HIA_LOG_INFO("mac %s saved to NVS\n", macstr);
    return true;
}


void hia_service_get_mac_to_NVS(char *mac)
{
    HIA_SERVICE_T pdata = &serviceData;
    uint32_t cap = sizeof(pdata->mac);
    bool ret = hia_nv_get_config(HIA_MAC_NV_KEY, pdata->mac, &cap);
    if (!ret) {
        //printf("[hia_service_get_mac_to_NVS]: get mac failed\n");
        return;
    }
    pdata->mac[sizeof(pdata->mac) - 1] = '\0'; // 确保字符串结束
    strncpy(mac, pdata->mac, sizeof(pdata->mac) - 1);
    mac[sizeof(pdata->mac) - 1] = '\0'; // 确保字符串结束
}

void hia_service_get_mac_to_module(char *mac)
{
    HIA_SERVICE_T pdata = &serviceData;
    if (mac == NULL) {
        //printf("[hia_service_get_mac_to_module]: invalid mac buffer\n");
        return;
    }
    hia_get_mac_to_module(pdata->mac);
    strncpy(mac, pdata->mac, sizeof(pdata->mac) - 1);
    mac[sizeof(pdata->mac) - 1] = '\0'; // 确保字符串结束
}

bool hia_service_set_ip(const char *ip)
{
    HIA_SERVICE_T pdata = &serviceData;
    if (ip == NULL || strlen(ip) >= sizeof(pdata->ip)) {
        //printf("[hia_service_set_ip]: invalid ip buffer\n");
        return false;
    }
    strncpy(pdata->ip, ip, sizeof(pdata->ip) - 1);
    pdata->ip[sizeof(pdata->ip) - 1] = '\0';
    return true;
}

void hia_service_get_ip(char *ip)
{
    HIA_SERVICE_T pdata = &serviceData;
    if (ip == NULL) {
         strncpy(ip, "127.0.0.0", sizeof(pdata->ip) - 1);
         ip[sizeof(pdata->ip) - 1] = '\0';
        return;
    }
    strncpy(ip, pdata->ip, sizeof(pdata->ip) - 1);
    ip[sizeof(pdata->ip) - 1] = '\0';
}

void hia_service_get_ip_to_network(char *ip)
{
    HIA_SERVICE_T pdata = &serviceData;

    if (hia_get_ip_to_network(ip)) {
        //printf("[MQTT][hia_service_get_ip_to_network]ip: %s\n", ip);
    } else {
        //printf("[MQTT][hia_service_get_ip_to_network]get ip failed\n");
        strncpy(ip, "127.0.0.0", sizeof(pdata->ip) - 1);
        ip[sizeof(pdata->ip) - 1] = '\0';
    }

    strncpy(pdata->ip, ip, sizeof(pdata->ip) - 1);
    pdata->ip[sizeof(pdata->ip) - 1] = '\0';
}

bool hia_service_get_default_wifi_info(char *ssid, char *password, cy_wcm_security_t *security)
{
    HIA_SERVICE_T pdata = &serviceData;
    strncpy(ssid, HIA_WIFI_SSID, HIA_WIFI_SSID_MAX_LEN);
    ssid[HIA_WIFI_SSID_MAX_LEN] = '\0';
    strncpy(password, HIA_WIFI_PASSWORD, HIA_WIFI_PWD_MAX_LEN);
    password[HIA_WIFI_PWD_MAX_LEN] = '\0';
    *security = HIA_WIFI_SECURITY;
    return true;
}


bool hia_service_set_current_ssid(const char *ssid)
{
    HIA_SERVICE_T pdata = &serviceData;

    const char *src = ssid;
    if (src == NULL || src[0] == '\0')
    {
        src = HIA_WIFI_SSID;
    }

    strncpy(pdata->current_ssid, src, CY_WCM_MAX_SSID_LEN);
    pdata->current_ssid[CY_WCM_MAX_SSID_LEN] = '\0';
    return true;
}

bool hia_service_get_current_ssid(char *out, uint32_t out_size)
{
    HIA_SERVICE_T pdata = &serviceData;

    if (out == NULL || out_size == 0)
    {
        return false;
    }

    strncpy(out, pdata->current_ssid, out_size - 1u);
    out[out_size - 1u] = '\0';

    if (out[0] == '\0')
    {
        strncpy(out, HIA_WIFI_SSID, out_size - 1u);
        out[out_size - 1u] = '\0';
    }
    return true;
}
