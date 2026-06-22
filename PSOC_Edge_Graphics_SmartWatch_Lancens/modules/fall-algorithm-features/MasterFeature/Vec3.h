#ifndef VEC3_H
#define VEC3_H

#pragma IMAGINET_FRAGMENT_BEGIN "Vec3"
typedef struct Vec3 {
    float x, y, z;
} Vec3;
#pragma IMAGINET_FRAGMENT_END


//***************************************
// Substracts vector b from a and stores it in out
//***************************************
#pragma IMAGINET_FRAGMENT_BEGIN "__vMinus"
#pragma IMAGINET_DEPENDENCY "Vec3.c:__vMinus"
void __vMinus(Vec3* out, Vec3* a, Vec3* b);
#pragma IMAGINET_FRAGMENT_END


//***************************************
// Calculates the length of a vector
//***************************************
#pragma IMAGINET_FRAGMENT_BEGIN "__vLen"
#pragma IMAGINET_DEPENDENCY "Vec3.c:__vLen"
float __vLen(const Vec3* in);
#pragma IMAGINET_FRAGMENT_END



//***************************************
// Resets a vector entry
//***************************************
#pragma IMAGINET_FRAGMENT_BEGIN "__vClear"
#pragma IMAGINET_DEPENDENCY "Vec3.c:__vClear"
void __vClear(Vec3 *in);
#pragma IMAGINET_FRAGMENT_END


//***************************************
// Scales a vector with the factor scale
//***************************************
#pragma IMAGINET_FRAGMENT_BEGIN "__vScale"
#pragma IMAGINET_DEPENDENCY "Vec3.c:__vScale"
void __vScale(Vec3 *in, float scale);
#pragma IMAGINET_FRAGMENT_END


//***************************************
// Normalizes a vector
//***************************************
#pragma IMAGINET_FRAGMENT_BEGIN "__vNorm"
#pragma IMAGINET_DEPENDENCY "Vec3.c:__vNorm"
void __vNorm(Vec3 *out, const Vec3 *in);
#pragma IMAGINET_FRAGMENT_END


//***************************************
// Vector multiplication
//***************************************
#pragma IMAGINET_FRAGMENT_BEGIN "__vDot"
#pragma IMAGINET_DEPENDENCY "Vec3.c:__vDot"
float __vDot(const Vec3 *a, const Vec3 *b);
#pragma IMAGINET_FRAGMENT_END


//***************************************
// Vector cross product
//***************************************
#pragma IMAGINET_FRAGMENT_BEGIN "__vCross"
#pragma IMAGINET_DEPENDENCY "Vec3.c:__vCross"
void __vCross(Vec3 *out, const Vec3 *a, const Vec3 *b );
#pragma IMAGINET_FRAGMENT_END


//***************************************
// Rotates a vektor around an axis (must be normalized)
//***************************************
#pragma IMAGINET_FRAGMENT_BEGIN "__vRotate"
#pragma IMAGINET_DEPENDENCY "Vec3.c:__vRotate"
void __vRotate(Vec3 *out, Vec3 *in, Vec3 *a, float rad);
#pragma IMAGINET_FRAGMENT_END


//***************************************
// Lp Filter for vector
//***************************************
#pragma IMAGINET_FRAGMENT_BEGIN "__vFilter"
#pragma IMAGINET_DEPENDENCY "Vec3.c:__vFilter"
void vFilter(Vec3 *filterVec, Vec3 *vec, float rate);
#pragma IMAGINET_FRAGMENT_END



// //***************************************
// // Copies a vector into a new memorty address
// //***************************************
// #pragma IMAGINET_FRAGMENT_BEGIN "__vCopy"
// #pragma IMAGINET_DEPENDENCY "Vec3.c:__vCopy"
// PUBLIC void vCopy(Vec3 *out, Vec3 *in)
// #pragma IMAGINET_FRAGMENT_END

#endif