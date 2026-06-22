#ifndef WIFI_TASK_H_
#define WIFI_TASK_H_

#include "cy_wcm.h"

#define HIA_WCM_INITIALIZED                             (1lu << 0)
#define HIA_WIFI_CONNECTED                              (1lu << 1)
#define HIA_MAX_WIFI_CONN_RETRIES             (120u)
#define HIA_WIFI_POWER_MODE_CONFIG            (0)
#define HIA_WIFI_CONN_RETRY_INTERVAL_MS       (5000)

cy_rslt_t hia_wifi_connect(const char* ssid, const char* password, cy_wcm_security_t security);

typedef void (*hia_wifi_connect_callback_t)(cy_rslt_t result, void *user_data);

cy_rslt_t hia_wifi_connect_async(const char* ssid, const char* password, cy_wcm_security_t security, hia_wifi_connect_callback_t callback, void *user_data);

bool hia_get_ip_to_network(char* ip);
bool hia_get_network_is_connected(void);
bool hia_get_mac_to_module(char* mac);
bool hia_get_wifi_signal_strength(int16_t* rssi);
bool hia_get_wifi_error_stats(uint32_t* tx_packets, uint32_t* tx_failed, uint32_t* tx_retries);
bool hia_get_wifi_packet_error_rate(float* per);
bool hia_get_wifi_band(uint8_t* band);

#endif /* WIFI_TASK_H_ */
