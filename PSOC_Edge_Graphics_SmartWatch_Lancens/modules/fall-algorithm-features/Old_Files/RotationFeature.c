#include "Vec3.c"


// Total rotation feature variables
int8_t rot_init[NUM_AXES];
Vec3 rot_previous[NUM_AXES];


/*****************************************************************************
 * Calculate the sensor reading rotation, requires a previous rotation
 * 
 * @return the rotation value
 *****************************************************************************/
PRIVATE float GetRotation()
{

	Vec3 pAcc_norm;
	Vec3 Acc_norm;
	vNorm(&pAcc_norm, &prevRawAcc); // Normalize vector (euclidean norm) 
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

	// assert(dot >= -1.0f || dot < 1.0f); // acosf returns unsafe values outside interval

	return acosf(dot);
}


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


void UpdateRotation() {

    /* Calculate total rotation */
	/*float rotation = GetRotation();*/
	float total_rotationX = GetRotationForAxis(RawAcc, AXIS_X);
	float total_rotationY = GetRotationForAxis(RawAcc, AXIS_Y);
	float total_rotationZ = GetRotationForAxis(RawAcc, AXIS_Z);
	float total_rotation = total_rotationX + total_rotationY + total_rotationZ;

    // Rotation lp Filter
	total_rotation = TOTAL_ROTATION_FILT * prev_total_rotation + ((1.0f - TOTAL_ROTATION_FILT) * total_rotation);
	prev_total_rotation = total_rotation;

    // Rotation trigger
	if (total_rotation > TOTAL_ROTATION_THRESHOLD && /*total_rotation <= TOTAL_ROTATION_BOUND &&*/ ((LastAccelTime - TRIGGER_TIMES[FEATURE_ROTATION_TOTAL]) > TRIGGER_TIMEOUT))
	{
		TRIGGER_TIMES[FEATURE_ROTATION_TOTAL] = LastAccelTime;
		TRIGGER_VALUE[FEATURE_ROTATION_TOTAL] = total_rotation;

		// Add new total rotation feature
		DBG_PRINTF(("SensorModelFeatures: Triggered total rotation %f > %f %d\n", total_rotation, TOTAL_ROTATION_THRESHOLD, TRIGGER_TIMES[FEATURE_ROTATION_TOTAL]));
		DBG_PRINTF(("---------- ROTATION TOTAL ---------------\n"));
		//TriggerNewFeature(FEATURE_ROTATION_TOTAL, DEFAULT_STRENGTH);
	}
	else if (total_rotation > TOTAL_ROTATION_THRESHOLD && ((LastAccelTime - TRIGGER_TIMES[FEATURE_ROTATION_TOTAL]) <= TRIGGER_TIMEOUT))
	{
		if (total_rotation > TRIGGER_VALUE[FEATURE_ROTATION_TOTAL])
		{
			TRIGGER_VALUE[FEATURE_ROTATION_TOTAL] = total_rotation;
			// DBG_PRINTF(("Maximus Rotatorius Totalus %f > %f\n", total_rotation, TOTAL_ROTATION_THRESHOLD));
		}
	}
}