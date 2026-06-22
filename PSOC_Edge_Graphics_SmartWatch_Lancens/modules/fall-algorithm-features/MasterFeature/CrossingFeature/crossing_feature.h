#pragma IMAGINET_INCLUDES_BEGIN
#include <stdio.h>
#include <math.h>
#pragma IMAGINET_INCLUDES_END


#include "../Vec3.h"
#include "../constants.h"

#pragma IMAGINET_FRAGMENT_BEGIN "crossing"
#pragma IMAGINET_DEPENDENCY "../Vec3.h:Vec3"
#pragma IMAGINET_DEPENDENCY "../constants.h:constants"


float num_crossings = 0;
float xprev, yprev, zprev;

float ZeroCrossing2(float current, float prev)
{
	if (prev < 0.0f && current > 0.0f)
	{
		return 1.0f * fabsf(prev - current); 
	}
	if (prev > 0.0f && current < 0.0f)
	{
		return 1.0f * fabsf(prev - current);
	}
	return 0;
}

float CalculateCrossings2(float x, float y, float z)
{

	x = CROSSING_ALPHA * xprev + ((1.0f - CROSSING_ALPHA) * x);
	y = CROSSING_ALPHA * yprev + ((1.0f - CROSSING_ALPHA) * y);
	z = CROSSING_ALPHA * zprev + ((1.0f - CROSSING_ALPHA) * z);

	float sum_cross = 0;
	sum_cross += ZeroCrossing2(x, xprev);
	sum_cross += ZeroCrossing2(y, yprev);
	sum_cross += ZeroCrossing2(z, zprev);
	xprev = x;
	yprev = y;
	zprev = z;
	num_crossings = 0.9f * num_crossings + ((1.0f - 0.9f) * sum_cross);
	return num_crossings;
}

void crossing_feature(const float* input, float* output) {

    // Calculate zero crossing
    float crossing_score = CalculateCrossings2(RawAcc.x, RawAcc.y, RawAcc.z);
	TRIGGER_TIMES[FEATURE_CROSSING] = LastAccelTime;
	TRIGGER_VALUE[FEATURE_CROSSING] = crossing_score;

}

#pragma IMAGINET_FRAGMENT_END