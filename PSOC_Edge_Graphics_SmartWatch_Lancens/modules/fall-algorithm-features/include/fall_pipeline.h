#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "imu_sample.h"
/* ---------- Types ---------- */

typedef enum
{
    FALL_EVENT_NONE = 0,
    FALL_EVENT_DETECTED = 1
} fall_event_t;

/* ---------- Lifecycle ---------- */

void fall_pipeline_init(void);
fall_event_t fall_pipeline_step(const imu_sample_t *sample);
const void *fall_pipeline_get_record(void);
uint32_t fall_pipeline_get_record_size(void);

/* ----------- User interacter ------------ */
void fall_pipeline_user_cancel(void);
void fall_pipeline_user_confirm(void);
