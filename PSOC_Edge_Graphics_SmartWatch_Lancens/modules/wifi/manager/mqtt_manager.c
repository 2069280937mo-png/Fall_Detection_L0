#include "mqtt_manager.h"
#include "mqtt_client_config.h"
#include "subscriber_task.h"
#include "mqtt_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <string.h>
#include "hia_log.h"
#include "inttypes.h"
#include "wifi_manager.h"



static uint8_t *mqtt_network_buffer = NULL;
static bool libs_initialized = false;
static bool connected = false;

cy_mqtt_t mqtt_connection;

#define MAX_CALLBACKS 5
static struct {
    mqtt_manager_callback_t func;
    void *arg;
} callbacks[MAX_CALLBACKS];
static uint8_t callback_count = 0;

static void notify(mqtt_manager_event_t event)
{
    for (int i = 0; i < callback_count; ++i)
    {
        if (callbacks[i].func) callbacks[i].func(event, callbacks[i].arg);
    }
}

static void event_cb(cy_mqtt_t handle, cy_mqtt_event_t event, void *user_data)
{
    (void)handle;
    (void)user_data;
    switch (event.type)
    {
        case CY_MQTT_EVENT_TYPE_DISCONNECT:
        {
            connected = false;
            mqtt_task_cmd_t cmd = HANDLE_DISCONNECTION;
            if (mqtt_task_q) xQueueSend(mqtt_task_q, &cmd, 0);
            notify(MQTT_MANAGER_EVENT_DISCONNECTED);
            break;
        }
        case CY_MQTT_EVENT_TYPE_SUBSCRIPTION_MESSAGE_RECEIVE:
        {
            cy_mqtt_publish_info_t *msg = &(event.data.pub_msg.received_message);
            mqtt_subscription_callback(msg);
            notify(MQTT_MANAGER_EVENT_MSG_RECEIVED);
            break;
        }
        default:
            break;
    }
}

cy_rslt_t mqtt_manager_init(void)
{
    cy_rslt_t r = CY_RSLT_SUCCESS;
    if (!libs_initialized)
    {
        HIA_LOG_INFO("[MQTT_MANAGER] Initializing MQTT libraries...\n");
        r = cy_mqtt_init();
        if (r != CY_RSLT_SUCCESS) return r;
        libs_initialized = true;
    }
    if (mqtt_network_buffer == NULL)
    {
        HIA_LOG_INFO("[MQTT_MANAGER] Allocating network buffer...\n");
        mqtt_network_buffer = (uint8_t *) pvPortMalloc(sizeof(uint8_t) * MQTT_NETWORK_BUFFER_SIZE);
        if (mqtt_network_buffer == NULL) return ~CY_RSLT_SUCCESS;
    }
    return CY_RSLT_SUCCESS;
}

