#ifndef CONSTANTS_H
#define CONSTANTS_H

#include "Vec3.h"
#include <stdint.h>

//***************************************
//		Features Modeller
//***************************************
#pragma IMAGINET_FRAGMENT_BEGIN "constants"

typedef enum
{
    AXIS_X,
    AXIS_Y,
    AXIS_Z,
    NUM_AXES
} Axis_t;

typedef enum
{
    FEATURE_FORCE,
    FEATURE_DIMENSION,
    FEATURE_ROTATION_TOTAL,
    FEATURE_CROSSING,
    FEATURE_CHAOS,
    FEATURE_SAMPLING_X,
    FEATURE_SAMPLING_Y,
    FEATURE_SAMPLING_Z,
    NUM_FEATURES
} Features_t;

typedef struct
{
    float x[3];
    float y[3];
} SampleState;

/******** Definitions/Configurations for FeatureModel ********/

Vec3 RawAcc = {0.0f, 0.0f, 0.0f};
Vec3 prevRawAcc = {0.0f, 0.0f, 0.0f};
uint32_t LastAccelTime;
#define TRIGGER_TIMEOUT 1000
uint32_t TRIGGER_TIMES[NUM_FEATURES] = {0, 0, 0, 0, 0};
float TRIGGER_VALUE[NUM_FEATURES] = {0, 0, 0, 0, 0};
float NeuralBuffer[6] = {0, 0, 0, 0, 0, 0};
#define MAX_INT 100000


//***************************************
//		Force
//***************************************

float force_sum = 0.0f;
float prev_force = 0.0f;

/*
This determines how much the
lpf filter will filter (0-1) higher = more filtering
*/
#define FORCE_ALPHA 0.7f

//***************************************
//		Dimension
//***************************************

float dim_sum = 0.0f;
float prev_dim = 0.0f;

/*
This determines how much the
lpf filter will filter (0-1) higher = more filtering
*/
#define DIM_ALPHA 0.4f

//***************************************
//		Rotation
//***************************************

float prev_total_rotation = 0.0f;
int8_t rot_init[NUM_AXES];
Vec3 rot_previous[NUM_AXES];

/*
This determines how much the
lpf filter will filter (0-1) higher = more filtering
*/
#define TOTAL_ROTATION_ALPHA 0.95f

//***************************************
//		Crossing
//***************************************

/*
This determines how much the
lpf filter will filter (0-1) higher = more filtering
*/
#define CROSSING_ALPHA 0.75f

//***************************************
//		Chaos
//***************************************

#define KURT_N 39
#define KURT_N_P (KURT_N + 1)


//***************************************
//		Sampling
//***************************************

#define STILLNESS_THRESHOLD 0.085f
#define EPSILON (STILLNESS_THRESHOLD * 0.1)
#define SECONDARY_STILLNESS_THRESHOLD 0.14f
#define AFTERFALL_TIMER 10000
#define ORIENTATION_THRESHOLD MAX_INT
#define SETTLING_ALPHA  0.95f
#define TOTAL_ROTATION_FILT  0.95f
int Fall = 0;
	/**
	 * Threshold and global variable for the steady-state(settling down Y)
	 */
#define SETTLING_Y_THRESHOLD MAX_INT //0.025f
float postFallSettlingY = 0.0f;
#define DEFAULT_STRENGTH 1
int CheckExtendedStillness = 0; 
int secondaryStillness = 0;
int SuccessfulFallTime = 0;

#pragma IMAGINET_FRAGMENT_END
#endif
