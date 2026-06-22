#ifndef WIFI_REGISTER_H_
#define WIFI_REGISTER_H_

#include "cJSON.h"
#include "user_data_layout.h"

/* 
 * MQTT 用户数据偏移地址定义已移至 user_data_layout.h
 * 
 * 可用宏定义：
 * - MQTT_USERDATA_OFFSET_SERVER      (0x00000000u) - 当前使用的服务器配置
 * - MQTT_USERDATA_OFFSET_TEST_SERVER (0x00000000u) - 测试服务器配置（同 SERVER）
 * - MQTT_USERDATA_OFFSET_PROD_SERVER (0x00010000u) - 生产服务器配置（预留）
 * - MQTT_USERDATA_SECTOR_SIZE_BYTES  (0x00040000u) - MQTT 区域总大小（256KB）
 */

#define WIFI_REGISTER_PROD_KEY "watch_20251201"
//#define WIFI_REGISTER_PROD_KEY "watch_test"
#define WIFI_REGISTER_PROD_SECRET "1234567890AAAAAA"

void hia_register_request(void);
//void hia_activate_request(void);
void hia_mqttApp_register(cJSON *json);
void hia_mqttApp_unregister(cJSON *json);



#endif // WIFI_REGISTER_H_
