// c
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

//#include "main.h"
#include "pah831x_comm.h"
#include "pah831x_config.h"
#include "pah831x_main.h"
#include "pah_hrv_alg.h"
// Platform support
//#include "pxi_nrf_debug_print.h"
// HRV algorithm
//#include "pxialg_hrv.h"
#include "pxialg_hrv_v3.h"

// 定义LOG_PRINT宏，用于兼容性
#ifndef LOG_PRINT
#include "alg_log_control.h"
#define LOG_PRINT(fmt, ...) ALG_LOG_INTERNAL("[HRV-ALG] " fmt, ##__VA_ARGS__)
#endif
typedef struct
{
     // pxialg
    void*                pxialg_buffer;
    pah8series_data_t      pxialg_data;
    bool                pxialg_has_init;
    uint64_t            last_report_time;
	uint8_t*             ppg_dac_data;
} main_hrv_state_s;

typedef struct
{
    void            *pBuffer;
    float           collect_duration;
    uint8_t         has_got_sdnn;
    uint8_t         has_time_out;
} hrv_state_s;

#define HRV_ENABLE_LHR            1

#define HRV_SAMPLING_RATE        25//20

#define HRV_COLLECTION_SECONDS  180    // HRV measure seconds

static main_hrv_state_s _state;
static hrv_state_s _hrv_state;
static bool need_log_header = true;

static uint32_t  duration_total=0;

static float SDNN        = 0.0f;
static float RMSSD       = 0;
static uint8_t HRAvg     = 0;
static float SQ_SDNN     = 0.0f;
static uint8_t AnomalyFlag=0;
static uint8_t  SDNN_ReadyFlag  = 0;

static uint8_t log_data_en_hrv= 0 ;
static uint8_t sample_rate_hrv= 0 ;

static float    rri           =  0.0f  ;
static float    rri_time_point=  0.0f  ;
static int      rri_confidence=  0     ;

/*============================================================================
STATIC FUNCTION PROTOTYPES
============================================================================*/


static void log_pah8series_data_header(uint32_t ch_num, uint32_t ir_ch_num, uint32_t g_sensor_mode);
static void log_pah8series_data(const pah8series_data_t *data);
//static void pah8116_ae_info_check(pah8series_data_t *pxialg_data, bool Tuning);        //V2.5
static bool hrv_algorithm_calculate(pah8series_data_t *pxialg_data, uint32_t ch_num);
static bool hrv_algorithm_process(pah8series_data_t *pxialg_data, uint32_t ch_num);	
static uint8_t run_hrv_pxialg(uint32_t duration, const uint32_t* ppg_data, uint32_t ppg_count_per_ch, uint32_t ppg_ch_num, uint8_t touch_flag);

