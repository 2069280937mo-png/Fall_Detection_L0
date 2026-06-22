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

// SHR algorithm
#include "pxialg.h"

// 定义LOG_PRINT宏，用于兼容性
#ifndef LOG_PRINT
#include "alg_log_control.h"
#define LOG_PRINT(fmt, ...) ALG_LOG_INTERNAL("[SHRD-ALG] " fmt, ##__VA_ARGS__)
#endif

// 添加FreeRTOS头文件支持
#include "FreeRTOS.h"
#include "task.h"


//#include "pxialg.h"
#if defined(ENABLE_PXI_ALG_HRD)
#include "pah8series_api_c.h"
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
   void*                 pxialg_buffer_hr;
    pah8series_data_t    pxialg_data;
    bool                 pxialg_has_init;
    uint64_t             last_report_time;
    uint32_t             Expo_time[3];
    uint8_t              LEDDAC[3];
    alg_status_e         alg_status;
    uint8_t              Tuning;
    uint16_t             Touch_data;
    uint8_t*             ppg_dac_data;
} main_shrd_state_s;


static bool need_log_header = true;
//static shrd_info_t    _shrd_detect_item;
static main_shrd_state_s _state;


static float    myHR                    = 0.0f;
static float    hr_grader               = 0.0f;

static uint8_t last_hr_info_shrd = 0 ;
static uint8_t log_data_en_shrd  = 0 ;
static uint8_t alg_work_mode_shrd= 0 ;


/*============================================================================
STATIC FUNCTION PROTOTYPES
============================================================================*/

static void log_pah8series_data_header(uint32_t ch_num, uint32_t ir_ch_num, uint32_t g_sensor_mode);
static void log_pah8series_data(const pah8series_data_t *data);
static bool shrd_algorithm_process(pah8series_data_t *pxialg_data, uint32_t ch_num);
static uint8_t shrd_algorithm_calculate(pah8series_data_t *pxialg_data);


