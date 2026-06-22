#pragma once
/**
 * Copyright (c) 2022 PixArt Imaging Inc.
 * All Rights Reserved.
 * Confidential and Proprietary - PixArt Imaging Inc.
 **/
#include "pah831x_define.h"
#include "pah831x_config.h"

#include "pah_plat.h"
#include "pah_reg.h"
#include "pah_ret.h"

//============================================================================
// Terminology
//============================================================================
/**
 *
 * [data]: channel data.
 * [data_size]: the size in bytes of [data].
 * [data_num]: the number of [data]
 * Ex: ch_num=2, data_size=5
 * |----------------------------------|----------------------------------|-------
 * |             data(ch0)            |          data(ch1)               |   ...
 * |----------------------------------|----------------------------------|-------
 * | byte | byte | byte | byte | byte | byte | byte | byte | byte | byte |   ...
 * |----------------------------------|----------------------------------|-------
 *
 *
 * [sample]: combination of one or more [data] at a point in time.
 * [ch_num]: the number of channel per [sample].
 * Ex: ch_num=2,
 * |-----------------------|-----------------------|-----------------------|-
 * |       sample(0)       |       sample(1)       |       sample(2)       |
 * |-----------------------|-----------------------|-----------------------|-
 * | data(ch0) | data(ch1) | data(ch0) | data(ch1) | data(ch0) | data(ch1) |
 * |-----------------------|-----------------------|-----------------------|-
 *
 *
 * [sample_num]: the number of [sample]
 * [sample_rate]: [sample_num] per second
 * Ex: sample_rate=20Hz
 * |-------------|-------------|-------------|-------------|-------------|-
 * |  time=50ms  |  time=100ms |  time=150ms |  time=200ms |  time=250ms |
 * |-------------|-------------|-------------|-------------|-------------|-
 * |  sample(0)  |  sample(1)  |  sample(2)  |  sample(3)  |  sample(4)  |
 * |-----------------------------------------|---------------------------|-
 *                                           v                           v
 *                                     sample_num=3                sample_num=5
 *
 *
 * [watermark]: Sensors trigger an interrupt signal when [sample_num] in FIFO
 *              reaches the number of watermark.
 * Ex: watermark=3
 * |-----------------------------------|-----------------------------------|-
 * | sample(0) | sample(1) | sample(2) | sample(0) | sample(1) | sample(2) |
 * |-----------------------------------|-----------------------------------|-
 *                                     v                                   v
 *                                 interrupt                           interrupt
 *
 **/

//============================================================================
// Preprocessor
//============================================================================
#if defined (__CC_ARM)
#pragma anon_unions
#endif

//============================================================================
// Public definition
//============================================================================
typedef void (*pah831x_read_fifo_cb)(void *user_data, uint8_t *fifo, uint16_t data_count, float read_bytes_ratio);

typedef enum
{
    // When enabling PPG, the driver turns on LED instantly
    PAH831X_PPG_LED_ON_INSTANTLY = 0,

    // When enabling PPG, the driver does not turn on LED.
    // and turn on LED once the first touch has been detected.
    PAH831X_PPG_LED_ON_DEFERRED,
} pah831x_ppg_led_on;

typedef enum
{
    PAH831X_CH__PPG_A1,
    PAH831X_CH__PPG_A2,
    PAH831X_CH__PPG_B1,
    PAH831X_CH__PPG_B2,
    PAH831X_CH__PPG_C1,
    PAH831X_CH__PPG_C2,
    PAH831X_CH__PPG_D1,
    PAH831X_CH__PPG_D2,
    PAH831X_CH__PPG_E1,
    PAH831X_CH__PPG_E2,
    PAH831X_CH__PPG_F1,
    PAH831X_CH__PPG_F2,
    PAH831X_CH__PPG_NUM,
    PAH831X_CH__ECG = PAH831X_CH__PPG_NUM,

    PAH831X_CH__NUM,
} pah831x_ch;

typedef enum
{
    PAH831X_VERIFY_REG_ARR_RET__SUCCESS,

    PAH831X_VERIFY_REG_ARR_RET__MISS_PPG1_F_ENH,

    PAH831X_VERIFY_REG_ARR_RET__PPG_MISS_REPORT_PERIOD,
    PAH831X_VERIFY_REG_ARR_RET__PPG_MISS_CH_ENH,
    PAH831X_VERIFY_REG_ARR_RET__PPG_INVALID_SAMPLE_RATE,
    PAH831X_VERIFY_REG_ARR_RET__PPG_INVALID_CH_NUM,
    PAH831X_VERIFY_REG_ARR_RET__PPG_FRAME_PERIOD_CAL_FAIL,
    PAH831X_VERIFY_REG_ARR_RET__PPG_FRAME_PERIOD_EXCEED,

    PAH831X_VERIFY_REG_ARR_RET__ECG_MISS_REPORT_PERIOD,
    PAH831X_VERIFY_REG_ARR_RET__ECG_MISS_CH_ENH,
    PAH831X_VERIFY_REG_ARR_RET__ECG_REDUNDANT_REG,
    PAH831X_VERIFY_REG_ARR_RET__ECG_INVALID_SAMPLE_RATE,
    PAH831X_VERIFY_REG_ARR_RET__ECG_INVALID_CH_NUM,

    PAH831X_VERIFY_REG_ARR_RET__ECG_PPG_NOT_DIVISIBLE,
} pah831x_verify_reg_arr_ret;

