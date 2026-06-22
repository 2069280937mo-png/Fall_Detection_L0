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

#include <float.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "../include/Movement.h"

#ifdef __GNUC__
	#define ALIGNED(x) __attribute__((aligned(x)))
#else
	#define ALIGNED(x) __declspec(align(x))
#endif

#if defined(__GNUC__) || defined(__clang__)
	#define ATTRIB_WEAK  __attribute__((weak))
#else
	#define ATTRIB_WEAK 
#endif

// Working memory
static ALIGNED(16) int8_t _buffer[4];
static ALIGNED(16) int8_t _state[364];

// Memory mapped buffers
#define _K4              ((int8_t *)(_state + 0x00000000))   // s8[364] (364 bytes)
#define _K1              ((float *)(_buffer + 0x00000000))   // f32[1] (4 bytes)

#define IPWIN_RET_SUCCESS 0
#define IPWIN_RET_NODATA -1
#define IPWIN_RET_ERROR -2
#define IPWIN_RET_STREAMEND -3

// Represents a Circular Buffer
// https://en.wikipedia.org/wiki/Circular_buffer
typedef struct
{
	char *buf;
	int size;		// total bytes allocated in *buf
	int used;		// current bytes used in buffer.
	int read;
	int write;
} cbuffer_t;

#define CBUFFER_SUCCESS 0
#define CBUFFER_NOMEM -1

// Reset instance (clear buffer)
static inline void cbuffer_reset(cbuffer_t* buf) {
	buf->read = 0;
	buf->write = 0;
	buf->used = 0;
}

// Initializes a cbuffer handle with given memory and size.
static inline void cbuffer_init(cbuffer_t *dest, void *mem, int size) {
	dest->buf = mem;
	dest->size = size;
	cbuffer_reset(dest);
}

// Returns the number of free bytes in buffer.
static inline int cbuffer_get_free(cbuffer_t *buf) {
	return buf->size - buf->used;
}

// Returns the number of used bytes in buffer.
static inline int cbuffer_get_used(cbuffer_t *buf) {
	return buf->used;
}

// Writes given data to buffer.
// Returns CBUFFER_SUCCESS or CBUFFER_NOMEM if out of memory.
static inline int cbuffer_enqueue(cbuffer_t *buf, const void *data, int data_size) {
	int free = cbuffer_get_free(buf);

	// Out of memory?
	if (free < data_size)
		return CBUFFER_NOMEM;

	// Is the data split in the end?
	if (buf->write + data_size > buf->size) {
		int first_size = buf->size - buf->write;
		memcpy(buf->buf + buf->write, data, first_size);
		memcpy(buf->buf, ((char *)data) + first_size, data_size - first_size);
	}
	else {
		memcpy(buf->buf + buf->write, data, data_size);
	}
	buf->write += data_size;
	if (buf->write >= buf->size)
		buf->write -= buf->size;

	buf->used += data_size;
	return CBUFFER_SUCCESS;
}

// Advances the read pointer by given count.
// Returns CBUFFER_SUCCESS on success or CBUFFER_NOMEM if count is more than available data
static inline int cbuffer_advance(cbuffer_t *buf, int count) {
	int used = cbuffer_get_used(buf);

	if (count > used)
		return CBUFFER_NOMEM;

	buf->read += count;
	if (buf->read >= buf->size)
		buf->read -= buf->size;

	// Reset pointers to 0 if buffer is empty in order to avoid unwanted wrapps.
	if (buf->read == buf->write) {
		buf->read = 0;
		buf->write = 0;
	}

	buf->used -= count;
	return CBUFFER_SUCCESS;
}

// Returns a read pointer at given offset and  
// updates *can_read_bytes (if not NULL) with the number of bytes that can be read.
// 
// Note! Byte count written to can_read_bytes can be less than what cbuffer_get_used() returns.
// This happens when the read has to be split in two since it's a circular buffer.
static inline void* cbuffer_readptr(cbuffer_t* buf, int offset, int* can_read_bytes)
{
	int a0 = buf->read + offset;
	if (a0 >= buf->size)
		a0 -= buf->size;
	if (can_read_bytes != NULL)
	{
		int c0 = buf->used;
		if (a0 + c0 > buf->size)
			c0 = buf->size - a0;

		*can_read_bytes = c0;
	}
	return buf->buf + a0;
}

// Copies given "count" bytes to the "dst" buffer without advancing the buffer read offset.
// Returns CBUFFER_SUCCESS on success or CBUFFER_NOMEM if count is more than available data.
static inline int cbuffer_copyto(cbuffer_t *buf, void *dst, int count, int offset) {
	
	if (count > cbuffer_get_used(buf))
		return CBUFFER_NOMEM;

	int can_read_bytes;
	void* src_ptr = cbuffer_readptr(buf, offset, &can_read_bytes);

	int c0 = (count < can_read_bytes) ? count : can_read_bytes;
	memcpy(dst, src_ptr, c0);
	
	int c1 = count - c0;

	if (c1 > 0)
		memcpy(((char *)dst) + c0, buf->buf, c1);

	return CBUFFER_SUCCESS;
}

