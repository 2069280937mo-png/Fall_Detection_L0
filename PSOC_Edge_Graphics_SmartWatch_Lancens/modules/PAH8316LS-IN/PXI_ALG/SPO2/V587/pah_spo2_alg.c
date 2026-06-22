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

// SPO2 algorithm
//#include "pxialg_spo2.h"
#include "pah_spo2_alg.h"
// HR   algorithm
// algorithm
#include "pxialg_spo2.h"
// HR algorithm
#include "pxialg.h"

// 定义LOG_PRINT宏，用于兼容性
#ifndef LOG_PRINT
#include "alg_log_control.h"
#define LOG_PRINT(fmt, ...) ALG_LOG_INTERNAL("[SPO2-ALG] " fmt, ##__VA_ARGS__)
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
    void*                pxialg_buffer_spo2;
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
} main_spo2_state_s;


static bool need_log_header = true;
//static SpO2_info_t    _spo2_detect_item;
static main_spo2_state_s _state;
//static SpO2_mems_t  mems_data_raw[PPG_BUF_MAX_SPO2]; 

static uint8_t  alg_cal_en              = 0 ;
static uint32_t data_buf_count          = 0 ;
static uint32_t data_buf_count_spo2_alg = 0 ;
static uint32_t data_buf_num            = 0 ;

static float    myHR                    = 0.0f;
static float    g_spo2_optimal_value    = 0.0f;  /* Latest optimal SpO2 value from algorithm */
static int      g_spo2_opt_flag         = 0;      /* Latest optimal SpO2 flag from algorithm */
//static float    myHR_opt                = 0.0f;
static float    mySpO2                  = 0.0f;
static float    hr_grader               = 0.0f;
//static float    HR_temp                 = 0.0f;
static uint8_t  mySPO2_ReadyFlag        = 0   ;
//static uint8_t  mySPO2_ReadyFlag_out  = 0   ;
static float    correlation             = 0.0f;
static float    trust_flag              = 0.0f;
static float    MEMS_RMS                = 0.0f;

static int32_t  alg_count=0;

static float hr_inupt_info = 0 ;
static uint8_t log_data_en_spo2  = 0 ;
//static uint8_t alg_work_mode_spo2= 0 ;
//static uint8_t afe_gain_spo2= 0 ;
//static uint8_t ppg_setting_spo2= 0 ;



static int32_t ppg_data_buf[120]={0};
static uint8_t ppg_dac_buf[120]={0};
/*============================================================================
STATIC FUNCTION PROTOTYPES
============================================================================*/

static void log_pah8series_data_header(uint32_t ch_num, uint32_t ir_ch_num, uint32_t g_sensor_mode);
static void log_pah8series_data(const pah8series_data_t *data);
static bool spo2_algorithm_process(pah8series_data_t *pxialg_data, uint32_t ch_num);
void spo2_algorithm_calculate_run(void);
static uint8_t spo2_algorithm_calculate(pah8series_data_t *pxialg_data);


