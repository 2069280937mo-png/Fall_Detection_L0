#include "wifi_prov.h"
#include <stdio.h>
#include <string.h>
#include "scan_task.h"
#include "app_bt_event_handler.h"
#include "cycfg_gatt_db.h"
#include "wiced_bt_gatt.h"
#include "wifi_task.h"
#include "wifi_manager.h"
#include "wifi_Provision.h"
#include "mqtt_task.h"
#include "hia_log.h"
#include "log_control.h"
#include "wifi_manager.h"
#include "core_data_exchange_cm55.h"
#include "wifi_service.h"
#include "mqtt_report.h"
#include "hia_register.h"


void app_bt_wifi_prov_start(void)
{
    HIA_LOG_INFO("[WIFI_PROV] Service started\n");
}

// Maps the full 32-bit cy_wcm_security_t to a unique 8-bit value for BLE transport
static uint8_t map_wcm_security_to_ble(cy_wcm_security_t security)
{
    switch (security)
    {
        case CY_WCM_SECURITY_OPEN:          return 0x00; // OPEN
        case CY_WCM_SECURITY_WEP_PSK:       return 0x01; // WEP
        case CY_WCM_SECURITY_WEP_SHARED:    return 0x01; // WEP
        
        case CY_WCM_SECURITY_WPA_TKIP_PSK:  return 0x02; // WPA_TKIP
        case CY_WCM_SECURITY_WPA_AES_PSK:   return 0x03; // WPA_AES

        case CY_WCM_SECURITY_WPA2_TKIP_PSK: return 0x04; // WPA2_TKIP
        case CY_WCM_SECURITY_WPA2_AES_PSK:  return 0x05; // WPA2_AES
        case CY_WCM_SECURITY_WPA2_MIXED_PSK:return 0x06; // WPA2_MIXED

        case CY_WCM_SECURITY_WPA3_SAE:      return 0x07; // WPA3_SAE
        case CY_WCM_SECURITY_WPA3_WPA2_PSK: return 0x08; // WPA3/WPA2 Mixed

        default:                            return 0xFF; // UNKNOWN
    }
}

void app_bt_wifi_prov_connect_cb(cy_rslt_t result, void *user_data)
{
    HIA_LOG_INFO("[WIFI_PROV] Connect callback: result=0x%08lx\n", result);
    
    // Notify App of connection result
    // Format: [Opcode(1)] [Result(1)] [ErrorCode(4)]
    uint8_t buffer[6];
    buffer[0] = WIFI_PROV_OPCODE_CONNECT_RESULT; 
    buffer[1] = (result == CY_RSLT_SUCCESS) ? 0x00 : 0x01; // 0=Success, 1=Fail
    // Encode 32-bit error code (Little Endian)
    buffer[2] = result & 0xFF;
    buffer[3] = (result >> 8) & 0xFF;
    buffer[4] = (result >> 16) & 0xFF;
    buffer[5] = (result >> 24) & 0xFF;
    
    wiced_bt_gatt_status_t status = wiced_bt_gatt_server_send_notification(
        hello_sensor_state.conn_id,
        HDLC_WIFI_PROVISIONING_SERVICE_PROVISIONING_DATA_CHARACTERISTIC_VALUE,
        sizeof(buffer),
        buffer,
        NULL
    );
    
    if (status != WICED_BT_GATT_SUCCESS) {
        HIA_LOG_INFO("[WIFI_PROV] Failed to send connect result notification: %d\n", status);
    }
}


