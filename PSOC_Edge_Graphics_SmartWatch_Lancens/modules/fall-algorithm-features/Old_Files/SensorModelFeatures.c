//****************************************************************************************************
//                      SensorBeat Features Modelling, originally made for BellPal
//                                    (c) 2017 Imagimob AB
//****************************************************************************************************

//#include "NeuralNet.h"

#ifdef USE_FEATURES_MODEL


//***************************************
//              Defines
//***************************************
#define SUMMATION_THRESHOLD

//#define FEAT_MODEL_ZEROG_ACTIVE 1

#ifdef FEAT_MODEL_ZEROG_ACTIVE

/*
We don't want to waste space in the struct
for BP so keep it outside it for now!
For Mossie we can move it into the Model properly.
*/
int zero_g_time = 0;
#define ZEROG_THRESHOLD 0.35f
#define TIME_BETWEEN_SAMPLES 20
#define ZEROGTIMEWINDOW 100

#endif


#define KURT_N 39
#define KURT_N_P (KURT_N+1)
/* Window data buffer */
float x_data_buffer[KURT_N + 1];
float y_data_buffer[KURT_N + 1];
float z_data_buffer[KURT_N + 1];

//#include "SortedBuffer.c"

float max_vals[3];  // Store max val for each axis in time eindow
int16_t buffer_pos;
int16_t buffer_len;

PRIVATE float CalcCenterScore();
PRIVATE float CalculateCrossings();
PRIVATE float CalculcateKurtosis();
PRIVATE float CalculcateKurtosisInt();
PRIVATE float CalcCenterScoreInt();
PRIVATE float CalculcateKurtosisMerged();

PRIVATE void CalcStd(float *res_x, float *res_y, float *res_z);

float prev_crossing = 0.0f; // Used for the filtering of crossing.

PRIVATE void PosNegForce();
float neg_force, pos_force;
float stdevsum;
PRIVATE float CalcPosStdDevSum();
PRIVATE void CalculateStillness(unsigned int ms, Vec3 RawAcc);
//#define NEG_FORCE_FEATURE 40

//#define CENT_THRES 0.9f
#define CENT_THRES 0.90f //0.46f



PRIVATE void SetFeaturesModelSettings()
{
	for (int i = 0; i < NUM_FEATURES; i++)
	{
		TRIGGER_TIMES[i] = 0;
		TRIGGER_VALUE[i] = 0;
	}
}

PRIVATE float lpfFilter(float p, float a, float prev)
{
	p = a * prev + (1 - a) * p;
	return p;
}

PRIVATE Vec3 vLpfFilter(Vec3 * in, float alpha, Vec3 * prev) 
{
	Vec3 ret; 	

	ret.x = lpfFilter(in->x, alpha, prev->x); 	
	ret.y = lpfFilter(in->y, alpha, prev->y); 	
	ret.z = lpfFilter(in->z, alpha, prev->z);

	 return ret;
}

/*****************************************************************************
* This will initialize the feature model
*****************************************************************************/
void InitFeaturesModel()
{

	SetFeaturesModelSettings();
	buffer_len = 0;
	buffer_pos = -1;


}


/*****************************************************************************
* Trigger a new feature in the library
*
* @param axis the axis on which the feature triggered
* @param strength the strength of the feature (note: type char)
*****************************************************************************/
PRIVATE void TriggerNewFeature(int axis, int strenght)
{

	//DBG_PRINTF(("\n**** SensorModelFeature: Triggering feature! axis: %d****\n", axis));
	//
	//if (FeatureCallbackFunc != NULL)
	//{
	//  FeatureCallbackFunc(axis,LastAccelTime, strenght);
	//}
	//SB_AddSignal(axis, strenght);

}



static Vec3 prevRawAcc = { 0.0f, 0.0f, 0.0f };

/*****************************************************************************
* Calculate the dimension
*
* return the dimension value
*****************************************************************************/
PRIVATE float GetDimension()
{
	Vec3 delta;
	vMinus(&delta, &RawAcc, &prevRawAcc);

	return vLen(&delta);
}

/*****************************************************************************
* Calculate the sensor reading rotation, requires a previous rotation
*
* return the rotation value
*****************************************************************************/
PRIVATE float GetRotation()
{

	Vec3 pAcc_norm;
	Vec3 Acc_norm;
	vNorm(&pAcc_norm, &prevRawAcc); /* Normalize vector (euclidean norm) */
	vNorm(&Acc_norm, &RawAcc);

	float dot = vDot(&pAcc_norm, &Acc_norm);

	if (dot >= 1.0f)
	{
		dot = 0.9999999999f;
	}

	if (dot < -1.0f)
	{
		dot = -1.0f;
	}


	//assert(dot >= -1.0f || dot < 1.0f); /* acosf returns unsafe values outside interval */

	return acosf(dot);
}

// Total rotation feature variables
int8_t rot_init[NUM_AXES];
Vec3 rot_previous[NUM_AXES];

/*****************************************************************************
* Calculate the sensor reading 'rotation' along 'axis'
* @param[in] direction current input vector
* @param[in] axis to caculate rotation for
* @return the rotation in radians
*****************************************************************************/
PRIVATE float GetRotationForAxis(Vec3 direction, int axis)
{
	switch (axis)
	{
	case AXIS_X:
		direction.x = 0.0f;
		break;
	case AXIS_Y:
		direction.y = 0.0f;
		break;
	case AXIS_Z:
		direction.z = 0.0f;
		break;

	default:
		break;
	}

	vNorm(&direction, &direction);

	if (!rot_init[axis])
	{
		rot_init[axis] = 1;
		rot_previous[axis].x = direction.x;
		rot_previous[axis].y = direction.y;
		rot_previous[axis].z = direction.z;

		vNorm(&rot_previous[axis], &rot_previous[axis]);
	}

	float dot = vDot(&direction, &rot_previous[axis]);

	if (dot >= 1.0f)
		dot = 0.9999999999f; /* acos(1) returns +0 and acos(x) returns NaN for abs(x) > 1 */

	if (dot < -1.0f)
		dot = -1.0f;

	rot_previous[axis] = direction;

	return acosf(dot); /* rotation */

}

