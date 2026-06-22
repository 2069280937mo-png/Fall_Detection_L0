#include "Vec3.c"

static Vec3 prevRawAcc = {0.0f, 0.0f, 0.0f};

/*****************************************************************************
 * Calculate the dimension (Length of the acceleration vector from prev to current acceleration)
 *
 * return the dimension value
 *****************************************************************************/
float GetDimension()
{
	Vec3 delta;
	vMinus(&delta, &RawAcc, &prevRawAcc);

	return vLen(&delta);
}

void UpdateDimension() {

    // Length of the delta vector from prev to current acceleration
	float dimension = GetDimension();

    // Dimensionality lpf filter
	dimension = DIM_ALPHA * prev_dim + (1.0f - DIM_ALPHA) * dimension;
	prev_dim = dimension;

	// Summation filter
	if (dimension <= DIM_SUM_THRESHOLD)
	{
		dim_sum = 0.0f;
	}
	else
	{
		dim_sum += dimension;
	}
	dimension = dim_sum; // This is now the filtered feature

    // Dimension trigger
	if (dimension > DIMENSION_TRIGGER_THRES && ((LastAccelTime - TRIGGER_TIMES[FEATURE_DIMENSION]) > TRIGGER_TIMEOUT))
	{
		TRIGGER_TIMES[FEATURE_DIMENSION] = LastAccelTime;
		TRIGGER_VALUE[FEATURE_DIMENSION] = dimension;

		DBG_PRINTF(("SensorModelFeatures: Triggered dimension %f > %f\n", dimension, DIMENSION_TRIGGER_THRES));
		// Add new dimension feature
		// TriggerNewFeature(FEATURE_DIMENSION, DEFAULT_STRENGTH);
	}
	else if (dimension > DIMENSION_TRIGGER_THRES && ((LastAccelTime - TRIGGER_TIMES[FEATURE_DIMENSION]) <= TRIGGER_TIMEOUT))
	{
		if (dimension > TRIGGER_VALUE[FEATURE_DIMENSION])
		{
			TRIGGER_VALUE[FEATURE_DIMENSION] = dimension;
			// DBG_PRINTF(("Maximus Dimensionus %f > %f\n", dimension, DIMENSION_TRIGGER_THRES));
		}
	}

}