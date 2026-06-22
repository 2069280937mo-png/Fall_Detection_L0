
#include "cybsp.h"

/* FreeRTOS header files */
#include "FreeRTOS.h"
#include "task.h"

/* Task header files */
#include "mqtt_task.h"
#include "subscriber_task.h"
#include "publisher_task.h"

/* Configuration file for Wi-Fi and MQTT client */
#include "wifi_task.h"
#include "wifi_Provision.h"
#include "mqtt_client_config.h"
#include "wifi_service.h"
#include "cy_retarget_io.h"
#include "cy_wcm.h"
#include "clock.h"
#include "cy_syspm.h"
#include <string.h>
#include "hia_log.h"
#include "log_control.h"
#include "wifi_manager.h"
#include "mqtt_manager.h"
#include "mqtt_router.h"
#include "core_data_exchange_cm55.h"

extern bool pairing_mode;

#define MQTT_TASK_QUEUE_LENGTH           (3u)

#ifndef MQTT_TASK_SKIP_WHEN_REGISTERED
#define MQTT_TASK_SKIP_WHEN_REGISTERED (1)
#endif

/* Time in milliseconds to wait before creating the publisher task. */
#define TASK_CREATION_DELAY_MS           (2000u)

/* Flag Masks for tracking which cleanup functions must be called. */
#define WCM_INITIALIZED                             (1lu << 0)
#define WIFI_CONNECTED                              (1lu << 1)
#define MQTT_MSG_RECEIVED                           (1lu << 6)

#include "cy_utils.h"

QueueHandle_t mqtt_task_q;
uint32_t status_flag;

static char sw_hostname_buf[128];
static uint16_t sw_hostname_len;
static uint16_t sw_port;
static char sw_username_buf[64];
static uint16_t sw_username_len;
static char sw_password_buf[64];
static uint16_t sw_password_len;
static char sw_sub_topic_buf[128];
static uint16_t sw_sub_topic_len;
static char g_mqtt_client_identifier[MQTT_CLIENT_IDENTIFIER_MAX_LEN + 1];
static TaskHandle_t mqtt_client_task_handle = NULL;

static void cleanup(void)
{
    if (mqtt_manager_is_connected())
    {
        mqtt_manager_disconnect();
        HIA_LOG_INFO("Disconnected from the MQTT Broker...\n");
    }
}

void terminate_tasks(void)
{
    HIA_LOG_INFO("\nTerminating Publisher and Subscriber tasks...\n");
    if (NULL != subscriber_task_handle )
    {
        vTaskDelete(subscriber_task_handle);
        subscriber_task_handle = NULL;
    }
    if (NULL != publisher_task_handle )
    {
        vTaskDelete(publisher_task_handle);
        publisher_task_handle = NULL;
    }
    cleanup();
    HIA_LOG_INFO("\nCleanup Done\nTerminating the MQTT task...\n\n");
    mqtt_client_task_handle = NULL;
    vTaskDelete(NULL);
}

static void mqtt_apply_config_by_uid(void)
{
    char topic[128];

    bool registered = hia_service_get_registered();
    if (registered)
    {
        HIA_LOG_INFO("[MQTT_TASK] Registered, skip applying broker config\n");
        return;
    }
    else
    {
        broker_info.hostname = MQTT_REGISTER_BROKER_ADDRESS;
        broker_info.hostname_len = sizeof(MQTT_REGISTER_BROKER_ADDRESS) - 1;
        broker_info.port = MQTT_REGISTER_PORT;

        connection_info.username = MQTT_REGISTER_USERNAME;
        connection_info.username_len = sizeof(MQTT_REGISTER_USERNAME) - 1;
        connection_info.password = MQTT_REGISTER_PASSWORD;
        connection_info.password_len = sizeof(MQTT_REGISTER_PASSWORD) - 1;
    }

    Get_subscriber_topic(topic, sizeof(topic));
    HIA_LOG_INFO("mqtt_apply_config_by_uid: %s\n", topic);
    HIA_LOG_INFO("[MQTT_TASK] target broker: %.*s:%d\n", broker_info.hostname_len, broker_info.hostname, (int)broker_info.port);
    subscriber_set_topic(topic, (uint16_t)strlen(topic));
}

