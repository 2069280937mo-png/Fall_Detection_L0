#ifndef WIFI_ACTIVATE_H_
#define WIFI_ACTIVATE_H_

#include "cJSON.h"  

#define HIA_ACTIVATE_NV_KEY "activate"

void hia_activate_request(void);
void hia_activate_response(cJSON *msg);

#endif // WIFI_ACTIVATE_H_

