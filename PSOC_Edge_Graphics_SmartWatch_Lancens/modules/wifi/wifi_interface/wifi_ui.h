#ifndef WIFI_UI_H_
#define WIFI_UI_H_

#include <stdint.h>
#include <stdbool.h>
#include "hia_ota_report.h"

//ui主动调用wifi模块接口
/*******************************ui->wifi status**************************************** */
//common service
bool hia_interface_set_mac_request(const char* mac);
void hia_interface_get_mac(char* mac);
void hia_interface_clear_uid(void);


//wifi
bool hia_interface_get_network_is_connected(void);
bool hia_interface_get_wifi_signal_strength(int16_t* rssi);
bool hia_interface_get_wifi_packet_error_rate(float* per);
bool hia_interface_get_wifi_band(uint8_t* band);


//mqtt
bool hia_interface_get_mqtt_is_connected(void);



//ota
void hia_interface_set_ota_status(uint8_t status);
void hia_interface_ota_start_request(void);
//差一个精度条

//恢复出厂设置
void hia_interface_factory_reset(void);
/*******************************ui->wifi end**************************************** */












//wifi主动调用wifi模块接口
/*******************************wifi->ui status**************************************** */
//ota
void hia_interface_ota_event_callback(OTA_UI_EVENT event, int progress);

/*******************************wifi->ui end**************************************** */

#endif /* WIFI_UI_H_ */