/*****************************************************************************
* Peform in place insertion sort on provided float array.
* @param[out] array to be sorted,
* @param[in] length of array to sort.
*****************************************************************************/
void InsertionSort(float * array, int arr_len)
{
	for (int i = 1; i < arr_len; i++)
	{
		int j = i;
		while (j > 0 && array[j - 1] > array[j])
		{
			// Swap values
			float temp = array[j];
			array[j] = array[j - 1];
			array[j - 1] = temp;

			j = j - 1;
		}
	}

}

const float b_1_factors[] = { 0.0f,0.02564103f,0.05128205f,0.07692308f,0.1025641f,0.1282051f,0.1538462f,0.1794872f,0.2051282f,0.2307692f,
0.2564103f,0.2820513f,0.3076923f,0.3333333f,0.3589744f,0.3846154f,0.4102564f,0.4358974f,0.4615385f,0.4871795f,0.5128205f,0.5384616f,0.5641026f,
0.5897436f,0.6153846f,0.6410257f,0.6666667f,0.6923077f,0.7179487f,0.7435898f,0.7692308f,0.7948718f,0.8205128f,0.8461539f,0.8717949f,0.8974359f,
0.9230769f,.948718f,0.974359f,1.0f };

const float b_2_factors[] =
{
	0.0f,0.0f,0.00134952f,0.00404858f,0.00809716f,0.01349528f,0.02024291f,0.02834008f,0.03778677f,0.048583f,0.06072874f,0.07422403f,0.08906882f
	,0.1052632f,0.122807f,0.1417004f,0.1619433f,0.1835358f,0.2064777f,0.2307692f,0.2564103f,0.2834008f,0.3117409f,0.3414305f,0.3724696f,0.4048583f
	,0.4385965f,0.4736842f,0.5101215f,0.5479082f,0.5870445f,0.6275303f,0.6693657f,0.7125506f,0.757085f,0.802969f,0.8502024f,0.8987854f,0.948718f,1.0f
};

const float b_3_factors[] =
{
	0.0f,0.0f,0.0f,0.0001094212f,0.0004376846f,0.001094212f,0.002188423f,0.003829741f,0.006127585f,0.009191378f,0.01313054f,0.01805449f,0.02407266f,
	0.03129445f,0.0398293f,0.04978663f,0.06127585f,0.07440639f,0.08928767f,0.1060291f,0.1247401f,0.1455301f,0.1685086f,0.1937849f,0.2214684f,0.2516687f,
	0.284495f,0.3200569f,0.3584637f,0.3998249f,0.4442499f,0.4918481f,0.542729f,0.5970019f,0.6547762f,0.7161615f,0.7812671f,0.8502024f,0.9230769f,1.0f
};

int floatcomp(const void* elem1, const void* elem2)
{
	if (*(const float*)elem1 < *(const float*)elem2)
		return -1;
	return *(const float*)elem1 > *(const float*)elem2;
}

float moments[4];
float data_vector[40];
/*****************************************************************************
* Calculates up to the 4th order L-moment, note the input vector has to be 4 samples long!
* @param[in] x
* @return the l-moments of up to 4th order
*****************************************************************************/
void lmom4(float *x)
{

	for (int i = 0; i < 40; i++)
	{
		data_vector[i] = x[i];
	}

	//qsort(data_vector, 40, sizeof(float), floatcomp);
	InsertionSort(data_vector, 40);

	float b0 = 0.0f;
	float b1 = 0.0f;
	float b2 = 0.0f;
	float b3 = 0.0f;

	for (int i = 0; i<40; i++)
	{
		b0 += data_vector[i];
		b1 += b_1_factors[i] * data_vector[i];
		b2 += b_2_factors[i] * data_vector[i];
		b3 += b_3_factors[i] * data_vector[i];
	}

	b0 = (b0) / 40.0f;
	b1 = (b1) / 40.0f;
	b2 = (b2) / 40.0f;
	b3 = (b3) / 40.0f;

	moments[0] = (b0);
	moments[1] = ((2.0f * b1) - b0);
	moments[2] = ((6.0f * b2) - (6.0f * b1) + b0);
	moments[3] = ((20.0f * b3) - (30.0f * b2) + (12.0f * b1) - b0);

}
/*****************************************************************************
* Resets triggers times if neede
*****************************************************************************/
void ResetFeatureModelTime()
{
#ifdef MODE_EMBEDDED
	// Handle embedded here
#endif // MODE_EMBEDDED

	for (int i = 0; i < NUM_AXES; ++i)
	{
		rot_init[i] = 0;
	}

	for (int i = 0; i < NUM_FEATURES; i++)
	{
		TRIGGER_TIMES[i] = 0;
		TRIGGER_VALUE[i] = 0;
	}

	DBG_PRINTF(("RESETING TIMES!\n"));

	/* Clear buffer. */
	buffer_pos = -1;
	buffer_len = 0;
	prev_crossing = 0.0f;
}

void GetRollingAvgLag3(float *x_avg, float *y_avg, float *z_avg)
{
	if (buffer_pos - 1 < 0)
	{
		*x_avg = (x_data_buffer[KURT_N - 1] + x_data_buffer[buffer_pos] + *x_avg) / 3.0f;
		*y_avg = (y_data_buffer[KURT_N - 1] + y_data_buffer[buffer_pos] + *y_avg) / 3.0f;
		*z_avg = (z_data_buffer[KURT_N - 1] + z_data_buffer[buffer_pos] + *z_avg) / 3.0f;

	}
	else
	{
		*x_avg = (x_data_buffer[buffer_pos - 1] + x_data_buffer[buffer_pos] + *x_avg) / 3.0f;
		*y_avg = (y_data_buffer[buffer_pos - 1] + y_data_buffer[buffer_pos] + *y_avg) / 3.0f;
		*z_avg = (z_data_buffer[buffer_pos - 1] + z_data_buffer[buffer_pos] + *z_avg) / 3.0f;
	}
}
void GetRollingAvgLag2(float *x_avg, float *y_avg, float *z_avg)
{
	*x_avg = (x_data_buffer[buffer_pos] + *x_avg) / 2.0f;
	*y_avg = (y_data_buffer[buffer_pos] + *y_avg) / 2.0f;
	*z_avg = (z_data_buffer[buffer_pos] + *z_avg) / 2.0f;

}
void GetBlendVal(float *x_avg, float *y_avg, float *z_avg, const float a)
{
	*x_avg = (a*x_data_buffer[buffer_pos]) + ((1.0f - a)*(*x_avg));
	*y_avg = (a*y_data_buffer[buffer_pos]) + ((1.0f - a)*(*y_avg));
	*z_avg = (a*z_data_buffer[buffer_pos]) + ((1.0f - a)*(*z_avg));

}

