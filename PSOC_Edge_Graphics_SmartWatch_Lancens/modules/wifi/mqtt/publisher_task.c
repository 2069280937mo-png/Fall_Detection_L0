/******************************************************************************
* File Name:   publisher_task.c
*
* Description: This file contains the task that sets up the user button GPIO 
*              for the publisher and publishes MQTT messages on the topic
*              'MQTT_PUB_TOPIC' to control a device that is actuated by the
*              subscriber task. The file also contains the ISR that notifies
*              the publisher task about the new device state to be published.
*
* Related Document: See README.md
*
*
*******************************************************************************
* Copyright 2024-2025, Cypress Semiconductor Corporation (an Infineon company) or
* an affiliate of Cypress Semiconductor Corporation.  All rights reserved.
*
* This software, including source code, documentation and related
* materials ("Software") is owned by Cypress Semiconductor Corporation
* or one of its affiliates ("Cypress") and is protected by and subject to
* worldwide patent protection (United States and foreign),
* United States copyright laws and international treaty provisions.
* Therefore, you may use this Software only as provided in the license
* agreement accompanying the software package from which you
* obtained this Software ("EULA").
* If no EULA applies, Cypress hereby grants you a personal, non-exclusive,
* non-transferable license to copy, modify, and compile the Software
* source code solely for use in connection with Cypress's
* integrated circuit products.  Any reproduction, modification, translation,
* compilation, or representation of this Software except as specified
* above is prohibited without the express written permission of Cypress.
*
* Disclaimer: THIS SOFTWARE IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND,
* EXPRESS OR IMPLIED, INCLUDING, BUT NOT LIMITED TO, NONINFRINGEMENT, IMPLIED
* WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE. Cypress
* reserves the right to make changes to the Software without notice. Cypress
* does not assume any liability arising out of the application or use of the
* Software or any product or circuit described in the Software. Cypress does
* not authorize its products for use in any products where a malfunction or
* failure of the Cypress product may reasonably be expected to result in
* significant property damage, injury or death ("High Risk Product"). By
* including Cypress's product in a High Risk Product, the manufacturer
* of such system or application assumes all risk of such use and in doing
* so agrees to indemnify Cypress against all liability.
*******************************************************************************/

#include "cybsp.h"
#include "FreeRTOS.h"

/* Task header files */
#include "publisher_task.h"
#include "mqtt_task.h"
#include "subscriber_task.h"

/* Configuration file for MQTT client */
#include "mqtt_client_config.h"

/* Middleware libraries */
#include "cy_mqtt_api.h"
#include "retarget_io_init.h"
#include <string.h>
#include <stdlib.h>
#include "cJSON.h"
#include "hia_register.h"
#include "mqtt_manager.h"
#include "hia_log.h"
#include "hia_aes.h"
#define PUBLISH_RETRY_LIMIT             (10U)
#define PUBLISH_RETRY_MS                (1000U)
#define PUBLISHER_TASK_QUEUE_LENGTH     (20U)

TaskHandle_t publisher_task_handle;
QueueHandle_t publisher_task_q;

cy_mqtt_publish_info_t publish_info =
{
    .qos = (cy_mqtt_qos_t) MQTT_MESSAGES_QOS,
    .topic = MQTT_PUB_TOPIC,
    .topic_len = (sizeof(MQTT_PUB_TOPIC) - 1),
    .retain = false,
    .dup = false
};

static bool publisher_is_company_private_topic(const char *topic)
{
    if (topic == NULL) {
        return false;
    }
    return (strncmp(topic, "life/", 5U) == 0);
}

