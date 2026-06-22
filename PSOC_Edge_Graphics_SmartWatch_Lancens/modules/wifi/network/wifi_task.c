#include "cy_wcm.h"
#include "cy_network_mw_core.h"
#include "lwip/netif.h"
#include "lwip/netifapi.h"
#include "lwip/dhcp.h"
#include "wifi_task.h"
#include "wifi_service.h"
#include "stdio.h"
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"
#include "hia_time.h"
#include "whd_wifi_api.h"
#include "hia_log.h"
#include "log_control.h"
#include "wifi_Provision.h"

extern uint32_t status_flag;
extern whd_interface_t whd_ifs[];
static const char hia_dhcp_hostname[] = "HiaSmartWatch";

static void hia_wifi_apply_dhcp_hostname(void)
{
#if LWIP_NETIF_HOSTNAME
    struct netif *n = (struct netif *)cy_network_get_nw_interface(CY_NETWORK_WIFI_STA_INTERFACE, 0);
    if (n == NULL)
    {
        n = netif_default;
    }
    if (n != NULL)
    {
        netif_set_hostname(n, hia_dhcp_hostname);
    }
    else
    {
        HIA_LOG_WARNING("[hia_wifi_apply_dhcp_hostname] netif is NULL, hostname not set\n");
    }

#endif
}

static void hia_wifi_restart_dhcp_with_hostname(void)
{
#if LWIP_NETIF_HOSTNAME
    struct netif *n = (struct netif *)cy_network_get_nw_interface(CY_NETWORK_WIFI_STA_INTERFACE, 0);
    if (n == NULL)
    {
        n = netif_default;
    }
    if (n != NULL)
    {
        struct dhcp *dhcp = netif_dhcp_data(n);
        if (dhcp != NULL)
        {
            netif_set_hostname(n, hia_dhcp_hostname);
            dhcp_stop(n);
            dhcp_start(n);
            HIA_LOG_INFO("[hia_wifi_restart_dhcp_with_hostname] DHCP restarted with hostname: %s\n", hia_dhcp_hostname);
        }
        else
        {
            netif_set_hostname(n, hia_dhcp_hostname);
            HIA_LOG_INFO("[hia_wifi_restart_dhcp_with_hostname] hostname set: %s (DHCP not running)\n", hia_dhcp_hostname);
        }
    }
    else
    {
        HIA_LOG_WARNING("[hia_wifi_restart_dhcp_with_hostname] netif is NULL\n");
    }

#endif
}

static void hia_wifi_apply_power_mode(void)
{
#if defined(HIA_WIFI_POWER_MODE_CONFIG)
    whd_listen_interval_t interval;
    if (HIA_WIFI_POWER_MODE_CONFIG == 0)
    {
        whd_wifi_disable_powersave(whd_ifs[CY_WCM_INTERFACE_TYPE_STA]);
        HIA_LOG_INFO("Wi-Fi Power Mode: NO_POWERSAVE_MODE (0)\n");
    }
    else if (HIA_WIFI_POWER_MODE_CONFIG == 1)
    {
        whd_wifi_enable_powersave(whd_ifs[CY_WCM_INTERFACE_TYPE_STA]);
        HIA_LOG_INFO("Wi-Fi Power Mode: PM1_POWERSAVE_MODE (1)\n");
    }
    else if (HIA_WIFI_POWER_MODE_CONFIG == 2)
    {
        whd_wifi_enable_powersave_with_throughput(whd_ifs[CY_WCM_INTERFACE_TYPE_STA], 20);
        whd_wifi_set_listen_interval(whd_ifs[CY_WCM_INTERFACE_TYPE_STA], 10, WHD_LISTEN_INTERVAL_TIME_UNIT_DTIM);
        whd_wifi_get_listen_interval(whd_ifs[CY_WCM_INTERFACE_TYPE_STA], &interval);
        HIA_LOG_INFO("ListenInterval assoc=%d beacon=%d dtim=%d\n", interval.assoc, interval.beacon, interval.dtim);
        HIA_LOG_INFO("Wi-Fi Power Mode: PM2_POWERSAVE_MODE (2)\n");
    }
    else
    {
        HIA_LOG_WARNING("Wi-Fi Power Mode: Unknown Configuration %d\n", HIA_WIFI_POWER_MODE_CONFIG);
    }
#endif
}

