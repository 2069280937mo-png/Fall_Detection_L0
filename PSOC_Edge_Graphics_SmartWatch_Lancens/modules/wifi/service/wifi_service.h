#ifndef WIFI_SERVICE_H
#define WIFI_SERVICE_H

#include "cy_wcm.h"
#include <stdbool.h>
#include <stdint.h>
// 使用 cJSON 类型需要显式包含其头文件

#if 0
#define HIA_WIFI_SSID                        "HIA life studio"
#define HIA_WIFI_PASSWORD                     "07550725Aa"
#else


//#define HIA_WIFI_SSID                        "HONOR 20 Lite"
//#define HIA_WIFI_PASSWORD                     "jigeli428lv"

//#define HIA_WIFI_SSID                        "HIAwatch5"

// #define HIA_WIFI_SSID                        "HIA_TEST_WIFI"
// #define HIA_WIFI_PASSWORD                     "1234567890"

#define HIA_WIFI_SSID                        "HIAwatch"
#define HIA_WIFI_PASSWORD                     "HIA123456"

//#define HIA_WIFI_SSID                        "Xiaomi_717D_5G"
//#define HIA_WIFI_PASSWORD                     "qq152152"
#endif
/* Security type of the Wi-Fi access point. See 'cy_wcm_security_t' structure
 * in "cy_wcm.h" for more details.
 */
#define HIA_WIFI_SECURITY                     CY_WCM_SECURITY_WPA2_AES_PSK


#define HIA_WORK_MODE_KEY "work_mode"
#define HIA_NODE_KEY "node_mode"
#define HIA_ACTIVATE_NV_KEY "hia_activate_key"
#define HIA_MAC_NV_KEY "hia_mac_key"

#define HIA_UID_LEN (38u)
#define HIA_UID_BUF_LEN (HIA_UID_LEN + 1u)

typedef enum
{
	HIA_WORK_MODE_NORMAL = 0, //正常模式
	HIA_WORK_MODE_FACTORY = 1, //工厂模式;测试模式

	HIA_WORK_MODE_UNKNOWN = 2, //未知模式
}HIA_WORK_MODE;

typedef enum
{
	HIA_NODE_MODE_CHINA = 0, //中国节点
	HIA_NODE_MODE_USA = 1, //美国节点
	HIA_NODE_MODE_EUROPE = 2, //欧洲节点

	HIA_NODE_UNKNOWN = 3, //未知节点
}HIA_NODE;

typedef struct
{
	//静态参数
    HIA_WORK_MODE work_mode; //工作模式
	HIA_NODE node; //服务器节点
	char uid[HIA_UID_BUF_LEN]; //注册授权码;
    char aws_thingName[128]; //AWS注册事物名
    long long aws_certificateValidityTs; //AWS证书生效时间(ms)
    bool is_registered; //是否注册
    bool activate; //激活状态
    char mac[18]; //设备MAC地址
    char ip[46]; //设备IP地址
	char current_ssid[CY_WCM_MAX_SSID_LEN + 1]; //当前连接的SSID名称
}HIA_SERVICE, *HIA_SERVICE_T;


void hia_service_init(void);

//工作模式
HIA_WORK_MODE hia_service_GetWorkMode(void);
//HIA_WORK_MODE hia_service_GetWorkMode_to_NVS(void);
void hia_service_SetWorkMode(HIA_WORK_MODE mode);

//服务器节点
HIA_NODE hia_service_GetNode(void);
HIA_NODE hia_service_GetNode_to_NVS(void);
void hia_service_SetNode(HIA_NODE node);

//UID;注册授权码
bool hia_service_check_uid(void);
bool hia_service_set_uid(const char *uid);
bool hia_service_get_uid(char *uid);
bool hia_service_get_uid_to_NVS(char *uid);

bool hia_service_set_aws_thingName(const char *thingName);
bool hia_service_get_aws_thingName_to_NVS(char *out, uint32_t out_size);
bool hia_service_set_aws_certificateValidityTs(long long ts_ms);
bool hia_service_get_aws_certificateValidityTs_to_NVS(long long *out_ts_ms);
//register;注册状态
bool hia_service_get_registered(void);

//activate;激活状态
bool hia_service_check_activate(void);
bool hia_service_set_activate(bool activate);
bool hia_service_get_activate(void);
bool hia_service_get_activate_to_NVS(void);

//MAC;设备MAC地址
bool hia_service_set_mac(const char *mac);
void hia_service_get_mac(char *mac);
bool hia_service_set_mac_to_NVS(void);
void hia_service_get_mac_to_NVS(char *mac);
void hia_service_get_mac_to_module(char *mac);

//ip地址:ipv4或者ipv6
bool hia_service_set_ip(const char *ip);
void hia_service_get_ip(char *ip);
void hia_service_get_ip_to_network(char *ip);

//默认wifi info
bool hia_service_get_default_wifi_info(char *ssid, char *password, cy_wcm_security_t *security);

bool hia_service_set_current_ssid(const char *ssid);
bool hia_service_get_current_ssid(char *out, uint32_t out_size);

// ====== 分享绑定状态管理 ======
#define HIA_BIND_USERID_NV_KEY "bind_userid"
#define HIA_BIND_USERID_MAX_LEN 128

void hia_bind_set_pending(bool pending);
bool hia_bind_is_pending(void);
bool hia_bind_set_userid(const char *userId);
bool hia_bind_get_userid(char *userId, uint32_t size);

#endif /* WIFI_SERVICE_H */

