#pragma IMAGINET_INCLUDES_BEGIN
#include <stdio.h>
#pragma IMAGINET_INCLUDES_END

#include "../Vec3.h"
#include "../constants.h"

#pragma IMAGINET_FRAGMENT_BEGIN "sampling"
#pragma IMAGINET_DEPENDENCY "../Vec3.h:Vec3"
#pragma IMAGINET_DEPENDENCY "../constants.h:constants"

SampleState fx = {0}, fy = {0}, fz = {0};

const float b[] = {0.0675, 0.1349, 0.0675};  // feedforward
const float a[] = {1.0, -1.1429, 0.4128};    // feedback

float filter_sample(float input, SampleState *state){
    
    // Shift input history
    state->x[2] = state->x[1];
    state->x[1] = state->x[0];
    state->x[0] = input;

    // Shift output history
    state->y[2] = state->y[1];
    state->y[1] = state->y[0];

    // Apply filter formula (Direct Form I)
    state->y[0] = b[0]*state->x[0] + b[1]*state->x[1] + b[2]*state->x[2] - a[1]*state->y[1] - a[2]*state->y[2];

    return state->y[0];
}

void sampling_feature(const float *input, float *output)
{
    TRIGGER_VALUE[FEATURE_SAMPLING_X] = filter_sample(RawAcc.x, &fx);
    TRIGGER_VALUE[FEATURE_SAMPLING_Y] = filter_sample(RawAcc.y, &fy);
    TRIGGER_VALUE[FEATURE_SAMPLING_Z] = filter_sample(RawAcc.z, &fz);
}

#pragma IMAGINET_FRAGMENT_END