

#define KURT_N 39
#define KURT_N_P (KURT_N + 1)

#define CENT_THRES 0.90f // 0.46f

/* Window data buffer */
float x_data_buffer[KURT_N + 1];
float y_data_buffer[KURT_N + 1];
float z_data_buffer[KURT_N + 1];

float max_vals[3]; // Store max val for each axis in time eindow
int16_t buffer_pos;
int16_t buffer_len;

void GetBlendVal(float *x_avg, float *y_avg, float *z_avg, const float a)
{
	*x_avg = (a * x_data_buffer[buffer_pos]) + ((1.0f - a) * (*x_avg));
	*y_avg = (a * y_data_buffer[buffer_pos]) + ((1.0f - a) * (*y_avg));
	*z_avg = (a * z_data_buffer[buffer_pos]) + ((1.0f - a) * (*z_avg));
}

/*****************************************************************************
 * Perform in place insertion sort on provided float array.
 * @param[out] array to be sorted,
 * @param[in] length of array to sort.
 *****************************************************************************/
void InsertionSort(float *array, int arr_len)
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

const float b_1_factors[] = {0.0f, 0.02564103f, 0.05128205f, 0.07692308f, 0.1025641f, 0.1282051f, 0.1538462f, 0.1794872f, 0.2051282f, 0.2307692f,
							 0.2564103f, 0.2820513f, 0.3076923f, 0.3333333f, 0.3589744f, 0.3846154f, 0.4102564f, 0.4358974f, 0.4615385f, 0.4871795f, 0.5128205f, 0.5384616f, 0.5641026f,
							 0.5897436f, 0.6153846f, 0.6410257f, 0.6666667f, 0.6923077f, 0.7179487f, 0.7435898f, 0.7692308f, 0.7948718f, 0.8205128f, 0.8461539f, 0.8717949f, 0.8974359f,
							 0.9230769f, .948718f, 0.974359f, 1.0f};

const float b_2_factors[] =
	{
		0.0f, 0.0f, 0.00134952f, 0.00404858f, 0.00809716f, 0.01349528f, 0.02024291f, 0.02834008f, 0.03778677f, 0.048583f, 0.06072874f, 0.07422403f, 0.08906882f, 0.1052632f, 0.122807f, 0.1417004f, 0.1619433f, 0.1835358f, 0.2064777f, 0.2307692f, 0.2564103f, 0.2834008f, 0.3117409f, 0.3414305f, 0.3724696f, 0.4048583f, 0.4385965f, 0.4736842f, 0.5101215f, 0.5479082f, 0.5870445f, 0.6275303f, 0.6693657f, 0.7125506f, 0.757085f, 0.802969f, 0.8502024f, 0.8987854f, 0.948718f, 1.0f};

const float b_3_factors[] =
	{
		0.0f, 0.0f, 0.0f, 0.0001094212f, 0.0004376846f, 0.001094212f, 0.002188423f, 0.003829741f, 0.006127585f, 0.009191378f, 0.01313054f, 0.01805449f, 0.02407266f,
		0.03129445f, 0.0398293f, 0.04978663f, 0.06127585f, 0.07440639f, 0.08928767f, 0.1060291f, 0.1247401f, 0.1455301f, 0.1685086f, 0.1937849f, 0.2214684f, 0.2516687f,
		0.284495f, 0.3200569f, 0.3584637f, 0.3998249f, 0.4442499f, 0.4918481f, 0.542729f, 0.5970019f, 0.6547762f, 0.7161615f, 0.7812671f, 0.8502024f, 0.9230769f, 1.0f};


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

	// qsort(data_vector, 40, sizeof(float), floatcomp);
	InsertionSort(data_vector, 40);

	float b0 = 0.0f;
	float b1 = 0.0f;
	float b2 = 0.0f;
	float b3 = 0.0f;

	for (int i = 0; i < 40; i++)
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
 * Calculate how well the center of mass is adjusted to the middle of the window
 * Note this uses a fucked up divider KURT_N +1 because of reasons.
 * @return score between 0 and 1, will always return 0 if max total force is less than 4G
 *****************************************************************************/
 
float CalcCenterScore()
{
	// used to be 3.0f
#define MIN_FORCE 1.5f
	max_vals[0] = -1000.0f;
	max_vals[1] = -1000.0f;
	max_vals[2] = -1000.0f;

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
		// sv_exp += ((float)pos + 1.0f) * tmp;// 1 to calc in octave, that is start index is 1
		sv_exp += ((float)i + 1.0f) * tmp; // 1 to calc in octave, that is start index is 1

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

	if (max_vals[0] + max_vals[1] + max_vals[2] < 4.0f) // Punish low force data.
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


void UpdateChaos() {

    // Fill up buffer if needed
	while (buffer_len < KURT_N)
	{
		x_data_buffer[buffer_len] = 0.0f; // RawAcc.x;
		y_data_buffer[buffer_len] = 0.0f; // RawAcc.y;
		z_data_buffer[buffer_len] = 0.0f; // RawAcc.z;
		buffer_len++;
	}

	float old_x = RawAcc.x;
	float old_y = RawAcc.y;
	float old_z = RawAcc.z;

	buffer_pos = (buffer_pos + 1) % KURT_N;

	GetBlendVal(&old_x, &old_y, &old_z, 0.5f); // Watch

	x_data_buffer[buffer_pos] = old_x;
	y_data_buffer[buffer_pos] = old_y;
	z_data_buffer[buffer_pos] = old_z;


    // Chaos trigger
    if (((LastAccelTime - TRIGGER_TIMES[FEATURE_CHAOS]) > TRIGGER_TIMEOUT) && (LastAccelTime - TRIGGER_TIMES[FEATURE_FORCE] < 1500) && (LastAccelTime - TRIGGER_TIMES[EXTRA_FEATURE_CROSSING] < 1500))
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

				if (kurt_score >= KURT_THRESHOLD /*&& kurt_score < KURT_BOUND*/ /*0.86f<-- i releasen */ /* 0.86f work alrighte, 1.0f*/ /*0.83f*/ /*0.6f */ /*&& k_dev < 0.145 */ /*&&  (kurt_score /diff) > 1.5f */ /*0.8f */ /*0.85f*/)
				{

					// 14.1f  == runt 37
					/* Check cool-off */
					TRIGGER_TIMES[FEATURE_CHAOS] = LastAccelTime;
					TRIGGER_VALUE[FEATURE_CHAOS] = kurt_score;
                    DBG_PRINTF(("SensorModelFeatures: Triggered CHAOS %d \n", TRIGGER_TIMES[FEATURE_CHAOS]));
					//TriggerNewFeature(FEATURE_CHAOS, DEFAULT_STRENGTH);
				
				}
			}
		}
	}
}