PRIVATE float ZeroCrossing2(float current, float prev)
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
float num_crossings = 0;
float xprev, yprev, zprev;
PRIVATE float CalculateCrossings2(float x, float y, float z)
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

/*****************************************************************************
* Update model, shoud be called after each accelerometer update
*****************************************************************************/
void UpdateFeaturesModels()
{

	float dimension = GetDimension();

	float total_force = vLen(&RawAcc);
	// Lpf filter
	total_force = FORCE_ALPHA * prev_force + ((1.0f - FORCE_ALPHA) * total_force);
	prev_force = total_force;

	/* Calculate total rotation */
	/*float rotation = GetRotation();*/
	float total_rotationX = GetRotationForAxis(RawAcc, AXIS_X);
	float total_rotationY = GetRotationForAxis(RawAcc, AXIS_Y);
	float total_rotationZ = GetRotationForAxis(RawAcc, AXIS_Z);
	float total_rotation = total_rotationX + total_rotationY + total_rotationZ;
	total_rotation = TOTAL_ROTATION_FILT * prev_total_rotation + ((1.0f - TOTAL_ROTATION_FILT) * total_rotation);

	prev_total_rotation = total_rotation;

	// Summation filter
	if (total_force <= FORCE_SUM_THRESHOLD)
	{
		force_sum = 0.0f;
	}
	else
	{
		force_sum += total_force;
	}

	total_force = force_sum;    // This is now the filtered feature.

								// Dimensionality lpf filter
	dimension = DIM_ALPHA * prev_dim + (1.0f - DIM_ALPHA)* dimension;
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

	if (dimension > DIMENSION_TRIGGER_THRES
		&& ((LastAccelTime - TRIGGER_TIMES[FEATURE_DIMENSION]) > TRIGGER_TIMEOUT))
	{
		TRIGGER_TIMES[FEATURE_DIMENSION] = LastAccelTime;
		TRIGGER_VALUE[FEATURE_DIMENSION] = dimension;

		DBG_PRINTF(("SensorModelFeatures: Triggered dimension %f > %f\n", dimension, DIMENSION_TRIGGER_THRES));
		// Add new dimension feature
		TriggerNewFeature(FEATURE_DIMENSION, DEFAULT_STRENGTH);
	}
	else if (dimension > DIMENSION_TRIGGER_THRES
		&& ((LastAccelTime - TRIGGER_TIMES[FEATURE_DIMENSION]) <= TRIGGER_TIMEOUT))
	{
		if (dimension > TRIGGER_VALUE[FEATURE_DIMENSION])
		{
			TRIGGER_VALUE[FEATURE_DIMENSION] = dimension;
			//DBG_PRINTF(("Maximus Dimensionus %f > %f\n", dimension, DIMENSION_TRIGGER_THRES));
		}
	}
	if (total_force > FORCE_TRIGGER_THRESHOLD
		&& ((LastAccelTime - TRIGGER_TIMES[FEATURE_FORCE]) > TRIGGER_TIMEOUT))
	{
		TRIGGER_TIMES[FEATURE_FORCE] = LastAccelTime;
		TRIGGER_VALUE[FEATURE_FORCE] = total_force;

		// Add new total force feature
		DBG_PRINTF(("SensorModelFeatures: Triggered total force %f > %f\n", total_force, FORCE_TRIGGER_THRESHOLD));

		TriggerNewFeature(FEATURE_FORCE, DEFAULT_STRENGTH);
	}
	else if (total_force > FORCE_TRIGGER_THRESHOLD
		&& ((LastAccelTime - TRIGGER_TIMES[FEATURE_FORCE]) <= TRIGGER_TIMEOUT))
	{
		if (total_force > TRIGGER_VALUE[FEATURE_FORCE])
		{
			TRIGGER_VALUE[FEATURE_FORCE] = total_force;
			//DBG_PRINTF(("Maximus Totalius Forceus %f > %f\n", total_force, FORCE_TRIGGER_THRESHOLD));
		}
	}
	if (total_rotation > TOTAL_ROTATION_THRESHOLD
		&& /*total_rotation <= TOTAL_ROTATION_BOUND &&*/ ((LastAccelTime - TRIGGER_TIMES[FEATURE_ROTATION_TOTAL]) > TRIGGER_TIMEOUT))
	{
		TRIGGER_TIMES[FEATURE_ROTATION_TOTAL] = LastAccelTime;
		TRIGGER_VALUE[FEATURE_ROTATION_TOTAL] = total_rotation;

		// Add new total rotation feature
		DBG_PRINTF(("SensorModelFeatures: Triggered total rotation %f > %f %d\n", total_rotation, TOTAL_ROTATION_THRESHOLD, TRIGGER_TIMES[FEATURE_ROTATION_TOTAL]));
		DBG_PRINTF(("---------- ROTATION TOTAL ---------------\n"));
		TriggerNewFeature(FEATURE_ROTATION_TOTAL, DEFAULT_STRENGTH);
	}
	else if (total_rotation > TOTAL_ROTATION_THRESHOLD
		&& ((LastAccelTime - TRIGGER_TIMES[FEATURE_ROTATION_TOTAL]) <= TRIGGER_TIMEOUT))
	{
		if (total_rotation > TRIGGER_VALUE[FEATURE_ROTATION_TOTAL])
		{
			TRIGGER_VALUE[FEATURE_ROTATION_TOTAL] = total_rotation;
			//DBG_PRINTF(("Maximus Rotatorius Totalus %f > %f\n", total_rotation, TOTAL_ROTATION_THRESHOLD));
		}
	}

	static float prevFreeFallY = 0.0f;
	postFallSettlingY = RawAcc.y;
	postFallSettlingY = lpfFilter(postFallSettlingY, SETTLING_ALPHA, prevFreeFallY);

	// Fill up buffer if needed
	while (buffer_len < KURT_N)
	{
		x_data_buffer[buffer_len] = 0.0f; //RawAcc.x;
		y_data_buffer[buffer_len] = 0.0f; //RawAcc.y;
		z_data_buffer[buffer_len] = 0.0f; //RawAcc.z;
		buffer_len++;

	}

	float old_x = RawAcc.x;
	float old_y = RawAcc.y;
	float old_z = RawAcc.z;

	buffer_pos = (buffer_pos + 1) % KURT_N;


	//GetBlendVal(&old_x, &old_y, &old_z, 0.5f);    // Analyser
	GetBlendVal(&old_x, &old_y, &old_z, 0.5f); // Watch

	x_data_buffer[buffer_pos] = old_x;
	y_data_buffer[buffer_pos] = old_y;
	z_data_buffer[buffer_pos] = old_z;

	//fake_alloc[0] = 1;  // Fake data to not let Tritech use up all memory


	float crossing_score = CalculateCrossings2(RawAcc.x, RawAcc.y, RawAcc.z);

	if (crossing_score >0.001 /*0.0047f */ && ((LastAccelTime - TRIGGER_TIMES[EXTRA_FEATURE_CROSSING]) > TRIGGER_TIMEOUT))
	{
		TRIGGER_TIMES[EXTRA_FEATURE_CROSSING] = LastAccelTime;
		TRIGGER_VALUE[EXTRA_FEATURE_CROSSING] = crossing_score;
		TriggerNewFeature(EXTRA_FEATURE_CROSSING, DEFAULT_STRENGTH);
		DBG_PRINTF(("SensorModelFeatures: Triggered CROSSING %d \n", TRIGGER_TIMES[EXTRA_FEATURE_CROSSING]));
	}

	if (((LastAccelTime - TRIGGER_TIMES[FEATURE_CHAOS]) > TRIGGER_TIMEOUT)
		&& (LastAccelTime - TRIGGER_TIMES[FEATURE_FORCE] < 1500)
		&& (LastAccelTime - TRIGGER_TIMES[EXTRA_FEATURE_CROSSING] < 1500)
		)
	{
		{

			float centering = CalcCenterScore();

			if (centering > CENT_THRES)
			{

				float kurt_score = 0.0f;

				lmom4(x_data_buffer);
				kurt_score += (moments[3] / moments[1]);

				lmom4(y_data_buffer);
				kurt_score += (moments[3] / moments[1]);

				lmom4(z_data_buffer);
				kurt_score += (moments[3] / moments[1]);


				if (kurt_score >= KURT_THRESHOLD /*&& kurt_score < KURT_BOUND*/ /*0.86f<-- i releasen */ /* 0.86f work alrighte, 1.0f*/ /*0.83f*/ /*0.6f *//*&& k_dev < 0.145 *//*&&  (kurt_score /diff) > 1.5f *//*0.8f *//*0.85f*/)
				{

					// 14.1f  == runt 37
					/* Check cool-off */
					TRIGGER_TIMES[FEATURE_CHAOS] = LastAccelTime;
					TRIGGER_VALUE[FEATURE_CHAOS] = kurt_score;
					TriggerNewFeature(FEATURE_CHAOS, DEFAULT_STRENGTH);
					DBG_PRINTF(("SensorModelFeatures: Triggered CHAOS %d \n", TRIGGER_TIMES[FEATURE_CHAOS]));

				}
			}
		}
	}

	CalculateStillness(LastAccelTime, RawAcc);


	prevRawAcc = RawAcc;

}

