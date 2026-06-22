#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include "hia_time.h"
#include "cJSON.h"
#include "cy_wcm.h"
#include "cy_rtc.h"
#include "lwip/sockets.h"
#include "lwip/netdb.h"
#include "lwip/inet.h"
#include "hia_log.h"
#include "wifi_service.h"
#include "utc_time_shared.h"
#include "sram_layout.h"

#include "FreeRTOS.h"
#include "task.h"

static long long s_cached_epoch_base = 0;
static TickType_t s_cached_tick_base = 0;
static TickType_t s_last_attempt_tick = 0;
static bool s_timezone_fetched = false;
static int s_timezone_offset_sec = 0; // Default to UTC
static char s_country_code[4] = {0};

static void hia_time_apply_region_defaults(void)
{
    if (s_timezone_fetched)
    {
        return;
    }

    HIA_NODE node = hia_service_GetNode_to_NVS();
    if (node == HIA_NODE_UNKNOWN)
    {
        return;
    }

    if (node == HIA_NODE_MODE_CHINA)
    {
        s_timezone_offset_sec = 8 * 3600;
        strcpy(s_country_code, "CN");
        s_timezone_fetched = true;
        return;
    }

    if (node == HIA_NODE_MODE_USA)
    {
        s_timezone_offset_sec = -4 * 3600;
        strcpy(s_country_code, "US");
        s_timezone_fetched = true;
        return;
    }

    if (node == HIA_NODE_MODE_EUROPE)
    {
        s_timezone_offset_sec = 1 * 3600;
        strcpy(s_country_code, "EU");
        s_timezone_fetched = true;
        return;
    }
}

static void u64_to_dec(char *buf, size_t buf_size, uint64_t val)
{
    char tmp[32];
    int i = 0;

    if (buf_size == 0)
        return;

    if (val == 0) {
        if (buf_size >= 2) {
            buf[0] = '0';
            buf[1] = '\0';
        } else {
            buf[0] = '\0';
        }
        return;
    }

    while (val > 0 && i < (int)sizeof(tmp)) {
        uint64_t q = val / 10;
        uint32_t r = (uint32_t)(val - q * 10);
        tmp[i++] = (char)('0' + r);
        val = q;
    }

    int j = 0;
    while (i > 0 && j + 1 < (int)buf_size) {
        buf[j++] = tmp[--i];
    }
    buf[j] = '\0';
}

static int epoch_ms_to_tm(long long epoch_ms, int offset_seconds, struct tm *out_tm)
{
    if (out_tm == NULL)
        return -1;

    if (epoch_ms <= 0)
        return -1;

    time_t sec = (time_t)(epoch_ms / 1000);
    sec += offset_seconds;

    struct tm *ptm = gmtime_r(&sec, out_tm);
    if (ptm == NULL)
        return -1;

    return 0;
}

static void update_rtc_local_time(long long epoch_ms)
{
    struct tm tm_local;
    // Use the fetched timezone offset (or 0 if not fetched yet)
    if (epoch_ms_to_tm(epoch_ms, s_timezone_offset_sec, &tm_local) != 0) {
        return;
    }

    // Write to RTC
    cy_stc_rtc_config_t rtc_config;
    rtc_config.sec = (uint8_t)tm_local.tm_sec;
    rtc_config.min = (uint8_t)tm_local.tm_min;
    rtc_config.hour = (uint8_t)tm_local.tm_hour;
    rtc_config.date = (uint8_t)tm_local.tm_mday;
    rtc_config.month = (uint8_t)(tm_local.tm_mon + 1);
    rtc_config.year = (uint8_t)(tm_local.tm_year + 1900 - 2000); 
    rtc_config.dayOfWeek = (uint8_t)(tm_local.tm_wday + 1); 
    rtc_config.hrFormat = CY_RTC_24_HOURS;
    rtc_config.amPm = CY_RTC_AM; 

    Cy_RTC_SetDateAndTime(&rtc_config);
}