static void log_pah8series_data_header(uint32_t ch_num, uint32_t ir_ch_num, uint32_t g_sensor_mode)
{
    //log pah8series data header
    // (1)Using total channel numbers;
    // (2)reserved;
    // (3)reserved;
    // (4)IR channel number;
    // (5)MEMS mode 0:2G, 1:4G, 2:8G
    //LOG_PRINT("PPG CH#, %d, %d, %d, %d, %d\n", ch_num, SETTING_VERSION, 0, ir_ch_num, g_sensor_mode);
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


bool  report_fifo_data_hrv(
uint32_t ppg_timestamp,     
uint32_t time_period, 
uint32_t *ppg_data,
uint8_t *dac_data,
uint8_t ppg_size,
uint8_t ch_num,
int16_t *acc_data,
uint8_t acc_size,
float *SDNN_out,
uint8_t *HR_out,
float *SDNN_singal_quality_out,
uint8_t  *AnomalyFlag_out,    
uint8_t *got_sdnn,
uint8_t *got_time_out,
uint8_t is_touched  ,
uint8_t log_data_en,
uint8_t sampling_rate
)
{
//    ALG_PRINT("time_period = %d  timestamp =%d \n", time_period , ppg_timestamp);
    log_data_en_hrv   =   log_data_en;
	sample_rate_hrv   =   sampling_rate ;
	LOG_PRINT("is_touched = %d\n",is_touched);
    _state.pxialg_data.mems_data = acc_data ;
    _state.pxialg_data.nf_mems =   acc_size  ;
    _state.pxialg_data.touch_flag = is_touched<2 ? 1 : 0;
    _state.pxialg_data.time = time_period;
    _state.pxialg_data.ppg_data = (int32_t*)ppg_data;
	
	_state.ppg_dac_data = dac_data ;
 
    _state.pxialg_data.nf_ppg_channel = ch_num;
    _state.pxialg_data.nf_ppg_per_channel = ppg_size;
    ++_state.pxialg_data.frame_count;
//    ALG_PRINT("_state.pxialg_data.time = %d  timestamp =%d \n", _state.pxialg_data.time , ppg_timestamp);
    hrv_algorithm_process(&_state.pxialg_data, _state.pxialg_data.nf_ppg_channel);
    *SDNN_out               = SDNN ;
    *HR_out                 = HRAvg ;
    *SDNN_singal_quality_out= SQ_SDNN;
    *got_sdnn               = _hrv_state.has_got_sdnn;
    *got_time_out           = _hrv_state.has_time_out;
    *AnomalyFlag_out        = AnomalyFlag;
    return true ;

    
}

static bool hrv_algorithm_process(pah8series_data_t *pxialg_data, uint32_t ch_num)
{
    if(log_data_en_hrv)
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
    // hrv
    if(_state.pxialg_data.touch_flag)
    {
        hrv_algorithm_calculate(&_state.pxialg_data, ch_num);
    }else
	{
		hrv_algorithm_close();
	}
    return true;
    
    
}
static bool hrv_algorithm_calculate(pah8series_data_t *pxialg_data, uint32_t ch_num)
{
 bool has_updated = false;
    
#if defined(ENABLE_PXI_ALG_HRV)
    //uint8_t ret = 0;
    // Algorithm support only data length >= 10
    if (pxialg_data->nf_ppg_per_channel < 10)
    {
        LOG_PRINT("hrv_algorithm_calculate(). fifo_data_num_per_ch = %d, is not enough to run algorithm \n", pxialg_data->nf_ppg_per_channel);
        return false;
    }
    // Initialize algorithm
    if (!_state.pxialg_has_init)
    {
        int buffer_size = 0;

        //memset(&_sdnn_state, 0, sizeof(_sdnn_state));
        memset(&_hrv_state, 0, sizeof(_hrv_state));
        LOG_PRINT("HHRVGetVersion() = %d \n", HHRVGetVersion());

        //buffer_size = HRVGetMemorySize(HRV_ENABLE_LHR, HRV_COLLECTION_SECONDS, HRV_SAMPLING_RATE);
        buffer_size = RESPGetMemorySize(HRV_ENABLE_LHR,0, HRV_COLLECTION_SECONDS, HRV_SAMPLING_RATE);
        LOG_PRINT("HRVGetMemorySize(), open_size = %d \n", buffer_size);

        if (!buffer_size)
        {
            LOG_PRINT("HRVGetMemorySize(), failed to get memory size \n");
            return 0;
        }
#ifdef _ALGO_NON_USE_HEAP_SIZE
        //ASSERT(sizeof(pah_alg_buffer)>=buffer_size);
		if (sizeof(pah_alg_buffer)>=buffer_size)
		{
		    memset(pah_alg_buffer,0x00,sizeof(pah_alg_buffer));
            _hrv_state.pBuffer = pah_alg_buffer;
		}else
		{
			ALG_PRINT("HRV_buffer_size_not enough \n");
			return false;
		}
        
#else
        _hrv_state.pBuffer = (uint8_t*)malloc(buffer_size);
#endif
        if (!_hrv_state.pBuffer)
        {
            LOG_PRINT("Out of memory \n");
            return 0;
        }

        if (!HHRVOpen(_hrv_state.pBuffer))
        {
            LOG_PRINT("HRVOpen() failed. \n");
#ifndef _ALGO_NON_USE_HEAP_SIZE
            free(_hrv_state.pBuffer);
            _hrv_state.pBuffer = NULL;
#endif
            return 0;
        }
        HHRVSetRRIQualityMode(1);
        HHRVSetMemsScale(3);
        
        duration_total=0;
        SDNN_ReadyFlag = 0 ;
        _state.pxialg_has_init = true;
    }

    // Calculate HRV
    run_hrv_pxialg(pxialg_data->time, (const uint32_t*)pxialg_data->ppg_data, pxialg_data->nf_ppg_per_channel, pxialg_data->nf_ppg_channel, pxialg_data->touch_flag);
        
#endif // ENABLE_PXI_ALG_HRV
    
    return has_updated;    
}


static uint8_t run_hrv_pxialg(uint32_t duration, const uint32_t* ppg_data, uint32_t ppg_count_per_ch_in, uint32_t ppg_ch_num_in, uint8_t touch_flag)
{
    uint32_t i = 0;
    uint32_t green1_index = 0, green2_index = 0;
	
	uint32_t ppg_count_per_ch = 0 ; 
	uint32_t ppg_ch_num  = 0 ; 
    float  duration_new=0;
	
	if((sample_rate_hrv==50)&&(ppg_ch_num_in==1))
	{
		ppg_ch_num=2;
		ppg_count_per_ch = ppg_count_per_ch_in/2 ;
	}else
	{
		ppg_ch_num=ppg_ch_num_in;
		ppg_count_per_ch = ppg_count_per_ch_in ;
	}
    
    if (_hrv_state.has_got_sdnn)
        return 1;

    if (ppg_ch_num == 2)
    {
        green1_index = 0;
        green2_index = 1;
    }else if ((ppg_ch_num == 1)||(ppg_ch_num == 3))
    {
        green1_index = 0;
        green2_index = 0;
    }else
    {
        LOG_PRINT("Not support ppg_ch_num = %d \n", ppg_ch_num);
        return 0;
    }

    duration_new = (float)duration;
	float timeInterval =duration_new / ppg_count_per_ch;
   //LOG_PRINT("timeInterval = "LOG_FLOAT_MARKER"  \n",LOG_FLOAT(timeInterval));

	for (i = 0; i < ppg_count_per_ch; ++i)
    {
        uint32_t green1 = ppg_data[i * ppg_ch_num + green1_index];
        uint32_t green2 = ppg_data[i * ppg_ch_num + green2_index];
        float raw_data = (float)green1 + (float) green2;
        // If using Interrupt mode call this API
        //HRVSetDiffTime(timeInterval,1);
              
        //HRVProcess(touch_flag, raw_data);
        HHRVProcess(touch_flag, raw_data, timeInterval);
        if (HHRVGetOnlineRRIReportFlag() == 1) 
        {
            rri = HHRVGetOnlineRRI();
            rri_time_point = HHRVGetOnlineRRITimePoint();
            LOG_PRINT("rri = %d,  rri_confidence_level= %d,  rri_time_point = %d, \n", (int)rri,rri_confidence,(int)rri_time_point);                 
        }    
        duration_total+=timeInterval;
        if((SDNN_ReadyFlag==0)&&(HHRVGetReadyFlag()==1))
        {
            SDNN_ReadyFlag = 1 ;
        }
        //if((duration_total>25000)&&(!HHRVGetReadyFlag()))
        if((duration_total>25000)&&(SDNN_ReadyFlag==0))      
                {
            LOG_PRINT("PPG Raw data is too Weak\r\n");
            LOG_PRINT("TEST Stop\r\n");
            hrv_algorithm_close();
            _hrv_state.has_time_out = 1;
            return 1;
        }    
              
                         
        if(SDNN_ReadyFlag  == 1 || HHRVGetReadyFlag())
        {
            SDNN_ReadyFlag=1;
            _hrv_state.collect_duration += timeInterval;
            //LOG_PRINT("collect_duration = %d \n", (int)_hrv_state.collect_duration);

            if(_hrv_state.collect_duration > (HRV_COLLECTION_SECONDS * 1000))
            {
                float SDNN  = 0;
                int   HRAvg = 0;
                HRAvg = HHRVGetHRAvg();
            
                SDNN = HHRVGetSDNN();
                RMSSD = HHRVGetRMSSD();
                float HRV_Quality=HHRVGetRRIQuality();
                LOG_PRINT("HRAvg = %d  ,SDNN = "LOG_FLOAT_MARKER"  ,HRV_Quality = "LOG_FLOAT_MARKER"  \n", HRAvg , LOG_FLOAT(SDNN),LOG_FLOAT(HRV_Quality));

                if(HRV_Quality>0.4f)
                {
                     LOG_PRINT("HRV_Quality Good\n");
                }
                else
                {
                    LOG_PRINT("HRV_Quality Weak\n");
                }

                hrv_algorithm_close();
                _hrv_state.has_got_sdnn = 1;
                return 1;
            }
        }    
    }
    LOG_PRINT("total_duration = %d \n",duration_total);

    LOG_PRINT("Ready = %d\r\n", SDNN_ReadyFlag);
    LOG_PRINT("collect_duration = %d \n", (int)_hrv_state.collect_duration);
    
    return 1;
}





void hrv_algorithm_close(void)
{
    
#if defined(ENABLE_PXI_ALG_HRV)
    HHRVClose();
#ifndef _ALGO_NON_USE_HEAP_SIZE	
    if (_hrv_state.pBuffer)
    {
        free(_hrv_state.pBuffer);
        _hrv_state.pBuffer = NULL;
    }
#endif
    _state.pxialg_has_init = 0 ;
    log_data_en_hrv = 0 ;
#endif // ENABLE_PXI_ALG_HRV
}


