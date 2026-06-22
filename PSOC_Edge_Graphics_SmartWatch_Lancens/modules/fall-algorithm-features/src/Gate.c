#include "../include/Gate.h"
#include <math.h>

/* ---------- Internal State ---------- */

typedef struct
{
    uint8_t fallTriggered;
    uint8_t prevFall;
    uint8_t checkingStillness;
    uint32_t successful_fall_time_ms;
    uint32_t stillness_time_ms;
    float last_confidence;
} GateState;

static GateState state = {0};
static uint8_t gate_initialized = 0;
static uint32_t last_ts = 0;

/* ---------- Initialization ---------- */

void gate_init(void)
{
    state.fallTriggered = 0;
    state.prevFall = 0;
    state.checkingStillness = 0;
    state.successful_fall_time_ms = 0;
    state.stillness_time_ms = 0;
    state.last_confidence = 0.0f;

    gate_initialized = 1;
}

/* ---------- One-sample gate step ---------- */
void gate_step(float movement, float confidence, uint32_t timestamp_ms, float *output)
{
    if (!gate_initialized)
    {
        gate_init();
    }

    *output = 0.0f;

    state.last_confidence = confidence;
    state.fallTriggered = (state.last_confidence > FALL_THRESHOLD);

    /* Rising edge: new fall attempt */
    if (state.fallTriggered && !state.prevFall)
    {
        state.successful_fall_time_ms = timestamp_ms;
        state.stillness_time_ms = 0;
        state.checkingStillness = 1;
        last_ts = timestamp_ms;
    }

    if (state.checkingStillness)
    {
        uint32_t elapsed_ms = timestamp_ms - state.successful_fall_time_ms;

        if (elapsed_ms <= AFTERFALL_TIMER_MS)
        {
            if (fabsf(movement) < SECONDARY_STILLNESS_THRESHOLD)
            {
                state.stillness_time_ms += (timestamp_ms - last_ts);
            }
            else
            {
                /* Movement detected ? reset stillness accumulation */
                state.stillness_time_ms = 0;
            }

            last_ts = timestamp_ms;

            if (state.stillness_time_ms >= SECONDARY_STILLNESS_TIMER_MS)
            {
                *output = 1.0f;

                /* Reset for next fall */
                state.checkingStillness = 0;
                state.stillness_time_ms = 0;
                state.fallTriggered = 0;
                last_ts = 0;
            }
        }
        else
        {
            /* Timeout ¡ú abort fall attempt */
            state.checkingStillness = 0;
            state.stillness_time_ms = 0;
            state.fallTriggered = 0;
            last_ts = 0;
        }
    }

    state.prevFall = state.fallTriggered;
}