static void hia_perform_ip_geolocation(void)
{
    if (s_timezone_fetched) return;
    if (cy_wcm_is_connected_to_ap() == 0) return;

    const char* host = "ip-api.com";
    const char* port = "80";
    // Fetch countryCode and offset
    const char* request = "GET /json?fields=status,countryCode,offset HTTP/1.1\r\nHost: ip-api.com\r\nConnection: close\r\n\r\n";
    
    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    struct addrinfo* res = NULL;
    HIA_LOG_INFO("[Time] Resolving IP-API DNS...\n");
    
    int rc = 0;
    int dns_retries = 3;
    while(dns_retries > 0) {
        rc = getaddrinfo(host, port, &hints, &res);
        if (rc == 0 && res != NULL) break;
        
        HIA_LOG_WARNING("[Time] IP-API DNS failed: %d. Retrying...\n", rc);
        dns_retries--;
        if (dns_retries > 0) vTaskDelay(pdMS_TO_TICKS(500));
    }

    if (rc != 0 || res == NULL) {
        HIA_LOG_WARNING("[Time] IP-API DNS failed finally: %d\n", rc);
        return;
    }
    HIA_LOG_INFO("[Time] DNS resolved\n");
    
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        HIA_LOG_ERROR("[Time] Socket creation failed\n");
        freeaddrinfo(res);
        return;
    }
    
    struct timeval tv;
    tv.tv_sec = 3; // 3 seconds timeout
    tv.tv_usec = 0;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
    
    if (connect(sock, res->ai_addr, res->ai_addrlen) < 0) {
        HIA_LOG_WARNING("[Time] Connect failed\n");
        lwip_close(sock);
        freeaddrinfo(res);
        return;
    }
    HIA_LOG_INFO("[Time] Connected to IP-API\n");
    freeaddrinfo(res);
    
    if (send(sock, request, strlen(request), 0) < 0) {
        HIA_LOG_WARNING("[Time] Send failed\n");
        lwip_close(sock);
        return;
    }
    
    char buf[1024];
    int received = 0;
    int total_received = 0;
    
    memset(buf, 0, sizeof(buf));
    while ((received = recv(sock, buf + total_received, sizeof(buf) - 1 - total_received, 0)) > 0) {
        total_received += received;
        if (total_received >= sizeof(buf) - 1) break;
    }
    HIA_LOG_INFO("[Time] Received %d bytes from IP-API\n", total_received);
    lwip_close(sock);
    
    if (total_received > 0) {
        buf[total_received] = '\0';
        // Find JSON start (after \r\n\r\n)
        char* json_start = strstr(buf, "\r\n\r\n");
        if (json_start) {
            json_start += 4;
        } else {
            char* brace = strchr(buf, '{');
            if (brace) json_start = brace;
        }
        
        if (json_start) {
            cJSON* json = cJSON_Parse(json_start);
            if (json) {
                cJSON* offset_item = cJSON_GetObjectItem(json, "offset");
                if (offset_item && offset_item->type == cJSON_Number) {
                    s_timezone_offset_sec = offset_item->valueint;
                    s_timezone_fetched = true;
                }
                
                cJSON* cc_item = cJSON_GetObjectItem(json, "countryCode");
                if (cc_item && cc_item->type == cJSON_String && (cc_item->valuestring != NULL)) {
                    strncpy(s_country_code, cc_item->valuestring, sizeof(s_country_code) - 1);
                    // Ensure null termination
                    s_country_code[sizeof(s_country_code) - 1] = '\0';
                }
                
                cJSON_Delete(json);
            }
        }
    }
}

