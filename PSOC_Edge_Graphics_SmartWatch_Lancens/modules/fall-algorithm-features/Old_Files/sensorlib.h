//****************************************
// Sensor beat defines/vars/structs 
//****************************************

#ifndef _SENSORLIB_H_
#define _SENSORLIB_H_

#include <math.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>

#include <string.h>
#include <ctype.h>


	//***************************************
	//			  Configuration
	//***************************************

// #include "SensorConfig.h"

	//***************************************
	// 		 Global header file
	//***************************************

#undef dec
#undef decset

#ifdef __SENSORGLOBALS__
#define dec(a) PUBLIC a;
#define decset(a,b) PUBLIC a = b;
#else
#define dec(a)	a;
#define decset(a,b) a;
#endif

	//***************************************
	//			   Types
	//***************************************

	typedef float sb_double;
	typedef unsigned int u32;
	typedef int s32;
	typedef unsigned short u16;
	typedef short s16;
	typedef unsigned char u8;
	typedef char s8;

	/*
	#ifdef USE_UINT_TYPEDEFS

	//#ifndef __GNUC__		//NO_UINT_TYPEDEFS
	#ifndef TARGET_OS_IPHONE
	#ifndef __ANDROID_API__

	#ifndef uint32_t
	typedef unsigned int uint32_t;
	#endif

	#ifndef int32_t
	typedef int int32_t;
	#endif

	#ifndef uint16_t
	typedef unsigned short uint16_t;
	#endif

	#ifndef int16_t
	typedef short int16_t;
	#endif

	#ifndef uint8_t
	typedef unsigned char uint8_t;
	#endif

	//#ifndef int8_t
	//typedef char int8_t;
	//#endif

	#endif	// __ANDROID_API__
	#endif	// TARGET_OS_IPHONE
	#endif	// USE_UINT_TYPEDEFS
	*/
	//***************************************
	//				Defines
	//***************************************

#define MAX_PEAK_SEARCH 16							// !!! Must be power of 2 !!!
#define PEAK_BUF_SIZE	(MAX_PEAK_SEARCH * 4)		// 2x Search length
#define PEAK_BUF_MASK	(PEAK_BUF_SIZE - 1)			// 2x Search length

	// Peak conditions

#define	PEAK_UP_FOR	0
#define	PEAK_UP_REV	1
#define	PEAK_DW_FOR	2
#define	PEAK_DW_REV	3

	//***************************************
	//				Models
	//***************************************

#define SB_MODEL_NONE			0
#define SB_MODEL_NEWTONIAN		1
#define SB_MODEL_PEAK			2
#define SB_MODEL_WAVE			3
#define SB_MODEL_DIMENSION		4
#define SB_MODEL_FEATURES		5

	//***************************************
	//
	//***************************************

#define INVALID_SCORE	10000000
#define MAX_EXIT_SCORE	1000

#define NOTE_FOUND		0
#define INVALID_INPUT	1
#define NOTE_NOT_FOUND	2


#define MAX_PATTERNS 32
	//#define SCRATCH_PATTERN (MAX_PATTERNS-1)

#define RESERVED_PATTERNS 3

#define FIRST_PATTERN (RESERVED_PATTERNS) 
#define LAST_PATTERN (MAX_PATTERNS - 1)

	//#define LAST_PATTERN (SCRATCH_PATTERN - 1)

#define CUSTOM_PATTERNS	1000

#define MASTER_PATTERN 0
#define ORIENT_PATTERN 1
#define VIBRATE_PATTERN 2


#define MATCH_DELAY_TICKS 10

#define LEARN_TYPE_NULL		0
#define LEARN_TYPE_PATTERN	1
#define LEARN_TYPE_ORIENT	2

	//***************************************
	//				Defines
	//***************************************

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

#define TWOPI (M_PI*2)

#define TO_RADIANS ((float)((float) 3.14159265358979323846f / (float) 180.0f))
#define TO_DEGREES ((float)((float) 180.0f / (float) 3.14159265358979323846f))

#define M_PI_D180 ((double)((double) 3.14159265358979323846 / (double) 180))
#define M_PI_R180 ((double)((double) 180.0 / (double) 3.14159265358979323846))

#define MAIN_MAX_NOTES_MASK (MAX_NOTES-1)			// Must be power of 2

	//***************************************
	//		Sensor Settings
	//***************************************
