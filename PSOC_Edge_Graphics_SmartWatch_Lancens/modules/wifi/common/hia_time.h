#pragma once

#include <stdint.h>
#include <stdbool.h>

long long hia_get_current_time_ms(void);
long long hia_get_current_time_s(void);

bool hia_time_fetch_network_epoch_ms(long long* out_ms);
bool hia_time_fetch_network_epoch_s(long long* out_s);

bool hia_time_update_rtc_local_time(void);

