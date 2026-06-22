/*
* ImagiNet Compiler 5.11.5172.0+686ed4352cb2b7977b9274e9b865b70e36e630b6
* Copyright © 2023- Imagimob AB, All Rights Reserved.
* 
* Generated at 06/15/2026 11:44:25 UTC. Any changes will be lost.
* 
* Model ID  0c095579-cd23-444e-884f-9c4c905b0dbf
* 
* Memory    Size                      Efficiency
* Buffers   1344 bytes (RAM)          100 %
* State     728 bytes (RAM)           100 %
* Readonly  33784 bytes (Flash)       100 %
* 
* Backend              tensorflow
* Keras Version        2.15.0
* Backend Model Type   Sequential
* Backend Model Name   conv1d-medium-accuracy-0
* 
* Class Index | Symbol Label
* 0           | unlabelled
* 1           | Fall
* 
* Exported functions:
* 
*  @description: Try read data from model.
*  @param dataout Output Features. Output float[2].
*  @param dataout_time Output timestamps for dataout. Output float[2].
*  @return IPWIN_RET_SUCCESS (0) or IPWIN_RET_NODATA (-1), IPWIN_RET_ERROR (-2), IPWIN_RET_STREAMEND (-3)
*  int MODEL_HIA_dequeue(float *dataout, float *dataout_time);
* 
*  @description: Try write data to model.
*  @param datain Input features. Input float[3].
*  @param datain_time Input timestamps for datain. Input float[2].
*  @return IPWIN_RET_SUCCESS (0) or IPWIN_RET_NODATA (-1), IPWIN_RET_ERROR (-2), IPWIN_RET_STREAMEND (-3)
*  int MODEL_HIA_enqueue(const float *datain, const float *datain_time);
* 
*  @description: Closes and flushes streams, free any heap allocated memory.
*  void MODEL_HIA_finalize(void);
* 
*  @description: Initializes buffers to initial state.
*  void MODEL_HIA_init(void);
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
#include <stddef.h>
#include <stdint.h>
#define MODEL_HIA_API_QUEUE_TIME

typedef int8_t q7_t;         // 8-bit fractional data type in Q1.7 format.
typedef int16_t q15_t;       // 16-bit fractional data type in Q1.15 format.
typedef int32_t q31_t;       // 32-bit fractional data type in Q1.31 format.
typedef int64_t q63_t;       // 64-bit fractional data type in Q1.63 format.
typedef float timestamp_t;

// All symbols in order
#define MODEL_HIA_SYMBOL_MAP {"unlabelled", "Fall"}

// Model GUID (16 bytes)
#define MODEL_HIA_MODEL_ID {0x79, 0x55, 0x09, 0x0c, 0x23, 0xcd, 0x4e, 0x44, 0x88, 0x4f, 0x9c, 0x4c, 0x90, 0x5b, 0x0d, 0xbf}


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


#define MODEL_HIA_DEQUEUE_INPUTS (0)
#define MODEL_HIA_DEQUEUE_OUTPUTS (2)
#define MODEL_HIA_DEQUEUE_OUT_TYPE float
#define MODEL_HIA_DEQUEUE_OUT_TYPE_ID IMAGINET_TYPES_FLOAT32
#define MODEL_HIA_DEQUEUE_OUT_NO_COPY false

#define MODEL_HIA_ENQUEUE_INPUTS (2)
#define MODEL_HIA_ENQUEUE_OUTPUTS (0)
#define MODEL_HIA_ENQUEUE_IN_TYPE float
#define MODEL_HIA_ENQUEUE_IN_TYPE_ID IMAGINET_TYPES_FLOAT32

// dataout [2] (8 bytes)
#define MODEL_HIA_DATAOUT_RANK (1)
#define MODEL_HIA_DATAOUT_SHAPE ((int[]){2})
#define MODEL_HIA_DATAOUT_COUNT (2)
#define MODEL_HIA_DATAOUT_BYTES (8)
#define MODEL_HIA_DATAOUT_TYPE float
#define MODEL_HIA_DATAOUT_TYPE_ID IMAGINET_TYPES_FLOAT32
#define MODEL_HIA_DATAOUT_SHIFT 0
#define MODEL_HIA_DATAOUT_OFFSET 0
#define MODEL_HIA_DATAOUT_SCALE 1
#define MODEL_HIA_DATAOUT_SYMBOLS {"unlabelled", "Fall"}
// Temporary backwards compatibility defines, use the variants below
#define MODEL_HIA_DATA_OUT_RANK MODEL_HIA_DATAOUT_RANK
#define MODEL_HIA_DATA_OUT_SHAPE MODEL_HIA_DATAOUT_SHAPE
#define MODEL_HIA_DATA_OUT_COUNT MODEL_HIA_DATAOUT_COUNT
#define MODEL_HIA_DATA_OUT_BYTES MODEL_HIA_DATAOUT_BYTES
#define MODEL_HIA_DATA_OUT_TYPE MODEL_HIA_DATAOUT_TYPE
#define MODEL_HIA_DATA_OUT_TYPE_ID MODEL_HIA_DATAOUT_TYPE_ID
#define MODEL_HIA_DATA_OUT_SHIFT MODEL_HIA_DATAOUT_SHIFT
#define MODEL_HIA_DATA_OUT_OFFSET MODEL_HIA_DATAOUT_OFFSET
#define MODEL_HIA_DATA_OUT_SCALE MODEL_HIA_DATAOUT_SCALE
#define MODEL_HIA_DATA_OUT_SYMBOLS MODEL_HIA_DATAOUT_SYMBOLS

// dataout_time [2] (8 bytes)
#define MODEL_HIA_DATAOUT_TIME_RANK (1)
#define MODEL_HIA_DATAOUT_TIME_SHAPE ((int[]){2})
#define MODEL_HIA_DATAOUT_TIME_COUNT (2)
#define MODEL_HIA_DATAOUT_TIME_BYTES (8)
#define MODEL_HIA_DATAOUT_TIME_TYPE float
#define MODEL_HIA_DATAOUT_TIME_TYPE_ID IMAGINET_TYPES_FLOAT32
#define MODEL_HIA_DATAOUT_TIME_SHIFT 0
#define MODEL_HIA_DATAOUT_TIME_OFFSET 0
#define MODEL_HIA_DATAOUT_TIME_SCALE 1
#define MODEL_HIA_DATAOUT_TIME_SYMBOLS { }

// datain [3] (12 bytes)
#define MODEL_HIA_DATAIN_RANK (1)
#define MODEL_HIA_DATAIN_SHAPE ((int[]){3})
#define MODEL_HIA_DATAIN_COUNT (3)
#define MODEL_HIA_DATAIN_BYTES (12)
#define MODEL_HIA_DATAIN_TYPE float
#define MODEL_HIA_DATAIN_TYPE_ID IMAGINET_TYPES_FLOAT32
#define MODEL_HIA_DATAIN_SHIFT 0
#define MODEL_HIA_DATAIN_OFFSET 0
#define MODEL_HIA_DATAIN_SCALE 1
#define MODEL_HIA_DATAIN_SYMBOLS {"X", "Y", "Z"}
// Temporary backwards compatibility defines, use the variants below
#define MODEL_HIA_DATA_IN_RANK MODEL_HIA_DATAIN_RANK
#define MODEL_HIA_DATA_IN_SHAPE MODEL_HIA_DATAIN_SHAPE
#define MODEL_HIA_DATA_IN_COUNT MODEL_HIA_DATAIN_COUNT
#define MODEL_HIA_DATA_IN_BYTES MODEL_HIA_DATAIN_BYTES
#define MODEL_HIA_DATA_IN_TYPE MODEL_HIA_DATAIN_TYPE
#define MODEL_HIA_DATA_IN_TYPE_ID MODEL_HIA_DATAIN_TYPE_ID
#define MODEL_HIA_DATA_IN_SHIFT MODEL_HIA_DATAIN_SHIFT
#define MODEL_HIA_DATA_IN_OFFSET MODEL_HIA_DATAIN_OFFSET
#define MODEL_HIA_DATA_IN_SCALE MODEL_HIA_DATAIN_SCALE
#define MODEL_HIA_DATA_IN_SYMBOLS MODEL_HIA_DATAIN_SYMBOLS

// datain_time [2] (8 bytes)
#define MODEL_HIA_DATAIN_TIME_RANK (1)
#define MODEL_HIA_DATAIN_TIME_SHAPE ((int[]){2})
#define MODEL_HIA_DATAIN_TIME_COUNT (2)
#define MODEL_HIA_DATAIN_TIME_BYTES (8)
#define MODEL_HIA_DATAIN_TIME_TYPE float
#define MODEL_HIA_DATAIN_TIME_TYPE_ID IMAGINET_TYPES_FLOAT32
#define MODEL_HIA_DATAIN_TIME_SHIFT 0
#define MODEL_HIA_DATAIN_TIME_OFFSET 0
#define MODEL_HIA_DATAIN_TIME_SCALE 1
#define MODEL_HIA_DATAIN_TIME_SYMBOLS { }

#define MODEL_HIA_KEY_MAX (37)

// Return codes
#define MODEL_HIA_RET_SUCCESS 0
#define MODEL_HIA_RET_NODATA -1
#define MODEL_HIA_RET_ERROR -2
#define MODEL_HIA_RET_STREAMEND -3

#define IPWIN_RET_SUCCESS 0
#define IPWIN_RET_NODATA -1
#define IPWIN_RET_ERROR -2
#define IPWIN_RET_STREAMEND -3

// Exported methods
int MODEL_HIA_dequeue(float *restrict dataout, float *restrict dataout_time);
int MODEL_HIA_enqueue(const float *restrict datain, const float *restrict datain_time);
void MODEL_HIA_finalize(void);
void MODEL_HIA_init(void);

// Profiling regions
#define MODEL_HIA_REGIONS_COUNT 0
#define MODEL_HIA_REGIONS_NAMES {}

// Call macros — invoke any exported function via a void* array of arguments
#define MODEL_HIA_DEQUEUE_PTR(a) MODEL_HIA_dequeue((float *)(a)[0], (float *)(a)[1])
#define MODEL_HIA_ENQUEUE_PTR(a) MODEL_HIA_enqueue((const float *)(a)[0], (const float *)(a)[1])
#define MODEL_HIA_FINALIZE_PTR(a) MODEL_HIA_finalize()
#define MODEL_HIA_INIT_PTR(a) MODEL_HIA_init()

typedef enum {
    MODEL_HIA_PARAM_UNDEFINED = 0,
    MODEL_HIA_PARAM_INPUT = 1,
    MODEL_HIA_PARAM_OUTPUT = 2,
    MODEL_HIA_PARAM_REFERENCE = 3,
    MODEL_HIA_PARAM_HANDLE = 7,
    MODEL_HIA_PARAM_CALLBACK = 8,
    MODEL_HIA_PARAM_OUTPUT_REF = 18,
} MODEL_HIA_param_attrib;

typedef char *label_text_t;

typedef struct {
    char* name;
    int size;
    label_text_t *labels;
} MODEL_HIA_shape_dim;

typedef struct {
    char* name;
    MODEL_HIA_param_attrib attrib;
    int32_t rank;
    MODEL_HIA_shape_dim *shape;
    int32_t count;
    int32_t bytes;
    int32_t type_id;
    float frequency;
    int shift;
    float scale;
    long offset;
} MODEL_HIA_param_def;

typedef enum {
    MODEL_HIA_FUNC_ATTRIB_NONE = 0,
    MODEL_HIA_FUNC_ATTRIB_CAN_FAIL = 1,
    MODEL_HIA_FUNC_ATTRIB_PUBLIC = 2,
    MODEL_HIA_FUNC_ATTRIB_INIT = 4,
    MODEL_HIA_FUNC_ATTRIB_DESTRUCTOR = 8,
} MODEL_HIA_func_attrib;

typedef struct {
    char* name;
    char* description;
    void* fn_ptr;
    MODEL_HIA_func_attrib attrib;
    int32_t param_count;
    MODEL_HIA_param_def *param_list;
} MODEL_HIA_func_def;

typedef struct {
    uint32_t size;
    uint32_t peak_usage;
} MODEL_HIA_mem_usage;

typedef enum {
    MODEL_HIA_API_TYPE_UNDEFINED = 0,
    MODEL_HIA_API_TYPE_FUNCTION = 1,
    MODEL_HIA_API_TYPE_QUEUE = 2,
    MODEL_HIA_API_TYPE_QUEUE_TIME = 3,
    MODEL_HIA_API_TYPE_USER_DEFINED = 4,
} MODEL_HIA_api_type;

typedef struct {
    uint32_t api_ver;
    uint8_t id[16];
    MODEL_HIA_api_type api_type;
    char* prefix;
    MODEL_HIA_mem_usage buffer_mem;
    MODEL_HIA_mem_usage static_mem;
    MODEL_HIA_mem_usage readonly_mem;
    int32_t func_count;
    MODEL_HIA_func_def *func_list;
} MODEL_HIA_api_def;

MODEL_HIA_api_def *MODEL_HIA_api(void);

#define MODEL_HIA_INPUT_META_COUNT 2
#define MODEL_HIA_OUTPUT_META_COUNT 2
#define MODEL_HIA_INPUT_META(i) ((MODEL_HIA_param_def*)(&MODEL_HIA_api()->func_list[1].param_list[(i)]))
#define MODEL_HIA_OUTPUT_META(i) ((MODEL_HIA_param_def*)(&MODEL_HIA_api()->func_list[0].param_list[(i)]))