#define SB_G_RANGE		8		/* used to check that acceleromter is within +- X G range */

	//***************************************
	//		Return Codes
	//***************************************
	typedef enum {
		RETURN_SUCCESS,
		RETURN_SENSOR_OUT_OF_RANGE,
		NUM_RETURN_CODES,
	} sensorUpdateReturnCode_t;

	//***************************************
	//
	//***************************************

	//#define HASH_SIZE_XY 64
	//#define HASH_SIZE_BITS 	(HASH_SIZE_XY*HASH_SIZE_XY)		//256
	//#define HASH_SIZE_BYTES (HASH_SIZE_BITS / 8)


	//#define ASSOC_PROB_BITS	32

#define MAX_ASSOC_ENTRIES	32				// Maximum entries on 1 assoc (always 32)

#define ASSOC_NAME_LEN 32					// Max chars 32
#define ASSOC_NAME_MAX (ASSOC_NAME_LEN-1)	// Max char index

#define ASSOC_INFO_LEN 32 					// Max chars 32

	//***************************************
	//
	//***************************************

	//#define PAT_DIST_MAX 	(FLT_MAX - 100)			// Max float

#define PAT_DIST_MAX 	(1000000000000)			// Max float
#define PAT_MAX_Q		1000000000.0			// max q value of element array


#define MAX_NORM		100.0

#define MAX_CHANS		6			//6

#define NETMEM_WIDTH	MAX_CHANS
#define NETMEM_SIZE		(NETMEM_WIDTH*NETMEM_WIDTH)

#define NETOFF(x,y)		((NETMEM_WIDTH * x) + y)

#define MAX_TIME_WINDOW 500	//500

	//#define NETMEM_HAS_NAME


#define GRAV_ACC 9.8				// acceleration due to gravity
#define STOP_OFF (-10000)

	//***************************************
	//
	//***************************************

	//#define USE_ACCEL_FILTER 
#define ACCEL_FILTER_RATE	0.50f

	//#define USE_ENERGY_FILTER 			// Wittra
#define ENERGY_FILTER_RATE	0.87f // 0.75f			//0.50f

#define ACC_SCALE	(1.0f / 16384.0f) //(1.0 / 4096.0) //(1.0 / 16384.0) freescale
#define QUAT_SCALE	(1.0f / (1<<30))
#define ACCEL_DELTA_SCALE (2.0f)  	//1.5 //2.0 //*1.5 //1.0   (Sensitivity)

#define PR_FILTER_SIZE 4	//(32*10)

#define COLOR_BLACK          0
#define COLOR_WHITE          1
#define COLOR_BLUE           2
#define COLOR_GREEN          3
#define COLOR_RED            4
#define COLOR_NAVY           5
#define COLOR_DARKBLUE       6
#define COLOR_DARKGREEN      7
#define COLOR_DARKCYAN       8
#define COLOR_CYAN           9
#define COLOR_TURQUOISE      10
#define COLOR_INDIGO         11
#define COLOR_DARKRED        12
#define COLOR_OLIVE          13
#define COLOR_GRAY           14
#define COLOR_SKYBLUE        15
#define COLOR_BLUEVIOLET     16
#define COLOR_LIGHTGREEN     17
#define COLOR_DARKVIOLET     18
#define COLOR_YELLOWGREEN    19
#define COLOR_BROWN          20
#define COLOR_DARKGRAY       21
#define COLOR_SIENNA         22
#define COLOR_LIGHTBLUE      23
#define COLOR_GREENYELLOW    24
#define COLOR_SILVER         25
#define COLOR_LIGHTGREY      26
#define COLOR_LIGHTCYAN      27
#define COLOR_VIOLET         28
#define COLOR_AZUR           29
#define COLOR_BEIGE          30
#define COLOR_MAGENTA        31
#define COLOR_TOMATO         32
#define COLOR_GOLD           33
#define COLOR_ORANGE         34
#define COLOR_SNOW           35
#define COLOR_YELLOW         36
#define COLOR_LAST         	 36

	//***************************************
	//			  Structures
	//***************************************

#ifndef VEC3
#define VEC3

	typedef struct
	{
		float x;
		float y;
		float z;
	} Vec3;

#endif

	typedef struct
	{
		float x;
		float y;
		float z;
		float w;
	} Vec4;

	typedef struct
	{
		Vec3 swingAxis;					// The orientation of the beater
		sb_double angle;				// current angle
		sb_double speed;				// speed
		float decay;					// amount of decay 
		float stopLow;					// stop angle lowest position
		float stopLowC;					// stop angle constant
		float stopSpd;					// stop low speed

		float stopHigh;					// stop angle highest position	
		float reflec;					// reflection decay
		float hit;
		short length;					// length of beater (0 for unused)	
	} Beat;

	//***************************************
	//
	//***************************************

