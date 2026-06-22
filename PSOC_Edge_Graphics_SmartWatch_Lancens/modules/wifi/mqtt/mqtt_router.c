#include "mqtt_router.h"
#include "hia_register.h"
#include "wifi_service.h"
#include "mqtt_report.h"
#include "subscriber_task.h"
#include "publisher_task.h"
#include "mqtt_manager.h"
#include "mqtt_client_config.h"
#include "core_data_exchange_cm55.h"
#include "hia_log.h"
#include "log_control.h"
#include <stdio.h>
#include <string.h>

#ifndef MQTT_ROUTER_MAX_CONNECT_RETRIES
#define MQTT_ROUTER_MAX_CONNECT_RETRIES 3
#endif

void mqtt_router_on_mqtt_connected(void)
{
    //HIA_LOG_INFO("[ROUTER] mqtt connected\n");
    if (!hia_service_get_registered())
    {
        HIA_LOG_INFO("[ROUTER] unregistered, sending register request\n");
        hia_register_request();
    }
    else
    {
        HIA_LOG_INFO("[ROUTER] registered, reporting device info\n");
        // 注册+连服务完成，恢复 CM33-NS 侧自动健康监测
        core_data_exchange_cm55_send_auto_health_resume();
        hia_report_devInfo();
    }
}

void mqtt_router_on_mqtt_disconnected(void)
{
    HIA_LOG_DEBUG("[ROUTER] mqtt disconnected\n");
}

cy_rslt_t mqtt_router_switch_server(const char *hostname, uint16_t hostname_len,
                                    uint16_t port,
                                    const char *username, uint16_t username_len,
                                    const char *password, uint16_t password_len,
                                    const char *sub_topic, uint16_t sub_topic_len)
{
    subscriber_data_t subscriber_q_data;
    publisher_data_t publisher_q_data;

    if (subscriber_task_q)
    {
        subscriber_q_data.cmd = UNSUBSCRIBE_FROM_TOPIC;
        xQueueSend(subscriber_task_q, &subscriber_q_data, portMAX_DELAY);
        HIA_LOG_INFO("[ROUTER] unsubscribe current topic\n");
    }

    if (mqtt_manager_is_connected())
    {
        mqtt_manager_disconnect();
        HIA_LOG_DEBUG("[ROUTER] disconnected from current broker\n");
    }

    broker_info.hostname = hostname;
    broker_info.hostname_len = hostname_len;
    broker_info.port = port;
    connection_info.username = username;
    connection_info.username_len = username_len;
    connection_info.password = password;
    connection_info.password_len = password_len;
    HIA_LOG_DEBUG("[ROUTER] broker updated: %.*s:%d\n", hostname_len, hostname, (int)port);

    cy_rslt_t res = CY_RSLT_SUCCESS;
    int attempts = MQTT_ROUTER_MAX_CONNECT_RETRIES;
    for (int i = 0; i < attempts; ++i)
    {
        res = mqtt_manager_connect();
        if (res == CY_RSLT_SUCCESS) break;
        HIA_LOG_WARNING("[ROUTER] connect failed: 0x%08lx, retry %d/%d\n", (unsigned long)res, i + 1, attempts);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
    if (res != CY_RSLT_SUCCESS) {
        // 切换服务器失败，恢复 CM33-NS 侧自动健康监测
        core_data_exchange_cm55_send_auto_health_resume();
        return ~CY_RSLT_SUCCESS;
    }

    if (sub_topic && sub_topic_len > 0)
    {
        subscriber_set_topic(sub_topic, sub_topic_len);
        HIA_LOG_INFO("[ROUTER] set sub topic: %.*s\n", sub_topic_len, sub_topic);
    }
    else
    {
        char topic[128] = {0};
        Get_subscriber_topic(topic, sizeof(topic));
        subscriber_set_topic(topic, (uint16_t)strlen(topic));
        HIA_LOG_INFO("[ROUTER] set sub topic by uid/mac: %s\n", topic);
    }
    subscriber_q_data.cmd = SUBSCRIBE_TO_TOPIC;
    xQueueSend(subscriber_task_q, &subscriber_q_data, portMAX_DELAY);
    HIA_LOG_INFO("[ROUTER] re-subscribed\n");

    publisher_q_data.cmd = PUBLISHER_INIT;
    xQueueSend(publisher_task_q, &publisher_q_data, portMAX_DELAY);
    HIA_LOG_INFO("[ROUTER] publisher re-init\n");

    mqtt_router_on_mqtt_connected();
    return CY_RSLT_SUCCESS;
}
