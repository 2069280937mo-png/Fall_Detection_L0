#include <stdint.h>
#include <stdbool.h>

/* ---------- Configuration ---------- */

/* Model confidence threshold to start fall tracking */
#define FALL_THRESHOLD 0.6f

/* Time window after fall trigger (ms) */
#define AFTERFALL_TIMER_MS 8000

/* Portion of AFTERFALL_TIMER required as stillness */
#define SECONDARY_STILLNESS_RATIO 0.6f
#define SECONDARY_STILLNESS_TIMER_MS (AFTERFALL_TIMER_MS * SECONDARY_STILLNESS_RATIO)

/* Movement threshold for stillness */
#define SECONDARY_STILLNESS_THRESHOLD 0.3f

/* ---------- Gate API ---------- */

/**
 * Initialize gate internal state.
 * Call once at boot (M55).
 */
void gate_init(void);

/**
 * Process one IMU sample.
 *
 * @param movement       Vector force from Movement module
 * @param confidence     Model confidence [0..1]
 * @param timestamp_ms   Monotonic timestamp in milliseconds
 * @param output         Pointer to float (1.0 = fall confirmed, 0.0 = no fall)
 */
/* Assumes gate_step is called once per IMU sample at ~50 Hz */
void gate_step(float movement, float confidence, uint32_t timestamp_ms, float *output);
