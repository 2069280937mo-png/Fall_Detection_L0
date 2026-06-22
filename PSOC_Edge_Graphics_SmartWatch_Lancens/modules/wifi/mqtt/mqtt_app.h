#ifndef MQTT_APP_H
#define MQTT_APP_H

#include <stdint.h>

void mqttApp_msg_handle(const char *topic, int topic_len, const char *payload, int payload_len);

#endif // MQTT_APP_H
