#ifndef MQTT_MANAGER_H_
#define MQTT_MANAGER_H_

#include "cy_result.h"
#include "cy_mqtt_api.h"
#include <stdbool.h>

typedef enum {
    MQTT_MANAGER_EVENT_CONNECTED,
    MQTT_MANAGER_EVENT_DISCONNECTED,
    MQTT_MANAGER_EVENT_MSG_RECEIVED,
    MQTT_MANAGER_EVENT_CONNECT_FAILED
} mqtt_manager_event_t;

typedef void (*mqtt_manager_callback_t)(mqtt_manager_event_t event, void *arg);

cy_rslt_t mqtt_manager_init(void);
cy_rslt_t mqtt_manager_register_callback(mqtt_manager_callback_t callback, void *arg);
bool mqtt_manager_is_connected(void);
cy_rslt_t mqtt_manager_connect(void);
void mqtt_manager_disconnect(void);
void mqtt_manager_deinit(void);

extern cy_mqtt_t mqtt_connection;

#endif