PRIVATE void CalcMeanReg(float *mean_x, float *mean_y, float *mean_z);

int my_pow_4(int32_t val)
{
	return val*val*val*val;
}
float my_pow_4f(float val)
{
	return val*val*val*val;
}

PRIVATE float CalculcateKurtosisInt()
{
	int imean_x = 0;

	for (int i = 0; i < KURT_N; i++)
	{
		imean_x += (int)ceil(x_data_buffer[i]);
	}
	int mean_x = (int)round((float)imean_x / (float)KURT_N);
	int k1_x = 0;
	int std_x = 0;
	for (int i = 0; i < KURT_N; i++)
	{
		int mean_val_m = (int)ceil(x_data_buffer[i]) - mean_x;
		k1_x += my_pow_4(mean_val_m);
		std_x += mean_val_m * mean_val_m;
	}
	float f_std_x = (float)sqrtf((float)std_x / (float)KURT_N);
	float f_k1_x = (float)k1_x / (float)KURT_N;
	f_k1_x = f_k1_x / my_pow_4f(f_std_x);


	int imean_y = 0;

	for (int i = 0; i < KURT_N; i++)
	{
		imean_y += (int)ceil(y_data_buffer[i]);
	}
	int mean_y = (int)round((float)imean_y / (float)KURT_N);
	int k1_y = 0;
	int std_y = 0;
	for (int i = 0; i < KURT_N; i++)
	{
		int mean_val_m = (int)ceil(y_data_buffer[i]) - mean_y;
		k1_y += my_pow_4(mean_val_m);
		std_y += mean_val_m * mean_val_m;
	}
	float f_std_y = (float)sqrtf((float)std_y / (float)KURT_N);
	float f_k1_y = (float)k1_y / (float)KURT_N;
	f_k1_y = f_k1_y / my_pow_4f(f_std_y);

	int imean_z = 0;

	for (int i = 0; i < KURT_N; i++)
	{
		imean_z += (int)ceil(z_data_buffer[i]);
	}
	int mean_z = (int)round((float)imean_z / (float)KURT_N);
	int k1_z = 0;
	int std_z = 0;
	for (int i = 0; i < KURT_N; i++)
	{
		int mean_val_m = (int)ceil(z_data_buffer[i]) - mean_z;
		k1_z += my_pow_4(mean_val_m);
		std_z += mean_val_m * mean_val_m;
	}
	float f_std_z = (float)sqrtf((float)std_z / (float)KURT_N);
	float f_k1_z = (float)k1_z / (float)KURT_N;
	f_k1_z = f_k1_z / my_pow_4f(f_std_z);

	return f_k1_x + f_k1_y + f_k1_z;
}
/*****************************************************************************
* Calculate the kurtosis .
* @return the kurtosis summed over all axis for current data window.
*****************************************************************************/
PRIVATE float CalculcateKurtosisMerged()
{
	//float mean_sum = 0.0f;
	//for (int i = 0; i < KURT_N; i++)
	//{
	//  mean_sum += fabsf(x_data_buffer[i]) + fabsf(y_data_buffer[i]) + fabsf(z_data_buffer[i]);
	//}
	//mean_sum = mean_sum / (float)KURT_N;

	//float stdev = 0.0f;
	//float k1 = 0.0f;
	//for (int i = 0; i < KURT_N; i++)
	//{
	//  k1 += powf((fabs(x_data_buffer[i])+ fabsf(y_data_buffer[i])+ fabsf(z_data_buffer[i])) - mean_sum, 4);
	//  stdev += powf((fabsf(x_data_buffer[i]) + fabsf(y_data_buffer[i]) + fabsf(z_data_buffer[i])) - mean_sum, 2);

	//}
	//stdev = sqrtf( stdev / (float)KURT_N);
	//k1 = k1 / (float)KURT_N;
	//k1 = k1 / powf(stdev, 4);
	//return k1;

	float mean_sum_x = 0.0f;
	float mean_sum_y = 0.0f;
	float mean_sum_z = 0.0f;
	for (int i = 0; i < KURT_N; i++)
	{
		mean_sum_x += (x_data_buffer[i]);
		mean_sum_y += (y_data_buffer[i]);
		mean_sum_z += (z_data_buffer[i]);

	}
	mean_sum_x = mean_sum_x / (float)KURT_N;
	mean_sum_y = mean_sum_y / (float)KURT_N;
	mean_sum_z = mean_sum_z / (float)KURT_N;

	float stdev_x = 0.0f;
	float k1_x = 0.0f;

	float stdev_y = 0.0f;
	float k1_y = 0.0f;

	float stdev_z = 0.0f;
	float k1_z = 0.0f;
	for (int i = 0; i < KURT_N; i++)
	{
		k1_x += powf(x_data_buffer[i] - mean_sum_x, 4);
		stdev_x += powf(x_data_buffer[i] - mean_sum_x, 2);

		k1_y += powf(y_data_buffer[i] - mean_sum_y, 4);
		stdev_y += powf(y_data_buffer[i] - mean_sum_y, 2);


		k1_z += powf(z_data_buffer[i] - mean_sum_z, 4);
		stdev_z += powf(z_data_buffer[i] - mean_sum_z, 2);

	}
	stdev_x = sqrtf(stdev_x / (float)KURT_N);
	k1_x = k1_x / (float)KURT_N;
	k1_x = k1_x / powf(stdev_x, 4);

	stdev_y = sqrtf(stdev_y / (float)KURT_N);
	k1_y = k1_y / (float)KURT_N;
	k1_y = k1_y / powf(stdev_y, 4);

	stdev_z = sqrtf(stdev_z / (float)KURT_N);
	k1_z = k1_z / (float)KURT_N;
	k1_z = k1_z / powf(stdev_z, 4);

	return k1_x + k1_y + k1_z;
}
/*****************************************************************************
* Calculate the kurtosis .
* @return the kurtosis summed over all axis for current data window.
*****************************************************************************/
PRIVATE float CalculcateKurtosis()
{
	float n = (float)KURT_N;
	float mean_x = 0.0f, mean_y = 0.0f, mean_z = 0.0f;
	float std_x = 0.0f, std_y = 0.0f, std_z = 0.0f;
	stdevsum = 0.0f;

	///* figure out mean for each axis*/
	//for (int i = 0; i < KURT_N; i++)
	//{
	//  mean_x += x_data_buffer[i];
	//  mean_y += y_data_buffer[i];
	//  mean_z += z_data_buffer[i];
	//}
	//mean_x = mean_x / n;
	//mean_y = mean_y / n;
	//mean_z = mean_z / n;
	CalcMeanReg(&mean_x, &mean_y, &mean_z);
	/* Calculate the std deviation */
	for (int i = 0; i < KURT_N; i++)
	{
		std_x += powf(x_data_buffer[i] - mean_x, 2);
		std_y += powf(y_data_buffer[i] - mean_y, 2);
		std_z += powf(z_data_buffer[i] - mean_z, 2);
	}
	std_x = sqrtf(std_x / (float)KURT_N);
	std_y = sqrtf(std_y / (float)KURT_N);
	std_z = sqrtf(std_z / (float)KURT_N);


	float koeff = ((n - 1.0f) / ((n - 2.0f) * (n - 3.0f)));


	float k1_x = 0.0f;
	for (int i = 0; i < KURT_N; i++)
	{
		k1_x += powf(x_data_buffer[i] - mean_x, 4);
	}
	k1_x = k1_x / n;
	k1_x = k1_x / powf(std_x, 4);

	float last_term_x = (float)((n + 1.0f) * k1_x - 3.0f * (n - 1.0f));
	float kurt_x = 3.0f + (float)(koeff * last_term_x);



	float k1_y = 0.0f;
	for (int i = 0; i < KURT_N; i++)
	{
		k1_y += powf(y_data_buffer[i] - mean_y, 4);
	}
	k1_y = k1_y / (float)KURT_N;    // Get mean
	k1_y = k1_y / powf(std_y, 4);

	float last_term_y = (float)((n + 1.0f) * k1_y - 3.0f * (n - 1.0f));
	float kurt_y = 3.0f + (float)(koeff * last_term_y);

	float k1_z = 0.0f;
	for (int i = 0; i < KURT_N; i++)
	{
		k1_z += powf(z_data_buffer[i] - mean_z, 4);
	}
	k1_z = k1_z / (float)KURT_N;
	k1_z = k1_z / powf(std_z, 4);

	float last_term_z = (float)((n + 1.0f) * k1_z - 3.0f * (n - 1.0f));
	float kurt_z = 3.0f + (float)(koeff * last_term_z);

	return kurt_x + kurt_y + kurt_z;
}

