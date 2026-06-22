
#include <time.h>
#include <math.h>
#include <float.h>
#include <stdint.h>
#include <stdio.h>


/******** Definitions/Configurations for FeatureModel ********/

#define FALL_THRESHOLD 0.6f
#define MAX_INT 100000
#define AFTERFALL_TIMER 8000
#define SECONDARY_STILLNESS_TIMER AFTERFALL_TIMER * 0.6
//#define STILLNESS_THRESHOLD 1.0f
#define SECONDARY_STILLNESS_THRESHOLD 0.3f

typedef struct
{
    float prevMovementTotal;
    int fallTriggered;
    int stillnessTime;
    int prevFall;
    int checkExtendedStillness;
    int secondaryStillness;
    float successful_fall_time;
    float last_confidence;
} GateState;

void initGateState(GateState *state)
{
    state->prevMovementTotal = 0.0f;
    state->fallTriggered = 0;
    state->stillnessTime = 0;
    state->prevFall = 0;
    state->checkExtendedStillness = 0;
    state->secondaryStillness = 0;
    state->successful_fall_time = 0.0f;
    state->last_confidence = 0.0f;
}

float check_stillness(float timestamp, float movement, GateState *state)
{
    state->fallTriggered = (state->last_confidence > FALL_THRESHOLD);

    if (state->fallTriggered && !state->prevFall)
    {
        state->successful_fall_time = timestamp;
    }

    //if ((fabsf(movement) <= STILLNESS_THRESHOLD) && state->fallTriggered)
    //{
    //    state->checkExtendedStillness = 1;
    //}

    if (state->fallTriggered)
    {
        state->checkExtendedStillness = 1;
    }

    static int prevSuccessfulFallTime;
    if (state->checkExtendedStillness)
    {
        if (state->successful_fall_time != prevSuccessfulFallTime)
            state->stillnessTime = 0;
        
        if (timestamp - state->successful_fall_time < AFTERFALL_TIMER)
        {
            prevSuccessfulFallTime = state->successful_fall_time;
            if (fabsf(movement) < SECONDARY_STILLNESS_THRESHOLD)
            {
                state->stillnessTime += 20;
            }
           
            if (state->stillnessTime >= (int)(SECONDARY_STILLNESS_TIMER))
            {
                state->secondaryStillness = 1;
                state->checkExtendedStillness = 0;
                state->stillnessTime = 0;
                state->fallTriggered = 0;
                state->prevMovementTotal = 0;
            }
        }
        else
        {
            state->stillnessTime = 0;
            state->secondaryStillness = 0;
            state->checkExtendedStillness = 0;
            state->fallTriggered = 0;
            state->prevMovementTotal = 0;
            
        }
    }
    else
    {
        state->stillnessTime = 0;
    }

    state->prevFall = state->fallTriggered;
    int result = state->secondaryStillness;

    return result;
}

void gate(const float *input, const float *confidence, float *output)
{

    static GateState state;
    static int initialized = 0;

    if (!initialized)
    {
        initGateState(&state);
        initialized = 1;
    }

    state.last_confidence = confidence[1];

    int result = 0;

    for (int i = 0; i < 13; ++i)
    {
        float movement = input[i];
        struct timespec ts;
        clock_gettime(CLOCK_MONOTONIC, &ts);
        float timestamp = (float)(ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6);

        if (check_stillness(timestamp, movement, &state))
            result = 1;
    }

    output[0] = 1.0f - result;
    output[1] = (float)result;
    
    state.secondaryStillness = 0;
}