static long long hia_perform_ntp_sync(void)
{
    if (cy_wcm_is_connected_to_ap() == 0) {
        return 0;
    }

    // Default international servers
    const char* servers_intl[] = { "pool.ntp.org", "time.google.com", "time.windows.com" };
    // CN servers
    const char* servers_cn[] = { "cn.pool.ntp.org", "ntp.aliyun.com", "ntp.tencent.com" };

    const char** servers = servers_intl;
    size_t num_servers = sizeof(servers_intl) / sizeof(servers_intl[0]);

    // Check if we are in China (CN)
    if (strcmp(s_country_code, "CN") == 0) {
        servers = servers_cn;
        num_servers = sizeof(servers_cn) / sizeof(servers_cn[0]);
    }

    uint8_t req[48];
    memset(req, 0, sizeof(req));
    req[0] = 0x1B; // NTP version 3, client mode

    // Retry loop (2-3 times)
    for (int attempt = 0; attempt < 3; ++attempt) {
        for (size_t i = 0; i < num_servers; ++i) {
            struct addrinfo hints;
            memset(&hints, 0, sizeof(hints));
            hints.ai_family = AF_INET;
            hints.ai_socktype = SOCK_DGRAM;
            struct addrinfo* res = NULL;
            
            int rc = getaddrinfo(servers[i], NULL, &hints, &res);
            if (rc != 0 || res == NULL) {
                continue;
            }
            
            struct addrinfo* p = res;
            while (p) {
                struct sockaddr_in addr;
                memset(&addr, 0, sizeof(addr));
                memcpy(&addr, p->ai_addr, sizeof(struct sockaddr_in));
                addr.sin_port = htons(123);
                
                int sock = socket(AF_INET, SOCK_DGRAM, 0);
                if (sock < 0) {
                    p = p->ai_next;
                    continue;
                }
                
                struct timeval tv;
                tv.tv_sec = 2; // Short timeout 2s
                tv.tv_usec = 0;
                setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
                setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
                
                int sent = sendto(sock, req, sizeof(req), 0, (struct sockaddr*)&addr, sizeof(addr));
                if (sent != sizeof(req)) {
                    lwip_close(sock);
                    p = p->ai_next;
                    continue;
                }
                
                uint8_t buf[48];
                struct sockaddr_in from;
                socklen_t fromlen = sizeof(from);
                
                // Using select for timeout
                fd_set rfds;
                FD_ZERO(&rfds);
                FD_SET(sock, &rfds);
                struct timeval rtv;
                rtv.tv_sec = 2; // 2 seconds recv timeout
                rtv.tv_usec = 0;
                
                int ready = select(sock + 1, &rfds, NULL, NULL, &rtv);
                if (ready <= 0) {
                    lwip_close(sock);
                    p = p->ai_next;
                    continue;
                }
                
                int recvd = recvfrom(sock, buf, sizeof(buf), 0, (struct sockaddr*)&from, &fromlen);
                if (recvd == sizeof(buf)) {
                    uint32_t sec_be;
                    uint32_t frac_be;
                    memcpy(&sec_be, buf + 40, 4);
                    memcpy(&frac_be, buf + 44, 4);
                    uint32_t sec = ntohl(sec_be);
                    uint32_t frac = ntohl(frac_be);
                    uint64_t unix_sec = (uint64_t)sec - 2208988800UL;
                    uint64_t ms = ((uint64_t)frac * 1000ULL) >> 32;
                    uint64_t epoch_ms = unix_sec * 1000ULL + ms;
                    
                    lwip_close(sock);
                    freeaddrinfo(res);
                    return (long long)epoch_ms;
                }
                
                lwip_close(sock);
                p = p->ai_next;
            }
            freeaddrinfo(res);
        }
        // Small delay between attempts if needed, but network delay is usually enough
    }
    
    return 0;
}