typedef struct
{
    pah_reg_arr init;
    pah_reg_arr init_cal_1;
    pah_reg_arr deinit; // optional
} pah831x_init_reg_setting;

typedef union
{
    struct
    {
        uint32_t lod_inp_h_state : 1;
        uint32_t lod_inp_l_state : 1;
        uint32_t lod_inm_h_state : 1;
        uint32_t lod_inm_l_state : 1;
        uint32_t lod_rld_h_state : 1;
        uint32_t lod_rld_l_state : 1;
        uint32_t reserve_06 : 1;
        uint32_t reserve_07 : 1;

        uint32_t notouch_detect : 1;
        uint32_t overflow : 1;
        uint32_t touch_detect : 1;
        uint32_t fifo_ready : 1;
        uint32_t touch_flag : 1;
        uint32_t reserve_15 : 1;
        uint32_t reserve_16 : 1;
        uint32_t reserve_17 : 1;
    };
    uint8_t data[2];
    uint16_t value;
} pah831x_int_flag;
#define PAH831X_HAS_FIFO_INT(int_flag)      (int_flag.fifo_ready)
#define PAH831X_HAS_TOUCH_INT(int_flag)     (int_flag.notouch_detect || int_flag.touch_detect)

typedef struct
{
    bool has_data[PAH831X_CH__PPG_NUM];
    uint32_t data[PAH831X_CH__PPG_NUM];
    uint8_t dac[PAH831X_CH__PPG_NUM];
} pah831x_ppg_sample;

typedef struct
{
    int32_t data;
    uint8_t tag;
} pah831x_ecg_sample;

//============================================================================
// Private definition
//============================================================================
typedef struct
{
    pah831x_init_reg_setting init_reg_setting;
    pah831x_ppg_led_on ppg_led_on;
    uint32_t batch_period_ms;
    bool enable_ecg_polar_switch;
} pah831x_setting;

typedef struct
{
    float sample_rate;
    uint16_t watermark;
    uint16_t sample_data_count;
    uint8_t ch_num;
} pah831x_ppg;

typedef struct
{
    float sample_rate;
    uint16_t watermark;
    uint16_t frame_num;
    uint16_t sample_data_count;
    uint8_t gain;
    bool enabled;
} pah831x_ecg;

typedef struct
{
    pah831x_setting setting;
    pah831x_ppg ppg;
    pah831x_ecg ecg;
    pah831x_int_flag int_flag;
    pah_plat plat;

    uint16_t fifo_watermark;
    uint16_t sample_data_count;

    uint8_t ppg_led[PAH831X_CH__PPG_NUM];

    bool is_started;
    bool is_ppg_led_on;
    bool fifo_clock_enabled;
    bool has_int_flag;
    uint16_t touch_value ;
    bool touch_flag ; 
    
    bool ir_r_led_switch_enable  ;
    bool ir_r_led_switch_status ;
    bool ir_r_led_switch_new_status ;
    
    uint8_t afe_gain_flag;
//    bool channel_f_touch_en_bit ;
} pah831x;