void app_bt_wifi_prov_scan_result_cb(cy_wcm_scan_result_t *result, void* user)
{
    // 扫描完成，发送结束通知
    if (result == NULL) {
        HIA_LOG_INFO("[WIFI_PROV] Scan complete. Sending end-of-scan notification.\n");

        // Restore auto-reconnect
        wifi_manager_set_auto_reconnect(true);

        // Send a 1-byte packet with value 0xFF to indicate completion
        uint8_t buffer[1] = {0xFF};
        wiced_bt_gatt_server_send_notification(
            hello_sensor_state.conn_id,
            HDLC_WIFI_PROVISIONING_SERVICE_WIFI_LIST_CHARACTERISTIC_VALUE,
            sizeof(buffer),
            buffer,
            NULL
        );

        // 扫描结果发送完毕，恢复 CM33-NS 侧自动健康监测
        core_data_exchange_cm55_send_auto_health_resume();
        return;
    }

    // Format: [BSSID(6)][RSSI(1)][Channel(1)][Security(1)][SSID_Len(1)][SSID(n)]
    uint8_t buffer[64];
    uint16_t offset = 0;
    uint8_t ssid_len = strlen((char*)result->SSID);

    if (offset + 6 <= sizeof(buffer)) {
        memcpy(&buffer[offset], result->BSSID, 6);
        offset += 6;
    }
    if (offset + 1 <= sizeof(buffer)) {
        buffer[offset++] = (uint8_t)result->signal_strength;
    }
    if (offset + 1 <= sizeof(buffer)) {
        buffer[offset++] = result->channel;
    }
    if (offset + 1 <= sizeof(buffer)) {
        buffer[offset++] = map_wcm_security_to_ble(result->security);
    }
    if (offset + 1 <= sizeof(buffer)) {
        buffer[offset++] = ssid_len;
    }
    if (offset + ssid_len <= sizeof(buffer)) {
        memcpy(&buffer[offset], result->SSID, ssid_len);
        offset += ssid_len;
    }

    // Send notification
    wiced_bt_gatt_status_t status = wiced_bt_gatt_server_send_notification(
        hello_sensor_state.conn_id,
        HDLC_WIFI_PROVISIONING_SERVICE_WIFI_LIST_CHARACTERISTIC_VALUE,
        offset,
        buffer,
        NULL
    );
    
    HIA_LOG_INFO("[WIFI_PROV] SSID: %s, BSSID: %02x:%02x:%02x:%02x:%02x:%02x, status=%d, security=%d\n", 
           result->SSID, result->BSSID[0], result->BSSID[1], result->BSSID[2],
           result->BSSID[3], result->BSSID[4], result->BSSID[5], status, result->security);
}

void app_bt_wifi_prov_send_connect_request(const char *ssid, const char *password)
{
    // 发送连接请求的存根
    HIA_LOG_INFO("[WIFI_PROV] Connect request: SSID=%s\n", ssid);
}

void app_bt_wifi_prov_handle_connect_success(void)
{
    // 处理WiFi网络返回的连接成功的存根
    HIA_LOG_INFO("[WIFI_PROV] Connected successfully\n");
}

wiced_bt_gatt_status_t app_bt_wifi_prov_handle_scan_command(uint8_t *p_data, uint16_t len)
{
    HIA_LOG_INFO("[WIFI_PROV] Received binary scan command, len=%d\n", len);

    // Protocol: [Opcode(1)] [Timeout(1)]
    if (len >= 2)
    {
        uint8_t opcode = p_data[0];
        uint8_t timeout = p_data[1];

        if (opcode == WIFI_PROV_OPCODE_SCAN)
        {
            HIA_LOG_INFO("[WIFI_PROV] Scan Requested. Timeout: %d seconds\n", timeout);
            
            static char dummy_buf[1]; 
            scan_request_t req = {0};
            req.buf = dummy_buf;
            req.buf_len = sizeof(dummy_buf);
            req.raw_cb = app_bt_wifi_prov_scan_result_cb;
            
            // 禁用自动重新连接以避免争用
            wifi_manager_set_auto_reconnect(false);

            cy_rslt_t rslt = scan_start_async(&req);
            if (rslt == CY_RSLT_SUCCESS) {
                 // 扫描开始，暂停 CM33-NS 侧自动健康监测
                 core_data_exchange_cm55_send_auto_health_pause();
                 HIA_LOG_INFO("[WIFI_PROV] Scan started async\n");
                 return WICED_BT_GATT_SUCCESS;
            } else {
                 HIA_LOG_INFO("[WIFI_PROV] Scan start failed: %lx\n", rslt);
                 // Restore auto-reconnect if start failed
                 wifi_manager_set_auto_reconnect(true);
                 return WICED_BT_GATT_ERROR;
            }
        }
        else
        {
            HIA_LOG_INFO("[WIFI_PROV] Unknown opcode: 0x%02X\n", opcode);
        }
    }
    else
    {
        HIA_LOG_INFO("[WIFI_PROV] Invalid data length\n");
    }

    return WICED_BT_GATT_INVALID_ATTR_LEN;
}

static void wifi_prov_connect_result_cb(cy_rslt_t result, void *arg)
{
    (void)arg;
    HIA_LOG_INFO("[WIFI_PROV] Connect Result: 0x%lx\n", result);

    // WiFi连接过程结束（无论成败），恢复 CM33-NS 侧自动健康监测
    core_data_exchange_cm55_send_auto_health_resume();

    // 配网结束，恢复自动重连
    wifi_manager_set_auto_reconnect(true);

    if (result == CY_RSLT_SUCCESS)
    {
        // Save to wifi_list only after successful connection
        char ssid[HIA_WIFI_SSID_MAX_LEN] = {0};
        char pwd[HIA_WIFI_PWD_MAX_LEN] = {0};
        cy_wcm_security_t sec = CY_WCM_SECURITY_UNKNOWN;
        hia_wifi_provision_get(ssid, pwd, &sec);
        if (strlen(ssid) > 0 && strlen(pwd) > 0)
        {
            hia_add_provision_network(ssid, pwd, sec);
        }
    }

    app_bt_wifi_prov_connect_cb(result, NULL);
}

