#pragma IMAGINET_INCLUDES_BEGIN
#include <stdio.h>
#pragma IMAGINET_INCLUDES_END


#include "../Vec3.h"
#include "../constants.h"

#pragma IMAGINET_FRAGMENT_BEGIN "force"
#pragma IMAGINET_DEPENDENCY "../Vec3.h:Vec3"
#pragma IMAGINET_DEPENDENCY "../Vec3.h:__vLen"
#pragma IMAGINET_DEPENDENCY "../constants.h:constants"


void force_feature(const float *input, float *output)
{
    
    float total_force = __vLen(&RawAcc);

    total_force = FORCE_ALPHA * prev_force + ((1.0f - FORCE_ALPHA) * total_force);
    prev_force = total_force;

    TRIGGER_TIMES[FEATURE_FORCE] = LastAccelTime;
    TRIGGER_VALUE[FEATURE_FORCE] = total_force;
    
}
#pragma IMAGINET_FRAGMENT_END