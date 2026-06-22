#include "wifi_manager.h"
#include "wifi_task.h"
#include "wifi_Provision.h"
#include "wifi_service.h"
#include "cy_wcm.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "hia_log.h"
#include "log_control.h"
#include "core_data_exchange_cm55.h"
#include <string.h>
#include "hia_time.h"

#define WIFI_MANAGER_TASK_STACK_SIZE    (2048)
#define WIFI_MANAGER_TASK_PRIORITY      (5)
#define WIFI_MANAGER_QUEUE_LENGTH       (10)
#define WIFI_MANAGER_RETRY_DELAY_MS     (5000)

typedef struct {
    char ssid[HIA_WIFI_SSID_MAX_LEN + 1];
    char password[HIA_WIFI_PWD_MAX_LEN + 1];
    cy_wcm_security_t security;
} wifi_connect_params_t;

typedef struct {
    wifi_manager_cmd_type_t type;
    void *data; // Can be used for generic data or pointer to params
    void *cb_func; // Optional: Single-shot callback for this specific command
    void *cb_arg;
} wifi_manager_cmd_t;

static QueueHandle_t g_wifi_manager_queue = NULL;
static TaskHandle_t g_wifi_manager_task_handle = NULL;
static bool g_wifi_connected = false;
static bool g_wifi_auto_reconnect_enabled = true;

extern bool pairing_mode;
static TickType_t g_bt_defer_until_tick = 0;
#define WIFI_BT_PAIRING_DEFER_MS (5000U)

//指数退避重试次数
static uint8_t retry_level = 0; // Current retry level index

static bool wifi_manager_should_defer_auto_reconnect(TickType_t now)
{
    if (pairing_mode)
    {
        g_bt_defer_until_tick = now + pdMS_TO_TICKS(WIFI_BT_PAIRING_DEFER_MS);
        return true;
    }

    if (g_bt_defer_until_tick != 0 && now < g_bt_defer_until_tick)
    {
        return true;
    }

    g_bt_defer_until_tick = 0;
    return false;
}

/* Simple callback list - could be dynamic list for multiple subscribers */
#define MAX_CALLBACKS 5
static struct {
    wifi_manager_callback_t func;
    void *arg;
} g_callbacks[MAX_CALLBACKS];
static uint8_t g_callback_count = 0;

static void wifi_manager_notify_callbacks(wifi_manager_event_t event)
{
    for (int i = 0; i < g_callback_count; i++)
    {
        if (g_callbacks[i].func)
        {
            g_callbacks[i].func(event, g_callbacks[i].arg);
        }
    }
}

static void wifi_manager_notify_connect_result(wifi_manager_cmd_t *cmd, cy_rslt_t result)
{
    if (cmd->cb_func) {
        wifi_manager_connect_result_cb_t cb = (wifi_manager_connect_result_cb_t)cmd->cb_func;
        cb(result, cmd->cb_arg);
    }
}

/* WCM Callback for link status */
static void wifi_link_callback(cy_wcm_event_t event, cy_wcm_event_data_t *event_data)
{
    wifi_manager_cmd_t cmd;
    cmd.data = NULL;

    switch (event)
    {
        case CY_WCM_EVENT_CONNECTING:
            break;
        case CY_WCM_EVENT_CONNECTED:
            // Handled by connect function return usually, but good to know
            cmd.type = WIFI_CMD_LINK_UP;
            xQueueSendFromISR(g_wifi_manager_queue, &cmd, NULL);
            break;
        case CY_WCM_EVENT_CONNECT_FAILED:
            // Handled by connect function return usually
            break;
        case CY_WCM_EVENT_DISCONNECTED:
            cmd.type = WIFI_CMD_LINK_DOWN;
            xQueueSendFromISR(g_wifi_manager_queue, &cmd, NULL);
            break;
        default:
            break;
    }
}

// static const uint32_t RETRY_INTERVALS_MS[] = {
//     5000,   // 5s
//     10000,  // 10s
//     30000,  // 30s
//     60000,  // 1min
//     300000, // 5min
//     600000  // 10min (max)
// };
static const uint32_t RETRY_INTERVALS_MS[] = {
    5000,   // 5s
    5000,  // 10s
    5000,  // 30s
    5000,  // 1min
    5000, // 5min
    5000  // 10min (max)
};
#define RETRY_LEVELS (sizeof(RETRY_INTERVALS_MS) / sizeof(RETRY_INTERVALS_MS[0]))

