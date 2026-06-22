#pragma IMAGINET_INCLUDES_BEGIN
#include <stdio.h>
#include <math.h>
#pragma IMAGINET_INCLUDES_END

#include "../Vec3.h"
#include "../constants.h"

#pragma IMAGINET_FRAGMENT_BEGIN "rotation"
#pragma IMAGINET_DEPENDENCY "../Vec3.h:Vec3"
#pragma IMAGINET_DEPENDENCY "../Vec3.h:__vNorm"
#pragma IMAGINET_DEPENDENCY "../Vec3.h:__vDot"
#pragma IMAGINET_DEPENDENCY "../constants.h:constants"

/*****************************************************************************
 * Calculate the sensor reading 'rotation' along 'axis'
 * @param[in] direction current input vector
 * @param[in] axis to caculate rotation for
 * @return the rotation in radians
 *****************************************************************************/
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

	__vNorm(&direction, &direction); // Normalize for Dot

	// set first previous vector to direction -> first rotation always 0
	if (!rot_init[axis])
	{
		rot_init[axis] = 1;
		rot_previous[axis].x = direction.x;
		rot_previous[axis].y = direction.y;
		rot_previous[axis].z = direction.z;

		__vNorm(&rot_previous[axis], &rot_previous[axis]); // Normalize for Dot
	}

	float dot = __vDot(&direction, &rot_previous[axis]); // Alignment of the vectors, both need to be normalized

	if (dot >= 1.0f)
		dot = 0.9999999999f; /* acos(1) returns +0 and acos(x) returns NaN for abs(x) > 1 */

	if (dot < -1.0f)
		dot = -1.0f;

	rot_previous[axis] = direction;

	return acosf(dot); /* rotation */
}

void rotation_feature(const float *input, float *output)
{

	float total_rotationX = GetRotationForAxis(RawAcc, AXIS_X);
	float total_rotationY = GetRotationForAxis(RawAcc, AXIS_Y);
	float total_rotationZ = GetRotationForAxis(RawAcc, AXIS_Z);
	float total_rotation = total_rotationX + total_rotationY + total_rotationZ;

	total_rotation = TOTAL_ROTATION_ALPHA * prev_total_rotation + ((1.0f - TOTAL_ROTATION_ALPHA) * total_rotation);
	prev_total_rotation = total_rotation;

	TRIGGER_TIMES[FEATURE_ROTATION_TOTAL] = LastAccelTime;
	TRIGGER_VALUE[FEATURE_ROTATION_TOTAL] = total_rotation;
}

#pragma IMAGINET_FRAGMENT_END