static void log_pah8series_data_header(uint32_t ch_num, uint32_t ir_ch_num, uint32_t g_sensor_mode)
{
    //log pah8series data header
    // (1)Using total channel numbers;
    // (2)reserved;
    // (3)reserved;
    // (4)IR channel number;
    // (5)MEMS mode 0:2G, 1:4G, 2:8G
    //LOG_PRINT("PPG CH#, %d, %d, %d, %d, %d\n", ch_num, get_ppg_setting_version(), 0, ir_ch_num, g_sensor_mode);
    LOG_PRINT("PPG CH#, %lu, %d, %d, %lu, %lu\n", (unsigned long)ch_num, 0, 0, (unsigned long)ir_ch_num, (unsigned long)g_sensor_mode);

}
static void log_pah8series_data(const pah8series_data_t *pxialg_data)
{
    int i = 0;
    uint32_t *ppg_data = (uint32_t *)pxialg_data->ppg_data;
    
    uint8_t *dac_data = _state.ppg_dac_data;
    
    int16_t *mems_data = pxialg_data->mems_data;
    int data_num = pxialg_data->nf_ppg_channel * pxialg_data->nf_ppg_per_channel;
    
    LOG_PRINT("Frame Count, %d \n", pxialg_data->frame_count);
    printf("Time, %lu \n", (unsigned long)pxialg_data->time);
    LOG_PRINT("PPG, %d, %d, ", pxialg_data->touch_flag, data_num);
    for (i = 0; i < data_num; ++i)
    {
        LOG_PRINT("%lu, ", (unsigned long)*ppg_data);
        ppg_data++;
    }
    LOG_PRINT("\n");
    LOG_PRINT("MEMS, %lu, ", (unsigned long)pxialg_data->nf_mems);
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
//    LOG_PRINT("DAC, %d, ", pxialg_data->nf_ppg_channel);
//    for (i = 0; i < pxialg_data->nf_ppg_channel; ++i)
//    {
//        LOG_PRINT("%d, ", *dac_data);
//        dac_data++;
//    }
//    LOG_PRINT("\n");

}



bool  report_fifo_data_spo2(
uint32_t ppg_timestamp,     
uint32_t time_period, 
uint32_t *ppg_data,
uint8_t *dac_data,
uint32_t ppg_size,
uint32_t ch_num,
int16_t *acc_data,
uint8_t acc_size, 
uint8_t *got_time_out, 
uint8_t is_touched,
float hr_inupt,
uint8_t log_data_en
)
{
//    ALG_PRINT("time_period = %d  timestamp =%d \n", time_period , ppg_timestamp);
    
    //afe_gain_spo2 = AFE_Gain;
    //ppg_setting_spo2 = ppg_setting ;
    
    hr_inupt_info  =   hr_inupt ; 
    log_data_en_spo2   =   log_data_en;
    //alg_work_mode_spo2 =   alg_work_mode ;
    
    _state.pxialg_data.mems_data = acc_data ;
    _state.pxialg_data.nf_mems =   acc_size  ;
    _state.pxialg_data.touch_flag = is_touched<2 ? 1 : 0;
    _state.pxialg_data.time = time_period;
	_state.pxialg_data.ppg_data = (int32_t*)ppg_data;
 
    _state.pxialg_data.nf_ppg_channel = ch_num;
    _state.pxialg_data.nf_ppg_per_channel = ppg_size;
	if(ch_num==5)
	{
		_state.pxialg_data.nf_ppg_channel = 4;
		for(int i = 0 ; i < ppg_size ;i++ )
		{
			ppg_data_buf[4*i]  =ppg_data[5*i+1] ;
			ppg_data_buf[4*i+1]=ppg_data[5*i+2] ;
			ppg_data_buf[4*i+2]=ppg_data[5*i+3] ;
			ppg_data_buf[4*i+3]=ppg_data[5*i+4] ;	
			ppg_dac_buf[4*i]   =dac_data[5*i+1] ;
			ppg_dac_buf[4*i+1] =dac_data[5*i+2] ;
			ppg_dac_buf[4*i+2] =dac_data[5*i+3] ;
			ppg_dac_buf[4*i+3] =dac_data[5*i+4] ;
			
		}		
		
		_state.pxialg_data.ppg_data = (int32_t*)ppg_data_buf;
		_state.ppg_dac_data = ppg_dac_buf ;
	}else
	{
		_state.pxialg_data.nf_ppg_channel = ch_num;
		_state.pxialg_data.ppg_data = (int32_t*)ppg_data;
		_state.ppg_dac_data = dac_data ;
	}
	
    ++_state.pxialg_data.frame_count;
    
    spo2_algorithm_process(&_state.pxialg_data, _state.pxialg_data.nf_ppg_channel);

    return true ;

    
}