cy_rslt_t hia_wifi_connect(const char* ssid, const char* password, cy_wcm_security_t security)
{
    cy_rslt_t result = CY_RSLT_SUCCESS;
    cy_wcm_connect_params_t connect_param;
    cy_wcm_ip_address_t ip_address;
    if (!(cy_wcm_is_connected_to_ap()))
    {
        // 在 cy_wcm_connect_ap 内部调用 cy_network_ip_up() 之前设置 hostname
        // 确保 DHCP Discover 报文中包含 hostname 选项
        hia_wifi_apply_dhcp_hostname();
        memset(&connect_param, 0, sizeof(cy_wcm_connect_params_t));
        strncpy((char*)connect_param.ap_credentials.SSID, ssid, CY_WCM_MAX_SSID_LEN);
        connect_param.ap_credentials.SSID[CY_WCM_MAX_SSID_LEN] = '\0';
        strncpy((char*)connect_param.ap_credentials.password, password, CY_WCM_MAX_PASSPHRASE_LEN);
        connect_param.ap_credentials.password[CY_WCM_MAX_PASSPHRASE_LEN] = '\0';
        connect_param.ap_credentials.security = security;
        connect_param.band = CY_WCM_WIFI_BAND_ANY;

        HIA_LOG_INFO("[hia_wifi_connect] Start connecting to AP: %s\n", ssid);
        result = cy_wcm_connect_ap(&connect_param, &ip_address);

        if (CY_RSLT_SUCCESS == result)
        {
            hia_wifi_restart_dhcp_with_hostname();
            hia_wifi_apply_power_mode();

            status_flag |= HIA_WIFI_CONNECTED;
            (void)hia_service_set_current_ssid(ssid);
            if (ip_address.version == CY_WCM_IP_VER_V4)
            {
                hia_service_set_ip(ip4addr_ntoa((const ip4_addr_t *) &ip_address.ip.v4));
                hia_add_provision_network(ssid,password,security);
                // long long time_ms = 0;
                // (void)hia_time_fetch_network_epoch_ms(&time_ms);
                // HIA_LOG_INFO("[hia_wifi_connect] Skipped blocking time sync. Will be done on demand.\n");
            }
            else if (ip_address.version == CY_WCM_IP_VER_V6)
            {
                hia_service_set_ip(ip6addr_ntoa((const ip6_addr_t *) &ip_address.ip.v6));
            }
            HIA_LOG_INFO("[hia_wifi_connect] Connected successfully.\n");
            return result;
        }
        else
        {
            HIA_LOG_WARNING("[hia_wifi_connect] Connect failed: 0x%08lx\n", (unsigned long)result);
        }
    }
    else
    {
         HIA_LOG_INFO("[hia_wifi_connect] Already connected to AP. Forcing state update.\n");
         // Update IP just in case
         cy_wcm_get_ip_addr(CY_WCM_INTERFACE_TYPE_STA, &ip_address);
         if (ip_address.version == CY_WCM_IP_VER_V4)
         {
             hia_service_set_ip(ip4addr_ntoa((const ip4_addr_t *) &ip_address.ip.v4));
         }
         
         status_flag |= HIA_WIFI_CONNECTED;
         (void)hia_service_set_current_ssid(ssid);
         return CY_RSLT_SUCCESS;
    }
    return result;
}

typedef struct {
    char ssid[CY_WCM_MAX_SSID_LEN + 1];
    char password[CY_WCM_MAX_PASSPHRASE_LEN + 1];
    cy_wcm_security_t security;
    hia_wifi_connect_callback_t callback;
    void *user_data;
} wifi_connect_async_ctx_t;

static void wifi_connect_async_task(void *arg)
{
    wifi_connect_async_ctx_t *ctx = (wifi_connect_async_ctx_t *)arg;
    if (ctx)
    {
        cy_rslt_t result = hia_wifi_connect(ctx->ssid, ctx->password, ctx->security);
        if (ctx->callback)
        {
            ctx->callback(result, ctx->user_data);
        }
        vPortFree(ctx);
    }
    vTaskDelete(NULL);
}

cy_rslt_t hia_wifi_connect_async(const char* ssid, const char* password, cy_wcm_security_t security, hia_wifi_connect_callback_t callback, void *user_data)
{
    wifi_connect_async_ctx_t *ctx = (wifi_connect_async_ctx_t *)pvPortMalloc(sizeof(wifi_connect_async_ctx_t));
    if (!ctx)
    {
        return CY_RSLT_WCM_OUT_OF_MEMORY;
    }
    strncpy(ctx->ssid, ssid, CY_WCM_MAX_SSID_LEN);
    ctx->ssid[CY_WCM_MAX_SSID_LEN] = '\0';
    strncpy(ctx->password, password, CY_WCM_MAX_PASSPHRASE_LEN);
    ctx->password[CY_WCM_MAX_PASSPHRASE_LEN] = '\0';
    ctx->security = security;
    ctx->callback = callback;
    ctx->user_data = user_data;
    if (xTaskCreate(wifi_connect_async_task, "WifiAsync", 4096, ctx, 3, NULL) != pdPASS)
    {
        vPortFree(ctx);
        return CY_RSLT_WCM_OUT_OF_MEMORY;
    }
    return CY_RSLT_SUCCESS;
}

