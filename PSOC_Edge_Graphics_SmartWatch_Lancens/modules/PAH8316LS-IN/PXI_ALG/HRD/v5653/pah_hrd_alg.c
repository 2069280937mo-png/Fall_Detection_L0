// c
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <inttypes.h>

#include "pah831x_config.h"
#include "pah831x_main.h"
#include "pah831x_comm.h"
// motion algorithm
//#include "hdppg_api.h"

#if defined(ENABLE_PXI_ALG_HRD)
#include "pah8series_api_c.h"
#endif

// 定义LOG_PRINT宏，用于兼容性
#ifndef LOG_PRINT
#include "alg_log_control.h"
#define LOG_PRINT(fmt, ...) ALG_LOG_INTERNAL("[HRD-ALG] " fmt, ##__VA_ARGS__)
#endif

// 添加FreeRTOS头文件支持
#include "FreeRTOS.h"
#include "task.h"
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
    void*                pxialg_buffer;
    pah8series_data_t    pxialg_data;
    bool                pxialg_has_init;
    uint64_t            last_report_time;
    uint8_t*             ppg_dac_data;


} main_hr_state_s;



static bool need_log_header = true;
static main_hr_state_s _state;

static float myHR =0.0f;
static int hr_trust_level = 0;
static int16_t grade = 0; 
//int8_t alg_ch[3]    = {2, 1, 0};
uint8_t pah8series_set_alg_ch_order(int8_t *alg_ch, int8_t ch_nr);

static uint8_t log_data_en_hrd=0;
/*============================================================================
STATIC FUNCTION PROTOTYPES
============================================================================*/


static void log_pah8series_data_header(uint32_t ch_num, uint32_t ir_ch_num, uint32_t g_sensor_mode);
static void log_pah8series_data(const pah8series_data_t *data);
static bool hr_algorithm_process(pah8series_data_t *pxialg_data, uint32_t ch_num);
static bool hr_algorithm_calculate(pah8series_data_t *pxialg_data, uint32_t ch_num);
#if defined(ENABLE_PXI_ALG_HRD)
static void algorithm_param_set(pah8series_param_idx_t param, float value);
#endif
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
    LOG_PRINT("PPG CH#, %" PRIu32 ", %d, %d, %" PRIu32 ", %" PRIu32 "\n", ch_num, 0, 0, ir_ch_num, g_sensor_mode);
}
static void log_pah8series_data(const pah8series_data_t *pxialg_data)
{
    int i = 0;
    uint32_t *ppg_data = (uint32_t *)pxialg_data->ppg_data;
    uint8_t *dac_data = _state.ppg_dac_data;
    int16_t *mems_data = pxialg_data->mems_data;
    int data_num = pxialg_data->nf_ppg_channel * pxialg_data->nf_ppg_per_channel;
    
    LOG_PRINT("Frame Count, %" PRIu8 " \n", pxialg_data->frame_count);
    printf("Time, %" PRIu32 " \n", pxialg_data->time);
    LOG_PRINT("PPG, %" PRIu8 ", %" PRIu32 ", ", pxialg_data->touch_flag, data_num);
    for (i = 0; i < data_num; ++i)
    {
        LOG_PRINT("%" PRIu32 ", ", *ppg_data);
        ppg_data++;
    }
    LOG_PRINT("\n");
    LOG_PRINT("MEMS, %" PRIu32 ", ", pxialg_data->nf_mems);
    for (i = 0; i < (pxialg_data->nf_mems * 3); ++i)
    {
        LOG_PRINT("%d, ", *mems_data);
        mems_data++;
    }
    LOG_PRINT("\n");
    LOG_PRINT("DAC, %" PRIu32 ", ", data_num);
    for (i = 0; i < data_num; ++i)
    {
        LOG_PRINT("%" PRIu8 ", ", *dac_data);
        dac_data++;
    }
    LOG_PRINT("\n");

}