typedef struct {
	cbuffer_t data_buffer;			// Circular Buffer for features
	cbuffer_t time_buffer;			// Circular Buffer for timestamps. Contains min,max for each input chunk
	int input_size;					// Number of bytes in each input chunk
} fixwin_time_t;

typedef float timestamp_t;
#define TIMESTAMP_MAX FLT_MAX
#define TIMESTAMP_MIN (-FLT_MAX)

#ifdef _MSC_VER
static_assert(sizeof(fixwin_time_t) <= 64, "Data structure 'fixwin_time_t' is too big");
#endif

/*
* Try to dequeue a window.
*
* @param handle Pointer to an initialized handle.
* @param dst Pointer where to write window.
* @param stride_count Number of items (of size handle->input_size) to stride window.
* @param time pointer to float[2] array where to write min and max timestamp.
* @return IPWIN_RET_SUCCESS (0) or IPWIN_RET_NODATA (-1) is no data is available.
*/
static inline int fixwin_time_dequeue(void* restrict handle, void* restrict dst, int count, int stride_count, void* restrict time, bool merge_time)
{
	fixwin_time_t* fep = (fixwin_time_t*)handle;

	const int size = count * fep->input_size;
	if (cbuffer_get_used(&fep->data_buffer) >= size) {
		if (cbuffer_copyto(&fep->data_buffer, dst, size, 0) != 0)
			return IPWIN_RET_ERROR;
	
		
		if (cbuffer_advance(&fep->data_buffer, stride_count * fep->input_size) != 0)
			return IPWIN_RET_ERROR;
		
		if (fep->time_buffer.used < count * 2 * sizeof(timestamp_t))
			return IPWIN_RET_ERROR;
		
		timestamp_t min;
		timestamp_t max;
		if (merge_time) {
			min = ((timestamp_t*)time)[0];
			max = ((timestamp_t*)time)[1];
		}
		else {
			min = TIMESTAMP_MAX;
			max = TIMESTAMP_MIN;
		}

		cbuffer_t* time_buf = &fep->time_buffer;
		for(int i = 0; i < count * 2; i++)
		{			
			const timestamp_t value = *(timestamp_t*)cbuffer_readptr(time_buf, i * sizeof(timestamp_t), NULL);
			if (value > max)
				max = value;
			if (value < min)
				min = value;
		}
		((timestamp_t *)time)[0] = min;
		((timestamp_t *)time)[1] = max;
		
		if (cbuffer_advance(time_buf, stride_count * 2 * sizeof(timestamp_t)) != 0)
			return IPWIN_RET_ERROR;
		
		return IPWIN_RET_SUCCESS;
	}

	return IPWIN_RET_NODATA;
}

#ifndef VEC3_H
#define VEC3_H

typedef struct Vec3
{
    float x, y, z;
} Vec3;

