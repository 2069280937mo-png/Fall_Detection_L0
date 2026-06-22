#include "../include/fall_pipeline.h"

/* Pipeline modules */
#include "../include/Model.h"
#include "../include/Movement.h"
#include "../include/Gate.h"
#include "../include/Snapshot.h"

#include "stdio.h"
#include "string.h"

/* Adapted for 2g, 0.000061 == 2g, 0.000122 == 4g, 0.000244 == 8g,  0.000488 == 16g*/
#define ACC_LSB_TO_G (0.000122f)

/* MODEL_HIA outputs float[2]: [0] = unlabelled probability, [1] = Fall probability.
 * MOVEMENT_HIA outputs float[13]: sliding window of stillness scalars.
 */
static float model_out[MODEL_HIA_DATAOUT_COUNT];       /* 2 floats: [unlabelled, Fall] */
static float model_out_time[2];
static float movement_out[MOVEMENT_HIA_DATAOUT_COUNT]; /* 13 floats (stillness scalars) */
static float movement_out_time[2];

static float gate_out   = 0.0f;
static bool  fall_latched = false;

void fall_pipeline_init(void)
{
    MODEL_HIA_init();
    MOVEMENT_HIA_init();
    gate_init();
    snapshot_init();
    printf("[FALL-INIT] All models initialized\r\n");
}

fall_event_t fall_pipeline_step(const imu_sample_t *s)
{
    snapshot_pre_push(s);
    /* Prepare input for model & movement */
    /* Sensor mounting remaps axes to match model training orientation:
     *   model X = s->ay, model Y = s->ax, model Z = -s->az
     * Verified against: Fig2 (hand up → Y=1), Fig3 (palm front → X=-1), Fig4 (palm up → Z=1). */
    float datain[3];
    datain[0] =  (float)s->ay * ACC_LSB_TO_G;
    datain[1] =  (float)s->ax * ACC_LSB_TO_G;
    datain[2] = -(float)s->az * ACC_LSB_TO_G;
    /*
     * ImagiNet enqueue API requires float[2] {min_ts, max_ts}.
     * A single float was passed before — that caused an out-of-bounds read of
     * the adjacent stack byte on every call.
     *
     * Note: float can represent uint32_t ms exactly only up to 2^24 ≈ 16.7M ms
     * (~4.6 h). After that, ImagiNet timestamp metadata loses sub-second precision.
     * This does not affect gate logic (which uses s->ts directly), only the
     * dataout_time fields that the ImagiNet runtime stores in the window.
     */
    float ts_f = (float)s->ts;
    float datain_time[2] = {ts_f, ts_f};

    // 调试：打印输入数据
    static uint32_t debug_count = 0;
    bool should_log = (debug_count % 50 == 0);      
/*    if (should_log) 
    {
        printf("[FALL-DBG] raw=(%d,%d,%d), datain=(%.3f,%.3f,%.3f), ts=%lu\r\n",
               s->ax, s->ay, s->az, datain[0], datain[1], datain[2], s->ts);
    }*/
    /* Enqueue into MODEL and MOVEMENT */  
    MODEL_HIA_enqueue(datain, datain_time);
    MOVEMENT_HIA_enqueue(datain, datain_time);

    /* Dequeue MODEL output (features) — returns IPWIN_RET_NODATA until window is full */
    int model_ret    = MODEL_HIA_dequeue(model_out, model_out_time);
    int movement_ret = MOVEMENT_HIA_dequeue(movement_out, movement_out_time);

    if (model_ret != IPWIN_RET_SUCCESS || movement_ret != IPWIN_RET_SUCCESS)
        return FALL_EVENT_NONE;

    float movement_scalar  = movement_out[MOVEMENT_HIA_DATAOUT_COUNT - 1];
    float model_confidence = model_out[1]; /* index 1 = "Fall" probability ∈ [0,1] */
    gate_step(movement_scalar, model_confidence, s->ts, &gate_out);

    if (should_log) 
    {
        printf("[FALL-DBG] raw=(%d,%d,%d), datain=(%.3f,%.3f,%.3f), ts=%lu\r\n",
              s->ax, s->ay, s->az, datain[0], datain[1], datain[2], s->ts);
        printf("[FALL-DBG] model_confidence=%.3f, movement=%.3f, gate_out=%.1f,model_ret=%d,movement_ret=%d\r\n",
               model_confidence, movement_scalar, gate_out,model_ret,movement_ret);
    }
    debug_count++;
	/* Fall confirmed (edge-triggered) */
    if (gate_out >= 1.0f && !fall_latched)
    {
        fall_latched = true;
        snapshot_on_fall_detected(s->ts);
        return FALL_EVENT_DETECTED;
    }

    /* Post-fall capture if active */
    if (snapshot_is_active())
    {
        snapshot_post_push(s);
    }

    if (snapshot_is_complete() && gate_out < 1.0f)
    {
        fall_latched = false;
    }

    return FALL_EVENT_NONE;
}

void fall_pipeline_user_cancel(void)
{
    snapshot_user_cancel();
}

void fall_pipeline_user_confirm(void)
{
    snapshot_user_confirm();
}

const void *fall_pipeline_get_record(void)
{
    return snapshot_get_record();
}

uint32_t fall_pipeline_get_record_size(void)
{
    return snapshot_get_record_size();
}
