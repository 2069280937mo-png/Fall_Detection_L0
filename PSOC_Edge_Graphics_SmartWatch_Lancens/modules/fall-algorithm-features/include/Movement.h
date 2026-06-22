/*
* ImagiNet Compiler 5.7.3938+5213730ae03159abbdafc49774c1243781f8a3db
* Copyright © 2023- Imagimob AB, All Rights Reserved.
* 
* Generated at 11/21/2025 08:34:46 UTC. Any changes will be lost.
* 
* Model ID  e390990c-74fd-47d1-968b-0776c006e939
* 
* Memory    Size                      Efficiency
* Buffers   4 bytes (RAM)             100 %
* State     364 bytes (RAM)           100 %
* 
* Exported functions:
* 
*  @description: Try read data from model.
*  @param dataout Output data buffer to write window to. Output float[13,1].
*  @param dataout_time Output timestamps for dataout. Output float[2].
*  @return IPWIN_RET_SUCCESS (0) or IPWIN_RET_NODATA (-1), IPWIN_RET_ERROR (-2), IPWIN_RET_STREAMEND (-3)
*  int MOVEMENT_HIA_dequeue(float *dataout, float *dataout_time);
* 
*  @description: Try write data to model.
*  @param datain Input features. Input float[3].
*  @param datain_time Input timestamps for datain. Input float[2].
*  @return IPWIN_RET_SUCCESS (0) or IPWIN_RET_NODATA (-1), IPWIN_RET_ERROR (-2), IPWIN_RET_STREAMEND (-3)
*  int MOVEMENT_HIA_enqueue(const float *datain, const float *datain_time);
* 
*  @description: Closes and flushes streams, free any heap allocated memory.
*  void MOVEMENT_HIA_finalize(void);
* 
*  @description: Initializes buffers to initial state.
*  void MOVEMENT_HIA_init(void);
* 
* 
* Disclaimer:
*   The generated code relies on the optimizations done by the C compiler.
*   For example many for-loops of length 1 must be removed by the optimizer.
*   This can only be done if the functions are inlined and simplified.
*   Check disassembly if unsure.
*   tl;dr Compile using gcc with -O3 or -Ofast
*/

#include <stdbool.h>
#include <stdint.h>
#define MOVEMENT_HIA_API_QUEUE_TIME

typedef int8_t q7_t;         // 8-bit fractional data type in Q1.7 format.
typedef int16_t q15_t;       // 16-bit fractional data type in Q1.15 format.
typedef int32_t q31_t;       // 32-bit fractional data type in Q1.31 format.
typedef int64_t q63_t;       // 64-bit fractional data type in Q1.63 format.

// Model GUID (16 bytes)
#define MOVEMENT_HIA_MODEL_ID {0x0c, 0x99, 0x90, 0xe3, 0xfd, 0x74, 0xd1, 0x47, 0x96, 0x8b, 0x07, 0x76, 0xc0, 0x06, 0xe9, 0x39}


// First nibble is bit encoding, second nibble is number of bytes
#define IMAGINET_TYPES_NONE	(0x0)
#define IMAGINET_TYPES_FLOAT32	(0x14)
#define IMAGINET_TYPES_FLOAT64	(0x18)
#define IMAGINET_TYPES_INT8	(0x21)
#define IMAGINET_TYPES_INT16	(0x22)
#define IMAGINET_TYPES_INT32	(0x24)
#define IMAGINET_TYPES_INT64	(0x28)
#define IMAGINET_TYPES_Q7	(0x31)
#define IMAGINET_TYPES_Q15	(0x32)
#define IMAGINET_TYPES_Q31	(0x34)
#define IMAGINET_TYPES_BOOL	(0x41)
#define IMAGINET_TYPES_STRING	(0x54)
#define IMAGINET_TYPES_D8	(0x61)
#define IMAGINET_TYPES_D16	(0x62)
#define IMAGINET_TYPES_D32	(0x64)
#define IMAGINET_TYPES_UINT8	(0x71)
#define IMAGINET_TYPES_UINT16	(0x72)
#define IMAGINET_TYPES_UINT32	(0x74)
#define IMAGINET_TYPES_UINT64	(0x78)

// dataout [13,1] (52 bytes)
#define MOVEMENT_HIA_DATAOUT_RANK (2)
#define MOVEMENT_HIA_DATAOUT_SHAPE (((int[]){1, 13})
#define MOVEMENT_HIA_DATAOUT_COUNT (13)
#define MOVEMENT_HIA_DATAOUT_TYPE float
#define MOVEMENT_HIA_DATAOUT_TYPE_ID IMAGINET_TYPES_FLOAT32
#define MOVEMENT_HIA_DATAOUT_SHIFT 0
#define MOVEMENT_HIA_DATAOUT_OFFSET 0
#define MOVEMENT_HIA_DATAOUT_SCALE 1
#define MOVEMENT_HIA_DATAOUT_SYMBOLS { }

// dataout_time [2] (8 bytes)
#define MOVEMENT_HIA_DATAOUT_TIME_RANK (1)
#define MOVEMENT_HIA_DATAOUT_TIME_SHAPE (((int[]){2})
#define MOVEMENT_HIA_DATAOUT_TIME_COUNT (2)
#define MOVEMENT_HIA_DATAOUT_TIME_TYPE float
#define MOVEMENT_HIA_DATAOUT_TIME_TYPE_ID IMAGINET_TYPES_FLOAT32
#define MOVEMENT_HIA_DATAOUT_TIME_SHIFT 0
#define MOVEMENT_HIA_DATAOUT_TIME_OFFSET 0
#define MOVEMENT_HIA_DATAOUT_TIME_SCALE 1
#define MOVEMENT_HIA_DATAOUT_TIME_SYMBOLS { }

