#include "hia_log.h"
#include "cybsp.h"
#include "string.h"
#include "FreeRTOS.h"

#include "subscriber_task.h"
#include "mqtt_task.h"
#include "mqtt_app.h"

#include "mqtt_client_config.h"

/* Middleware libraries */
#include "cy_mqtt_api.h"
#include "cy_retarget_io.h"
#include "hia_register.h"
#include "wifi_service.h"

#define MAX_SUBSCRIBE_RETRIES                   (3U)
#define MQTT_SUBSCRIBE_RETRY_INTERVAL_MS        (1000U)
#define SUBSCRIPTION_COUNT                      (1U)
#define SUBSCRIBER_TASK_QUEUE_LENGTH            (1U)
TaskHandle_t subscriber_task_handle;
QueueHandle_t subscriber_task_q;
uint32_t current_device_state = DEVICE_OFF_STATE;

static cy_mqtt_subscribe_info_t subscribe_info =
{
    .qos = (cy_mqtt_qos_t) MQTT_MESSAGES_QOS,
    .topic = MQTT_SUB_TOPIC_FMT,
    .topic_len = (sizeof(MQTT_SUB_TOPIC_FMT) - 1)
};

static void subscribe_to_topic(void)
{
    /* Status variable */
    cy_rslt_t result = CY_RSLT_SUCCESS;

    /* Command to the MQTT client task */
    mqtt_task_cmd_t mqtt_task_cmd;

    /* Subscribe with the configured parameters. */
    for (uint32_t retry_count = 0; retry_count < MAX_SUBSCRIBE_RETRIES; retry_count++)
    {
        result = cy_mqtt_subscribe(mqtt_connection, &subscribe_info, SUBSCRIPTION_COUNT);
        if (result == CY_RSLT_SUCCESS)
        {
            HIA_LOG_INFO("[Subscriber] Subscribed to topic '%.*s' successfully.\n",
                    subscribe_info.topic_len, subscribe_info.topic);
            break;
        }

        vTaskDelay(pdMS_TO_TICKS(MQTT_SUBSCRIBE_RETRY_INTERVAL_MS));
    }

    if (CY_RSLT_SUCCESS != result)
    {
        HIA_LOG_ERROR("[Subscriber] Subscribe failed with error 0x%0X after %d retries...\n\n",
               (int)result, MAX_SUBSCRIBE_RETRIES);

        /* Notify the MQTT client task about the subscription failure */
        mqtt_task_cmd = HANDLE_MQTT_SUBSCRIBE_FAILURE;
        xQueueSend(mqtt_task_q, &mqtt_task_cmd, portMAX_DELAY);
    }
}

static void unsubscribe_from_topic(void)
{
    cy_rslt_t result = cy_mqtt_unsubscribe(mqtt_connection,
                                           (cy_mqtt_unsubscribe_info_t *) &subscribe_info,
                                           SUBSCRIPTION_COUNT);

    if (CY_RSLT_SUCCESS != result)
    {
        // HIA_LOG_ERROR("MQTT Unsubscribe operation failed with error 0x%0X!\n", (int)result);
    }
}

void subscriber_task(void *pvParameters)
{
    subscriber_data_t subscriber_q_data;

    /* To avoid compiler warnings */
    (void) pvParameters;

    /* Subscribe to the specified MQTT topic. */
    subscribe_to_topic();

    /* Create a message queue to communicate with other tasks and callbacks. */
    subscriber_task_q = xQueueCreate(SUBSCRIBER_TASK_QUEUE_LENGTH, sizeof(subscriber_data_t));

    while (true)
    {
        /* Wait for commands from other tasks and callbacks. */
        if (pdTRUE == xQueueReceive(subscriber_task_q, &subscriber_q_data, portMAX_DELAY))
        {
            switch(subscriber_q_data.cmd)
            {
                case SUBSCRIBE_TO_TOPIC:
                {
                    subscribe_to_topic();
                    break;
                }

                case UNSUBSCRIBE_FROM_TOPIC:
                {
                    unsubscribe_from_topic();
                    break;
                }

                case UPDATE_DEVICE_STATE:
                {
                    current_device_state = subscriber_q_data.data;

                    break;
                }
            }
        }
    }
}