static void log_pah8series_data_header(uint32_t ch_num, uint32_t ir_ch_num, uint32_t g_sensor_mode)
{
    //log pah8series data header
    // (1)Using total channel numbers;
    // (2)reserved;
    // (3)reserved;
    // (4)IR channel number;
    // (5)MEMS mode 0:2G, 1:4G, 2:8G
    //LOG_PRINT("PPG CH#, %d, %d, %d, %d, %d\n", ch_num, get_ppg_setting_version(), 0, ir_ch_num, g_sensor_mode);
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
    LOG_PRINT("PPG, %d, %d, ", pxialg_data->touch_flag+alg_work_mode_shrd, data_num);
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

bool  report_fifo_data_shrd(
uint32_t ppg_timestamp,     
uint32_t time_period, 
uint32_t *ppg_data,
uint8_t *dac_data,
uint32_t ppg_size,
uint32_t ch_num,
int16_t *acc_data,
uint8_t acc_size, 
float *hr_out, 
float *hr_grader_out, 
uint8_t is_touched,
uint8_t log_data_en 
)
{
//    ALG_PRINT("time_period = %d  timestamp =%d \n", time_period , ppg_timestamp);
 
    log_data_en_shrd   =   log_data_en;

    
    _state.pxialg_data.mems_data = acc_data ;
    _state.pxialg_data.nf_mems =   acc_size  ;
    _state.pxialg_data.touch_flag = is_touched<2 ? 1 : 0;
    //_state.pxialg_data.touch_flag = is_touched;
    _state.pxialg_data.time = time_period;
    _state.pxialg_data.ppg_data = (int32_t*)ppg_data;
 
    _state.pxialg_data.nf_ppg_channel = ch_num;
    _state.pxialg_data.nf_ppg_per_channel = ppg_size;
    ++_state.pxialg_data.frame_count;

    _state.ppg_dac_data = dac_data ;
    
    shrd_algorithm_process(&_state.pxialg_data, _state.pxialg_data.nf_ppg_channel);
    
    *hr_out        = myHR ;
    *hr_grader_out  = hr_grader ;
    return true ;

    
}

static bool shrd_algorithm_process(pah8series_data_t *pxialg_data, uint32_t ch_num)
{
    
    if(log_data_en_shrd)
    {
        // log header
        if (need_log_header)
        {
            need_log_header = false;
            log_pah8series_data_header(ch_num, PPG_IR_CH_NUM, ALG_GSENSOR_MODE);
        }
        
        log_pah8series_data(&_state.pxialg_data);
    }
	if(_state.pxialg_data.touch_flag)
    {
		shrd_algorithm_calculate(&_state.pxialg_data);
	}
    
    return true;        
}


static uint8_t shrd_algorithm_calculate(pah8series_data_t *pxialg_data)
{
    
    int     i    ;

   
    uint8_t ret_value = 0;
    uint8_t ready_flag = 0;

#if defined(ENABLE_PXI_ALG_SHRD)
    // Initialize algorithm
    if (!_state.pxialg_has_init)
    {
        int32_t version     = 0;
        int     buffer_size = 0;
        
             
        /// static  Hr
        version = PxiAlg_Version();
        LOG_PRINT("HR_Version = %d \r\n", version);		
         
        uint32_t Query_Mem_Size = PxiAlg_Query_Mem_Size();
        LOG_PRINT("HR_Mem_Size = %d \r\n", Query_Mem_Size);
            
        _state.pxialg_buffer_hr = malloc(Query_Mem_Size);
             
                
        if (!PxiAlg_Open_Mem(_state.pxialg_buffer_hr))
        {
            LOG_PRINT("PxiAlg_Open_Mem fail \n\r");
            return -1.0;
        }
                    
        PxiAlg_SetQualityThreshold(0.35f); 
        PxiAlg_SetHRSmoothWeight(0.9f); 
        PxiAlg_SetProcWindow(5.0f, 5.0f); 
        PxiAlg_SetTimeoutLength(30.0f);
        PxiAlg_SetMemsScale(0);		      //MEMS 2/4/8/16G : 0/1/2/3
        PxiAlg_SetSkipSampleNum(10); 
        PxiAlg_SetMemsScaleBase(1, 0);	//MEMS 2/4/8/16G : 0/1/2/3
        PxiAlg_SetForceOutputLink(15, 90, 60, 1, 0.9f); 
        //PxiAlg_SetNormalOutput(200, 40, 1); 
        PxiAlg_SetForceRipple(3, 1); 
        //PxiAlg_SetForceOutput(30, 120, 45);
        //PxiAlg_SetForceOutputTime(10);
        
        if(_state.pxialg_data.nf_ppg_channel==5)
        {
            PxiAlg_SetPackage(0, 1);
        }else if(_state.pxialg_data.nf_ppg_channel==4)
        {
            PxiAlg_SetPackage(2, 1);
        }
        //_state.pxialg_data.frame_count=0;
        myHR = 0 ;
        hr_grader = 0 ;
        _state.pxialg_has_init = true;
    }
    //log_printf("frame_count =  %d  \n",frame_number);	


       // PxiAlg_Process(ppg_raw, MEMS_Data);
    TickType_t raw_tick_count_s = xTaskGetTickCount();
    uint32_t time_s = (uint32_t)(raw_tick_count_s * 1000 / configTICK_RATE_HZ);  // 转换为毫秒
    ret_value = PxiAlg_Entrance(pxialg_data);
    TickType_t raw_tick_count_e = xTaskGetTickCount();
    uint32_t time_e = (uint32_t)(raw_tick_count_e * 1000 / configTICK_RATE_HZ);  // 转换为毫秒

    uint32_t time_diff=time_e-time_s;
    LOG_PRINT("hr process-time = %d \n",time_diff);

    //if( ret_value == FLAG_DATA_READY) 
    if(PxiAlg_GetHrUpdateFlag())
    {
        PxiAlg_HrGet(&myHR);
        ready_flag = PxiAlg_GetReadyFlag();
        PxiAlg_GetSigGrade(&hr_grader);      
    }
    LOG_PRINT("myHR = "LOG_FLOAT_MARKER" ",LOG_FLOAT(myHR));
    LOG_PRINT(",grade = "LOG_FLOAT_MARKER" \n",LOG_FLOAT(hr_grader));
 

#endif
    
    return true;
}





void shrd_algorithm_close(void)
{
 #if defined(ENABLE_PXI_ALG_SHRD)
    if (_state.pxialg_has_init)
    {
        _state.pxialg_has_init = false;
        need_log_header = true;
        _state.pxialg_data.frame_count=0;

        PxiAlg_Close();

        free(_state.pxialg_buffer_hr);

        LOG_PRINT("shrd_algorithm_close\n");

    }
#endif // ENABLE_PXI_ALG_SHRD
}   

void shrd_algorithm_init(void)
{
    #if defined(ENABLE_PXI_ALG_SHRD)
    
    memset(&_state, 0, sizeof(_state));
    TickType_t raw_tick_count = xTaskGetTickCount();
    _state.last_report_time = (uint64_t)(raw_tick_count * 1000 / configTICK_RATE_HZ);  // 转换为毫秒
    LOG_PRINT("_state.last_report_time = %d \n", _state.last_report_time);
    PxiAlg_Close();
    free(_state.pxialg_buffer_hr);

    _state.pxialg_data.frame_count=0;
    need_log_header = true;
#endif // ENABLE_PXI_ALG_SHRD
}