// datain [3] (12 bytes)
#define MOVEMENT_HIA_DATAIN_RANK (1)
#define MOVEMENT_HIA_DATAIN_SHAPE (((int[]){3})
#define MOVEMENT_HIA_DATAIN_COUNT (3)
#define MOVEMENT_HIA_DATAIN_TYPE float
#define MOVEMENT_HIA_DATAIN_TYPE_ID IMAGINET_TYPES_FLOAT32
#define MOVEMENT_HIA_DATAIN_SHIFT 0
#define MOVEMENT_HIA_DATAIN_OFFSET 0
#define MOVEMENT_HIA_DATAIN_SCALE 1
#define MOVEMENT_HIA_DATAIN_SYMBOLS {"X", "Y", "Z"}

// datain_time [2] (8 bytes)
#define MOVEMENT_HIA_DATAIN_TIME_RANK (1)
#define MOVEMENT_HIA_DATAIN_TIME_SHAPE (((int[]){2})
#define MOVEMENT_HIA_DATAIN_TIME_COUNT (2)
#define MOVEMENT_HIA_DATAIN_TIME_TYPE float
#define MOVEMENT_HIA_DATAIN_TIME_TYPE_ID IMAGINET_TYPES_FLOAT32
#define MOVEMENT_HIA_DATAIN_TIME_SHIFT 0
#define MOVEMENT_HIA_DATAIN_TIME_OFFSET 0
#define MOVEMENT_HIA_DATAIN_TIME_SCALE 1
#define MOVEMENT_HIA_DATAIN_TIME_SYMBOLS { }

#define MOVEMENT_HIA_KEY_MAX (4)

// Return codes
#define MOVEMENT_HIA_RET_SUCCESS 0
#define MOVEMENT_HIA_RET_NODATA -1
#define MOVEMENT_HIA_RET_ERROR -2
#define MOVEMENT_HIA_RET_STREAMEND -3

#define IPWIN_RET_SUCCESS 0
#define IPWIN_RET_NODATA -1
#define IPWIN_RET_ERROR -2
#define IPWIN_RET_STREAMEND -3

// Exported methods
int MOVEMENT_HIA_dequeue(float *restrict dataout, float *restrict dataout_time);
int MOVEMENT_HIA_enqueue(const float *restrict datain, const float *restrict datain_time);
void MOVEMENT_HIA_finalize(void);
void MOVEMENT_HIA_init(void);

// Profiling regions
#define MOVEMENT_HIA_REGIONS_COUNT 0
#define MOVEMENT_HIA_REGIONS_NAMES {}
typedef enum {MOVEMENT_HIA_REGIONS_EMPTY} MOVEMENT_HIA_Region_t;

typedef enum {
    MOVEMENT_HIA_PARAM_UNDEFINED = 0,
    MOVEMENT_HIA_PARAM_INPUT = 1,
    MOVEMENT_HIA_PARAM_OUTPUT = 2,
    MOVEMENT_HIA_PARAM_REFERENCE = 3,
    MOVEMENT_HIA_PARAM_HANDLE = 7,
} MOVEMENT_HIA_param_attrib;

typedef char *label_text_t;

typedef struct {
    char* name;
    int size;
    label_text_t *labels;
} MOVEMENT_HIA_shape_dim;

typedef struct {
    char* name;
    MOVEMENT_HIA_param_attrib attrib;
    int32_t rank;
    MOVEMENT_HIA_shape_dim *shape;
    int32_t count;
    int32_t type_id;
    float frequency;
    int shift;
    float scale;
    long offset;
} MOVEMENT_HIA_param_def;

typedef enum {
    MOVEMENT_HIA_FUNC_ATTRIB_NONE = 0,
    MOVEMENT_HIA_FUNC_ATTRIB_CAN_FAIL = 1,
    MOVEMENT_HIA_FUNC_ATTRIB_PUBLIC = 2,
    MOVEMENT_HIA_FUNC_ATTRIB_INIT = 4,
    MOVEMENT_HIA_FUNC_ATTRIB_DESTRUCTOR = 8,
} MOVEMENT_HIA_func_attrib;

typedef struct {
    char* name;
    char* description;
    void* fn_ptr;
    MOVEMENT_HIA_func_attrib attrib;
    int32_t param_count;
    MOVEMENT_HIA_param_def *param_list;
} MOVEMENT_HIA_func_def;

typedef struct {
    uint32_t size;
    uint32_t peak_usage;
} MOVEMENT_HIA_mem_usage;

typedef enum {
    MOVEMENT_HIA_API_TYPE_UNDEFINED = 0,
    MOVEMENT_HIA_API_TYPE_FUNCTION = 1,
    MOVEMENT_HIA_API_TYPE_QUEUE = 2,
    MOVEMENT_HIA_API_TYPE_QUEUE_TIME = 3,
    MOVEMENT_HIA_API_TYPE_USER_DEFINED = 4,
} MOVEMENT_HIA_api_type;

typedef struct {
    uint32_t api_ver;
    uint8_t id[16];
    MOVEMENT_HIA_api_type api_type;
    char* prefix;
    MOVEMENT_HIA_mem_usage buffer_mem;
    MOVEMENT_HIA_mem_usage static_mem;
    MOVEMENT_HIA_mem_usage readonly_mem;
    int32_t func_count;
    MOVEMENT_HIA_func_def *func_list;
} MOVEMENT_HIA_api_def;

MOVEMENT_HIA_api_def *MOVEMENT_HIA_api(void);