static void wifi_manager_task(void *arg)
{
    (void)arg;
    wifi_manager_cmd_t cmd;
    char wifi_ssid[HIA_WIFI_SSID_MAX_LEN + 1];
    char wifi_pwd[HIA_WIFI_PWD_MAX_LEN + 1];
    cy_wcm_security_t wifi_sec;
    cy_rslt_t result;
    static TickType_t next_retry_tick = 0;

    HIA_LOG_INFO("[WifiManager] Task Started (Entry)\n");

    /* Register WCM callback for link events */
    cy_wcm_register_event_callback(wifi_link_callback);
    
    // Auto-connect on startup if configured
    wifi_manager_connect();

    while (1)
    {
        if (xQueueReceive(g_wifi_manager_queue, &cmd, pdMS_TO_TICKS(500)) == pdTRUE)
        {
            switch (cmd.type)
            {
                case WIFI_CMD_CONNECT:
                    if (cmd.cb_func == NULL)
                    {
                        TickType_t now = xTaskGetTickCount();
                        if (wifi_manager_should_defer_auto_reconnect(now))
                        {
                            HIA_LOG_INFO("[WifiManager] BT pairing active, deferring CONNECT cmd\n");
                            next_retry_tick = now + pdMS_TO_TICKS(WIFI_BT_PAIRING_DEFER_MS);
                            break;
                        }
                    }

                    if (g_wifi_connected)
                    {
                        HIA_LOG_INFO("[WifiManager] Already connected, ignoring connect request.\n");
                        wifi_manager_notify_connect_result(&cmd, CY_RSLT_SUCCESS);
                        break;
                    }

                    // 扫描并选择最佳网络，如果没有找到合适的网络，开始重试机制
                    if (!hia_provision_select_best_network(wifi_ssid, wifi_pwd, &wifi_sec))
                    {
                        HIA_LOG_INFO("[WifiManager] No suitable network found in local list.\n");
                        wifi_manager_notify_connect_result(&cmd, HIA_RSLT_WIFI_MANAGER_NO_SUITABLE_NETWORK);
                        
                        // Start retry mechanism
                        next_retry_tick = xTaskGetTickCount() + pdMS_TO_TICKS(RETRY_INTERVALS_MS[retry_level]);
                        if (retry_level < RETRY_LEVELS - 1) retry_level++;
                        break;
                    }

                    HIA_LOG_INFO("[WifiManager] Connecting to %s (Level %d)...\n", wifi_ssid, retry_level);

                    // 连接网络开始，暂停 CM33-NS 侧自动健康监测
                    core_data_exchange_cm55_send_auto_health_pause();

                    // 尝试立即连接3次，如果失败，开始重试机制，如果成功，结束重试机制
                    for (int attempt = 1; attempt <= 3; attempt++)
                    {
                        // Check if auto-reconnect is still enabled
                        if (!g_wifi_auto_reconnect_enabled)
                        {
                            HIA_LOG_INFO("[WifiManager] Auto-reconnect disabled, aborting connection attempts.\n");
                            //result = CY_RSLT_CANCELED;
                            break;
                        }

                        result = hia_wifi_connect(wifi_ssid, wifi_pwd, wifi_sec);
                        if (result == CY_RSLT_SUCCESS)
                        {
                            break;
                        }
                        else
                        {
                            HIA_LOG_WARNING("[WifiManager] Attempt %d/3 failed (0x%lx)\n", attempt, result);
                            if (attempt < 3)
                            {
                                vTaskDelay(pdMS_TO_TICKS(1000)); // Wait 1s between immediate retries
                            }
                        }
                    }

                    // 连接网络结束（无论成败），恢复 CM33-NS 侧自动健康监测
                    core_data_exchange_cm55_send_auto_health_resume();

                    
                    if (result == CY_RSLT_SUCCESS)// 自动回连成功
                    {
                        HIA_LOG_INFO("[WifiManager] Connected successfully.\n");
                        hia_time_update_rtc_local_time();
                        g_wifi_connected = true;
                        retry_level = 0; // Reset retry level on success
                        next_retry_tick = 0; // Stop auto-retry
                        wifi_manager_notify_callbacks(WIFI_MANAGER_EVENT_CONNECTED);
                        wifi_manager_notify_connect_result(&cmd, CY_RSLT_SUCCESS);
                    }
                    else// 如果3次立即连接都失败，开始重试机制
                    {
                        HIA_LOG_INFO("[WifiManager] Connection failed (0x%lx). Retry in %ld ms.\n", result, RETRY_INTERVALS_MS[retry_level]);
                        wifi_manager_notify_callbacks(WIFI_MANAGER_EVENT_CONNECT_FAILED);
                        
                        // Calculate next retry time with exponential backoff
                        next_retry_tick = xTaskGetTickCount() + pdMS_TO_TICKS(RETRY_INTERVALS_MS[retry_level]);
                        if (retry_level < RETRY_LEVELS - 1) retry_level++;
                        
                        wifi_manager_notify_connect_result(&cmd, result);
                    }
                    break;

                case WIFI_CMD_CONNECT_WITH_PROVISION: //蓝牙一键配网

                    if (g_wifi_connected) // 如果当前已连接，先断开当前连接
                    {
                        HIA_LOG_INFO("[WifiManager] Disconnecting previous connection for new provision...\n");
                        cy_wcm_disconnect_ap();
                        (void)hia_service_set_current_ssid(HIA_WIFI_SSID);
                        g_wifi_connected = false;
                        // Don't break, proceed to connect
                    }

                    // 从cmd.data中提取配网参数(SSID,密码,加密方式)
                    wifi_connect_params_t *params = (wifi_connect_params_t *)cmd.data;
                    if (params == NULL)
                    {
                        HIA_LOG_ERROR("[WifiManager] Missing provisioned params.\n");
                        wifi_manager_notify_connect_result(&cmd, HIA_RSLT_WIFI_MANAGER_MISSING_PROV_PARAMS);
                        break;
                    }

                    // 从params中提取SSID,密码,加密方式
                    strncpy(wifi_ssid, params->ssid, sizeof(wifi_ssid));
                    strncpy(wifi_pwd, params->password, sizeof(wifi_pwd));
                    wifi_sec = params->security;
                    
                    // 释放params内存,防止内存泄漏
                    vPortFree(params);
                    
                    // 检查SSID是否为空
                    if (strlen(wifi_ssid) == 0)
                    {
                        HIA_LOG_INFO("[WifiManager] Provisioned SSID is empty.\n");
                        wifi_manager_notify_connect_result(&cmd, HIA_RSLT_WIFI_MANAGER_PROV_SSID_EMPTY);
                        break;
                    }

                    //开始尝试连接配网网络
                    HIA_LOG_INFO("[WifiManager] Connecting to provisioned network: %s\n", wifi_ssid);
                    result = hia_wifi_connect(wifi_ssid, wifi_pwd, wifi_sec);

                    if (result == CY_RSLT_SUCCESS) // 配网成功
                    {
                        HIA_LOG_INFO("[WifiManager] Provisioned connection successful.\n");
                        hia_time_update_rtc_local_time();
                        g_wifi_connected = true;
                        retry_level = 0;
                        next_retry_tick = 0;
                        wifi_manager_notify_callbacks(WIFI_MANAGER_EVENT_CONNECTED);
                        wifi_manager_notify_connect_result(&cmd, CY_RSLT_SUCCESS);
                    }
                    else// 配网失败
                    {
                        HIA_LOG_INFO("[WifiManager] Provisioned connection failed (0x%lx).\n", result);
                        wifi_manager_notify_callbacks(WIFI_MANAGER_EVENT_CONNECT_FAILED);
                        wifi_manager_notify_connect_result(&cmd, result);

                        // Enable auto-reconnect for fallback to saved networks
                        retry_level = 0;
                        next_retry_tick = xTaskGetTickCount() + pdMS_TO_TICKS(WIFI_MANAGER_RETRY_DELAY_MS);
                        HIA_LOG_INFO("[WifiManager] Auto-reconnect scheduled in %d ms\n", WIFI_MANAGER_RETRY_DELAY_MS);
                    }
                    break;

                case WIFI_CMD_DISCONNECT:
                    (void)hia_service_set_current_ssid(HIA_WIFI_SSID);
                    if (g_wifi_connected)
                    {
                        HIA_LOG_INFO("[WifiManager] Disconnecting...\n");
                        cy_wcm_disconnect_ap(); // Assuming this is the disconnect API
                        g_wifi_connected = false;
                        retry_level = 0; // Reset retry logic
                        next_retry_tick = 0;
                        wifi_manager_notify_callbacks(WIFI_MANAGER_EVENT_DISCONNECTED);
                    }
                    break;

                case WIFI_CMD_LINK_DOWN:
                    (void)hia_service_set_current_ssid(HIA_WIFI_SSID);
                    if (g_wifi_connected)
                    {
                        HIA_LOG_INFO("[WifiManager] Link Down detected.\n");
                        g_wifi_connected = false;
                        wifi_manager_notify_callbacks(WIFI_MANAGER_EVENT_DISCONNECTED);

                        if (g_wifi_auto_reconnect_enabled)
                        {
                            TickType_t now = xTaskGetTickCount();
                            if (wifi_manager_should_defer_auto_reconnect(now))
                            {
                                HIA_LOG_INFO("[WifiManager] BT pairing active, deferring auto-reconnect...\n");
                                retry_level = 0;
                                next_retry_tick = now + pdMS_TO_TICKS(WIFI_BT_PAIRING_DEFER_MS);
                            }
                            else
                            {
                                HIA_LOG_INFO("[WifiManager] Auto-reconnecting...\n");
                                retry_level = 0;
                                wifi_manager_connect();
                            }
                        }
                    }
                    break;

                case WIFI_CMD_LINK_UP:
                    // Usually handled by synchronous connect, but useful for async updates
                    if (!g_wifi_connected)
                    {
                        HIA_LOG_INFO("[WifiManager] Link Up detected via Callback.\n");
                        hia_time_update_rtc_local_time();
                        g_wifi_connected = true;
                        retry_level = 0;
                        next_retry_tick = 0;
                        wifi_manager_notify_callbacks(WIFI_MANAGER_EVENT_CONNECTED);
                    }
                    else
                    {
                        HIA_LOG_INFO("[WifiManager] Link Up detected (already connected).\n");
                    }
                    break;
            }
        }
        else
        {
            TickType_t now = xTaskGetTickCount();
            if (g_wifi_auto_reconnect_enabled && !g_wifi_connected && next_retry_tick != 0 && now >= next_retry_tick)
            {
                if (wifi_manager_should_defer_auto_reconnect(now))
                {
                    HIA_LOG_INFO("[WifiManager] BT pairing active, deferring periodic auto-reconnect...\n");
                    next_retry_tick = now + pdMS_TO_TICKS(WIFI_BT_PAIRING_DEFER_MS);
                    continue;
                }

                // Time to retry
                HIA_LOG_INFO("[WifiManager] Periodic auto-reconnect (Level %d)...\n", retry_level);
                wifi_manager_connect();
                // next_retry_tick will be updated in the connect command handling
                // but temporarily set it to far future to avoid tight loop if queue is full
                next_retry_tick = now + pdMS_TO_TICKS(10000); 
            }
        }
    }
}