static inline void __vMinus(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

static inline float __vLen(const Vec3 *in)
{
    return sqrtf((in->x * in->x) + (in->y * in->y) + (in->z * in->z));
}

static inline void __vScale(Vec3 *in, float scale)
{
    in->x *= scale;
    in->y *= scale;
    in->z *= scale;
}

static inline void __vNorm(Vec3 *out, const Vec3 *in)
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

static inline float __vDot(const Vec3 *a, const Vec3 *b)
{
    return (a->x * b->x) + (a->y * b->y) + (a->z * b->z);
}

#endif

typedef struct
{
    float prevMovementTotal;
    Vec3 prevAcc;
} StillnessState;

float lpfFilter(float current, float alpha, float prev)
{
    return alpha * prev + (1.0f - alpha) * current;
}

void initStillnessState(StillnessState *state)
{
    state->prevMovementTotal = 0.0f;
    state->prevAcc = (Vec3){0.0f, 0.0f, 0.0f};
}

float calculate_stillness(unsigned int timestamp, Vec3 acc, StillnessState *state)
{
    Vec3 capAcc = acc;
    Vec3 diffAcc;

    float len = __vLen(&capAcc);
    if (len > 2.5f)
        __vScale(&capAcc, 1.0f / len);

    __vMinus(&diffAcc, &capAcc, &state->prevAcc);
    float movement = __vLen(&diffAcc);

    state->prevAcc = capAcc;
    movement = lpfFilter(movement, 0.95f, state->prevMovementTotal);
    state->prevMovementTotal = movement;

    return movement;
}

void stillness(const float *input, float *output)
{
    static StillnessState state;
    static int initialized = 0;
    static unsigned int timestamp = 0;

    if (!initialized)
    {
        initStillnessState(&state);
        initialized = 1;
    }

    Vec3 acc = {input[0], input[1], input[2]};

    timestamp += 20;

    *output = calculate_stillness(timestamp, acc, &state);
}

/**
 * Enqueue handle->input_size values from given *data pointer to internal window buffer.
 *
 * @param handle Pointer to an initialized handle.
 * @param data Data to enqueue.
 * @param time Pointer to time_count timestamps.
 * @param time_count Number of float values in *time pointer
 * @return IPWIN_RET_SUCCESS (0) or IPWIN_RET_ERROR (-2) if internal buffer is out of memory.
 */
static inline int fixwin_time_enqueue(void* restrict handle, const void* restrict data, const void* restrict time, int time_count)
{
	fixwin_time_t* fep = (fixwin_time_t*)handle;

	if (cbuffer_enqueue(&fep->data_buffer, data, fep->input_size) != 0) 
		return IPWIN_RET_ERROR;
	
	timestamp_t min = TIMESTAMP_MAX;
	timestamp_t max = TIMESTAMP_MIN;
	for (int i = 0; i < time_count; i++)
	{
		const float value = ((timestamp_t *)time)[i];
		if (value > max)
			max = value;
		if (value < min)
			min = value;
	}

	if (cbuffer_enqueue(&fep->time_buffer, &min, sizeof(timestamp_t)) != 0)
		return IPWIN_RET_ERROR;
	
	if (cbuffer_enqueue(&fep->time_buffer, &max, sizeof(timestamp_t)) != 0)
		return IPWIN_RET_ERROR;

	return IPWIN_RET_SUCCESS;
}

/**
* Initializes a fixwin_time sampler handle.
*
* @param handle Pointer to a preallocated memory area of fixwin_time_handle_size() bytes to initialize.
*
* @param input_size Number of bytes to enqueue.
* @param count Number of items (of size input_size) in each window
*/
static inline void fixwin_time_init(void* restrict handle, int input_size, int count)
{
	fixwin_time_t* fep = (fixwin_time_t*)handle;
	fep->input_size = input_size;
	
	char* mem = ((char*)handle) + sizeof(fixwin_time_t);

	int data_buffer = input_size * count;
	int time_buffer = 2 * count * sizeof(timestamp_t);	// 2 = min,max
	
	cbuffer_init(&fep->data_buffer, mem, data_buffer);	
	cbuffer_init(&fep->time_buffer, mem + data_buffer, time_buffer);
}

#ifndef __CLOSE_HOOKS
	#define __CLOSE_HOOKS() do { } while(0)
#endif
#define __RETURN_ERROR(_exp) do { int __ret = (_exp); if(__ret < 0) { __CLOSE_HOOKS(); return __ret; } } while(0)
#define __RETURN_ALWAYS(_exp) __CLOSE_HOOKS(); return (_exp)
#define __RETURN_ERROR_BREAK_EMPTY(_exp) {  int __ret = (_exp); if(__ret == -1) break; if(__ret < 0) { __CLOSE_HOOKS(); return __ret; } }
#define __RETURN_ERROR_BREAK_EMPTY_END(_exp) {  int __ret = (_exp); if(__ret == -1 || __ret == -3) break; if(__ret < 0) { __CLOSE_HOOKS(); return __ret; } }
#define __RETURN_ERROR_CANCEL_EMPTY(_exp) {  int __ret = (_exp); if(__ret == -1) { __CLOSE_HOOKS(); return 0; } if(__ret < 0) { __CLOSE_HOOKS(); return __ret; } }
#define __BREAK_ERROR(_exp) {  int __ret = (_exp); if(__ret < 0) break; }

/*
* Try read data from model.
* 
*  @param dataout Output data buffer to write window to. Output float[13,1].
*  @param dataout_time Output timestamps for dataout. Output float[2].
*  @return IPWIN_RET_SUCCESS (0) or IPWIN_RET_NODATA (-1), IPWIN_RET_ERROR (-2), IPWIN_RET_STREAMEND (-3)
*/
int MOVEMENT_HIA_dequeue(float *restrict dataout, float *restrict dataout_time) {    
    __RETURN_ERROR(fixwin_time_dequeue(_K4, dataout, 13, 10, dataout_time, false));
    return 0;
}

/*
* Try write data to model.
* 
*  @param datain Input features. Input float[3].
*  @param datain_time Input timestamps for datain. Input float[2].
*  @return IPWIN_RET_SUCCESS (0) or IPWIN_RET_NODATA (-1), IPWIN_RET_ERROR (-2), IPWIN_RET_STREAMEND (-3)
*/
int MOVEMENT_HIA_enqueue(const float *restrict datain, const float *restrict datain_time) {    
    stillness(datain, _K1);
    __RETURN_ERROR(fixwin_time_enqueue(_K4, _K1, datain_time, 2));
    return 0;
}

/*
* Closes and flushes streams, free any heap allocated memory.
* 
*/
void MOVEMENT_HIA_finalize(void) {    
}

/*
* Initializes buffers to initial state.
* 
*/
void MOVEMENT_HIA_init(void) {    
    fixwin_time_init(_K4, 4, 13);
}

static MOVEMENT_HIA_api_def _MOVEMENT_HIA_api_def = {
    .api_ver = 1,
    .id = {0x0c, 0x99, 0x90, 0xe3, 0xfd, 0x74, 0xd1, 0x47, 0x96, 0x8b, 0x07, 0x76, 0xc0, 0x06, 0xe9, 0x39},
    .api_type = MOVEMENT_HIA_API_TYPE_QUEUE_TIME,
    .prefix = "MOVEMENT_HIA_",
    .buffer_mem = {
        .size = 4,
        .peak_usage = 4,
    },
    .static_mem = {
        .size = 364,
        .peak_usage = 364,
    },
    .readonly_mem = {
        .size = 0,
        .peak_usage = 0,
    },
    .func_count = 4,
    .func_list = (MOVEMENT_HIA_func_def[]) {
        {
            .name = "MOVEMENT_HIA_dequeue",
            .description = "Try read data from model.",
            .fn_ptr = MOVEMENT_HIA_dequeue,
            .attrib = 3,
            .param_count = 2,
            .param_list = (MOVEMENT_HIA_param_def[]) {
                {
                    .name = "dataout",
                    .attrib = MOVEMENT_HIA_PARAM_OUTPUT,
                    .rank = 2,
                    .shape = (MOVEMENT_HIA_shape_dim[]) {
                        {
                            .name = "",
                            .size = 1,
                        },
                        {
                            .name = "",
                            .size = 13,
                        },
                    },
                    .count = 13,
                    .type_id = IMAGINET_TYPES_FLOAT32,
                    .frequency = 5,
                    .shift = 0,
                    .scale = 1,
                    .offset = 0,
                },
                {
                    .name = "dataout_time",
                    .attrib = MOVEMENT_HIA_PARAM_OUTPUT,
                    .rank = 1,
                    .shape = (MOVEMENT_HIA_shape_dim[]) {
                        {
                            .name = "",
                            .size = 2,
                        },
                    },
                    .count = 2,
                    .type_id = IMAGINET_TYPES_FLOAT32,
                    .frequency = NAN,
                    .shift = 0,
                    .scale = 1,
                    .offset = 0,
                },
            },
        },
        {
            .name = "MOVEMENT_HIA_enqueue",
            .description = "Try write data to model.",
            .fn_ptr = MOVEMENT_HIA_enqueue,
            .attrib = 3,
            .param_count = 2,
            .param_list = (MOVEMENT_HIA_param_def[]) {
                {
                    .name = "datain",
                    .attrib = MOVEMENT_HIA_PARAM_INPUT,
                    .rank = 1,
                    .shape = (MOVEMENT_HIA_shape_dim[]) {
                        {
                            .name = "test1",
                            .size = 3,
                            .labels = (label_text_t[]) { "X","Y","Z" },
                        },
                    },
                    .count = 3,
                    .type_id = IMAGINET_TYPES_FLOAT32,
                    .frequency = 50,
                    .shift = 0,
                    .scale = 1,
                    .offset = 0,
                },
                {
                    .name = "datain_time",
                    .attrib = MOVEMENT_HIA_PARAM_INPUT,
                    .rank = 1,
                    .shape = (MOVEMENT_HIA_shape_dim[]) {
                        {
                            .name = "",
                            .size = 2,
                        },
                    },
                    .count = 2,
                    .type_id = IMAGINET_TYPES_FLOAT32,
                    .frequency = NAN,
                    .shift = 0,
                    .scale = 1,
                    .offset = 0,
                },
            },
        },
        {
            .name = "MOVEMENT_HIA_finalize",
            .description = "Closes and flushes streams, free any heap allocated memory.",
            .fn_ptr = MOVEMENT_HIA_finalize,
            .attrib = 10,
            .param_count = 0,
            .param_list = (MOVEMENT_HIA_param_def[]) {
            },
        },
        {
            .name = "MOVEMENT_HIA_init",
            .description = "Initializes buffers to initial state.",
            .fn_ptr = MOVEMENT_HIA_init,
            .attrib = 6,
            .param_count = 0,
            .param_list = (MOVEMENT_HIA_param_def[]) {
            },
        },
    },
};

MOVEMENT_HIA_api_def *MOVEMENT_HIA_api(void) {
    return &_MOVEMENT_HIA_api_def;
}

