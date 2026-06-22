#pragma IMAGINET_INCLUDES_BEGIN
#include <stdio.h>
#pragma IMAGINET_INCLUDES_END


#include "../Vec3.h"
#include "../constants.h"

#pragma IMAGINET_FRAGMENT_BEGIN "dimension"
#pragma IMAGINET_DEPENDENCY "../Vec3.h:Vec3"
#pragma IMAGINET_DEPENDENCY "../Vec3.h:__vMinus"
#pragma IMAGINET_DEPENDENCY "../Vec3.h:__vLen"
#pragma IMAGINET_DEPENDENCY "../constants.h:constants"

float GetDimension(Vec3 RawAcc, Vec3 prevRawAcc)
{
    Vec3 delta;
    __vMinus(&delta, &RawAcc, &prevRawAcc);
    return __vLen(&delta);
}

void dimension_feature(const float *input, float *output)
{
    static Vec3 prevRawAcc = {0.0f, 0.0f, 0.0f};

    float dimension = GetDimension(RawAcc, prevRawAcc);
    prevRawAcc = RawAcc;

    dimension = DIM_ALPHA * prev_dim + (1.0f - DIM_ALPHA) * dimension;
    prev_dim = dimension;

    TRIGGER_TIMES[FEATURE_DIMENSION] = LastAccelTime;
    TRIGGER_VALUE[FEATURE_DIMENSION] = dimension;

}
#pragma IMAGINET_FRAGMENT_END