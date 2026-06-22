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
#include "pah_stress_alg.h"
// Platform support
//#include "pxi_nrf_debug_print.h"
// HRV algorithm
//#include "pxialg_hrv.h"
#include "pxialg_hrv_v3.h"

// 定义LOG_PRINT宏，用于兼容性
#ifndef LOG_PRINT
#include "alg_log_control.h"
#define LOG_PRINT(fmt, ...) ALG_LOG_INTERNAL("[STRESS-ALG] " fmt, ##__VA_ARGS__)
#endif
typedef struct
{
     // pxialg
    void*            pxialg_buffer;
    pah8series_data_t   pxialg_data;
    bool             pxialg_has_init;
    uint64_t         last_report_time;
	uint8_t*             ppg_dac_data;
} main_stress_state_s;

typedef struct
{
    void            *pBuffer;
    float           collect_duration;
    uint8_t         has_got_sdnn;
    uint8_t         has_time_out;
} stress_state_s;

#define STRESS_ENABLE_LHR            1

#define STRESS_SAMPLING_RATE        25//20

#define STRESS_COLLECTION_SECONDS  60    // HRV measure seconds

static main_stress_state_s _state;
static stress_state_s _stress_state;
static bool need_log_header = true;

static uint32_t  duration_total=0;

static  float Stress         = 0.0f;
static  uint8_t HRAvg        = 0;
static  float SQ_Stress      = 0.0f;
static  uint8_t AnomalyFlag  = 0;
uint8_t Stress_ReadyFlag     = 0;
static uint8_t log_data_en_stress  = 0 ;

static int grade=100;

/*============================================================================
STATIC FUNCTION PROTOTYPES
============================================================================*/


static void log_pah8series_data_header(uint32_t ch_num, uint32_t ir_ch_num, uint32_t g_sensor_mode);
static void log_pah8series_data(const pah8series_data_t *data);
//static void pah8116_ae_info_check(pah8series_data_t *pxialg_data, bool Tuning);        //V2.5
static bool stress_algorithm_calculate(pah8series_data_t *pxialg_data, uint32_t ch_num);
static bool stress_algorithm_process(pah8series_data_t *pxialg_data, uint32_t ch_num);	

#if defined(ENABLE_PXI_ALG_STRESS)
static uint8_t run_stress_pxialg(uint32_t duration, const uint32_t* ppg_data, uint32_t ppg_count_per_ch, uint32_t ppg_ch_num, uint8_t touch_flag);
#endif // ENABLE_PXI_ALG_HRV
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


bool  report_fifo_data_stress(
uint32_t ppg_timestamp,     
uint32_t time_period, 
uint32_t *ppg_data,
uint8_t *dac_data,
uint8_t ppg_size,
uint8_t ch_num,
int16_t *acc_data,
uint8_t acc_size,
float *Stress_out,
uint8_t *HR_out,
float *Stress_singal_quality_out,
uint8_t  *AnomalyFlag_out,    
uint8_t *got_Stress,
uint8_t is_touched,
int32_t score  ,
uint8_t log_data_en  
)
{
//    ALG_PRINT("time_period = %d  timestamp =%d \n", time_period , ppg_timestamp);
    log_data_en_stress   =   log_data_en;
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
    grade = score ;
    stress_algorithm_process(&_state.pxialg_data, _state.pxialg_data.nf_ppg_channel);
    *Stress_out               = Stress ;
    *HR_out                   = HRAvg ;
    *Stress_singal_quality_out= SQ_Stress;
    *got_Stress               = _stress_state.has_got_sdnn;
    *AnomalyFlag_out            = AnomalyFlag;
    return true ;

    
}

static bool stress_algorithm_process(pah8series_data_t *pxialg_data, uint32_t ch_num)
{
    if(log_data_en_stress)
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
        stress_algorithm_calculate(&_state.pxialg_data, ch_num);
    }else
	{
		stress_algorithm_close();
	}
    return true;
    
    
}
static bool stress_algorithm_calculate(pah8series_data_t *pxialg_data, uint32_t ch_num)
{
 bool has_updated = false;
    
#if defined(ENABLE_PXI_ALG_STRESS)
    //uint8_t ret = 0;
    // Algorithm support only data length >= 10

    // Initialize algorithm
    if (!_state.pxialg_has_init)
    {
        int buffer_size = 0;

        //memset(&_sdnn_state, 0, sizeof(_sdnn_state));
        memset(&_stress_state, 0, sizeof(_stress_state));
        LOG_PRINT("HHRVGetVersion() = %d \n", HHRVGetVersion());

        buffer_size = RESPGetMemorySize(STRESS_ENABLE_LHR,0 ,STRESS_COLLECTION_SECONDS, STRESS_SAMPLING_RATE);
        LOG_PRINT("RESPGetMemorySize(), open_size = %d \n", buffer_size);

        if (!buffer_size)
        {
            LOG_PRINT("RESPGetMemorySize(), failed to get memory size \n");
            return 0;
        }
#ifdef _ALGO_NON_USE_HEAP_SIZE
        //ASSERT(sizeof(pah_alg_buffer)>=buffer_size);
		if (sizeof(pah_alg_buffer)>=buffer_size)
		{
		    memset(pah_alg_buffer,0x00,sizeof(pah_alg_buffer));
            _stress_state.pBuffer = pah_alg_buffer;
		}else
		{
			ALG_PRINT("HRV_buffer_size_not enough \n");
			return false;
		}
        
#else
        _stress_state.pBuffer = (uint8_t*)malloc(buffer_size);
#endif
        if (!_stress_state.pBuffer)
        {
            LOG_PRINT("Out of memory \n");
            return 0;
        }

        if (!HHRVOpen(_stress_state.pBuffer))
        {
            LOG_PRINT("HRVOpen() failed. \n");
#ifndef _ALGO_NON_USE_HEAP_SIZE
            free(_stress_state.pBuffer);
            _stress_state.pBuffer = NULL;
#endif
            return 0;
        }
        HHRVSetRRIQualityMode(1);
        HHRVSetMemsScale(3);
        duration_total=0;
        Stress_ReadyFlag = 0 ;

        _state.pxialg_has_init = true;
    }

    // Calculate HRV
     run_stress_pxialg(pxialg_data->time, (const uint32_t*)pxialg_data->ppg_data, pxialg_data->nf_ppg_per_channel, pxialg_data->nf_ppg_channel, pxialg_data->touch_flag);
        
#endif // ENABLE_PXI_ALG_HRV
    
    return has_updated;    
}