void mqtt_subscription_callback(cy_mqtt_publish_info_t *received_msg_info)
{
    /* Received MQTT message */
    const char *received_msg = received_msg_info->payload;
    int received_msg_len = received_msg_info->payload_len;

    /* Data to be sent to the subscriber task queue. */
    subscriber_data_t subscriber_q_data;

    HIA_LOG_DEBUG("  \nSubsciber: Incoming MQTT message received:\n"
           "    Publish topic name: %.*s\n"
           "    Publish QoS: %d\n"
           "    Publish payload: %.*s\n",
           received_msg_info->topic_len, received_msg_info->topic,
           (int) received_msg_info->qos,
           (int) received_msg_info->payload_len, (const char *)received_msg_info->payload);

    /* Handle the incoming MQTT message. */
    mqttApp_msg_handle(received_msg_info->topic, received_msg_info->topic_len, received_msg, received_msg_len);
    
    /* Assign the command to be sent to the subscriber task. */
    subscriber_q_data.cmd = UPDATE_DEVICE_STATE;

    /* Assign the device state depending on the received MQTT message. */
    if ((strlen(MQTT_DEVICE_ON_MESSAGE) == received_msg_len) &&
        (strncmp(MQTT_DEVICE_ON_MESSAGE, received_msg, received_msg_len) == 0))
    {
        subscriber_q_data.data = DEVICE_ON_STATE;
    }
    else if ((strlen(MQTT_DEVICE_OFF_MESSAGE) == received_msg_len) &&
             (strncmp(MQTT_DEVICE_OFF_MESSAGE, received_msg, received_msg_len) == 0))
    {
        subscriber_q_data.data = DEVICE_OFF_STATE;
    }
    else
    {
        // HIA_LOG_ERROR("  Subscriber: Received MQTT message not in valid format!\n");
        return;
    }

    /* Send the command and data to subscriber task queue */
    xQueueSend(subscriber_task_q, &subscriber_q_data, portMAX_DELAY);
}


/* [] END OF FILE */
static char g_subscriber_topic[128];

void subscriber_set_topic(const char *topic, uint16_t topic_len)
{
    if (topic_len < sizeof(g_subscriber_topic))
    {
        memcpy(g_subscriber_topic, topic, topic_len);
        g_subscriber_topic[topic_len] = '\0';
        subscribe_info.topic = g_subscriber_topic;
        subscribe_info.topic_len = topic_len;
    }
    else
    {
        // HIA_LOG_ERROR("Error: Topic length exceeds buffer size\n");
    }
}


void Get_subscriber_topic(char *topic, uint16_t len)
{
    bool registered = hia_service_get_registered();

    if (registered) //如果注册了
    {   
        char uid[39] = {0};
        hia_service_get_uid(uid); 
        snprintf(topic, len, "life/%s/%s/set", WIFI_REGISTER_PROD_KEY, uid);
    }
    else
    {
        char mac[18];
        hia_service_get_mac(mac);
        snprintf(topic, len, "life/%s/%s/register", WIFI_REGISTER_PROD_KEY, mac);
    }
    //HIA_LOG_INFO("Get_subscriber_topic: %s\n", topic);
}

void subscriber_task_deinit(void)
{
    HIA_LOG_DEBUG("start");
    if (subscriber_task_handle != NULL)
    {
        vTaskDelete(subscriber_task_handle);
        subscriber_task_handle = NULL;
    }
    if (subscriber_task_q != NULL)
    {
        vQueueDelete(subscriber_task_q);
        subscriber_task_q = NULL;
    }
}