bool  report_fifo_data_hr(
uint32_t ppg_timestamp,     
uint32_t time_period, 
uint32_t *ppg_data,
uint8_t *dac_data,
uint32_t ppg_size,
uint8_t ch_num,
int16_t *acc_data,
uint32_t acc_size, 
uint8_t *hr_out,
uint8_t *hr_trust_level_out,
uint8_t is_touched,
uint8_t log_data_en   
)
{
//    ALG_PRINT("time_period = %d  timestamp =%d \n", time_period , ppg_timestamp);
    log_data_en_hrd = log_data_en ;
    _state.pxialg_data.mems_data = acc_data ;
    _state.pxialg_data.nf_mems =   acc_size  ;
    _state.pxialg_data.touch_flag = is_touched<2 ? 1 : 0;
    _state.pxialg_data.time = time_period;
    _state.pxialg_data.ppg_data = (int32_t*)ppg_data;
 
    _state.pxialg_data.nf_ppg_channel = ch_num;
    _state.pxialg_data.nf_ppg_per_channel = ppg_size;
    ++_state.pxialg_data.frame_count;
    
    _state.ppg_dac_data = dac_data ;

    //if(is_touched)
    {
        hr_algorithm_process(&_state.pxialg_data, _state.pxialg_data.nf_ppg_channel);
        *hr_out = (uint8_t) myHR ;
        *hr_trust_level_out = hr_trust_level ;
    }
    return true ;

    
}

static bool hr_algorithm_process(pah8series_data_t *pxialg_data, uint32_t ch_num)
{
    if(log_data_en_hrd)
    {
        // log header
        if (need_log_header)
        {
            need_log_header = false;
            log_pah8series_data_header(ch_num, PPG_IR_CH_NUM, ALG_GSENSOR_MODE);
        }
        // log
        log_pah8series_data(&_state.pxialg_data);  
    }
    // hr
    
    hr_algorithm_calculate(&_state.pxialg_data, ch_num);


    return true;
}
static bool hr_algorithm_calculate(pah8series_data_t *pxialg_data, uint32_t ch_num)
{
    bool has_updated = false;
    int8_t alg_ch[3]    = {2, 1, 0};
#if defined(ENABLE_PXI_ALG_HRD)
    uint8_t ret = 0;
     // Initialize algorithm
    if (!_state.pxialg_has_init)
    {
        
        LOG_PRINT("VERSION= %" PRIu32 " \n\r", pah8series_version());
        int open_size = pah8series_query_open_size();
        _state.pxialg_buffer = malloc(open_size); 

        LOG_PRINT("open_size= %" PRIu32 " \n\r", open_size);
        ret = pah8series_open(_state.pxialg_buffer);
        if (ret != MSG_SUCCESS)
        {
            LOG_PRINT("pah8series_open fail \n\r");
            free(_state.pxialg_buffer);
            _state.pxialg_buffer = NULL;
            return -1.0;
        }

        //version = pah8series_version();
        algorithm_param_set(PAH8SERIES_PARAM_IDX_GSENSOR_MODE, ALG_GSENSOR_MODE);
        algorithm_param_set(PAH8SERIES_PARAM_IDX_PPG_CH_NUM, ch_num);
        algorithm_param_set(PAH8SERIES_PARAM_IDX_HAS_IR_CH, PPG_IR_CH_NUM);
        algorithm_param_set(PAH8SERIES_PARAM_IDX_SET_FLAG_LIMIT_HR_UB, 1); //v
        algorithm_param_set(PAH8SERIES_PARAM_IDX_SET_LIMIT_HR_UB, 220);//v
        algorithm_param_set(PAH8SERIES_PARAM_IDX_SET_FLAG_LIMIT_HR_LB, 1);//v
        algorithm_param_set(PAH8SERIES_PARAM_IDX_SET_LIMIT_HR_LB, 110);//vv
        algorithm_param_set(PAH8SERIES_PARAM_IDX_IS_8002, 0);
        algorithm_param_set(PAH8SERIES_PARAM_IDX_SET_FALG_INIT_HR_LBUB_BY_SIG_QUAL, 1);
        algorithm_param_set(PAH8SERIES_PARAM_IDX_SET_FLAG_PREDICTION_FEEDBACK, 1);
        algorithm_param_set(PAH8SERIES_PARAM_IDX_SET_FLAG_PREDICTION_SMOOTH, 1);
        algorithm_param_set(PAH8SERIES_PARAM_IDX_SET_SMOOTH_TRUST_LEVEL_TH, 1);
        algorithm_param_set(PAH8SERIES_PARAM_IDX_SET_FLAG_SUPPORT_FFT120, 0);
        algorithm_param_set(PAH8SERIES_PARAM_IDX_SET_IIR_LP_ALPHA_STATIC, 0.125f);
        algorithm_param_set(PAH8SERIES_PARAM_IDX_SET_IIR_LP_MOTION_TO_STATIC_COUNT, 6);
        algorithm_param_set(PAH8SERIES_PARAM_IDX_SET_FLAG_EN_CHANNEL_QUALITY, 1);

        _state.pxialg_has_init = true;
    }
    TickType_t raw_tick_cal_start = xTaskGetTickCount();
    uint32_t cal_start = (uint32_t)(raw_tick_cal_start * 1000 / configTICK_RATE_HZ);  // 转换为毫秒
    // Calculate Heart Rate
    ret = pah8series_entrance(pxialg_data);
    TickType_t raw_tick_cal_end = xTaskGetTickCount();
    uint32_t cal_end = (uint32_t)(raw_tick_cal_end * 1000 / configTICK_RATE_HZ);  // 转换为毫秒
   
    ALG_PRINT("hd_hr_cal_time = %" PRIu32 " \n", cal_end-cal_start);
    if (ret == MSG_HR_READY)
    {
        pah8series_get_hr(&myHR);
        pah8series_get_hr_trust_level(&hr_trust_level);
        pah8series_get_signal_grade(&grade);
        
        LOG_PRINT("myHR = %d, hr_trust_level = %d, grade = %d \n", (int)myHR, hr_trust_level, grade);
    
        has_updated = true;
    }
    else
    {
        switch (ret)
        {
            case MSG_SUCCESS:
                ALG_PRINT("Algorithm entrance success. \n");
                break;
            case MSG_ALG_NOT_OPEN:
                ALG_PRINT("Algorithm is not initialized. \n");
                break;
            case MSG_MEMS_LEN_TOO_SHORT:
                ALG_PRINT("MEMS data length is shorter than PPG data length. \n");
                break;
            case MSG_NO_TOUCH:
                ALG_PRINT("PPG is no touch. \n");
                break;
            case MSG_PPG_LEN_TOO_SHORT:
                ALG_PRINT("PPG data length is too short. \n");
                break;
            case MSG_FRAME_LOSS:
                ALG_PRINT("Frame count is not continuous. \n");
                break;
            default:
                ALG_PRINT("Algorithm unhandle error = %" PRIu8 " \n", ret);
                break;
        }
    } 
    
    

#endif // ENABLE_PXI_ALG_HRD
    return has_updated;
}