/*****************************************************************************
* Calculate crossimg over zero line
* @param[in] current current sensor value
* @param[int] prev previous sensor value
* @return score of how much it crosses
*****************************************************************************/
PRIVATE float ZeroCrossing(float current, float prev)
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
PRIVATE float OLD_CalculateCrossings()
{


	float crossings = 0;
	float crossingsPerSecond;

	float x_prev = x_data_buffer[buffer_pos];
	float y_prev = y_data_buffer[buffer_pos];
	float z_prev = z_data_buffer[buffer_pos];

	float alpha = 0.75f;

	for (int i = 1; i < KURT_N; i++)
	{
		int pos = buffer_pos - i < 0 ? KURT_N - abs(buffer_pos - i) : buffer_pos - i;

		float x = alpha * x_prev + ((1.0f - alpha) * x_data_buffer[pos]);
		float y = alpha * y_prev + ((1.0f - alpha) * y_data_buffer[pos]);
		float z = alpha * z_prev + ((1.0f - alpha) * z_data_buffer[pos]);

		//float x = alpha * x_prev + ((1.0f - alpha) * x_data_buffer[i]);
		//float y = alpha * y_prev + ((1.0f - alpha) * y_data_buffer[i]);
		//float z = alpha * z_prev + ((1.0f - alpha) * z_data_buffer[i]);
		crossings += ZeroCrossing(x, x_prev);
		crossings += ZeroCrossing(y, y_prev);
		crossings += ZeroCrossing(z, z_prev);

		//if (CrossoverBetweenAxes(x_prev, x, y_prev, y, &intensity))
		//  crossings += 1.0f * intensity;

		//if (CrossoverBetweenAxes(x_prev, x, z_prev, z, &intensity))
		//  crossings += 1.0f * intensity;

		//if (CrossoverBetweenAxes(y_prev, y, z_prev, z, &intensity))
		//  crossings += 1.0f * intensity;

		x_prev = x;
		y_prev = y;
		z_prev = z;
		//crossingsPerSecond = crossings * 20.0; // (1000.0 / dTime); /* 1000.0 == milliseconds per second */
	}
	crossingsPerSecond = crossings / (float)KURT_N_P;
	float cros = 0.9f * prev_crossing + ((1.0f - 0.9f) * crossingsPerSecond); // lpfDim.filterDouble(lpfDim.filterDouble(crossingsPerSecond)); /// projectModel.GetFrequency();
	prev_crossing = crossingsPerSecond;
	//cros = 0.9f * crossingsPerSecond + ((1.0f - 0.9f) * cros);
	return cros;
}