void wifi_manager_set_auto_reconnect(bool enabled)
{
    g_wifi_auto_reconnect_enabled = enabled;
    HIA_LOG_INFO("[WifiManager] Auto-reconnect %s\n", enabled ? "ENABLED" : "DISABLED");

    if(enabled == true)
    {
        // 放开自动重连时，默认重试次数为0
        wifi_manager_set_retry_level(0);
    }
   
}

cy_rslt_t wifi_manager_init(void)
{
    HIA_LOG_INFO("[WifiManager] wifi_manager_init start\n");
    //HIA_LOG_DEBUG("[HeapSize][WifiManager]   Free Heap: %u\n", xPortGetFreeHeapSize());
    
    if (g_wifi_manager_queue != NULL)
    {
        HIA_LOG_INFO("[WifiManager] Already initialized\n");
        return CY_RSLT_SUCCESS; // Already initialized
    }

    HIA_LOG_INFO("Creating queue...\n");
    g_wifi_manager_queue = xQueueCreate(WIFI_MANAGER_QUEUE_LENGTH, sizeof(wifi_manager_cmd_t));
    if (g_wifi_manager_queue == NULL)
    {
        HIA_LOG_ERROR("[WifiManager] Queue create failed\n");
        return HIA_RSLT_WIFI_MANAGER_QUEUE_CREATE_FAILED;
    }

    HIA_LOG_INFO("[WifiManager] Creating task...\n");
    BaseType_t task_res = xTaskCreate(wifi_manager_task, "WifiManager", WIFI_MANAGER_TASK_STACK_SIZE, NULL, WIFI_MANAGER_TASK_PRIORITY, &g_wifi_manager_task_handle);
    if (task_res != pdPASS)
    {
        HIA_LOG_ERROR("[WifiManager] Failed to create task! Heap might be full. Res=%ld\n", task_res);
        vQueueDelete(g_wifi_manager_queue);
        g_wifi_manager_queue = NULL;
        return HIA_RSLT_WIFI_MANAGER_TASK_CREATE_FAILED;
    }
    HIA_LOG_INFO("[WifiManager] Task created successfully.\n");

    return CY_RSLT_SUCCESS;
}

