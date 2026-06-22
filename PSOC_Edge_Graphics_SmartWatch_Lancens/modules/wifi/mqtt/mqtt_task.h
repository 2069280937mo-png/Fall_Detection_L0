#ifndef MQTT_TASK_H_
#define MQTT_TASK_H_

#include "FreeRTOS.h"
#include "queue.h"
#include "cy_mqtt_api.h"

/* Commands for the MQTT Client Task. */
typedef enum
{
    HANDLE_MQTT_SUBSCRIBE_FAILURE,
    HANDLE_MQTT_PUBLISH_FAILURE,
    HANDLE_DISCONNECTION,
    HANDLE_SWITCH_SERVER,
    MQTT_DEINIT
} mqtt_task_cmd_t;

extern cy_mqtt_t mqtt_connection;
extern QueueHandle_t mqtt_task_q;

void mqtt_task_init(void);
void mqtt_task_deinit(void);
bool mqtt_task_is_running(void);
/* 请求在 MQTT 客户端任务上下文中执行服务器切换 */
cy_rslt_t mqtt_request_switch_server(const char *hostname, uint16_t hostname_len,
                                     uint16_t port,
                                     const char *username, uint16_t username_len,
                                     const char *password, uint16_t password_len,
                                     const char *sub_topic, uint16_t sub_topic_len);

/* 服务器切换流程已由 mqtt_router 管理，保留请求接口触发队列 */

bool mqtt_is_connected(void);

#endif /* MQTT_TASK_H_ */

/* [] END OF FILE */