cy_rslt_t mqtt_manager_connect(void)
{
    cy_rslt_t result = CY_RSLT_SUCCESS;
    bool ok = false;

    if (mqtt_manager_init() != CY_RSLT_SUCCESS) return ~CY_RSLT_SUCCESS;

    /* 如果已存在旧的连接实例，先删除以释放资源 */
    if (mqtt_connection != NULL)
    {
        HIA_LOG_INFO("[MQTT_MANAGER] Deleting existing MQTT connection instance before create\n");
        cy_mqtt_delete(mqtt_connection);
        mqtt_connection = NULL;
    }

    HIA_LOG_INFO("[MQTT_MANAGER] Creating MQTT instance...\n");
    result = cy_mqtt_create(mqtt_network_buffer, MQTT_NETWORK_BUFFER_SIZE,
                            security_info, &broker_info, "MQTThandleID",
                            &mqtt_connection);
    if (result != CY_RSLT_SUCCESS) {
        HIA_LOG_WARNING("[MQTT_MANAGER] create failed: 0x%08lx for %.*s:%d\n",
                        (unsigned long)result,
                        broker_info.hostname_len, broker_info.hostname, (int)broker_info.port);
        return result;
    }

    result = cy_mqtt_register_event_callback(mqtt_connection, (cy_mqtt_callback_t)event_cb, NULL);
    if (result != CY_RSLT_SUCCESS) return result;

    for (uint32_t retry = 0; retry < 3; retry++)
    {
        /* 检查 Wi-Fi 是否连接 */
        if (!wifi_manager_is_connected())
        {
            HIA_LOG_WARNING("[MQTT_MANAGER] Wi-Fi disconnected, aborting MQTT connect retry\n");
            result = ~CY_RSLT_SUCCESS; // 确保返回失败状态
            break;
        }

        HIA_LOG_INFO("[MQTT_MANAGER] Connecting to %.*s... (Attempt %lu/3)\n", 
                     broker_info.hostname_len, broker_info.hostname, retry + 1);
                     
        result = cy_mqtt_connect(mqtt_connection, &connection_info);
        if (result == CY_RSLT_SUCCESS) // 成功连接
        {
            HIA_LOG_INFO("[MQTT_MANAGER] Connected successfully!\n");
            connected = true;
            notify(MQTT_MANAGER_EVENT_CONNECTED);
            ok = true;
            break;
        }
        HIA_LOG_WARNING("[MQTT_MANAGER] connect failed: 0x%08lx to %.*s:%d. Retrying...\n",
                        (unsigned long)result,
                        broker_info.hostname_len, broker_info.hostname, (int)broker_info.port);
        HIA_LOG_INFO("[MQTT_MANAGER] Deleting MQTT instance for retry...\n");
        cy_mqtt_delete(mqtt_connection);
        vTaskDelay(pdMS_TO_TICKS(2000));
        HIA_LOG_INFO("[MQTT_MANAGER] Re-creating MQTT instance...\n");
        result = cy_mqtt_create(mqtt_network_buffer, MQTT_NETWORK_BUFFER_SIZE,
                                security_info, &broker_info, "MQTThandleID",
                                &mqtt_connection);
        if (result != CY_RSLT_SUCCESS)
        {
            HIA_LOG_ERROR("[MQTT_MANAGER] Retry create failed: 0x%08lx\n", (unsigned long)result);
            break;
        }
        cy_mqtt_register_event_callback(mqtt_connection, (cy_mqtt_callback_t)event_cb, NULL);
        vTaskDelay(pdMS_TO_TICKS(MQTT_CONN_RETRY_INTERVAL_MS));
    }

    return ok ? CY_RSLT_SUCCESS : result;
}

void mqtt_manager_disconnect(void)
{
    if (connected)
    {
        HIA_LOG_INFO("[MQTT_MANAGER] Disconnecting from broker...\n");
        cy_mqtt_disconnect(mqtt_connection);
        connected = false;
        HIA_LOG_INFO("[MQTT_MANAGER] Disconnected.\n");
    }
}

void mqtt_manager_deinit(void)
{
    if (connected)
    {
        HIA_LOG_INFO("[MQTT_MANAGER] Deinit: Disconnecting...\n");
        cy_mqtt_disconnect(mqtt_connection);
        connected = false;
    }
    if (mqtt_connection)
    {
        HIA_LOG_INFO("[MQTT_MANAGER] Deinit: Deleting instance...\n");
        cy_mqtt_delete(mqtt_connection);
        mqtt_connection = NULL;
    }
    if (mqtt_network_buffer != NULL)
    {
        vPortFree(mqtt_network_buffer);
        mqtt_network_buffer = NULL;
    }
}
cy_rslt_t mqtt_manager_register_callback(mqtt_manager_callback_t callback, void *arg)
{
    if (callback_count >= MAX_CALLBACKS) return CY_RSLT_TYPE_ERROR;
    callbacks[callback_count].func = callback;
    callbacks[callback_count].arg = arg;
    callback_count++;
    return CY_RSLT_SUCCESS;
}

bool mqtt_manager_is_connected(void)
{
    return connected;
}
