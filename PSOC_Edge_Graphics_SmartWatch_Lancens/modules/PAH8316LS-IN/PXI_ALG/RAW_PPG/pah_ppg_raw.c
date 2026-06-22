// c
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "pah831x_config.h"
#include "pah831x_main.h"
#include "pah831x_comm.h"

#if defined(ENABLE_PXI_ALG_HRD)
#include "pah8series_api_c.h"
#endif

// 定义LOG_PRINT宏，用于兼容性
#ifndef LOG_PRINT
#include "alg_log_control.h"
#define LOG_PRINT(fmt, ...) ALG_LOG_INTERNAL("[RAW-PPG-ALG] " fmt, ##__VA_ARGS__)
#endif

#ifndef ENABLE_PXI_ALG_HRD
typedef struct {
    uint8_t                     frame_count;
    uint32_t                    time;
    uint8_t                     touch_flag;
    uint32_t                    nf_ppg_channel;
    uint32_t                    nf_ppg_per_channel;
    int32_t                     *ppg_data;
    uint32_t                    nf_mems;
    int16_t                     *mems_data;
} pah8series_data_t;
#endif

typedef struct
{
     // pxialg
    //void*                pxialg_buffer;
    pah8series_data_t    pxialg_data;
    bool                pxialg_has_init;
    uint64_t            last_report_time;
    uint8_t*             ppg_dac_data;
} main_hr_state_s;

static bool need_log_header = true;
static main_hr_state_s _state;

/*============================================================================
STATIC FUNCTION PROTOTYPES
============================================================================*/

static void log_pah8series_data_header(uint32_t ch_num, uint32_t ir_ch_num, uint32_t g_sensor_mode);
static void log_pah8series_data(const pah8series_data_t *data);
static bool Log_process(pah8series_data_t *pxialg_data, uint32_t ch_num);

static void log_pah8series_data_header(uint32_t ch_num, uint32_t ir_ch_num, uint32_t g_sensor_mode)
{
 //log pah8series data header
    // (1)Using total channel numbers;
    // (2)reserved;
    // (3)reserved;
    // (4)IR channel number;
    // (5)MEMS mode 0:2G, 1:4G, 2:8G
    //LOG_PRINT("PPG CH#, %d, %d, %d, %d, %d\n", ch_num, get_ppg_setting_version(), 0, ir_ch_num, g_sensor_mode);
    //LOG_PRINT("PPG CH#, %d, %d, %d, %d\n", ch_num, 0, ir_ch_num, g_sensor_mode);
    LOG_PRINT("PPG CH#, %d, %d, %d, %d, %d\n", ch_num, 0, 0, ir_ch_num, g_sensor_mode);
}
static void log_pah8series_data(const pah8series_data_t *pxialg_data)
{
    int i = 0;
    uint32_t *ppg_data = (uint32_t *)pxialg_data->ppg_data;
    
    uint8_t *dac_data = _state.ppg_dac_data;
    
    int16_t *mems_data = pxialg_data->mems_data;
    int data_num = pxialg_data->nf_ppg_channel * pxialg_data->nf_ppg_per_channel;
    
    LOG_PRINT("Frame Count, %d \n", pxialg_data->frame_count);
    LOG_PRINT("Time, %d \n", pxialg_data->time);
    LOG_PRINT("PPG, %d, %d, ", pxialg_data->touch_flag, data_num);
    for (i = 0; i < data_num; ++i)
    {
        LOG_PRINT("%d, ", *ppg_data);
        ppg_data++;
    }
    LOG_PRINT("\n");
    LOG_PRINT("MEMS, %d, ", pxialg_data->nf_mems);
    for (i = 0; i < (pxialg_data->nf_mems * 3); ++i)
    {
        LOG_PRINT("%d, ", *mems_data);
        mems_data++;
    }
    LOG_PRINT("\n");
    LOG_PRINT("DAC, %d, ", data_num);
    for (i = 0; i < data_num; ++i)
    {
        LOG_PRINT("%d, ", *dac_data);
        dac_data++;
    }
    LOG_PRINT("\n");

}


bool  report_ppg_fifo_data(
uint32_t ppg_timestamp,     
uint32_t time_period, 
uint32_t *ppg_data,
uint8_t *dac_data,
uint32_t ppg_size,
uint8_t ch_num,
int16_t *acc_data,
uint8_t acc_size, 
uint8_t is_touched  
)
{
//    ALG_PRINT("time_period = %d  timestamp =%d \n", time_period , ppg_timestamp);
    
    _state.pxialg_data.mems_data = acc_data ;
    _state.pxialg_data.nf_mems =   acc_size  ;
    _state.pxialg_data.touch_flag = is_touched<2 ? 1 : 0;
    _state.pxialg_data.time = time_period;
    _state.pxialg_data.ppg_data = (int32_t*)ppg_data;
    
    _state.pxialg_data.nf_ppg_channel = ch_num;
    _state.pxialg_data.nf_ppg_per_channel = ppg_size;
    ++_state.pxialg_data.frame_count;
    
    _state.ppg_dac_data = dac_data ;
    
    Log_process(&_state.pxialg_data, _state.pxialg_data.nf_ppg_channel);
    return true ;
}

static bool Log_process(pah8series_data_t *pxialg_data, uint32_t ch_num)
{
    // log header
    if (need_log_header)
    {
        need_log_header = false;
        log_pah8series_data_header(ch_num, PPG_IR_CH_NUM, ALG_GSENSOR_MODE);
    }
    // log
    log_pah8series_data(&_state.pxialg_data);  

    return true;
}

void raw_ppg_close(void)
{
    need_log_header = true;
    _state.pxialg_data.frame_count = 0 ;
    LOG_PRINT("raw_ppg_close \n");

}
void raw_ppg_init(void)
{
    need_log_header = true;
    _state.pxialg_data.frame_count = 0 ;
    LOG_PRINT("raw_ppg_init \n");
}