static bool spo2_algorithm_process(pah8series_data_t *pxialg_data, uint32_t ch_num)
{
    if(log_data_en_spo2)
    {
    // log header
    if (need_log_header)
    {
        need_log_header = false;
        log_pah8series_data_header(ch_num, PPG_IR_CH_NUM, ALG_GSENSOR_MODE);
    }
    
    log_pah8series_data(&_state.pxialg_data);
    }
   // data_buf_count_spo2_alg += _state.pxialg_data.nf_ppg_per_channel ;
    alg_cal_en = 1 ;
    //LOG_PRINT("data_buf_count = %d data_buf_count_spo2_alg = %d  \n",data_buf_count, data_buf_count_spo2_alg);
	if(_state.pxialg_data.touch_flag)
    {
		spo2_algorithm_calculate_run();
	}
    return true;        
}



void spo2_algorithm_calculate_run(void)
{
    if(alg_cal_en == 1)
    {
        alg_cal_en = 0 ;
        data_buf_num = data_buf_count ;
        data_buf_count = 0 ;

        TickType_t raw_tick_count_1 = xTaskGetTickCount();
        uint32_t qq1 = (uint32_t)(raw_tick_count_1 * 1000 / configTICK_RATE_HZ);  // 转换为毫秒
        spo2_algorithm_calculate(&_state.pxialg_data);
        TickType_t raw_tick_count_2 = xTaskGetTickCount();
        uint32_t qq2 = (uint32_t)(raw_tick_count_2 * 1000 / configTICK_RATE_HZ);  // 转换为毫秒
        LOG_PRINT("Cal time = %lu data_buf_num = %lu  \n", (unsigned long)(qq2-qq1), (unsigned long)data_buf_num);
    }
}