static void mqtt_set_client_id(void)
{
    memset(g_mqtt_client_identifier, 0, sizeof(g_mqtt_client_identifier));
    if (hia_service_check_uid())
    {
        char uid[39] = {0};
        hia_service_get_uid(uid);
        size_t ulen = strlen(uid);
        if (ulen > MQTT_CLIENT_IDENTIFIER_MAX_LEN) ulen = MQTT_CLIENT_IDENTIFIER_MAX_LEN;
        memcpy(g_mqtt_client_identifier, uid, ulen);
        g_mqtt_client_identifier[ulen] = '\0';
    }
    else
    {
        char mac[18] = {0};
        hia_service_get_mac(mac);
        char mhex[13] = {0};
        size_t mi = 0;
        for (size_t i = 0; mac[i] != '\0' && mi < sizeof(mhex) - 1; ++i)
        {
            if (mac[i] != ':' && mac[i] != '-' && mac[i] != ' ')
            {
                mhex[mi++] = mac[i];
            }
        }
        unsigned long ms = (unsigned long)Clock_GetTimeMs();
        char rid[33] = {0};
        (void)snprintf(rid, sizeof(rid), "r%s%08lx", mhex, ms & 0xFFFFFFFFUL);
        size_t rlen = strlen(rid);
        if (rlen > MQTT_CLIENT_IDENTIFIER_MAX_LEN) rlen = MQTT_CLIENT_IDENTIFIER_MAX_LEN;
        memcpy(g_mqtt_client_identifier, rid, rlen);
        g_mqtt_client_identifier[rlen] = '\0';
    }
    connection_info.client_id = g_mqtt_client_identifier;
    connection_info.client_id_len = strlen(g_mqtt_client_identifier);
    if (connection_info.username == NULL && strlen(MQTT_USERNAME) > 0)
    {
        connection_info.username = MQTT_USERNAME;
        connection_info.password = MQTT_PASSWORD;
        connection_info.username_len = sizeof(MQTT_USERNAME) - 1;
        connection_info.password_len = sizeof(MQTT_PASSWORD) - 1;
    }
}

static void mqtt_wifi_event_handler(wifi_manager_event_t event, void *arg)
{
    (void)arg;
    if (event == WIFI_MANAGER_EVENT_CONNECTED)
    {
        HIA_LOG_INFO("[MQTT_TASK] Wi-Fi connected, MQTT connection attempt initiated\n");
        /* no-op: rely on periodic self-connect path */
    }
    else if (event == WIFI_MANAGER_EVENT_DISCONNECTED)
    {
        /* Ensure MQTT is marked disconnected; reconnection will occur when Wi-Fi comes back */
        mqtt_manager_disconnect();
        HIA_LOG_INFO("[MQTT_TASK] MQTT disconnected, by Wi-Fi disconnect event\n");
    }
}

bool mqtt_is_connected(void) { return mqtt_manager_is_connected(); }