cy_rslt_t wifi_manager_register_callback(wifi_manager_callback_t callback, void *arg)
{
    if (g_callback_count >= MAX_CALLBACKS)
    {
        return HIA_RSLT_WIFI_MANAGER_TOO_MANY_CALLBACKS;
    }
    g_callbacks[g_callback_count].func = callback;
    g_callbacks[g_callback_count].arg = arg;
    g_callback_count++;
    return CY_RSLT_SUCCESS;
}

bool wifi_manager_is_connected(void)
{
    return g_wifi_connected;
}

void wifi_manager_connect(void)
{
    wifi_manager_connect_with_callback(NULL, NULL);
}

void wifi_manager_connect_with_callback(wifi_manager_connect_result_cb_t callback, void *arg)
{
    wifi_manager_cmd_t cmd;
    cmd.type = WIFI_CMD_CONNECT;
    cmd.data = NULL;
    cmd.cb_func = (void *)callback;
    cmd.cb_arg = arg;

    if (g_wifi_manager_queue)
    {
        if (xQueueSend(g_wifi_manager_queue, &cmd, 0) != pdTRUE)
        {
             HIA_LOG_ERROR("[WifiManager] Failed to send CONNECT cmd (Queue full)\n");
             if (callback) callback(HIA_RSLT_WIFI_MANAGER_QUEUE_FULL, arg);
        }
        else
        {
             HIA_LOG_INFO("[WifiManager] Sent CONNECT cmd\n");
        }
    }
    else
    {
        HIA_LOG_ERROR("[WifiManager] Queue not initialized\n");
        if (callback) callback(HIA_RSLT_WIFI_MANAGER_NOT_INITIALIZED, arg);
    }
}