/*****************************************************************************
* Calculate how well the center of mass is adjusted to the middle of the window
* Note this uses a fucked up divider KURT_N +1 because of reasons.
* @return score between 0 and 1, will always return 0 if max total force is less than 4G
*****************************************************************************/
PRIVATE float CalcCenterScore()
{
	// used to be 3.0f
#define MIN_FORCE 1.5f 
	max_vals[0] = -1000.0f;
	max_vals[1] = -1000.0f;
	max_vals[1] = -1000.0f;

	float sv = 0.0f;
	float sv_exp = 0.0f;
	for (int i = 0; i < KURT_N; i++)
	{
		int pos = buffer_pos - i < 0 ? (KURT_N - abs(buffer_pos - i)) : (buffer_pos - i);

		float tmp =
			(fabsf(x_data_buffer[pos]) < MIN_FORCE ? 0 : fabsf(x_data_buffer[pos])) +
			(fabsf(y_data_buffer[pos]) < MIN_FORCE ? 0 : fabsf(y_data_buffer[pos])) +
			(fabsf(z_data_buffer[pos]) < MIN_FORCE ? 0 : fabsf(z_data_buffer[pos]));

		sv += tmp;
		//sv_exp += ((float)pos + 1.0f) * tmp;// 1 to calc in octave, that is start index is 1
		sv_exp += ((float)i + 1.0f) * tmp;// 1 to calc in octave, that is start index is 1

										  /* Find max value in each axis */
		if (fabsf(x_data_buffer[pos]) > max_vals[0])
		{
			max_vals[0] = fabsf(x_data_buffer[pos]);
		}
		if (fabsf(y_data_buffer[pos]) > max_vals[1])
		{
			max_vals[1] = fabsf(y_data_buffer[pos]);
		}
		if (fabsf(z_data_buffer[pos]) > max_vals[2])
		{
			max_vals[2] = fabsf(z_data_buffer[pos]);
		}

	}

	if (max_vals[0] + max_vals[1] + max_vals[2] < 4.0f)  // Punish low force data.
	{
		return 0.0f;
	}


	if (sv_exp == 0 || sv == 0)
	{
		return 0.0f;
	}
	sv = sv_exp / sv;
	float diff = (fabsf((float)(KURT_N_P / 2) - sv));
	diff = (float)(KURT_N_P / 2) / diff;
	diff = diff <= 1.0f ? 1.0f : diff;

	return 1.0f - (1.0f / diff);
}

/*****************************************************************************
* Calculate how well the center of mass is adjusted to the middle of the window,
* optizmied with more integer arithmetic and less floating point
* Note this uses a fucked up divider KURT_N +1 because of reasons.
* @return score between 0 and 1, will always return 0 if max total force is less than 4G
*****************************************************************************/
PRIVATE float CalcCenterScoreInt()
{
	max_vals[0] = -1000.0f;
	max_vals[1] = -1000.0f;
	max_vals[1] = -1000.0f;

	int sv = 0;
	int sv_exp = 0;
	for (int i = 0; i < KURT_N; i++)
	{
		int pos = buffer_pos - i < 0 ? (KURT_N - abs(buffer_pos - i)) : (buffer_pos - i);

		int tmp =
			(fabsf(x_data_buffer[pos]) < 3.0f ? 0 : (int)ceil(fabsf(x_data_buffer[pos]))) +
			(fabsf(y_data_buffer[pos]) < 3.0f ? 0 : (int)ceil(fabsf(y_data_buffer[pos]))) +
			(fabsf(z_data_buffer[pos]) < 3.0f ? 0 : (int)ceil(fabsf(z_data_buffer[pos])));

		sv += tmp;
		//sv_exp += ((float)pos + 1.0f) * tmp;// 1 to calc in octave, that is start index is 1
		//sv_exp += ((float)i + 1.0f) * tmp;// 1 to calc in octave, that is start index is 1
		sv_exp += (i + 1) * tmp;// 1 to calc in octave, that is start index is 1


								/* Find max value in each axis */
		if (fabsf(x_data_buffer[pos]) > max_vals[0])
		{
			max_vals[0] = fabsf(x_data_buffer[pos]);
		}
		if (fabsf(y_data_buffer[pos]) > max_vals[1])
		{
			max_vals[1] = fabsf(y_data_buffer[pos]);
		}
		if (fabsf(z_data_buffer[pos]) > max_vals[2])
		{
			max_vals[2] = fabsf(z_data_buffer[pos]);
		}

	}

	if (max_vals[0] + max_vals[1] + max_vals[2] < 4.0f)  // Punish low force data.
	{
		return 0.0f;
	}


	if (sv_exp == 0 || sv == 0)
	{
		return 0.0f;
	}
	float fsv = (float)sv_exp / (float)sv;
	float diff = (fabsf((float)(KURT_N_P / 2) - fsv));
	diff = (float)(KURT_N_P / 2) / diff;
	diff = diff <= 1.0f ? 1.0f : diff;

	return 1.0f - (1.0f / diff);
}