#define ENTITY_NAME_MAX 16

	typedef struct
	{
		//---------------------------------------
		//			Header magic
		//---------------------------------------

		int			magic;

		//---------------------------------------
		// Internal heap and size management
		//---------------------------------------

		u32			HashSizeBytes;
		int			HashSizeBits;
		int			HashWidth;

		int			ModelType;						// Type of model to use
		int			MaxTimeWindow;					// Size of the note window
		int			MaxNGramWindow;					// Maximum NGram window size
		int			NGramChunkSize;					// Size of individual ngram chunk
		char		NGramPositionEncoding;			// Switches on position encoding
		char		NGramSeedEncoding;				// Switches on position seed encoding

		int			AssocSumPositiveBias;			// Bias value for true assocsums
		int			AssocSumNegativeBias;			// Bias value for false assocsums
		int			ClearTime;						// How long after last beat to when the score is cleared

		float		ProbMatchThresh;				// Multiplied by match elements in classifier

													//---------------------------------------
													//			Encoder Variables
													//---------------------------------------

		u32			EncoderKey;
		int			EncoderPrev[4];
		int			EncoderCollisions;


		// 32 bit associative sum array of probabilities
		s32			ProbSum[MAX_ASSOC_ENTRIES];			// 8bits  * 32  bytes, current prob threshold for each pattern
		s32 		LastProbSum[MAX_ASSOC_ENTRIES];		// Debug copy

														//#ifdef SYSTEM_CAN_LEARN
		float		MinProbSums[MAX_ASSOC_ENTRIES];		// changed to float
														//#else
														//	const float * MinProbSums;
														//#endif

#ifdef USE_NAMES_AND_INFO
		char		AssocNames[MAX_ASSOC_ENTRIES * ASSOC_NAME_LEN];
		char		AssocInfo[MAX_ASSOC_ENTRIES * ASSOC_INFO_LEN];
		char		EntityName[ENTITY_NAME_MAX];
#endif

		// 1 bit active arryas
		u8			*ActiveArray;				// size = 1 bit  * HashSizeBits

												// 32 bit associative storage
		u32			*AssocStore;				// size = 32 bits * HashSizeBits

		float		*ActiveProbs;				// size = 32 * float * HashSizeBits, current score of each pattern

#ifdef SYSTEM_CAN_LEARN
		int			LearnCount[32];
#endif

	} AssocMem;

	//***************************************
	//	   Sensor rec var / defines
	//***************************************

	typedef struct
	{
		int time;
		char vel;
		int chan;
	} Note;

	typedef struct
	{
		int lastEntry;
		int period;
	} Channel;

	typedef struct
	{
		Note *NoteList;
		short MaxNotes;
		Channel Channels[MAX_CHANNELS];
		short NextNote;
		int end_window;
		int max_notes_mask;
	} Score;

	//***************************************
	//			Peak Modeller
	//***************************************

	typedef struct
	{
		float rate;
		int min_peak;

		float ins;
		float prev_ins;
		int	prev_y;
		int trend;
		int trend_pos;
		int trend_y;
		int prev_peak_y;				// last y pos
		int last_trend_pos;				// last x pos (in time)

		float lpf_rate;
		float lpf;
	} PeakInfo;

	//***************************************
	//			Wave Modeller
	//***************************************

	typedef struct
	{
		int y;
		int py;
		int	type;
		int len;
		int bang;
		int bang_type;
		int quant;
		int thresh;
		int rate;

		float lpf_rate;
		float lpf;
		float lpf_prev;
	} WaveModel;

	// global wave model setting variables
	typedef enum {
		WAVE_MODEL_THRESH_INT,
		WAVE_MODEL_RATE_INT,
		NUM_INT_SETTINGS
	} intSettings_t;

	typedef enum {
		WAVE_MODEL_LPF_RATE_FLOAT,
		NUM_FLOAT_SETTINGS
	} floatSettings_t;

	int intSettings[NUM_INT_SETTINGS];
	float floatSettings[NUM_FLOAT_SETTINGS];


	typedef enum {
		AXIS_X,
		AXIS_Y,
		AXIS_Z,
		NUM_AXES
	} Axis_t;

	// exposing callback function for features for the mqtt client
	void(*FeatureCallbackFunc)(int axis, int time, int strength) = NULL;


	//***************************************
	//		Features Modeller
	//***************************************