static uint8_t spo2_algorithm_calculate(pah8series_data_t *pxialg_data)
{
    
    int     i    ;
    //int8_t alg_ch[2]    = {1, 0};
    
    uint8_t ReadyFlag   = 0;
    
    // CH1
    float   ch1_spo2            = 0.0f;
    float   ch1_correlation     = 0.0f;
	float   ch1_trust_flag      = 0.0f;
	uint8_t ch1_no_value_reason = 0   ;
    float   ch1_ratio           = 0.0f;
    float   ch1_periodocity     = 0.0f;
    
    // CH2
    float   ch2_spo2            = 0.0f;
    float   ch2_correlation     = 0.0f;
	float   ch2_trust_flag      = 0.0f;
	uint8_t ch2_no_value_reason = 0   ;
    float   ch2_ratio           = 0.0f;
    float   ch2_periodocity     = 0.0f;
    
    // CH3
    float   ch3_spo2            = 0.0f;
    float   ch3_correlation     = 0.0f;
	float   ch3_trust_flag      = 0.0f;
	uint8_t ch3_no_value_reason = 0   ;
    float   ch3_ratio           = 0.0f;
    float   ch3_periodocity     = 0.0f;
      
    float   Opt_SpO2   = 0   ;
	float   MEMS_RMS   = 0.0f;
	float   MEMS_Mean_X= 0.0f;
	float   MEMS_Mean_Y= 0.0f;
	float   MEMS_Mean_Z= 0.0f;
//	float   myHR       = 0.0f;
	int     ret_value  = 0   ;
//	float   hr_grader  = 0.0f;
	uint8_t ready_flag = 0   ;
    int     Opt_falg   = 0   ;
    
    
#if defined(ENABLE_PXI_ALG_SPO2)
    // Initialize algorithm
    if (!_state.pxialg_has_init)
    {
        int32_t version     = 0;
        int     buffer_size = 0;
        version     = SpO2_Version();
        LOG_PRINT("SPO2_version =%ld \n", (long)version);
        buffer_size = SpO2_OpenSize();
        LOG_PRINT("SPO2_size = %d  \n", buffer_size);
        _state.pxialg_buffer_spo2 = malloc(buffer_size);

       // nrf_delay_ms(50);
        if (!_state.pxialg_buffer_spo2)
        {
            LOG_PRINT("Out of memory. \n");
            return false;
        }
        //nrf_delay_ms(50);
        if (SpO2_Open(_state.pxialg_buffer_spo2) != SPO2_MSG_SUCCESS)
        {
            LOG_PRINT("SpO2_Open() failed. \n");
            free(_state.pxialg_buffer_spo2);
            return false;
        }
           //log_printf("pBuffer =%x \n",pBuffer);
        
        SpO2_SetInputRatioHighBound(94.0f);
        SpO2_SetInputRatioLowBound(83.0f);
        SpO2_SetInputModelScale(1.10000002384186f);
    
        SpO2_SetInputCoefHigh0(-10648.826171875f);
        SpO2_SetInputCoefHigh1(334.476318359375f);
        SpO2_SetInputCoefHigh2(-3.47309589385986f);
        SpO2_SetInputCoefHigh3(0.0120320003479719f);
    
        SpO2_SetInputCoefMid0(-90.8541793823242f);
        SpO2_SetInputCoefMid1(6.06652688980103f);
        SpO2_SetInputCoefMid2(-0.071273997426033f);
        SpO2_SetInputCoefMid3(0.000297999999020249f);
    
        SpO2_SetInputCoefLow0(37.8047142028809f);
        SpO2_SetInputCoefLow1(0.723900973796844f);
        SpO2_SetInputCoefLow2(-0.00353899993933737f);
        SpO2_SetInputCoefLow3(0.0000319999999192078f);
            
        SpO2_SetIIRFilterRatio(0.5f);
        SpO2_SetInputCorrelationTh(0.850000023841858f);
        SpO2_SetInputRatioLow(0.05f);        
    
        SpO2_SetInputFlagCheckHr(1);
        SpO2_SetMotionDetectionLevel(2.0f);
        SpO2_Set_Update_Sec(1);
            
        SpO2_Set_Init_Low_SpO2_Constrain(0.0);  
        SpO2_SetOutputHighBound(100.0f);
        SpO2_SetOutputLowBound(60.0f);
                    
        SpO2_Set_Keep_Init_SpO2_Bound(92.00f);    
        SpO2_Set_Keep_Init_SpO2_Count_Th(15.0f);  
        SpO2_Set_SpO2_Bias_Value(0.3f);           
        SpO2_Set_SpO2_Outlier_Smooth_Coef(5.5f);  
        SpO2_Set_SpO2_Decrease_Coef(0.5f);        
        SpO2_SetSkipDataLen(25);
    
        SpO2_Set_Flag_Hold_Breathe_Mode(0);
        SpO2_Set_Input_Correlation_Th2(0.85000022411346f);
        SpO2_Set_Correlation_Th2_Count(15);
        SpO2_Set_Init_Low_SpO2_Th(92.0f);
        SpO2_Set_Motion_Rms_Th(5000.0f);
        SpO2_Set_Motion_Rms_Th2(5000.0f);
        SpO2_Set_Motion_MEMS_Th(0.0f);
        SpO2_Set_T1(0.85f);
        SpO2_Set_Spo2_Force_Output_Second(27.0f);    
        //SpO2_SetChMapping(alg_ch, 3); // Swap Channel
        
        Spo2_Set_Force_Output_Value(97.50f);  // Good Signal Force SpO2
        Spo2_Set_Force_Output_Value2(95.00f); // Bad  Signal Force SpO2
        
        SpO2_Set_Init_Low_SpO2_Check_Sec(20);
        Spo2_Set_SpO2_First_Smooth_Th(92.0f);
        Spo2_Set_SpO2_First_Smooth_Sec(15);
        Spo2_Set_SpO2_Correlation_Smooth_Th(0.85f);
        SpO2_Set_Signal_Periodicity_Th(0.30f); 
        SpO2_Set_Spo2_Normal_Mems_Seconds(15);
      

                
        _state.pxialg_has_init = true;
        //return true;
    }
    //log_printf("frame_count =  %d  \n",frame_number);	
//    uint8_t ppg_raw[13];
//    float MEMS_Data[3]={0,0,0};
    uint32_t time_s  = 0 ;
    uint32_t time_e  = 0 ;
    uint32_t time_diff= 0 ;

//       // PxiAlg_Process(ppg_raw, MEMS_Data);
//    time_s = pxi_nrf_get_tick_count();
//    ret_value = PxiAlg_Entrance(pxialg_data); 
//    time_e = pxi_nrf_get_tick_count();         
//    
//    time_diff=time_e-time_s;
//    LOG_PRINT("hr process-time = %d \n",time_diff);

//    //if( ret_value == FLAG_DATA_READY) 
//    if(PxiAlg_GetHrUpdateFlag())
//    {
//        PxiAlg_HrGet(&myHR);
//        ready_flag = PxiAlg_GetReadyFlag();
//        PxiAlg_GetSigGrade(&hr_grader);      
//    }

    alg_count  = alg_count + _state.pxialg_data.nf_ppg_per_channel ;
    myHR = hr_inupt_info ;

    

    if(pxialg_data->nf_ppg_channel==6)
    {
        for(i = 0 ; i<_state.pxialg_data.nf_ppg_per_channel;i++)
        {
            ppg_data_buf[4*i]  =pxialg_data->ppg_data[6*i+2];
            ppg_data_buf[4*i+1]=pxialg_data->ppg_data[6*i+3];
            ppg_data_buf[4*i+2]=pxialg_data->ppg_data[6*i+4];
            ppg_data_buf[4*i+3]=pxialg_data->ppg_data[6*i+5];
        }
        SpO2_SetHrValue(myHR);
        SpO2_SetMems((SpO2_mems_t*)pxialg_data->mems_data, pxialg_data->nf_mems);
        TickType_t raw_tick_count_s1 = xTaskGetTickCount();
        time_s = (uint32_t)(raw_tick_count_s1 * 1000 / configTICK_RATE_HZ);  // 转换为毫秒
        ret_value = SpO2_Process(1, 4, (int*)ppg_data_buf, pxialg_data->nf_ppg_per_channel,pxialg_data->time);
        TickType_t raw_tick_count_e1 = xTaskGetTickCount();
        time_e = (uint32_t)(raw_tick_count_e1 * 1000 / configTICK_RATE_HZ);  // 转换为毫秒
        time_diff=time_e-time_s;
        LOG_PRINT("spo2 process-time = %lu \n",(unsigned long)time_diff);
    

    }else if(pxialg_data->nf_ppg_channel==4)
    {
    SpO2_SetHrValue(myHR);
    SpO2_SetMems((SpO2_mems_t*)pxialg_data->mems_data, pxialg_data->nf_mems);
    TickType_t raw_tick_count_s2 = xTaskGetTickCount();
    time_s = (uint32_t)(raw_tick_count_s2 * 1000 / configTICK_RATE_HZ);  // 转换为毫秒
    ret_value = SpO2_Process(1, pxialg_data->nf_ppg_channel, (int*)pxialg_data->ppg_data, pxialg_data->nf_ppg_per_channel,pxialg_data->time );

    TickType_t raw_tick_count_e2 = xTaskGetTickCount();
    time_e = (uint32_t)(raw_tick_count_e2 * 1000 / configTICK_RATE_HZ);  // 转换为毫秒
    time_diff=time_e-time_s;
    }
    

   
    LOG_PRINT("spo2 process-time = %lu \n",(unsigned long)time_diff);
    SpO2_GetSpO2(&Opt_SpO2);
    g_spo2_optimal_value = Opt_SpO2;  /* Store the optimal SpO2 value for external access */
    Opt_falg = SpO2_GetFlagOptimalSpO2Info();
    g_spo2_opt_flag = Opt_falg;       /* Store the optimal SpO2 flag for external access */

   
    SpO2_info_t    _spo2_detect_item;

    // CH1  
    SpO2_GetInfo_ByIndex(&_spo2_detect_item,0);
    ch1_spo2       =_spo2_detect_item.SpO2;
    ch1_correlation=_spo2_detect_item.Noise;
    ch1_trust_flag =_spo2_detect_item.Output[3];
    ch1_no_value_reason=_spo2_detect_item.Output[4];
    ch1_ratio=_spo2_detect_item.R_IR_Ratio;
    SpO2_GetPeriodicityByCh(0, &ch1_periodocity);


    //  CH2   
    SpO2_GetInfo_ByIndex(&_spo2_detect_item,1);
    ch2_spo2       =_spo2_detect_item.SpO2;
    ch2_correlation=_spo2_detect_item.Noise;
    ch2_trust_flag =_spo2_detect_item.Output[3];
    ch2_no_value_reason=_spo2_detect_item.Output[4];
    ch2_ratio     = _spo2_detect_item.R_IR_Ratio;
    SpO2_GetPeriodicityByCh(1, &ch2_periodocity);

    // CH3   
    SpO2_GetInfo_ByIndex(&_spo2_detect_item,2);
    ch3_spo2       =_spo2_detect_item.SpO2;
    ch3_correlation=_spo2_detect_item.Noise;
    ch3_trust_flag =_spo2_detect_item.Output[3];
    ch3_no_value_reason=_spo2_detect_item.Output[4];
    ch3_ratio=_spo2_detect_item.R_IR_Ratio;
    SpO2_GetPeriodicityByCh(2, &ch3_periodocity);
    
    MEMS_RMS  =_spo2_detect_item.RMS;
    MEMS_Mean_X=_spo2_detect_item.xyz_mean[0];
    MEMS_Mean_Y=_spo2_detect_item.xyz_mean[1];
    MEMS_Mean_Z=_spo2_detect_item.xyz_mean[2];
    uint8_t update_flag = 0 ;    
    if( ret_value == 0  && (alg_count>=25) )
    {        
        update_flag = 1 ;
        alg_count = alg_count -25;
        
        LOG_PRINT("myHR = %c%" PRId32 ".%05" PRId32 "\n", LOG_FLOAT(myHR));
        LOG_PRINT("grade = %c%" PRId32 ".%05" PRId32 "\n", LOG_FLOAT(hr_grader));

        printf("CH1_spo2 = %c%" PRId32 ".%05" PRId32 "\n", LOG_FLOAT(ch1_spo2));
        LOG_PRINT("CH1_trust_flag = %c%" PRId32 ".%05" PRId32 "\n", LOG_FLOAT(ch1_trust_flag));
        LOG_PRINT("CH1_correlation = %c%" PRId32 ".%05" PRId32 "\n", LOG_FLOAT(ch1_correlation));
        LOG_PRINT("CH1_ratio = %c%" PRId32 ".%05" PRId32 "\n", LOG_FLOAT(ch1_ratio));
        LOG_PRINT("CH1_perio = %c%" PRId32 ".%05" PRId32 "\n", LOG_FLOAT(ch1_periodocity));

        printf("CH2_spo2 = %c%" PRId32 ".%05" PRId32 "\n", LOG_FLOAT(ch2_spo2));
        LOG_PRINT("CH2_trust_flag = %c%" PRId32 ".%05" PRId32 "\n", LOG_FLOAT(ch2_trust_flag));
        LOG_PRINT("CH2_correlation = %c%" PRId32 ".%05" PRId32 "\n", LOG_FLOAT(ch2_correlation));
        LOG_PRINT("CH2_ratio = %c%" PRId32 ".%05" PRId32 "\n", LOG_FLOAT(ch2_ratio));
        LOG_PRINT("CH2_perio = %c%" PRId32 ".%05" PRId32 "\n", LOG_FLOAT(ch2_periodocity));

        printf("CH3_spo2 = %c%" PRId32 ".%05" PRId32 "\n", LOG_FLOAT(ch3_spo2));
        LOG_PRINT("CH3_trust_flag = %c%" PRId32 ".%05" PRId32 "\n", LOG_FLOAT(ch3_trust_flag));
        LOG_PRINT("CH3_correlation = %c%" PRId32 ".%05" PRId32 "\n", LOG_FLOAT(ch3_correlation));
        LOG_PRINT("CH3_ratio = %c%" PRId32 ".%05" PRId32 "\n", LOG_FLOAT(ch3_ratio));
        LOG_PRINT("CH3_perio = %c%" PRId32 ".%05" PRId32 "\n", LOG_FLOAT(ch3_periodocity));


        LOG_PRINT("MEMS_RMS = %c%" PRId32 ".%05" PRId32 "\n", LOG_FLOAT(MEMS_RMS));
        printf("Optimize_spo2 = %c%" PRId32 ".%05" PRId32 "\n", LOG_FLOAT(Opt_SpO2));
        LOG_PRINT(",Optimize_flag =  %d \n", Opt_falg);
            
        
                
         
    }
    else
    {
   
        switch (ret_value)
        {
            case SPO2_MSG_ALG_NOT_OPEN:
                 //debug_printf("Algorithm is not initialized. \n");
            break;
                            
            case SPO2_MSG_ALG_REOPEN:
                 //debug_printf("Algorithm is re initialized. \n");
            break;
                            
            case SPO2_MSG_ALG_NOT_SUPPORT:
                 //debug_printf("Algorithm is not support. \n");
            break;
                            
            default:
                 //debug_printf("Algorithm unhandle error = %d \n", ret_value);
            break;
        }
     }    
   
#endif
    return true;
}





