#pragma IMAGINET_INCLUDES_BEGIN
#include <stdio.h>
#include <stdbool.h>
#include <math.h>
#pragma IMAGINET_INCLUDES_END

#include "Vec3.h"
#include "constants.h"
#include "ForceFeature/force_feature.h"
#include "DimensionFeature/dimension_feature.h"
#include "RotationFeature/rotation_feature.h"
#include "CrossingFeature/crossing_feature.h"
#include "ChaosFeature/chaos_feature.h"
#include "SamplingFeature/sampling_feature.h"

#pragma IMAGINET_FRAGMENT_BEGIN "master"
#pragma IMAGINET_DEPENDENCY "Vec3.h:Vec3"
#pragma IMAGINET_DEPENDENCY "constants.h:constants"
#pragma IMAGINET_DEPENDENCY "ForceFeature/force_feature.h:force"
#pragma IMAGINET_DEPENDENCY "DimensionFeature/dimension_feature.h:dimension"
#pragma IMAGINET_DEPENDENCY "RotationFeature/rotation_feature.h:rotation"
#pragma IMAGINET_DEPENDENCY "CrossingFeature/crossing_feature.h:crossing"
#pragma IMAGINET_DEPENDENCY "ChaosFeature/chaos_feature.h:chaos"
#pragma IMAGINET_DEPENDENCY "SamplingFeature/sampling_feature.h:sampling"

static inline void update_features(const float *input, bool force, bool dim, bool rot, bool cross, bool chaos, bool sampling, float *output)
{

   RawAcc.x = input[0];
   RawAcc.y = input[1];
   RawAcc.z = input[2];

   int i = 0;

   if (force)
   {
      force_feature(input, output);
      output[i] = TRIGGER_VALUE[FEATURE_FORCE];
      printf("Force: %f, \n", output[i]);
      i++;
   }

   if (dim)
   {
      dimension_feature(input, output);
      output[i] = TRIGGER_VALUE[FEATURE_DIMENSION];
      printf("Dimension: %f, \n", output[i]);
      i++;
   }

   if (rot)
   {
      rotation_feature(input, output);
      output[i] = TRIGGER_VALUE[FEATURE_ROTATION_TOTAL];
      printf("Rotation: %f, \n", output[i]);
      i++;
   }

   if (cross)
   {
      crossing_feature(input, output);
      output[i] = TRIGGER_VALUE[FEATURE_CROSSING];
      printf("Crossing: %f, \n", output[i]);
      i++;
   }

   if (chaos)
   {
      chaos_feature(input, output);
      output[i] = TRIGGER_VALUE[FEATURE_CHAOS];
      printf("Chaos: %f, \n", output[i]);
      i++;
   }

   if (sampling) {
      sampling_feature(input, output);
      output[i] = TRIGGER_VALUE[FEATURE_SAMPLING_X];
      i++;
      output[i] = TRIGGER_VALUE[FEATURE_SAMPLING_Y];
      i++;
      output[i] = TRIGGER_VALUE[FEATURE_SAMPLING_Z];
      printf("Sampling: %f,%f,%f\n", output[i-2], output[i-1], output[i]);
   }
   prevRawAcc = RawAcc;
   LastAccelTime += 20;
}

#pragma IMAGINET_FRAGMENT_END