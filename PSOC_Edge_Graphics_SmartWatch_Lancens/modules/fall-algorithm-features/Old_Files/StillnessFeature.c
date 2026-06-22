
#include "Vec3.c"

int Stillness = 0;
float AxisAlignment(Vec3 *vec, Vec3 *axis);
#define EPSILON (STILLNESS_THRESHOLD * 0.1)

void CalculateStillness(unsigned int ms, Vec3 RawAcc)
{
	static int PrevFall = 0;
	static float minMovement = MAX_INT * 1.0f; /* init to HUGE value */
	static float minRotation = MAX_INT * 1.0f;
	static float orientation = 0.0f;
	static Vec3 prevCapAcc = {0.0f, 0.0f, 0.0f};
	static Vec3 diffAcc = {0.0f, 0.0f, 0.0f};
	static float prev_movement_total = 0;
	float rotation = 0.0f;
	// const Vec3 xAxis = { 1.0f, 0.0f, 0.0f };
	const Vec3 yAxis = {0.0f, 1.0f, 0.0f};
	// const Vec3 zAxis = { 0.0f, 0.0f, 1.0f };

	float movementFilterAlpha = 0.95f;

	Vec3 capAcc = RawAcc;
	float len = vLen(&capAcc);

	if (len > 2.5f) // 2.5f
	{
		vScale(&capAcc, 1.0f / len);
	}

	vMinus(&diffAcc, &capAcc, &prevCapAcc);

	float movement_total = vLen(&diffAcc);

	// if (movement_total < (STILLNESS_THRESHOLD - EPSILON))
	//{
	//	movement_total = STILLNESS_THRESHOLD;
	// }

	prevCapAcc = capAcc;
	movement_total = movementFilterAlpha * prev_movement_total + ((1.0f - movementFilterAlpha) * movement_total); // low pass filter
	float changeMovement = movement_total;																		  // fabsf(movement_total - prev_movement_total);
	prev_movement_total = movement_total;
	rotation = GetRotationTotal(ms, RawAcc);
	// DBG_PRINTF(("Stillness: %f \n\r", (fabsf(changeMovement))));

	if (Fall && (PrevFall != Fall))
	{
		minMovement = MAX_INT;
		minRotation = MAX_INT;
	}

	// DBG_PRINTF(("Alignment: %f, X: %f, Y: %f, Z: %f \n\r", AxisAlignment(&RawAcc, &xAxis), RawAcc.x, RawAcc.y, RawAcc.z));  ///StillnessTime++;

	if (changeMovement < minMovement)
	{
		minMovement = changeMovement;
		orientation = AxisAlignment(&RawAcc, (Vec3 *)&yAxis); // 0 means perpendicular to vertical axis while +-1 is parallel
		// DBG_PRINTF(("Orientation: %f, X: %f, Y: %f, Z: %f \n\r", orientation, RawAcc.x, RawAcc.y, RawAcc.z));  ///StillnessTime++;
	}

	if (rotation < minRotation)
	{
		minRotation = rotation;
	}

	int NeuralCheck = 0;
	if (!Fall && (PrevFall != Fall))
	{
		// OpenThresholdDumpFile();
		// DBG_PRINTF(("Opened File\n"));
		// if (DumpFp)
		//{
		//	WriteStillnessDumpFile(fabsf(minMovement), fabsf(minRotation), orientation);
		// }
		NeuralBuffer[5] = fabsf(minMovement);
		NeuralCheck = CheckNeuralNetwork();
	}

	// Get total rotation
	if ((fabsf(changeMovement) <= STILLNESS_THRESHOLD) && (fabsf(orientation) <= ORIENTATION_THRESHOLD) && postFallSettlingY <= SETTLING_Y_THRESHOLD && NeuralCheck) // 0.00025 //0.0002
	{
		// DBG_PRINTF(("Stillness: %f \n\r", (fabsf(changeMovement))));  ///StillnessTime++;
		// DBG_PRINTF(("Orientation: %f \n\r", orientation));  ///StillnessTime++;

		// if (DumpFp)
		//{
		//	WriteStillnessDumpFile(fabsf(minMovement), fabsf(minRotation), orientation);
		// }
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
				// TODO: make this dynamic
				stillnessTime += 20; // this should be made
				DBG_PRINTF(("Secondary stillness time: %d, movement: %f\n", stillnessTime, fabsf(changeMovement)));
			}

			if (stillnessTime >= (int)(AFTERFALL_TIMER * 0.848f)) // 0.848 jens constant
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


void UpdateStillness() {

    static float prevFreeFallY = 0.0f;
	postFallSettlingY = RawAcc.y;
	postFallSettlingY = lpfFilter(postFallSettlingY, SETTLING_ALPHA, prevFreeFallY);

    CalculateStillness(LastAccelTime, RawAcc);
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

float GetRotationForAxis(Vec3 direction, int axis)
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

	vNorm(&direction, &direction); // Normalize for Dot

    // set first previous vector to direction -> first rotation always 0
	if (!rot_init[axis])
	{
		rot_init[axis] = 1;
		rot_previous[axis].x = direction.x;
		rot_previous[axis].y = direction.y;
		rot_previous[axis].z = direction.z;

		vNorm(&rot_previous[axis], &rot_previous[axis]); // Normalize for Dot
	}

	float dot = vDot(&direction, &rot_previous[axis]); // Alignment of the vectors, both need to be normalized

	if (dot >= 1.0f)
		dot = 0.9999999999f; /* acos(1) returns +0 and acos(x) returns NaN for abs(x) > 1 */

	if (dot < -1.0f)
		dot = -1.0f;

	rot_previous[axis] = direction;

	return acosf(dot); /* rotation */
}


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

/******************************************************************
@param vec input vector
@param axis axis
@return a number representing how aligned 'vec' is along 'axis'
If vec and axis is completely aligned on the positive and negative
direction the return value is 1.0, If 'axis' and 'vec' is orthogonal
0.0f is returned.
******************************************************************/
float AxisAlignment(Vec3 *vec, Vec3 *axis)
{
	Vec3 normAcc;
	// float dotP;
	// static float dotPprev;
	vNorm(&normAcc, vec); /* we're not interested in length, just direction */
	// DBG_PRINTF(("Orientation: %f Absolutely? %f \n\r", vDot(&normAcc, axis), fabsf(vDot(&normAcc, axis))));

	return vDot(&normAcc, axis);
	// dotP = vDot(&normAcc, axis);
	// dotP = lpfFilter(dotP, 0.5, dotPprev);
	// return dotP;
}

int getStillnessDependentPattern()
{
	if (Stillness)
	{
		// DBG_PRINTF(("Activated Secondary stillness\n"));
		CheckExtendedStillness = 1;
		SuccessfulFallTime = LastAccelTime; // SB_GetTickCount();
		Stillness = 0;
	}

	return secondaryStillness;
}