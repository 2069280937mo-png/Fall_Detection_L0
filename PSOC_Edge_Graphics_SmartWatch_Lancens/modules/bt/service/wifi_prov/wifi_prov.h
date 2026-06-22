#ifndef __BT_WIFI_PROV_H__
#define __BT_WIFI_PROV_H__
#include <stdint.h>
#include <stdbool.h>
#include "wiced_bt_gatt.h"


#define WIFI_PROV_OPCODE_SCAN          0x01
#define WIFI_PROV_OPCODE_CONFIG        0x02  
#define WIFI_PROV_OPCODE_CONNECT_RESULT 0x03 
#define WIFI_PROV_OPCODE_CONFIG_SHARE  0x04  
#define WIFI_PROV_OPCODE_BIND_RESULT   0x05  
#define WIFI_PROV_OPCODE_UNBIND        0x06 

// 发起配网服务
void app_bt_wifi_prov_start(void);

// 发送扫描结果
void app_bt_wifi_prov_send_scan_result(void);

// 发送连接请求
void app_bt_wifi_prov_send_connect_request(const char *ssid, const char *password);

// 处理WiFi网络返回的连接成功
void app_bt_wifi_prov_handle_connect_success(void);

// 处理 Scan Command (Binary)
// 协议: [Opcode(1B)] [Timeout(1B)]
wiced_bt_gatt_status_t app_bt_wifi_prov_handle_scan_command(uint8_t *p_data, uint16_t len);


wiced_bt_gatt_status_t app_bt_wifi_prov_handle_config_command(uint8_t *p_data, uint16_t len);

// 处理解绑请求
wiced_bt_gatt_status_t app_bt_wifi_prov_handle_unbind_command(void);

// // 发送绑定结果通知给App
// // result: 0x00=成功, 0x01=失败
// // reason: 透传服务端 pair 值 (1=成功, 2=已被绑定, 3=其他原因...)
// void app_bt_wifi_prov_send_bind_result(uint8_t result, uint8_t reason);

// // 发送解绑结果通知给App
// // result: 0x00=成功, 0x01=失败
// void app_bt_wifi_prov_send_unbind_result(uint8_t result);

#endif