void wifi_manager_connect_provisioned(const char* ssid, const char* pwd, cy_wcm_security_t sec)
{
    wifi_manager_connect_provisioned_with_callback(ssid, pwd, sec, NULL, NULL);
}

void wifi_manager_connect_provisioned_with_callback(const char* ssid, const char* pwd, cy_wcm_security_t sec, wifi_manager_connect_result_cb_t callback, void *arg)
{
    wifi_connect_params_t *params = (wifi_connect_params_t *)pvPortMalloc(sizeof(wifi_connect_params_t));
    if (params == NULL)
    {
        HIA_LOG_ERROR("[WifiManager] Failed to allocate memory for connect params\n");
        if (callback) callback(HIA_RSLT_WIFI_MANAGER_ALLOC_FAILED, arg);
        return;
    }

    strncpy(params->ssid, ssid, HIA_WIFI_SSID_MAX_LEN);
    params->ssid[HIA_WIFI_SSID_MAX_LEN] = '\0';
    strncpy(params->password, pwd, HIA_WIFI_PWD_MAX_LEN);
    params->password[HIA_WIFI_PWD_MAX_LEN] = '\0';
    params->security = sec;

    wifi_manager_cmd_t cmd;
    cmd.type = WIFI_CMD_CONNECT_WITH_PROVISION;
    cmd.data = (void *)params;
    cmd.cb_func = (void *)callback;
    cmd.cb_arg = arg;

    if (g_wifi_manager_queue)
    {
        if (xQueueSend(g_wifi_manager_queue, &cmd, 0) != pdTRUE)
        {
             HIA_LOG_ERROR("[WifiManager] Failed to send CONNECT_WITH_PROVISION cmd (Queue full)\n");
             vPortFree(params);
             if (callback) callback(HIA_RSLT_WIFI_MANAGER_QUEUE_FULL, arg);
        }
        else
        {
             HIA_LOG_INFO("[WifiManager] Sent CONNECT_WITH_PROVISION cmd\n");
        }
    }
    else
    {
        HIA_LOG_ERROR("[WifiManager] Queue not initialized\n");
        vPortFree(params);
        if (callback) callback(HIA_RSLT_WIFI_MANAGER_NOT_INITIALIZED, arg);
    }
}

void wifi_manager_disconnect(void)
{
    wifi_manager_cmd_t cmd;
    cmd.type = WIFI_CMD_DISCONNECT;
    cmd.data = NULL;
    if (g_wifi_manager_queue)
    {
        xQueueSend(g_wifi_manager_queue, &cmd, 0);
    }
}

void wifi_manager_set_retry_level(uint8_t connect_retry_level)
{
    retry_level = connect_retry_level;
    HIA_LOG_INFO("set retry level to %d\n", retry_level);
}

uint8_t wifi_manager_get_retry_level(void)
{
    return retry_level;
}
