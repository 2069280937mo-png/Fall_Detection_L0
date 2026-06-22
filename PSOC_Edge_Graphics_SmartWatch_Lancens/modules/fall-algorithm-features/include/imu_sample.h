#pragma once
#include <stdint.h>

typedef struct {
    int16_t ax;
    int16_t ay;
    int16_t az;
    uint32_t ts; /* monotonic milliseconds since boot */
} imu_sample_t;