static long long perform_network_time_sync(void)
{
    HIA_LOG_INFO("[Time] perform_network_time_sync start\n");
    TickType_t now = xTaskGetTickCount();
    s_last_attempt_tick = now;

    hia_time_apply_region_defaults();
    if (s_timezone_fetched)
    {
        HIA_LOG_INFO("[Time] Timezone from region (TZ Offset: %d)\n", s_timezone_offset_sec);
    }
    else
    {
        hia_perform_ip_geolocation();
    }
    
    if (!s_timezone_fetched) {
        HIA_LOG_WARNING("[Time] Timezone fetch failed, retrying once...\n");
        vTaskDelay(pdMS_TO_TICKS(500));
        hia_perform_ip_geolocation();
    }
    
    HIA_LOG_INFO("[Time] NTP Sync start (TZ Offset: %d)\n", s_timezone_offset_sec);
    // Then perform NTP sync (using country code to select server)
    long long time = hia_perform_ntp_sync();
    // Fix printing issue for %lld by converting to string manually
    char time_str[32];
    u64_to_dec(time_str, sizeof(time_str), (uint64_t)time);
    HIA_LOG_INFO("[Time] NTP Sync done: %s\n", time_str);

    if (time > 0) {
        // Print formatted date for verification
        struct tm tm_info;
        // Use current timezone offset if available
        if (epoch_ms_to_tm(time, s_timezone_offset_sec, &tm_info) == 0) {
             HIA_LOG_INFO("[Time] Date: %04d/%02d/%02d %02d:%02d:%02d\n", 
                tm_info.tm_year + 1900, tm_info.tm_mon + 1, tm_info.tm_mday,
                tm_info.tm_hour, tm_info.tm_min, tm_info.tm_sec);
        }
        s_cached_epoch_base = time;
        s_cached_tick_base = now;

        update_rtc_local_time(time);

        /* 写入 UTC 秒和时区偏移到 SRAM 共享区，供 CM33 读取 */
        sram_utc_time_t *utc = (sram_utc_time_t *)SRAM_GET_ADDR(SRAM_OFFSET_UTC_TIME);
        if (utc != NULL) {
            utc_time_set(utc, (uint32_t)(time / 1000LL), (int16_t)s_timezone_offset_sec);
            HIA_LOG_INFO("[Time] UTC %lu TZ %d written to SRAM\n", (unsigned long)(time / 1000LL), s_timezone_offset_sec);
        }
    }
    return time;
}

long long hia_get_current_time_ms(void)
{
    TickType_t now = xTaskGetTickCount();
    
    // 1. Try to return cached time if valid
    if (s_cached_epoch_base != 0) {
        // Check if it's time to re-sync (e.g. every hour)
        if ((now - s_cached_tick_base) < pdMS_TO_TICKS(3600000)) {
             long long current_ms = s_cached_epoch_base + (long long)((now - s_cached_tick_base) * portTICK_PERIOD_MS);
             
             /* 每小时更新一次 SRAM UTC 区，供 CM33 读取当前 UTC */
             static TickType_t last_sram_update_tick = 0;
             if (last_sram_update_tick == 0 || (now - last_sram_update_tick) >= pdMS_TO_TICKS(3600000)) {
                 sram_utc_time_t *utc = (sram_utc_time_t *)SRAM_GET_ADDR(SRAM_OFFSET_UTC_TIME);
                 if (utc != NULL) {
                     utc_time_set(utc, (uint32_t)(current_ms / 1000LL), (int16_t)s_timezone_offset_sec);
                     last_sram_update_tick = now;
                 }
             }
             
             return current_ms;
        }
    }

    // 2. Check rate limit for sync attempts (e.g. 1 minute)
    if (s_last_attempt_tick != 0 && (now - s_last_attempt_tick) < pdMS_TO_TICKS(60000)) {
        if (s_cached_epoch_base != 0) {
             return s_cached_epoch_base + (long long)((now - s_cached_tick_base) * portTICK_PERIOD_MS);
        }
        return 0; // Prevent blocking if failed recently
    }

    // 3. Perform Sync
    long long time = perform_network_time_sync();
    
    if (time > 0) {
        return time;
    }
    
    // 4. Fallback if sync failed but we have old cache
    if (s_cached_epoch_base != 0) {
         return s_cached_epoch_base + (long long)((now - s_cached_tick_base) * portTICK_PERIOD_MS);
    }
    
    return 0;
}

