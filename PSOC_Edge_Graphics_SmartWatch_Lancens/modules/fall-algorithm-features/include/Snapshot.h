#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "imu_sample.h"

/* Lifecycle */
void snapshot_init(void);

/* Always-on pre-fall buffer */
void snapshot_pre_push(const imu_sample_t *s);

/* Triggered ONCE when gate confirms fall */
void snapshot_on_fall_detected(uint32_t fall_ts);

/* Post-fall capture (only active after detection) */
void snapshot_post_push(const imu_sample_t *s);

/* User interaction */
void snapshot_user_cancel(void);
void snapshot_user_confirm(void);

/* State */
bool snapshot_is_active(void);
bool snapshot_is_complete(void);

/* Final record access (for storage/MQTT task) */
const void *snapshot_get_record(void);
uint32_t snapshot_get_record_size(void);
