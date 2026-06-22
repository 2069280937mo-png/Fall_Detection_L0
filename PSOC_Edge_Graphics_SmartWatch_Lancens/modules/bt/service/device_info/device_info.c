#include "device_info.h"
#include "healthwatch_version.h"
#include "wifi_service.h"
#include <stdio.h>
#include <string.h>
#include "wiced_bt_dev.h"
#if defined(COMPONENT_CM55)
// #include "wifi_shared_mem.h"
#include "cy_device_headers.h"
#include "app_bt_event_handler.h"
#else
#include "app_bt_event_handler.h"
#endif
// #include "core_data_exchange_cm33ns.h"
#include "bq27426.h" 

uint8_t app_bt_get_battery_level(void) 
{
    // // 1. 发送 IPC 请求获取最新电量
    // core_data_exchange_cm33ns_request_bat_soc();
    
    // // 2. 短暂等待响应（轮询方式，最高等待 500ms）
    // // 通常 IPC 响应在几毫秒到几十毫秒内完成
    // for (int i = 0; i < 50; i++) {
    //     if (core_data_exchange_cm33ns_is_bat_soc_updated()) {
    //         break;
    //     }
    //     vTaskDelay(pdMS_TO_TICKS(10));
    // }

    // // 3. 获取最新电量百分比
    // uint16_t soc = core_data_exchange_cm33ns_get_bat_soc();
    // // 4. 处理无效值 (0xFFFF 表示尚未获取到有效数据)
    // if (soc == 0xFFFF) {
    //     return 0; 
    // }
    
    // if (soc > 100) soc = 100;
    
    // return (uint8_t)soc;
    // CM55 侧直接读取本地电量计
    return (uint8_t)bq27426_get_soc();
}

void app_bt_get_version_value(uint8_t *version_buffer, uint8_t *length) // add by liangxiaohu 20260131 add version value
{
    char temp_buffer[64];
    // Format: HealthWatch-v1.7.3.26
    snprintf(temp_buffer, sizeof(temp_buffer), "%s-v%d.%d.%d.%s", 
             PROJECT_NAME, 
             FW_VERSION_MAJOR, 
             FW_VERSION_MINOR, 
             FW_BUILD_NUMBER, 
             FW_TEMP_VERSION);
    
    uint8_t str_len = (uint8_t)strlen(temp_buffer);
    
   //确保我们不会溢出提供的缓冲区，尽管调用方通常会提供足够的缓冲区
//但协议可能会限制它。在这里，我们信任调用者传递的最大长度为*长度
//或者我们假设一个安全最大值。
//标准GATT读取通常提供缓冲区。
//*长度参数可能是输入/输出参数：输入最大长度，输出实际长度。
    if (str_len > *length) {
        str_len = *length;
    }
    
    memcpy(version_buffer, temp_buffer, str_len);
    *length = str_len;
}
void app_bt_get_uid_value(uint8_t *uid_buffer, uint8_t *length){
    char temp_uid[39] = {0};
    if (hia_service_get_uid(temp_uid)) {
        uint8_t uid_len = (uint8_t)strlen(temp_uid);
        
        if (uid_len > *length) {
            uid_len = *length;
        }
        memcpy(uid_buffer, temp_uid, uid_len);
        *length = uid_len;
    } else {
        *length = 0;
    }
}



bool bt_get_mac(char *mac_buffer)
{
    wiced_bt_device_address_t bda = {0};
    wiced_bt_dev_read_local_addr(bda);

    if (mac_buffer != NULL) {
        sprintf(mac_buffer, "%02X:%02X:%02X:%02X:%02X:%02X",
                bda[0], bda[1], bda[2], bda[3], bda[4], bda[5]);
        return true;
    }
    return false;
}

bool bt_is_connected(void)
{
    if (hello_sensor_state.conn_id != 0) {
        return true;
    }
    for (size_t i = 0; i < sizeof(hello_sensor_state.remote_addr); i++) {
        if (hello_sensor_state.remote_addr[i] != 0) {
            return true;
        }
    }
    return false;
}

bool hia_get_bt_is_connected(void)
{
    return bt_is_connected();
}

bool app_bt_set_region_byte_and_store_nv(const uint8_t *val, uint16_t len)
{
    if (val == NULL || len != 1)
    {
        return false;
    }

    HIA_NODE node = HIA_NODE_UNKNOWN;
    switch (val[0])
    {
        case 0x00:
            node = HIA_NODE_MODE_CHINA;
            break;
        case 0x01:
            node = HIA_NODE_MODE_USA;
            break;
        case 0x02:
            node = HIA_NODE_MODE_EUROPE;
            break;
        default:
            return false;
    }

    hia_service_SetNode(node);
    return true;
}
