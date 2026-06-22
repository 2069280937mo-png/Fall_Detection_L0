
#pragma IMAGINET_INCLUDES_BEGIN
#include <math.h>
#include <float.h>
#include <stdint.h>
#include <stdio.h>
#pragma IMAGINET_INCLUDES_END

#pragma IMAGINET_FRAGMENT_BEGIN "gate"


/******** Definitions/Configurations for FeatureModel ********/

#define FALL_THRESHOLD 0.5f
#define MAX_INT 100000
#define AFTERFALL_TIMER 10000
#define SECONDARY_STILLNESS_TIMER AFTERFALL_TIMER * 0.4
#define STILLNESS_THRESHOLD 0.5f
#define SECONDARY_STILLNESS_THRESHOLD 0.14f

typedef struct
{
    float prevMovementTotal;
    int fallTriggered;
    int stillnessTime;
    int prevFall;
    int checkExtendedStillness;
    int secondaryStillness;
    unsigned int successful_fall_time;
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
    state->successful_fall_time = 0;
    state->last_confidence = 0.0f;
}

float check_stillness(unsigned int timestamp, float movement, GateState *state)
{
    state->fallTriggered = (state->last_confidence > FALL_THRESHOLD);

    if (state->fallTriggered && !state->prevFall)
    {
        state->successful_fall_time = timestamp;
    }

    if ((fabsf(movement) <= STILLNESS_THRESHOLD) && state->fallTriggered)
    {
        state->checkExtendedStillness = 1;
    }
    // else
    // {
    //     if (state->fallTriggered)
    //     {
    //         // state->checkExtendedStillness = 0;
    //         // printf("timestamp: %u, confidence: %f\n", timestamp, state->last_confidence);
    //         // printf("movement: %f, threshold: %f\n", movement, STILLNESS_THRESHOLD);
    //     }
    //     // printf("not still");
    // }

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
            // else
            // {
            //     printf("timestamp: %u, confidence: %f\n", timestamp, state->last_confidence);
            //     printf("movement: %f, threshold: %f\n", movement, SECONDARY_STILLNESS_THRESHOLD);
            // }
            // printf("Secondary stillness time: %u\n", state->stillnessTime);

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
    static unsigned int timestamp = 0;

    if (!initialized)
    {
        initGateState(&state);
        initialized = 1;
    }

    state.last_confidence = confidence[1];

    int result = 0;

    for (int i = 0; i < 13; i++)
    {
        float movement = input[i];
        timestamp += 20;

        if (check_stillness(timestamp, movement, &state))
            result = 1;
    }

    output[0] = 1.0f - result;
    output[1] = (float)result;
    
    state.secondaryStillness = 0;
}

#pragma IMAGINET_FRAGMENT_END