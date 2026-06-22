#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "imu_sample.h"

/* ---------- Configuration ---------- */

/* Output rate: 5 Hz => one sample every 200 ms, Change to 500 for 2Hz */
#define DATA_LOGGER_PERIOD_MS   200

/* Retention window (seconds) */
#define DATA_LOGGER_RETENTION_SEC  (10 * 60)   /* 10 minutes */

/* Derived sizes */
#define DATA_LOGGER_SAMPLES (DATA_LOGGER_RETENTION_SEC * 1000 / DATA_LOGGER_PERIOD_MS)

/* ---------- API ---------- */

/* Initialize logger */
void data_logger_init(void);

/* Enable / disable logging (default: enabled) */
void data_logger_enable(bool enable);

/* Push raw IMU sample (call at 50 Hz) */
void data_logger_push(const imu_sample_t *s);

/* Access downsampled buffer */
const imu_sample_t *data_logger_get_buffer(void);
uint32_t data_logger_get_count(void);
uint32_t data_logger_get_capacity(void);

/*
 * Returns the index of the chronologically oldest sample in the buffer.
 *
 * The internal storage is a ring buffer. Once it wraps (count == capacity)
 * the oldest sample is NOT at index 0 — it is at write_idx.
 * Callers must use this to read in time order:
 *
 *   uint32_t start = data_logger_get_oldest_idx();
 *   uint32_t n     = data_logger_get_count();
 *   uint32_t cap   = data_logger_get_capacity();
 *   for (uint32_t i = 0; i < n; i++)
 *       process( buf[(start + i) % cap] );
 *
 * Returns 0 when the buffer has not yet wrapped (count < capacity).
 */
uint32_t data_logger_get_oldest_idx(void);

/* Optional: clear buffer */
void data_logger_clear(void);