void hr_algorithm_close(void)
{
    
#if defined(ENABLE_PXI_ALG_HRD)
    if (_state.pxialg_has_init)
    {
        _state.pxialg_has_init = false;
        pah8series_close();
        free(_state.pxialg_buffer);
        LOG_PRINT("_state.pxialg_buffer = %p \n",(void*)_state.pxialg_buffer);
        need_log_header = true;
        myHR =0.0f;
        hr_trust_level = 0 ;
        _state.pxialg_data.frame_count = 0 ;
        LOG_PRINT("hr_algorithm_close \n");
    }
#endif // ENABLE_PXI_ALG_HRD
}
void hr_algorithm_init(void)
{
#if defined(ENABLE_PXI_ALG_HRD)
    if (_state.pxialg_has_init)
    {
        _state.pxialg_has_init = false;
        pah8series_close();
        free(_state.pxialg_buffer);
        need_log_header = true;
        myHR =0.0f;
        hr_trust_level = 0 ;
        _state.pxialg_data.frame_count = 0 ;
        LOG_PRINT("hr_algorithm_init \n");
    }
#endif // ENABLE_PXI_ALG_HRD
}
#if defined(ENABLE_PXI_ALG_HRD)
static void algorithm_param_set(pah8series_param_idx_t param, float value)
{
    pah8series_set_param(param, value);
     //LOG_PRINT("Param[%02d] = %f \n", param, value);
    LOG_PRINT("Param[%02d] = "LOG_FLOAT_MARKER" \n", param, LOG_FLOAT(value));
}
#endif // ENABLE_PXI_ALG_HRD




