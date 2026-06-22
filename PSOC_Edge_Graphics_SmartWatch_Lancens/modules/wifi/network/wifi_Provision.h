#ifndef HIA_WIFI_PROVISION_H
#define HIA_WIFI_PROVISION_H

#include "cy_wcm.h"
#include <stdbool.h>

#define HIA_WIFI_LIST_NV_KEY "wifi_list"
#define HIA_WIFI_SSID_MAX_LEN 32
#define HIA_WIFI_PWD_MAX_LEN 64


void hia_add_provision_network(const char* ssid, const char* password, cy_wcm_security_t security);
void hia_remove_provision_network(const char* ssid);
bool hia_remove_provision_all_network(void);

//获取最后一个配置的网络
bool hia_provision_get_last_network(char *ssid, char *password, cy_wcm_security_t *security);

//初始化Wi-Fi配置
void hia_wifi_provision_init(void);

//设置Wi-Fi配置
void hia_wifi_provision_set(const char* ssid, const char* pwd, cy_wcm_security_t sec);
//获取Wi-Fi配置
void hia_wifi_provision_get(char* ssid, char* pwd, cy_wcm_security_t* sec);

// 从本地列表和扫描结果中选择最佳网络
bool hia_provision_select_best_network(char *ssid, char *password, cy_wcm_security_t *security);

#endif // HIA_WIFI_PROVISION_H
