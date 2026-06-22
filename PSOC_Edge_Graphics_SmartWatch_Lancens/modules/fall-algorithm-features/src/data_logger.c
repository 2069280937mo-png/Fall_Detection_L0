#include "../include/data_logger.h"
#include <string.h>

/* ---------- Internal State ---------- */

typedef struct
{
    imu_sample_t buf[DATA_LOGGER_SAMPLES];
    uint32_t write_idx;
    uint32_t count;
    uint32_t last_log_ts_ms;
    bool enabled;
} data_logger_state_t;

static data_logger_state_t logger;

/* ---------- Public API ---------- */

void data_logger_init(void)
{
    memset(&logger, 0, sizeof(logger));
    logger.enabled = true;
    logger.last_log_ts_ms = 0;
}

void data_logger_enable(bool enable)
{
    logger.enabled = enable;
}

void data_logger_clear(void)
{
    logger.write_idx = 0;
    logger.count = 0;
    logger.last_log_ts_ms = 0;
}

void data_logger_push(const imu_sample_t *s)
{
    if (!logger.enabled)
        return;

    /* First sample always logs */
    if (logger.last_log_ts_ms == 0 || (s->ts - logger.last_log_ts_ms) >= DATA_LOGGER_PERIOD_MS)
    {
        logger.buf[logger.write_idx] = *s;

        logger.write_idx = (logger.write_idx + 1) % DATA_LOGGER_SAMPLES;

        if (logger.count < DATA_LOGGER_SAMPLES)
            logger.count++;

        logger.last_log_ts_ms = s->ts;
    }
}

const imu_sample_t *data_logger_get_buffer(void)
{
    return logger.buf;
}

uint32_t data_logger_get_count(void)
{
    return logger.count;
}

uint32_t data_logger_get_capacity(void)
{
    return DATA_LOGGER_SAMPLES;
}

uint32_t data_logger_get_oldest_idx(void)
{
    /* Before the first wrap the buffer is filled linearly from index 0. */
    if (logger.count < DATA_LOGGER_SAMPLES)
        return 0;

    /*
     * After wrapping, write_idx points to the slot that will be overwritten
     * NEXT — i.e. the slot that currently holds the OLDEST sample.
     */
    return logger.write_idx;
}
