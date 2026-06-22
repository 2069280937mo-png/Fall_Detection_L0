#include "../include/Snapshot.h"
#include <string.h>

/* ---------- Configuration ---------- */

#define IMU_HZ             50
#define PRE_FALL_SEC       10
#define POST_FALL_SEC      10

#define PRE_FALL_SAMPLES   (IMU_HZ * PRE_FALL_SEC)
#define POST_FALL_SAMPLES  (IMU_HZ * POST_FALL_SEC)

/* ---------- Data Structures ---------- */

typedef struct {
    imu_sample_t buf[PRE_FALL_SAMPLES];
    uint16_t write_idx;
    bool full;
} pre_fall_ring_t;

typedef struct {
    imu_sample_t buf[POST_FALL_SAMPLES];
    uint16_t idx;
    bool active;
} post_fall_buf_t;

typedef struct {
    imu_sample_t pre[PRE_FALL_SAMPLES];
    uint16_t pre_count;

    imu_sample_t post[POST_FALL_SAMPLES];
    uint16_t post_count;

    /*
     * Stored as uint32_t (monotonic ms since boot) to match imu_sample_t.ts.
     * A float can only represent consecutive milliseconds exactly up to
     * 2^24 ≈ 16.7 M ms (~4.6 h), after which precision degrades.
     */
    uint32_t fall_ts;

    bool user_canceled;
    bool user_confirmed;
} snapshot_record_t;

/* ---------- Module State ---------- */

static pre_fall_ring_t   pre_ring;
static post_fall_buf_t   post_buf;
static snapshot_record_t record;

static bool snapshot_active   = false;
static bool snapshot_complete = false;

/* ---------- Helpers ---------- */

/*
 * Copies the circular pre-fall ring buffer into a
 * linear, time-ordered array so it can be stored
 * or transmitted after a fall.
 *
 * This must be called exactly once at fall detection.
 */
static void snapshot_copy_pre_fall(void)
{
    uint16_t i;
    uint16_t idx = pre_ring.write_idx;

    if (pre_ring.full) {
        for (i = 0; i < PRE_FALL_SAMPLES; i++) {
            record.pre[i] = pre_ring.buf[idx];
            idx = (idx + 1) % PRE_FALL_SAMPLES;
        }
        record.pre_count = PRE_FALL_SAMPLES;
    } else {
        for (i = 0; i < pre_ring.write_idx; i++) {
            record.pre[i] = pre_ring.buf[i];
        }
        record.pre_count = pre_ring.write_idx;
    }
}

/* ---------- Public API ---------- */

void snapshot_init(void)
{
    memset(&pre_ring, 0, sizeof(pre_ring));
    memset(&post_buf, 0, sizeof(post_buf));
    memset(&record,   0, sizeof(record));

    snapshot_active   = false;
    snapshot_complete = false;
}

void snapshot_pre_push(const imu_sample_t *s)
{
    /* Always running */
    pre_ring.buf[pre_ring.write_idx++] = *s;

    if (pre_ring.write_idx >= PRE_FALL_SAMPLES) {
        pre_ring.write_idx = 0;
        pre_ring.full = true;
    }
}

void snapshot_on_fall_detected(uint32_t fall_ts)
{
    if (snapshot_active || snapshot_complete)
        return;

    snapshot_active = true;

    record.fall_ts = fall_ts;
    record.user_canceled  = false;
    record.user_confirmed = false;

    snapshot_copy_pre_fall();

    post_buf.idx    = 0;
    post_buf.active = true;
}

void snapshot_post_push(const imu_sample_t *s)
{
    if (!post_buf.active)
        return;

    post_buf.buf[post_buf.idx++] = *s;

    if (post_buf.idx >= POST_FALL_SAMPLES) {
        post_buf.active = false;

        memcpy(record.post,
               post_buf.buf,
               sizeof(imu_sample_t) * POST_FALL_SAMPLES);

        record.post_count = POST_FALL_SAMPLES;

        snapshot_active   = false;
        snapshot_complete = true;
    }
}

void snapshot_user_cancel(void)
{
    if (!snapshot_active && !snapshot_complete)
        return;

    record.user_canceled = true;
}

void snapshot_user_confirm(void)
{
    if (!snapshot_active && !snapshot_complete)
        return;

    record.user_confirmed = true;
}

bool snapshot_is_active(void)
{
    return snapshot_active;
}

bool snapshot_is_complete(void)
{
    return snapshot_complete;
}

const void *snapshot_get_record(void)
{
    if (!snapshot_complete)
        return NULL;

    return &record;
}

uint32_t snapshot_get_record_size(void)
{
    return sizeof(snapshot_record_t);
}