static char *publisher_encrypt_payload_cbc_base64(const char *plaintext)
{
    size_t n;
    size_t blocks;
    size_t out_bin_len;
    size_t out_b64_len;
    char *cipher_b64;
    int ret;

    if (plaintext == NULL) {
        return NULL;
    }
    n = strlen(plaintext);
    blocks = (n / 16U) + 1U;
    out_bin_len = (blocks * 16U);
    out_b64_len = ((out_bin_len + 2U) / 3U) * 4U;

    cipher_b64 = (char *)malloc(out_b64_len + 1U);
    if (cipher_b64 == NULL) {
        return NULL;
    }
    memset(cipher_b64, 0, out_b64_len + 1U);

    ret = hia_aes_encrypt_cbc(plaintext, cipher_b64, out_b64_len + 1U);
    if (ret != 0) {
        free(cipher_b64);
        return NULL;
    }
    return cipher_b64;
}

cy_rslt_t mqtt_publish_message(const char* topic, const char* payload, cy_mqtt_qos_t qos, bool retain)
{
    HIA_LOG_INFO("[mqtt_publish_message] Publishing to '%s'\n", topic);

    if (!mqtt_manager_is_connected())
    {
        HIA_LOG_ERROR("[mqtt_publish_message] Error: MQTT not connected\n");
        return ~CY_RSLT_SUCCESS;
    }

    cy_mqtt_publish_info_t info;
    memset(&info, 0, sizeof(info));
    info.qos = qos;
    info.topic = topic;
    info.topic_len = (uint16_t)strlen(topic);
    info.payload = payload;
    info.payload_len = strlen(payload);
    info.retain = retain;
    info.dup = false;
    cy_rslt_t result = cy_mqtt_publish(mqtt_connection, &info);

    if (result != CY_RSLT_SUCCESS)
    {
        HIA_LOG_ERROR("[mqtt_publish_message] Failed with error: 0x%08lx\n", (unsigned long)result);
    }
    else
    {
        HIA_LOG_INFO("[mqtt_publish_message] Success\n");
    }

    return result;
}


int mqttApp_publish_json(cJSON *msg)
{
    if (!msg) {
        // HIA_LOG_ERROR("[mqttApp_publish_json] Invalid parameters: msg is NULL");
        return -1;
    }

    char uid[39];
    // char topic[64];

    hia_service_get_uid(uid);
    // snprintf(topic, sizeof(topic), "life/%s/%s/property/post", WIFI_REGISTER_PROD_KEY, uid);
    
    char *topic = malloc(128);
    if(topic == NULL){
        // HIA_LOG_ERROR("[mqttApp_publish_json] Failed to allocate memory for topic");
        return -2;
    }
    snprintf(topic, 128, "life/%s/%s/property/post", WIFI_REGISTER_PROD_KEY, uid);

    char *payload = cJSON_PrintUnformatted(msg);

    if(payload == NULL)
    {
        // HIA_LOG_ERROR("[mqttApp_publish_json] Failed to print JSON message");
        free(topic);
        return -3;
    }

    if (publisher_is_company_private_topic(topic))
    {
        char *cipher_b64 = publisher_encrypt_payload_cbc_base64(payload);
        if (cipher_b64 != NULL) {
            free(payload);
            payload = cipher_b64;
        } else {
            HIA_LOG_WARNING("[mqttApp_publish_json] aes encrypt failed, fallback plaintext publish\n");
        }
    }

    publisher_data_t publisher_q_data;
    publisher_q_data.cmd = PUBLISH_MQTT_MSG;
    publisher_q_data.topic = topic;
    publisher_q_data.data = payload;

    if (pdTRUE != xQueueSend(publisher_task_q, &publisher_q_data, 0))
    {
        // HIA_LOG_ERROR("[mqttApp_publish_json] Failed to send message to publisher queue\n");
        free(topic);
        free(payload);
        return -4;
    }
    return 0;
}