/*****************************************************************************
* Calculate the mean of the buffer for each axis
* @param[out] mean_x place to store mean x-axis
* @param[out] mean_y place to store mean y-axis
* @param[out] mean_z place to store mean z-axis
*****************************************************************************/
PRIVATE void CalcMean(float *mean_x, float *mean_y, float *mean_z)
{
	*mean_x = 0.0f;
	*mean_y = 0.0f;
	*mean_z = 0.0f;
	for (int i = 0; i < KURT_N; i++)
	{
		*mean_x += fabsf(x_data_buffer[i]);
		*mean_y += fabsf(y_data_buffer[i]);
		*mean_z += fabsf(z_data_buffer[i]);
	}
	*mean_x = *mean_x / (float)KURT_N;
	*mean_y = *mean_y / (float)KURT_N;
	*mean_z = *mean_z / (float)KURT_N;

}
PRIVATE void CalcMeanReg(float *mean_x, float *mean_y, float *mean_z)
{
	*mean_x = 0.0f;
	*mean_y = 0.0f;
	*mean_z = 0.0f;
	for (int i = 0; i < KURT_N; i++)
	{
		*mean_x += (x_data_buffer[i]);
		*mean_y += (y_data_buffer[i]);
		*mean_z += (z_data_buffer[i]);
	}
	*mean_x = *mean_x / (float)KURT_N;
	*mean_y = *mean_y / (float)KURT_N;
	*mean_z = *mean_z / (float)KURT_N;

}
PRIVATE void CalcStd(float *res_x, float *res_y, float *res_z)
{
	float mean_x, mean_y, mean_z;
	CalcMeanReg(&mean_x, &mean_y, &mean_z);
	//float x=0.0f, y = 0.0f , z = 0.0f;
	for (int i = 0; i < KURT_N; i++)
	{

		*res_x += powf(fabsf(x_data_buffer[i]) - mean_x, 2);
		*res_y += powf(fabsf(y_data_buffer[i]) - mean_y, 2);
		*res_z += powf(fabsf(z_data_buffer[i]) - mean_z, 2);

	}
	*res_x = sqrtf(*res_x / (float)KURT_N);
	*res_y = sqrtf(*res_y / (float)KURT_N);
	*res_z = sqrtf(*res_z / (float)KURT_N);
}
/*****************************************************************************
* Calculate the standard deviation of the absolute value of all axis summed
* @returns the standard deviation
*****************************************************************************/
PRIVATE float CalcPosStdDevSum()
{
	stdevsum = 0.0f;
	float mean_x, mean_y, mean_z;
	CalcMean(&mean_x, &mean_y, &mean_z);
	float x = 0.0f, y = 0.0f, z = 0.0f;
	for (int i = 0; i < KURT_N; i++)
	{

		x += powf(fabsf(x_data_buffer[i]) - mean_x, 2);
		y += powf(fabsf(y_data_buffer[i]) - mean_y, 2);
		z += powf(fabsf(z_data_buffer[i]) - mean_z, 2);

	}
	x = sqrtf(x / (float)KURT_N);
	y = sqrtf(y / (float)KURT_N);
	z = sqrtf(z / (float)KURT_N);

	return (x != 0 ? x : 1) + (y != 0 ? y : 1) + (z != 0 ? z : 1);
}

//FILE * DumpFp = 0x0;
//
//FILE* OpenThresholdDumpFile()
//{
//	if (!DumpFp)
//	{
//		DumpFp = fopen("threshold.dump", "w+");
//		fprintf(DumpFp, "%s", "[");
//	}
//	//else
//	//{
//	//	DumpFp = fopen("threshold.dump", "a+");
//	//}
//
//
//	return DumpFp;
//}
//
//void CloseThresholdDumpFile()
//{
//	//fprintf(DumpFp, "%s", "]");
//	fclose(DumpFp);
//}
//
//void WriteThresholdDumpFile(float FEATURE_CHAOS, float FEATURE_FORCE, float FEATURE_DIMENSION, float FEATURE_ROTATION_TOTAL, float EXTRA_FEATURE_CROSSING)
//{
//	OpenThresholdDumpFile();
//	if (DumpFp)
//	{
//		char string[200];
//		sprintf(string, "[ %f, %f, %f, %f, %f", FEATURE_CHAOS, FEATURE_FORCE, FEATURE_DIMENSION, FEATURE_ROTATION_TOTAL, EXTRA_FEATURE_CROSSING);
//		fwrite(string, 1, strlen(string), DumpFp);
//		fflush(DumpFp);
//	}
//}
//
//void WriteStillnessDumpFile(float stillness, float rotation, float orientation)
//{
//	OpenThresholdDumpFile();
//	if (DumpFp)
//	{
//		char string[150];
//		sprintf(string, ", %f, %f, %f],", stillness, rotation, orientation);
//		fwrite(string, 1, strlen(string), DumpFp);
//		fflush(DumpFp);
//	}
//}

float GetRotationTotal(unsigned int ms, Vec3 RawAcc)
{
	static float prev_total_rotation = 0.0f;
	/* Calculate total rotation */
	/*float rotation = GetRotation();*/
	float total_rotationX = GetRotationForAxis(RawAcc, AXIS_X);
	float total_rotationY = GetRotationForAxis(RawAcc, AXIS_Y);
	float total_rotationZ = GetRotationForAxis(RawAcc, AXIS_Z);
	float total_rotation = total_rotationX + total_rotationY + total_rotationZ;
	total_rotation = lpfFilter(total_rotation, TOTAL_ROTATION_FILT, prev_total_rotation);

	prev_total_rotation = total_rotation;

	return total_rotation;
}

/**
 * Passes global buffer (NeuralBuffer) to
 */
