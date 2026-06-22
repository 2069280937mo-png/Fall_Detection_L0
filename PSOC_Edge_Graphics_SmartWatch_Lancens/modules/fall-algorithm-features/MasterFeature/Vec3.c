//****************************************************************************************************
//								Imagimob Vector Library
//							   (c) 2013-2014 Imagimob AB
//****************************************************************************************************

#include "Vec3.h"
#include <math.h>


//***************************************
// Substracts vector b from a and stores it in out
//***************************************
#pragma IMAGINET_FRAGMENT_BEGIN "__vMinus"
void __vMinus(Vec3* out, Vec3* a, Vec3* b)
{
	out->x = a->x - b->x;
	out->y = a->y - b->y;
	out->z = a->z - b->z;
}
#pragma IMAGINET_FRAGMENT_END



//***************************************
// Calculates the length of a vector
//***************************************
#pragma IMAGINET_FRAGMENT_BEGIN "__vLen"
float __vLen(const Vec3* in)
{    
    return sqrtf((in->x * in->x) + (in->y * in->y) + (in->z * in->z));
}
#pragma IMAGINET_FRAGMENT_END



//***************************************
// Resets a vector entry
//***************************************
#pragma IMAGINET_FRAGMENT_BEGIN "__vClear"
void __vClear(Vec3 *in)
{    
    in->x = in->y = in->z = 0.0f;
}
#pragma IMAGINET_FRAGMENT_END



//***************************************
// Scales a vector with the factor scale
//***************************************
#pragma IMAGINET_FRAGMENT_BEGIN "__vScale"
void __vScale(Vec3 *in, float scale)
{    
    in->x *= scale; 
   	in->y *= scale;
   	in->z *= scale;
}
#pragma IMAGINET_FRAGMENT_END



//***************************************
// Normalizes a vector
//***************************************
#pragma IMAGINET_FRAGMENT_BEGIN "__vNorm"
void __vNorm(Vec3 *out, const Vec3 *in)
{    
	float len = (in->x * in->x) + (in->y * in->y) + (in->z * in->z);
	float d = 0.0f;

	if (len != 0.0f)
	{
		d = 1.0f / sqrtf(len);
	}

	out->x = in->x * d;
	out->y = in->y * d;
	out->z = in->z * d;
}
#pragma IMAGINET_FRAGMENT_END



//***************************************
// Vector multiplication
//***************************************
#pragma IMAGINET_FRAGMENT_BEGIN "__vDot"
float __vDot(const Vec3 *a, const Vec3 *b)
{
    return (a->x * b->x) + (a->y * b->y) + (a->z * b->z);
}
#pragma IMAGINET_FRAGMENT_END



//***************************************
// Vector cross product
//***************************************
#pragma IMAGINET_FRAGMENT_BEGIN "__vCross"
void __vCross(Vec3 *out, const Vec3 *a, const Vec3 *b )
{    
    out->x = a->y * b->z - a->z * b->y;
    out->y = a->z * b->x - a->x * b->z;
    out->z = a->x * b->y - a->y * b->x;
}
#pragma IMAGINET_FRAGMENT_END



//***************************************
// Rotates a vektor around an axis (must be normalized)
//***************************************
#pragma IMAGINET_FRAGMENT_BEGIN "__vRotate"
void __vRotate(Vec3 *out, Vec3 *in, Vec3 *a, float rad)
{    
    float t = 1.0f - cosf(rad);
    float c = cosf(rad);
    float s = sinf(rad);

    float az = a->z;
    float ax = a->x;    
    float ay = a->y;
    
    float x = in->x;
    float y = in->y;
    float z = in->z;
        
    out->x = ((t * (ax*ax) + c) * x) + ((t * ax * ay + s * az) * y) + ((t * ax * az - s * ay) * z);
    out->y = ((t * ax * ay - s * az) * x) + ((t * (ay*ay) + c) * y) + ((t * ay * az + s * ax) * z);
    out->z = ((t * ax * az + s * ay) * x) + ((t * ay * az - s * ax) * y) + ((t * (az*az) + c) * z);  
}
#pragma IMAGINET_FRAGMENT_END



//***************************************
// Lp Filter for vector
//***************************************
#pragma IMAGINET_FRAGMENT_BEGIN "__vFilter"
void vFilter(Vec3 *filterVec, Vec3 *vec, float rate)
{
	filterVec->x = ((1.0f - rate) * filterVec->x) + (rate * vec->x); // 0.95 and 0.05
	filterVec->y = ((1.0f - rate) * filterVec->y) + (rate * vec->y); // TODO: Defines for these.
	filterVec->z = ((1.0f - rate) * filterVec->z) + (rate * vec->z);
}
#pragma IMAGINET_FRAGMENT_END



// #pragma IMAGINET_FRAGMENT_BEGIN "__vCopy"
// //***************************************
// // Copies a vector into a new memorty address
// //***************************************

// PUBLIC void vCopy(Vec3 *out, Vec3 *in)
// {
// 	memcpy(out, in, sizeof(Vec3));
// }
// #pragma IMAGINET_FRAGMENT_END