void spo2_algorithm_close(void)
{
 #if defined(ENABLE_PXI_ALG_SPO2)
    if (_state.pxialg_has_init)
    {
        _state.pxialg_has_init = false;
        need_log_header = true;
        _state.pxialg_data.frame_count=0;
        SpO2_Close();
//        PxiAlg_Close();
        free(_state.pxialg_buffer_spo2);
        free(_state.pxialg_buffer_hr);
        alg_count = 0 ;
        g_spo2_optimal_value = 0.0f;  /* Reset optimal SpO2 value */
        g_spo2_opt_flag = 0;          /* Reset optimal SpO2 flag */
        LOG_PRINT("spo2_algorithm_close\n");

    }
#endif // ENABLE_PXI_ALG_SPO2
}

/*******************************************************************************
 * @fn          float spo2_algorithm_get_spo2_value(void)
 *******************************************************************************
 * @brief       获取最新的血氧值（Opt_SpO2）
 * @details     从算法中获取计算出的最佳血氧值
 * @return      float 血氧值 (0-100%)，0表示无效或未准备好
 *******************************************************************************/
float spo2_algorithm_get_spo2_value(void)
{
    return g_spo2_optimal_value;
}

int spo2_algorithm_get_spo2_opt_flag(void)
{
    return g_spo2_opt_flag;
}

void spo2_algorithm_init(void)
{
    #if defined(ENABLE_PXI_ALG_SPO2)
    
    memset(&_state, 0, sizeof(_state));
    TickType_t raw_tick_count = xTaskGetTickCount();
    _state.last_report_time = (uint64_t)(raw_tick_count * 1000 / configTICK_RATE_HZ);  // 转换为毫秒
    LOG_PRINT("_state.last_report_time = %d \n", _state.last_report_time);
    SpO2_Close();
    //PxiAlg_Close();
    free(_state.pxialg_buffer_spo2);
    free(_state.pxialg_buffer_hr);
    alg_count = 0 ;
    _state.pxialg_data.frame_count=0;
    need_log_header = true;
#endif // ENABLE_PXI_ALG_SPO2
}