#ifdef USE_FEATURES_MODEL


	typedef enum {

		FEATURE_ROTATION,
		FEATURE_ROTATION_AXIS_X,
		FEATURE_ROTATION_AXIS_Y,
		FEATURE_ROTATION_AXIS_Z,
		FEATURE_FORCE,
		FEATURE_DIMENSION,
		FEATURE_NORMALIZED_VECTOR,
		FEATURE_ZERO_G,
		FEATURE_NORM,
		FEAUTRE_VERTICAL_ACC,
		FEATURE_ROTATION_TOTAL,
		FEATURE_CHAOS,
		EXTRA_FEATURE_GENERIC,
		EXTRA_FEATURE_CROSSING,
		NUM_FEATURES
	}Features_t;


	/******** Definitions/Configurations for FeatureModel ********/
	/*
	Sets the summation threshold, i.e. it will summarize
	above this thresholds
	*/
#define DIM_SUM_THRESHOLD  2.1f
	float dim_sum = 0.0f;// Get it?
	float prev_dim = 0.0f;

	/*
	Sets the summation threshold, i.e. it will summarize
	above this thresholds
	*/
#define FORCE_SUM_THRESHOLD  2.1f
	float force_sum = 0.0f;
	float prev_force = 0.0f;

	/*
	This determines how much the
	lpf filter will filter (0-1) higher = more filtering
	*/
#define DIM_ALPHA 0.4f

	/*
	This determines how much the
	lpf filter will filter (0-1) higher = more filtering
	*/
#define FORCE_ALPHA  0.7f
    /*
    This determines how much the
    lpf filter will filter (0-1) higher = more filtering
    */
#define SETTLING_ALPHA  0.95f

	/* Large int for initialisation*/
#define MAX_INT 100000

	/* Set triggers thresholds */
#define DIMENSION_TRIGGER_THRES 11.0f // 11.0f --> used up until 19 april //14.0f // 11.0f -> march test 1
#define FORCE_TRIGGER_THRESHOLD 25.0f //20.1f //17.0f //21.0f //20.1f --> used until 19 april // 25.0f // 21.0f -> march test //16.9f
#define KURT_THRESHOLD 0.86f
#define KURT_BOUND 1.6f
#define STILLNESS_THRESHOLD 0.085f
#define SECONDARY_STILLNESS_THRESHOLD 0.14f
#define AFTERFALL_TIMER 10000
#define ORIENTATION_THRESHOLD MAX_INT
	/**
	 * Threshold and global variable for the steady-state(settling down Y)
	 */
#define SETTLING_Y_THRESHOLD MAX_INT //0.025f
    float postFallSettlingY = 0.0f;


	/* Set trigger maximum thresholds*/
#define MAX_FORCE MAX_INT
#define MAX_DIMENSION MAX_INT
#define MAX_ROTATION MAX_INT

	// Hard thresholds
	// DIM: 16
	// FORCE: 27
	// ROTATION: 1.2


#define DEFAULT_STRENGTH 1

#define TRIGGER_TIMEOUT 1000

#include <stdint.h>
	uint32_t TRIGGER_TIMES[NUM_FEATURES];
	float	TRIGGER_VALUE[NUM_FEATURES];
	float   NeuralBuffer[6] = {0, 0, 0, 0, 0, 0};

	/* Settings for total rotation */
#define TOTAL_ROTATION_THRESHOLD  1.2f
#define TOTAL_ROTATION_FILT  0.95f
#define TOTAL_ROTATION_BOUND 2.0f
	float prev_total_rotation = 0.0f;


	/*************************************************************/



#endif

	//***************************************
	//
	//***************************************

	//dec(Score MainScore)
	//	dec(int Learning)
	//	dec(int LearningType)
		dec(int MatchDelay)
	//	decset(float SenstvtyMult, 0.5f) // Wittra 0.65f)			//Normally 1.0f
		
		int Fall = 0;
		unsigned int FallTime = 0;
        int CheckExtendedStillness = 0;         //flags for the second time check
        int secondaryStillness = 0;
        int SuccessfulFallTime = 0;

		dec(u32 LastAccelTickCount)
		dec(double LastAccelTick)

		dec(u32 timeBase)

		dec(uint32_t LastAccelTime)

#define GetTickCount_Ext() LastAccelTickCount


		dec(float dFilterLen)

		//dec(float shdFilterLen)
		//dec(float dFilterLenX)
		//dec(float dFilterLenY)
		//dec(float dFilterLenZ)
		//dec(float pFilterLenX)
		//dec(float pFilterLenY)
		//dec(float pFilterLenZ)


		//dec(Beat BeatList[MAX_BEATS])
		//dec(int NextBeat)

		decset(unsigned int lastBeatTick, 0)

		decset(double globalDT, 0.0)
		decset(int lastTick, -1)					// last tick count


		//decset(short velocityEncodingEnabled, 1);
	//decset(short orderEncodingEnabled, 1);

// #include "SBLibProtos.h"

#ifdef __cplusplus
}
#endif

#endif //_SENSORLIB_H_


