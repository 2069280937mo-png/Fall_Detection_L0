#ifndef HIA_NV_H_
#define HIA_NV_H_

#include "cy_result.h"
#include <stdbool.h>

void app_kv_store_init(void);
bool hia_nv_set_config(const char *key, const void *data, uint32_t size);
bool hia_nv_get_config(const char *key, void *buf, uint32_t *size);

#endif // HIA_NV_H_

