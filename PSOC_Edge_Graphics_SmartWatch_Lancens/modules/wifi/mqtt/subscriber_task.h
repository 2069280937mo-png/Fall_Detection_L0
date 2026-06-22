#ifndef SUBSCRIBER_TASK_H_
#define SUBSCRIBER_TASK_H_

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "cy_mqtt_api.h"

#define SUBSCRIBER_TASK_PRIORITY           (2U)
#define SUBSCRIBER_TASK_STACK_SIZE         (1024U + 512U)

#define DEVICE_ON_STATE                    (0x01U)
#define DEVICE_OFF_STATE                   (0x00U)

typedef enum
{
    SUBSCRIBE_TO_TOPIC,
    UNSUBSCRIBE_FROM_TOPIC,
    UPDATE_DEVICE_STATE
} subscriber_cmd_t;

typedef struct{
    subscriber_cmd_t cmd;
    uint8_t data;
} subscriber_data_t;

extern TaskHandle_t subscriber_task_handle;
extern QueueHandle_t subscriber_task_q;
extern uint32_t current_device_state;

void subscriber_task(void *pvParameters);
void subscriber_task_deinit(void);
void mqtt_subscription_callback(cy_mqtt_publish_info_t *received_msg_info);
void subscriber_set_topic(const char *topic, uint16_t topic_len);
void Get_subscriber_topic(char *topic, uint16_t len);

#endif /* SUBSCRIBER_TASK_H_ */