bool hia_time_fetch_network_epoch_ms(long long* out_ms)
{
    if (out_ms == NULL) {
        return false;
    }
    if (cy_wcm_is_connected_to_ap() == 0) {
        return false;
    }
    long long v = hia_get_current_time_ms();

    if (v <= 0) {
        return false;
    }

    // Print detailed time info for debugging
    char epoch_ms_str[32];
    u64_to_dec(epoch_ms_str, sizeof(epoch_ms_str), (uint64_t)v);

    struct tm tm_utc;
    struct tm tm_cst;

    int r_utc = epoch_ms_to_tm(v, 0, &tm_utc);
    int r_cst = epoch_ms_to_tm(v, 8 * 3600, &tm_cst);

    char utc_str[32];
    char cst_str[32];

    if (r_utc == 0) {
        snprintf(utc_str, sizeof(utc_str),
                 "%04d-%02d-%02dT%02d:%02d:%02dZ",
                 tm_utc.tm_year + 1900,
                 tm_utc.tm_mon + 1,
                 tm_utc.tm_mday,
                 tm_utc.tm_hour,
                 tm_utc.tm_min,
                 tm_utc.tm_sec);
    } else {
        utc_str[0] = '\0';
    }

    if (r_cst == 0) {
        snprintf(cst_str, sizeof(cst_str),
                 "%04d-%02d-%02dT%02d:%02d:%02d+08:00",
                 tm_cst.tm_year + 1900,
                 tm_cst.tm_mon + 1,
                 tm_cst.tm_mday,
                 tm_cst.tm_hour,
                 tm_cst.tm_min,
                 tm_cst.tm_sec);
    } else {
        cst_str[0] = '\0';
    }
    //printf("[hia_time] epoch_ms: %s\n", epoch_ms_str);
    if (utc_str[0] != '\0') {
        //printf("[hia_time] utc: %s\n", utc_str);
    }
    if (cst_str[0] != '\0') {
        //printf("[hia_time] beijing: %s\n", cst_str);
    }
    *out_ms = v;
    return true;
}

static bool s_is_syncing = false;

static void time_sync_task(void *arg)
{
    (void)arg;
    HIA_LOG_INFO("[Time] time_sync_task started\n");
    
    perform_network_time_sync();
    
    s_is_syncing = false;
    HIA_LOG_INFO("[Time] time_sync_task done\n");
    vTaskDelete(NULL);
}

bool hia_time_update_rtc_local_time(void)
{
    HIA_LOG_INFO("[Time] hia_time_update_rtc_local_time: Request\n");
    if (cy_wcm_is_connected_to_ap() == 0) {
        HIA_LOG_WARNING("[Time] hia_time_update_rtc_local_time: Not connected to AP\n");
        return false;
    }

    if (s_is_syncing) {
        HIA_LOG_INFO("[Time] hia_time_update_rtc_local_time: Already syncing, skip\n");
        return true;
    }

    s_is_syncing = true;
    if (xTaskCreate(time_sync_task, "TimeSync", 4096, NULL, 5, NULL) != pdPASS) {
        HIA_LOG_ERROR("[Time] hia_time_update_rtc_local_time: Failed to create task\n");
        s_is_syncing = false;
        return false;
    }

    return true;
}

inline bool hia_time_fetch_network_epoch_s(long long* out_s) {
    bool ok = hia_time_fetch_network_epoch_ms(out_s);
    if (ok && out_s) *out_s /= 1000LL;
    return ok;
}

inline long long hia_get_current_time_s(void) {
    return hia_get_current_time_ms() / 1000LL;
}
