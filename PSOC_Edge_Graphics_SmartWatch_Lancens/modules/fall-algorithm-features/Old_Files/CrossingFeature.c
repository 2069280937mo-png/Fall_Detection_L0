
#include "Vec3.c"


#define KURT_N 39
#define KURT_N_P (KURT_N + 1)
/* Window data buffer */
float x_data_buffer[KURT_N + 1];
float y_data_buffer[KURT_N + 1];
float z_data_buffer[KURT_N + 1];

float prev_crossing = 0.0f; // Used for the filtering of crossing.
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

	float alpha = 0.75f;

	x = alpha * xprev + ((1.0f - alpha) * x);
	y = alpha * yprev + ((1.0f - alpha) * y);
	z = alpha * zprev + ((1.0f - alpha) * z);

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

void UpdateCrossing() {

    // Calculate zero crossing
    float crossing_score = CalculateCrossings2(RawAcc.x, RawAcc.y, RawAcc.z);


	// Crossing trigger
	if (crossing_score > 0.001 /*0.0047f */ && ((LastAccelTime - TRIGGER_TIMES[EXTRA_FEATURE_CROSSING]) > TRIGGER_TIMEOUT))
	{
		TRIGGER_TIMES[EXTRA_FEATURE_CROSSING] = LastAccelTime;
		TRIGGER_VALUE[EXTRA_FEATURE_CROSSING] = crossing_score;
		DBG_PRINTF(("SensorModelFeatures: Triggered CROSSING %d \n", TRIGGER_TIMES[EXTRA_FEATURE_CROSSING]));
		//TriggerNewFeature(EXTRA_FEATURE_CROSSING, DEFAULT_STRENGTH);
	}

}