int CheckNeuralNetwork()
{
    float NeuralScore = 0;
    int sizeofArray = sizeof(NeuralBuffer) / sizeof(float);
    NeuralScore = run_network(NeuralBuffer, sizeofArray);
    if (NeuralScore >= 0.5)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

int Stillness = 0;
float AxisAlignment(Vec3 * vec, Vec3 * axis);
#define EPSILON (STILLNESS_THRESHOLD * 0.1)
PRIVATE void CalculateStillness(unsigned int ms, Vec3 RawAcc)
{
	static int PrevFall = 0;
	static float minMovement = MAX_INT*1.0f; /* init to HUGE value */
	static float minRotation = MAX_INT*1.0f;
	static float orientation = 0.0f;
	static Vec3 prevCapAcc = { 0.0f, 0.0f, 0.0f };
	static Vec3 diffAcc = { 0.0f, 0.0f, 0.0f };
	static float prev_movement_total = 0;
	float rotation = 0.0f;
	//const Vec3 xAxis = { 1.0f, 0.0f, 0.0f };
	const Vec3 yAxis = { 0.0f, 1.0f, 0.0f };
	//const Vec3 zAxis = { 0.0f, 0.0f, 1.0f };

	float movementFilterAlpha = 0.95f;

	Vec3 capAcc = RawAcc;
	float len = vLen(&capAcc);

	if (len > 2.5f)	//2.5f
	{
		vScale(&capAcc, 1.0f / len);
	}

	vMinus(&diffAcc, &capAcc, &prevCapAcc);

	float movement_total = vLen(&diffAcc);

	//if (movement_total < (STILLNESS_THRESHOLD - EPSILON))
	//{
	//	movement_total = STILLNESS_THRESHOLD;
	//}

	prevCapAcc = capAcc;
	movement_total = movementFilterAlpha * prev_movement_total + ((1.0f - movementFilterAlpha) * movement_total); //low pass filter
	float changeMovement = movement_total;//fabsf(movement_total - prev_movement_total);
	prev_movement_total = movement_total;
	rotation  = GetRotationTotal(ms, RawAcc);
	//DBG_PRINTF(("Stillness: %f \n\r", (fabsf(changeMovement))));

	if (Fall && (PrevFall != Fall))
	{
		minMovement = MAX_INT;
		minRotation = MAX_INT;
	}

	//DBG_PRINTF(("Alignment: %f, X: %f, Y: %f, Z: %f \n\r", AxisAlignment(&RawAcc, &xAxis), RawAcc.x, RawAcc.y, RawAcc.z));  ///StillnessTime++;

	if (changeMovement < minMovement)
	{
		minMovement = changeMovement;
		orientation = AxisAlignment(&RawAcc, (Vec3 *) &yAxis);	//0 means perpendicular to vertical axis while +-1 is parallel
		//DBG_PRINTF(("Orientation: %f, X: %f, Y: %f, Z: %f \n\r", orientation, RawAcc.x, RawAcc.y, RawAcc.z));  ///StillnessTime++;
	}

	if (rotation < minRotation)
	{
		minRotation = rotation;
	}

    int NeuralCheck = 0;
	if (!Fall && (PrevFall != Fall))
	{
		//OpenThresholdDumpFile();
		//DBG_PRINTF(("Opened File\n"));
		//if (DumpFp)
		//{
		//	WriteStillnessDumpFile(fabsf(minMovement), fabsf(minRotation), orientation);
		//}
	    NeuralBuffer[5] = fabsf(minMovement);
	    NeuralCheck = CheckNeuralNetwork();
	}

	//Get total rotation
	

	if ((fabsf(changeMovement) <= STILLNESS_THRESHOLD) && (fabsf(orientation) <= ORIENTATION_THRESHOLD) && postFallSettlingY <= SETTLING_Y_THRESHOLD && NeuralCheck)  //0.00025 //0.0002
	{
		//DBG_PRINTF(("Stillness: %f \n\r", (fabsf(changeMovement))));  ///StillnessTime++;
		//DBG_PRINTF(("Orientation: %f \n\r", orientation));  ///StillnessTime++;

		//if (DumpFp)
		//{
		//	WriteStillnessDumpFile(fabsf(minMovement), fabsf(minRotation), orientation);
		//}
		Stillness = 1;
	}
	else
	{
		Stillness = 0;
	}

    static int stillnessTime;
    static int prevSuccessfulFallTime;
    if (CheckExtendedStillness)
    {
        if (SuccessfulFallTime != prevSuccessfulFallTime)
            stillnessTime = 0;
        if (LastAccelTime - SuccessfulFallTime < AFTERFALL_TIMER)
        {
            prevSuccessfulFallTime = SuccessfulFallTime;
            if (fabsf(changeMovement) < SECONDARY_STILLNESS_THRESHOLD)
            {
                //TODO: make this dynamic
                stillnessTime += 20;                    //this should be made
                DBG_PRINTF(("Secondary stillness time: %d, movement: %f\n", stillnessTime, fabsf(changeMovement)));
            }

            if (stillnessTime >= (int) (AFTERFALL_TIMER * 0.848f))  //0.848 jens constant
            {
                DBG_PRINTF(("Secondary Stillness Check Passed: %d\n", stillnessTime));
                secondaryStillness = 1;
                CheckExtendedStillness = 0;
                stillnessTime = 0;
            }
        }
        else
        {
            stillnessTime = 0;
            secondaryStillness = 0;
            CheckExtendedStillness = 0;
        }
    }
    else
    {
        stillnessTime = 0;
    }

	PrevFall = Fall;
}

/******************************************************************
@param vec input vector
@param axis axis
@return a number representing how aligned 'vec' is along 'axis'
If vec and axis is completely aligned on the positive and negative
direction the return value is 1.0, If 'axis' and 'vec' is orthogonal
0.0f is returned.
******************************************************************/
float AxisAlignment(Vec3 * vec, Vec3 * axis)
{
	Vec3 normAcc;
	//float dotP;
	//static float dotPprev;
	vNorm(&normAcc, vec); /* we're not interested in length, just direction */
	//DBG_PRINTF(("Orientation: %f Absolutely? %f \n\r", vDot(&normAcc, axis), fabsf(vDot(&normAcc, axis))));

	return vDot(&normAcc, axis);
	//dotP = vDot(&normAcc, axis);
	//dotP = lpfFilter(dotP, 0.5, dotPprev);
	//return dotP;
}

int getStillnessDependentPattern()
{
    if (Stillness)
    {
        //DBG_PRINTF(("Activated Secondary stillness\n"));
        CheckExtendedStillness = 1;
        SuccessfulFallTime = LastAccelTime; //SB_GetTickCount();
        Stillness = 0;
    }

    return secondaryStillness;
}


#endif
