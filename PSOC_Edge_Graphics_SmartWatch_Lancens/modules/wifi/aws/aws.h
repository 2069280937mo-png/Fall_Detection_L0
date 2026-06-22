#ifndef AWS_H_
#define AWS_H_

#include <stdbool.h>
#include <stdint.h>
#include "cy_result.h"
#include "cy_mqtt_api.h"
#include "cJSON.h"

void aws_init(void);
void aws_request_provision_if_needed(void);
void aws_request_rotate_certificate(void);
bool aws_is_connected(void);
bool aws_factory_reset_clear_flash(void);
bool aws_get_current_certificate_id(char *out, uint32_t out_size);

cy_rslt_t aws_publish_json(const char *topic, cJSON *payload, cy_mqtt_qos_t qos);
void aws_deinit_subscription(void);

void aws_wdog_pause_begin(void);
void aws_wdog_pause_end(void);

#endif /* AWS_H_ */