int mqttApp_publish_ota_report(cJSON *msg)
{
    if (!msg) {
        return -1;
    }

    char uid[39];
    hia_service_get_uid(uid);
    
    char *topic = malloc(128);
    if(topic == NULL){
        return -2;
    }
    snprintf(topic, 128, "life/%s/%s/command/back", WIFI_REGISTER_PROD_KEY, uid);

    char *payload = cJSON_PrintUnformatted(msg);

    if(payload == NULL)
    {
        free(topic);
        return -3;
    }

    if (publisher_is_company_private_topic(topic))
    {
        char *cipher_b64 = publisher_encrypt_payload_cbc_base64(payload);
        if (cipher_b64 != NULL) {
            free(payload);
            payload = cipher_b64;
        } else {
            HIA_LOG_WARNING("[mqttApp_publish_ota_report] aes encrypt failed, fallback plaintext publish\n");
        }
    }

    publisher_data_t publisher_q_data;
    publisher_q_data.cmd = PUBLISH_MQTT_MSG;
    publisher_q_data.topic = topic;
    publisher_q_data.data = payload;

    if (pdTRUE != xQueueSend(publisher_task_q, &publisher_q_data, 0))
    {
        free(topic);
        free(payload);
        return -4;
    }

    return 0;
}

void publisher_task(void *pvParameters)
{
    /* Status variable */
    cy_rslt_t result;

    publisher_data_t publisher_q_data;

    /* Command to the MQTT client task */
    mqtt_task_cmd_t mqtt_task_cmd;

    /* To avoid compiler warnings */
    CY_UNUSED_PARAMETER(pvParameters);

    
    /* Create a message queue to communicate with other tasks and callbacks. */
    publisher_task_q = xQueueCreate(PUBLISHER_TASK_QUEUE_LENGTH, sizeof(publisher_data_t));

    while (true)
    {
        /* Wait for commands from other tasks and callbacks. */
        if (pdTRUE == xQueueReceive(publisher_task_q, &publisher_q_data, portMAX_DELAY))
        {
            switch(publisher_q_data.cmd)
            {
                case PUBLISHER_INIT:
                {
                    break;
                }

                case PUBLISHER_DEINIT:
                {
                    break;
                }

                case PUBLISH_MQTT_MSG:
                {
                    if (!mqtt_manager_is_connected())
                    {
                        mqtt_task_cmd = HANDLE_MQTT_PUBLISH_FAILURE;
                        xQueueSend(mqtt_task_q, &mqtt_task_cmd, portMAX_DELAY);
                        if (publisher_q_data.data != NULL) free(publisher_q_data.data);
                        if (publisher_q_data.topic != NULL) free(publisher_q_data.topic);
                        break;
                    }
                    HIA_LOG_INFO("\nPublisher: Publishing '%s' on the topic '%s'\n",
                          (char *) publisher_q_data.data,
                          (publisher_q_data.topic != NULL) ? publisher_q_data.topic : publish_info.topic);
                    cy_mqtt_publish_info_t info;
                    memset(&info, 0, sizeof(info));
                    info.qos = (cy_mqtt_qos_t) MQTT_MESSAGES_QOS;
                    
                    if (publisher_q_data.topic != NULL) {
                        info.topic = publisher_q_data.topic;
                        info.topic_len = strlen(publisher_q_data.topic);
                    } else {
                        info.topic = publish_info.topic;
                        info.topic_len = publish_info.topic_len;
                    }
                    
                    info.payload = publisher_q_data.data;
                    info.payload_len = strlen(publisher_q_data.data);
                    info.retain = false;
                    info.dup = false;
                    result = cy_mqtt_publish(mqtt_connection, &info);

                    if (result != CY_RSLT_SUCCESS)
                    {
                        mqtt_task_cmd = HANDLE_MQTT_PUBLISH_FAILURE;
                        xQueueSend(mqtt_task_q, &mqtt_task_cmd, portMAX_DELAY);
                    }
                    
                    vTaskDelay(pdMS_TO_TICKS(100)); // 等待 100ms，确保数据已送入 TCP 缓冲区
                    if (publisher_q_data.data != NULL) {
                        free(publisher_q_data.data);
                    }
                    if (publisher_q_data.topic != NULL) {
                        free(publisher_q_data.topic);
                    }

                    break;
                }
            }
        }
    }
}