bool hia_get_ip_to_network(char* ip)
{
  if (ip == NULL) return false;
  ip[0] = '\0';
  if (cy_wcm_is_connected_to_ap() == 0) return false;
  struct netif *n = netif_default;
  if (n == NULL) return false;
#if LWIP_IPV4
  {
    const ip4_addr_t *ipv4 = netif_ip4_addr(n);
    if (ipv4 != NULL && !ip4_addr_isany_val(*ipv4))
    {
      const char *s = ip4addr_ntoa(ipv4);
      if (s != NULL)
      {
        strncpy(ip, s, 45);
        ip[45] = '\0';
        hia_service_set_ip(ip);
        return true;
      }
    }
  }
#endif
#if LWIP_IPV6
  {
    const ip6_addr_t *ipv6 = netif_ip6_addr(n, 0);
    if (ipv6 != NULL && !ip6_addr_isany(ipv6))
    {
      const char *s6 = ip6addr_ntoa(ipv6);
      if (s6 != NULL)
      {
        strncpy(ip, s6, 45);
        ip[45] = '\0';
        hia_service_set_ip(ip);
        return true;
      }
    }
  }
#endif
  return false;
}

bool hia_get_network_is_connected(void)
{
  return cy_wcm_is_connected_to_ap() != 0;
}

bool hia_get_mac_to_module(char* mac)
{
  if (mac == NULL) return false;
  mac[0] = '\0';
  cy_wcm_mac_t wcm_mac;
  if (cy_wcm_get_mac_addr(CY_WCM_INTERFACE_TYPE_STA, &wcm_mac) == CY_RSLT_SUCCESS)
  {
    int len = snprintf(mac, 18, "%02X:%02X:%02X:%02X:%02X:%02X",
                       wcm_mac[0], wcm_mac[1], wcm_mac[2],
                       wcm_mac[3], wcm_mac[4], wcm_mac[5]);
    if (len <= 0) return false;
    mac[17] = '\0';
    hia_service_set_mac(mac);
    return true;
  }
  return false;
}

bool hia_get_wifi_signal_strength(int16_t* rssi)
{
    if (rssi == NULL) return false;
    if (!hia_get_network_is_connected())
    {
        *rssi = 0;
        return false;
    }
    cy_wcm_associated_ap_info_t ap_info;
    cy_rslt_t result = cy_wcm_get_associated_ap_info(&ap_info);
    if (result == CY_RSLT_SUCCESS)
    {
        *rssi = ap_info.signal_strength;
        return true;
    }
    return false;
}

bool hia_get_wifi_error_stats(uint32_t* tx_packets, uint32_t* tx_failed, uint32_t* tx_retries)
{
    if (!hia_get_network_is_connected()) return false;
    cy_wcm_wlan_statistics_t stats;
    cy_rslt_t result = cy_wcm_get_wlan_statistics(CY_WCM_INTERFACE_TYPE_STA, &stats);
    if (result == CY_RSLT_SUCCESS)
    {
        if (tx_packets != NULL) *tx_packets = stats.tx_packets;
        if (tx_failed != NULL) *tx_failed = stats.tx_failed;
        if (tx_retries != NULL) *tx_retries = stats.tx_retries;
        return true;
    }
    return false;
}

bool hia_get_wifi_packet_error_rate(float* per)
{
    if (per == NULL) return false;
    if (!hia_get_network_is_connected()) return false;
    cy_wcm_wlan_statistics_t stats;
    cy_rslt_t result = cy_wcm_get_wlan_statistics(CY_WCM_INTERFACE_TYPE_STA, &stats);
    if (result == CY_RSLT_SUCCESS)
    {
        uint32_t total_attempts = stats.tx_packets + stats.tx_failed;
        if (total_attempts > 0)
        {
            *per = (float)stats.tx_failed / total_attempts * 100.0f;
        }
        else
        {
            *per = 0.0f;
        }
        return true;
    }
    return false;
}

bool hia_get_wifi_band(uint8_t* band)
{
    if (band == NULL) return false;
    *band = 0;
    if (!hia_get_network_is_connected()) return false;
    cy_wcm_associated_ap_info_t ap_info;
    cy_rslt_t result = cy_wcm_get_associated_ap_info(&ap_info);
    if (result == CY_RSLT_SUCCESS)
    {
        uint32_t ch = ap_info.channel;
        if (ch >= 1 && ch <= 14) { *band = 1; return true; }
        if (ch >= 36 && ch <= 165) { *band = 2; return true; }
        return true;
    }
    return false;
}