#if defined(ENABLE_PXI_ALG_STRESS)
static uint8_t run_stress_pxialg(uint32_t duration, const uint32_t* ppg_data, uint32_t ppg_count_per_ch, uint32_t ppg_ch_num, uint8_t touch_flag)
{
    uint32_t i = 0;
    uint32_t green1_index = 0, green2_index = 0;
    float  duration_new=0;
    
    if (_stress_state.has_got_sdnn)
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
    LOG_PRINT("timeInterval = "LOG_FLOAT_MARKER"  \n",LOG_FLOAT(timeInterval));

    for (i = 0; i < ppg_count_per_ch; ++i)
    {
        uint32_t green1 = ppg_data[i * ppg_ch_num + green1_index];
        uint32_t green2 = ppg_data[i * ppg_ch_num + green2_index];
        float raw_data = (float)green1 + (float) green2;
        // If using Interrupt mode call this API

        HHRVProcess(touch_flag, raw_data, timeInterval);  

        
        duration_total+=timeInterval;
        if((Stress_ReadyFlag==0)&&(HHRVGetReadyFlag()==1))
        {
            Stress_ReadyFlag = 1 ;
        }
      
        if((duration_total>25000)&&(Stress_ReadyFlag==0))
        {
            LOG_PRINT("PPG Raw data is too Weak\r\n");
            LOG_PRINT("TEST Stop\r\n");
            stress_algorithm_close();
                return 1;
        }    

                         
        if(Stress_ReadyFlag  == 1 || HHRVGetReadyFlag())
        {
            Stress_ReadyFlag=1;
            _stress_state.collect_duration += timeInterval;
            //LOG_PRINT("collect_duration = %d \n", (int)_hrv_state.collect_duration);

            if(_stress_state.collect_duration > (STRESS_COLLECTION_SECONDS * 1000))
            {
                
                HRAvg = HHRVGetHRAvg();
                Stress= HHRVGetStress(grade);
                //SDNN = HRVGetSDNN();
              
                SQ_Stress=HHRVGetRRIQuality();
                LOG_PRINT("HRAvg = %d  ,Stress = "LOG_FLOAT_MARKER"  ,HRV_Quality = "LOG_FLOAT_MARKER"   \n", HRAvg , LOG_FLOAT(Stress),LOG_FLOAT(SQ_Stress));
                if(Stress >=80 &&  Stress<=100)
                {
                    LOG_PRINT("Stress_Level High\n");
                }
                else if(Stress >=60 &&  Stress<80)
                {
                    LOG_PRINT("Stress_Level Medium\n");
                }
                else if(Stress >=30 &&  Stress<60)
                {
                    LOG_PRINT("Stress_Level Normal\n");
                }
                else
                {
                    LOG_PRINT("Stress_Level Relaxed\n");
                }                                    
            
            
                if(SQ_Stress>0.4f)
                {
                        LOG_PRINT("Stress_Quality Good\n");
                }
                else
                {
                        LOG_PRINT("Stress_Quality Weak\n");
                }

                stress_algorithm_close();
                _stress_state.has_got_sdnn = 1;
            
                return 1;
            }
        }    
    }
    LOG_PRINT("total_duration = %d \n",duration_total);

    LOG_PRINT("Ready = %d\r\n", Stress_ReadyFlag);
    LOG_PRINT("collect_duration = %d \n", (int)_stress_state.collect_duration);

    return 1;
}
#endif // ENABLE_PXI_ALG_HRV




void stress_algorithm_close(void)
{
    
#if defined(ENABLE_PXI_ALG_STRESS)
    if (_state.pxialg_has_init)
    {
        HHRVClose();
#ifndef _ALGO_NON_USE_HEAP_SIZE	
        if (_stress_state.pBuffer)
        {
            free(_stress_state.pBuffer);
            _stress_state.pBuffer = NULL;
        }
#endif
        _state.pxialg_has_init = 0 ;
    }
#endif // ENABLE_PXI_ALG_HRV
}