//============================================================================
// Public function
//============================================================================
#ifdef __cplusplus
extern  "C" {
#endif

// Default
uint16_t    pah831x_default_i2c_slave_addr(void);

// Init
void        pah831x_init(pah831x *state, const pah_plat *plat, const pah831x_init_reg_setting *init_reg_setting);
void        pah831x_deinit(pah831x *state);

// Optional config (Set for next start)
void        pah831x_set_ppg_led_on(pah831x *state, pah831x_ppg_led_on ppg_led_on);
void        pah831x_set_batch_period(pah831x *state, uint32_t batch_period_ms);
void        pah831x_set_ecg_polar_switch(pah831x *state, bool enable_ecg_polar_switch);

// Power
pah_ret     pah831x_soft_reset(pah831x *state);
pah_ret     pah831x_power_off(pah831x *state);

// Start_1
// reg_arr can be NULL
pah_ret     pah831x_start(pah831x *state, const pah_reg_arr *reg_arr);

// Start_2
// ppg_reg_arr or ecg_reg_arr can be NULL
pah_ret     pah831x_start_2(pah831x *state, const pah_reg_arr *ppg_reg_arr, const pah_reg_arr *ecg_reg_arr);

// Basic verification
pah_ret     pah831x_verify_product_id(pah831x *state, uint16_t *product_id);
pah_ret     pah831x_hal_verify_product_id(pah_plat *plat, uint16_t *product_id);
pah_ret     pah831x_hal_soft_reset(pah_plat *plat);
pah_ret     pah831x_hal_power_down(pah_plat *plat);

// PPG/ECG
pah_ret     pah831x_reset_batch_period(pah831x *state, uint32_t batch_period_ms);
uint32_t    pah831x_get_batch_period(pah831x *state);
uint32_t    pah831x_get_max_batch_period(pah831x *state);
uint16_t    pah831x_get_fifo_watermark(pah831x *state);
size_t      pah831x_get_sample_size(pah831x *state);
bool        pah831x_get_ppg_is_enabled(pah831x *state);
float       pah831x_get_ppg_sample_rate(pah831x *state);
uint16_t    pah831x_get_ppg_watermark(pah831x *state);
uint16_t    pah831x_get_max_ppg_watermark(void);
uint8_t     pah831x_get_ppg_ch_num(pah831x *state);
bool        pah831x_get_ecg_is_enabled(pah831x *state);
float       pah831x_get_ecg_sample_rate(pah831x *state);
uint16_t    pah831x_get_ecg_watermark(pah831x *state);
uint16_t    pah831x_get_ecg_frame_num(pah831x *state);
uint8_t     pah831x_get_ecg_gain(pah831x *state);
uint16_t    pah831x_get_max_ecg_watermark(void);

// Task
pah_ret     pah831x_read_int_flag(pah831x *state, pah831x_int_flag *int_flag);

// 注释掉重复声明，使用pah831x_comm.h中的声明
// pah_plat*   pah831x_get_plat_ptr(void);
uint16_t    pah831x_read_fifo_data_count(pah831x *state);
void        pah831x_deduce_sample_num(pah831x *state, uint16_t data_count, uint16_t *sample_num, uint16_t *ppg_sample_num, uint16_t *ecg_sample_num);
pah_ret     pah831x_read_fifo(pah831x *state, uint8_t *buffer, size_t buffer_size, uint16_t data_count, pah831x_read_fifo_cb read_fifo_cb, void *user_data);
pah_ret     pah831x_read_touch_flag(pah831x *state, bool *touch_flag);
pah_ret     pah831x_read_touch_value(pah831x *state, uint16_t *touch_value);
pah_ret     pah831x_polling_fifo_begin(pah831x *state);
pah_ret     pah831x_manual_read_fifo_begin(pah831x *state);
pah_ret     pah831x_manual_read_fifo(pah831x *state, uint8_t *buffer, size_t read_size);
pah_ret     pah831x_manual_read_fifo_end(pah831x *state);
pah_ret     pah831x_task(pah831x *state);

// Helper
void        pah831x_extract_sample_num(const uint8_t *fifo, uint16_t data_count, uint16_t *ppg_sample_num, uint16_t *ecg_sample_num);
void        pah831x_extract_ppg_sample(const uint8_t *fifo, uint16_t data_count, uint16_t sample_index, pah831x_ppg_sample *ppg_sample);
void        pah831x_extract_ecg_sample(const uint8_t *fifo, uint16_t data_count, uint16_t sample_index, pah831x_ecg_sample *ecg_sample);

float       pah831x_extract_ppg_sample_rate(const pah_reg_arr *reg_arr);
float       pah831x_extract_ecg_sample_rate(const pah_reg_arr *reg_arr);

float       pah831x_ecg_to_adc(pah831x *state, int32_t data);

// Verify
pah831x_verify_reg_arr_ret pah831x_verify_reg_arr_start(pah831x *state, const pah_reg_arr *reg_arr);
pah831x_verify_reg_arr_ret pah831x_verify_reg_arr_start_2(pah831x *state, const pah_reg_arr *ppg_reg_arr, const pah_reg_arr *ecg_reg_arr);
pah831x_verify_reg_arr_ret pah831x_verify_ppg_reg_arr(pah831x *state, const pah_reg_arr *ppg_reg_arr);
pah831x_verify_reg_arr_ret pah831x_verify_ecg_reg_arr(pah831x *state, const pah_reg_arr *ecg_reg_arr);

//ADC Data
pah_ret pah831x_extract_PPG_ADC(uint16_t* adc_buf);

pah_ret pah831x_update_ch_a_1000k(void);
pah_ret pah831x_update_ch_a_150k(void);

pah_ret pah831x_update_ch_a_75k(void);
pah_ret pah831x_update_ch_a_350k_low(void);

pah_ret pah831x_update_hrd_ch_gain(uint16_t adc_data);


pah_ret pah831x_ir_r_led_control(uint8_t enable);

#ifdef __cplusplus
}
#endif

