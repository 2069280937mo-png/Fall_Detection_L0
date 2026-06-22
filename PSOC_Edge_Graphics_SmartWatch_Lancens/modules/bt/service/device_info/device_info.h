#ifndef __BT_DEVICE_INFO_H__
#define __BT_DEVICE_INFO_H__
#include <stdint.h>
#include <stdbool.h>
// #include "cy_result.h"
// 电池电量
uint8_t app_bt_get_battery_level(void); 
void app_bt_get_version_value(uint8_t *version_buffer, uint8_t *length);
void app_bt_get_uid_value(uint8_t *uid_buffer, uint8_t *length);


/**
 * @brief 获取当前设备的MAC地址
 * @param mac_buffer 用于存储MAC地址的字符数组，必须至少为18字节（包括null终止符）
 * @return 如果成功获取MAC地址，返回true；否则返回false
 */
bool bt_get_mac(char *mac_buffer);
bool bt_is_connected(void);
bool hia_get_bt_is_connected(void);

bool app_bt_set_region_byte_and_store_nv(const uint8_t *val, uint16_t len);

#endif