static void mqtt_client_task(void *pvParameters)
{
    /* Structures that store the data to be sent/received to/from various
     * message queues.
     */
    mqtt_task_cmd_t mqtt_status;
    subscriber_data_t subscriber_q_data;
    publisher_data_t publisher_q_data;
    static TickType_t next_reconnect_tick = 0;
    
    HIA_LOG_INFO("[MQTT_TASK] mqtt_client_task start\n");
    /* To avoid compiler warnings */
    (void) pvParameters;

    /* Create a message queue to communicate with other tasks and callbacks. */
    mqtt_task_q = xQueueCreate(MQTT_TASK_QUEUE_LENGTH, sizeof(mqtt_task_cmd_t));
    
    //调试代码，后续删掉，用于测试wifi添加到本地列表
    //hia_add_provision_network(HIA_WIFI_SSID, HIA_WIFI_PASSWORD, HIA_WIFI_SECURITY);

    /* Register for Wi-Fi events (Wi-Fi Manager 应由上层初始化) */
    wifi_manager_register_callback(mqtt_wifi_event_handler, NULL);

    while (true)
    {
        mqtt_task_cmd_t cmd;
        if (pdTRUE == xQueueReceive(mqtt_task_q, &cmd, pdMS_TO_TICKS(100)))
        {
            switch (cmd)
            {
                case HANDLE_DISCONNECTION:
                {
                    HIA_LOG_INFO("[MQTT_TASK] Handling MQTT disconnection\n");
                    /* 停止发布者，清理 MQTT 连接 */
                    publisher_q_data.cmd = PUBLISHER_DEINIT;
                    xQueueSend(publisher_task_q, &publisher_q_data, portMAX_DELAY);
                    mqtt_manager_disconnect();

                    /* 仅在网络已连接时尝试 MQTT 重连；不主动驱动 Wi-Fi */
                    if (wifi_manager_is_connected())
                    {
                        if (MQTT_TASK_SKIP_WHEN_REGISTERED && hia_service_get_registered())
                        {
                            HIA_LOG_INFO("[MQTT_TASK] Registered, skip MQTT reconnect\n");
                            break;
                        }
                        if (pairing_mode)
                        {
                            HIA_LOG_INFO("[MQTT_TASK] BT pairing active, deferring MQTT reconnect\n");
                            break;
                        }

                        HIA_LOG_INFO("[MQTT_TASK] WiFi up, attempting MQTT reconnect\n");
                        // 连服务开始，暂停 CM33-NS 侧自动健康监测
                        core_data_exchange_cm55_send_auto_health_pause();
                        if (CY_RSLT_SUCCESS == mqtt_manager_connect())
                        {
                            subscriber_q_data.cmd = SUBSCRIBE_TO_TOPIC;
                            xQueueSend(subscriber_task_q, &subscriber_q_data, portMAX_DELAY);
                            publisher_q_data.cmd = PUBLISHER_INIT;
                            xQueueSend(publisher_task_q, &publisher_q_data, portMAX_DELAY);
                            mqtt_router_on_mqtt_connected();
                        }
                        else
                        {
                            // 连服务失败，恢复 CM33-NS 侧自动健康监测
                            core_data_exchange_cm55_send_auto_health_resume();
                            HIA_LOG_WARNING("[MQTT_TASK] MQTT reconnect failed\n");
                        }
                    }
                    else
                    {
                        HIA_LOG_DEBUG("[MQTT_TASK] WiFi not connected, skip MQTT reconnect\n");
                    }
                    break;
                }
                case HANDLE_SWITCH_SERVER:
                {
                    mqtt_router_switch_server(sw_hostname_buf, sw_hostname_len,
                                              sw_port,
                                              sw_username_buf, sw_username_len,
                                              sw_password_buf, sw_password_len,
                                              sw_sub_topic_buf, sw_sub_topic_len);
                    break;
                }
                case MQTT_DEINIT:
                {
                    terminate_tasks();
                    break;
                }
                default:
                    break;
            }
        }
        else
        {
            if (MQTT_TASK_SKIP_WHEN_REGISTERED && hia_service_get_registered())
            {
                if (mqtt_manager_is_connected())
                {
                    HIA_LOG_INFO("[MQTT_TASK] Registered, disconnect registration MQTT\n");
                    if (publisher_task_handle)
                    {
                        vTaskDelete(publisher_task_handle);
                        publisher_task_handle = NULL;
                    }
                    if (subscriber_task_handle)
                    {
                        vTaskDelete(subscriber_task_handle);
                        subscriber_task_handle = NULL;
                    }
                    cleanup();
                }
                vTaskDelay(pdMS_TO_TICKS(500));
                continue;
            }
            TickType_t now = xTaskGetTickCount();
            if (next_reconnect_tick == 0 || now >= next_reconnect_tick)
            {
                next_reconnect_tick = now + pdMS_TO_TICKS(2000);
                if (wifi_manager_is_connected() && !mqtt_manager_is_connected())
                {
                    if (MQTT_TASK_SKIP_WHEN_REGISTERED && hia_service_get_registered())
                    {
                        HIA_LOG_INFO("[MQTT_TASK] Registered, skip periodic MQTT connect\n");
                        continue;
                    }
                    if (pairing_mode)
                    {
                        HIA_LOG_DEBUG("[MQTT_TASK] BT pairing active, skip MQTT connect\n");
                        continue;
                    }
                    HIA_LOG_INFO("[MQTT_TASK] Periodic check: attempting MQTT connect\n");
                    mqtt_apply_config_by_uid();
                    mqtt_set_client_id();
                    // 连服务开始，暂停 CM33-NS 侧自动健康监测
                    core_data_exchange_cm55_send_auto_health_pause();
                    if (CY_RSLT_SUCCESS == mqtt_manager_connect())
                    {
                        if (subscriber_task_handle == NULL)
                        {
                            xTaskCreate(subscriber_task, "Subscriber task", SUBSCRIBER_TASK_STACK_SIZE, NULL, SUBSCRIBER_TASK_PRIORITY, &subscriber_task_handle);
                        }
                        else
                        {
                            /* Re-subscribe if task already exists */
                            subscriber_data_t subscriber_q_data;
                            subscriber_q_data.cmd = SUBSCRIBE_TO_TOPIC;
                            xQueueSend(subscriber_task_q, &subscriber_q_data, portMAX_DELAY);
                        }

                        if (publisher_task_handle == NULL)
                        {
                            xTaskCreate(publisher_task, "Publisher task", PUBLISHER_TASK_STACK_SIZE, NULL, PUBLISHER_TASK_PRIORITY, &publisher_task_handle);
                        }
                        else
                        {
                             /* Re-init publisher if task already exists */
                             publisher_data_t publisher_q_data;
                             publisher_q_data.cmd = PUBLISHER_INIT;
                             xQueueSend(publisher_task_q, &publisher_q_data, portMAX_DELAY);
                        }

                        mqtt_router_on_mqtt_connected();
                    }
                    else
                    {
                        // 连服务失败，恢复 CM33-NS 侧自动健康监测
                        core_data_exchange_cm55_send_auto_health_resume();
                        HIA_LOG_WARNING("[MQTT_TASK] Periodic MQTT connect failed\n");
                    }
                }
            }
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }
}

void mqtt_task_init(void)
{
    HIA_LOG_INFO("mqtt_task_init\n");
    /* Increase stack size from 4*Minimal(4KB) to 6*Minimal(6KB) to avoid stack overflow during TLS/MQTT connect */
    xTaskCreate(mqtt_client_task, "MQTT Client task", (1536U),
                 NULL, (2U), &mqtt_client_task_handle);

    HIA_LOG_INFO("mqtt_task_init end\n");
}

void mqtt_task_deinit(void)
{
    if (mqtt_client_task_handle != NULL)
    {
        mqtt_task_cmd_t cmd = MQTT_DEINIT;
        if (pdTRUE != xQueueSend(mqtt_task_q, &cmd, pdMS_TO_TICKS(100)))
        {
            HIA_LOG_WARNING("[mqtt_task_deinit] enqueue timeout\n");
        }
    }
}

bool mqtt_task_is_running(void)
{
    return (mqtt_client_task_handle != NULL);
}

cy_rslt_t mqtt_request_switch_server(const char *hostname, uint16_t hostname_len,
                                     uint16_t port,
                                     const char *username, uint16_t username_len,
                                     const char *password, uint16_t password_len,
                                     const char *sub_topic, uint16_t sub_topic_len)
{
    if (hostname && hostname_len > 0) {
        if (hostname_len >= sizeof(sw_hostname_buf)) {
            sw_hostname_len = (uint16_t)(sizeof(sw_hostname_buf) - 1);
        } else {
            sw_hostname_len = hostname_len;
        }
        memcpy(sw_hostname_buf, hostname, sw_hostname_len);
        sw_hostname_buf[sw_hostname_len] = '\0';
    } else {
        sw_hostname_len = 0;
        sw_hostname_buf[0] = '\0';
    }
    sw_port = port;
    if (username && username_len > 0) {
        if (username_len >= sizeof(sw_username_buf)) {
            sw_username_len = (uint16_t)(sizeof(sw_username_buf) - 1);
        } else {
            sw_username_len = username_len;
        }
        memcpy(sw_username_buf, username, sw_username_len);
        sw_username_buf[sw_username_len] = '\0';
    } else {
        sw_username_len = 0;
        sw_username_buf[0] = '\0';
    }
    if (password && password_len > 0) {
        if (password_len >= sizeof(sw_password_buf)) {
            sw_password_len = (uint16_t)(sizeof(sw_password_buf) - 1);
        } else {
            sw_password_len = password_len;
        }
        memcpy(sw_password_buf, password, sw_password_len);
        sw_password_buf[sw_password_len] = '\0';
    } else {
        sw_password_len = 0;
        sw_password_buf[0] = '\0';
    }
    if (sub_topic && sub_topic_len > 0) {
        if (sub_topic_len >= sizeof(sw_sub_topic_buf)) {
            sw_sub_topic_len = (uint16_t)(sizeof(sw_sub_topic_buf) - 1);
        } else {
            sw_sub_topic_len = sub_topic_len;
        }
        memcpy(sw_sub_topic_buf, sub_topic, sw_sub_topic_len);
        sw_sub_topic_buf[sw_sub_topic_len] = '\0';
    } else {
        sw_sub_topic_len = 0;
        sw_sub_topic_buf[0] = '\0';
    }

    mqtt_task_cmd_t cmd = HANDLE_SWITCH_SERVER;
    if (pdTRUE != xQueueSend(mqtt_task_q, &cmd, pdMS_TO_TICKS(100)))
    {
        HIA_LOG_WARNING("[mqtt_request_switch_server] enqueue timeout\n");
        return ~CY_RSLT_SUCCESS;
    }
    HIA_LOG_INFO("[mqtt_request_switch_server] enqueued\n");
    return CY_RSLT_SUCCESS;
}