wiced_bt_gatt_status_t app_bt_wifi_prov_handle_config_command(uint8_t *p_data, uint16_t len)
{
    HIA_LOG_INFO("[WIFI_PROV] Received binary config command, len=%d\n", len);

    if (len < 7)
    {
        HIA_LOG_INFO("[WIFI_PROV] Invalid data length\n");
        return WICED_BT_GATT_INVALID_ATTR_LEN;
    }

    uint8_t opcode = p_data[0];
    uint32_t security = p_data[1] | (p_data[2] << 8) | (p_data[3] << 16) | (p_data[4] << 24);
    uint8_t ssid_len = p_data[5];
    uint8_t pwd_len = p_data[6];

    if (opcode != WIFI_PROV_OPCODE_CONFIG && opcode != WIFI_PROV_OPCODE_CONFIG_SHARE)
    {
        HIA_LOG_INFO("[WIFI_PROV] Unknown opcode: 0x%02X\n", opcode);
        return WICED_BT_GATT_INVALID_ATTR_LEN;
    }

    uint8_t data_offset;
    uint8_t userid_len = 0;
    //为了兼容之前配网模式
    if (opcode == WIFI_PROV_OPCODE_CONFIG)
    {
        data_offset = 7;
        if (len < (7 + ssid_len + pwd_len))
        {
            HIA_LOG_INFO("[WIFI_PROV] Data incomplete. Expected %d bytes, got %d\n",
                         (7 + ssid_len + pwd_len), len);
            return WICED_BT_GATT_INVALID_ATTR_LEN;
        }
    }
    else
    {
        if (len < 8)
        {
            HIA_LOG_INFO("[WIFI_PROV] Data incomplete for share bind\n");
            return WICED_BT_GATT_INVALID_ATTR_LEN;
        }
        userid_len = p_data[7];
        data_offset = 8;
        if (len < (8 + ssid_len + pwd_len + userid_len))
        {
            HIA_LOG_INFO("[WIFI_PROV] Data incomplete. Expected %d bytes, got %d\n",
                         (8 + ssid_len + pwd_len + userid_len), len);
            return WICED_BT_GATT_INVALID_ATTR_LEN;
        }
    }

    char ssid[33] = {0};
    if (ssid_len > 0 && ssid_len < sizeof(ssid))
    {
        memcpy(ssid, &p_data[data_offset], ssid_len);
        ssid[ssid_len] = '\0';
    }

    char password[65] = {0};
    if (pwd_len > 0 && pwd_len < sizeof(password))
    {
        memcpy(password, &p_data[data_offset + ssid_len], pwd_len);
        password[pwd_len] = '\0';
    }

    char userId[HIA_BIND_USERID_MAX_LEN] = {0};
    if (userid_len > 0 && userid_len < sizeof(userId))
    {
        memcpy(userId, &p_data[data_offset + ssid_len + pwd_len], userid_len);
        userId[userid_len] = '\0';
    }

    HIA_LOG_INFO("[WIFI_PROV] Config: opcode=0x%02X SSID='%s' Sec=0x%08lx userId='%s'\n",
                 opcode, ssid, security, userId);

    hia_wifi_provision_set(ssid, password, (cy_wcm_security_t)security);


    if (opcode == WIFI_PROV_OPCODE_CONFIG_SHARE && userid_len > 0)
    {
        hia_bind_set_userid(userId);
        hia_bind_set_pending(true);
        HIA_LOG_INFO("[WIFI_PROV] Share bind: userId='%s' pending=true\n", userId);
    }

    // 禁用自动重连，避免配网过程中重连指令干扰
    wifi_manager_set_auto_reconnect(false);

    // 暂停 CM33-NS 侧自动健康监测
    core_data_exchange_cm55_send_auto_health_pause();

    // 触发 WiFi 连接
    wifi_manager_connect_provisioned_with_callback(ssid, password, (cy_wcm_security_t)security,
                                                    wifi_prov_connect_result_cb, NULL);
    HIA_LOG_INFO("[WIFI_PROV] Triggered WifiManager Reconnect (Provisioned)\n");

    return WICED_BT_GATT_SUCCESS;
}

wiced_bt_gatt_status_t app_bt_wifi_prov_handle_unbind_command(void)
{
    /* 解绑由后台和APP端操作，设备端不主动发起解绑 */
    HIA_LOG_INFO("[WIFI_PROV] Unbind command ignored: device does not handle unbind\n");
    return WICED_BT_GATT_SUCCESS;
}
