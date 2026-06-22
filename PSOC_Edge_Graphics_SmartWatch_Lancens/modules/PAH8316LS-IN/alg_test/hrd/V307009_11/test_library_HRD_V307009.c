
#include "pah8151_testpattern_STATIC_HRD.h"
// platform
#include <stdlib.h>
#include "pah_815x_comm.h"
#include "pah_815x_config.h"
#include "pah_815x_main.h"
#include <math.h>  
//#include "nrf_delay.h"
#define array_szie(arr) (sizeof(arr) / sizeof(arr[0]))

// HR   algorithm
#include "pxialg.h"

#pragma pack(1)
typedef struct raw_data_13bytes_t
{
    uint8_t loss;
    uint32_t rawData;
    uint8_t non_zero1;
    uint8_t non_zero2;
    uint8_t non_zero3;
    uint8_t frame_count;
    uint8_t time;
    uint8_t rsv;
    uint8_t touch;
    uint8_t rsv2;
} sRaw_Data_13Bytes;
typedef struct {    
    float                 MEMS_Data[3] ;
    //pah_800x_touch_data touch_data;
} ppg_mems_data_t;

typedef enum {
    MSG_ALG_NOCHANGE = 0,
    MSG_ALG_ENABLE,
    MSG_ALG_DISABLE,
} alg_msg_code_t;
#pragma pack()

void test_library_HRD_v30x009(void)
{
    int i               = 0;
    int32_t version     = 0;
  
    void *hr_pBuffer = NULL;
    static ppg_mems_data_t ppg_mems_data_alg;

    sRaw_Data_13Bytes hr_data;
     
    /// static  Hr
    version = PxiAlg_Version();
    LOG_PRINT("HR_Version = %d \r\n", version);    
     
    uint32_t Query_Mem_Size = PxiAlg_Query_Mem_Size();
    LOG_PRINT("HR_Mem_Size = %d \r\n", Query_Mem_Size);
    
    hr_pBuffer = malloc(Query_Mem_Size);
    PxiAlg_Open_Mem(hr_pBuffer);
    
   
    //V114009 parameter defeine
    PxiAlg_SetQualityThreshold(0.35f); 
    PxiAlg_SetHRSmoothWeight(0.9f); 
    PxiAlg_SetProcWindow(5.0f, 5.0f); 
    PxiAlg_SetTimeoutLength(30.0f);
     //PxiAlg_SetMemsScale(1);          //MEMS 2/4/8/16G : 0/1/2/3
    PxiAlg_SetSkipSampleNum(10); 
    PxiAlg_SetMemsScaleBase(1, 0);  //MEMS 2/4/8/16G : 0/1/2/3
    PxiAlg_SetForceOutputLink(10, 90, 60, 1, 0.9f); 
    PxiAlg_SetNormalOutput(200, 40, 1); 
    PxiAlg_SetForceRipple(3, 1); 
    //PxiAlg_SetForceOutput(30, 120, 45);
    //PxiAlg_SetForceOutputTime(10);
    PxiAlg_SetPackage(0, 1);

//-----------------------------------------------//
     
    LOG_PRINT("ARRAY_SIZE = %d\n",array_szie(PAH8009_rawdata_HRD));
//******************************************************************     
     
    float   hr         = 0.0f;

    float   hr_grader  = 0.0f;
    
//*******************************************************************     
     
    for( i = 0 ; i <array_szie(PAH8009_rawdata_HRD) ; i ++)
    {
        
        memset(&hr_data, 0, sizeof(hr_data));
        hr_data.loss        = 1;
        hr_data.rawData     = (uint32_t)PAH8009_rawdata_HRD[i][1] ;
        //LOG_PRINT("rawData = %d \n ", hr_data.rawData);
        hr_data.non_zero1   = 1;
        hr_data.non_zero2   = 2;
        hr_data.non_zero3   = 3;
        hr_data.frame_count = frame_HRD[i];
        //LOG_PRINT("frame_count = %d  ", hr_data.frame_count);
        hr_data.time        = duration_HRD[i];  
        //LOG_PRINT("time = %d  ", hr_data.time);
        hr_data.rsv         = 0;
        hr_data.touch       = touch_HRD[i] > 0 ? 0x80 : 0x00;
        //LOG_PRINT("touch = %d  ", hr_data.touch);
        hr_data.rsv2        = 0;

        int exposure_time      = Expo_time[i][1];
        //LOG_PRINT("exposure_time = %d  \n",exposure_time);
        ppg_mems_data_alg.MEMS_Data[0]=PAH8009_mems_HRD[i][0];
        ppg_mems_data_alg.MEMS_Data[1]=PAH8009_mems_HRD[i][1]; 
        ppg_mems_data_alg.MEMS_Data[2]=PAH8009_mems_HRD[i][2]; 
        int32_t ret = PxiAlg_Process_Expo((uint8_t*)&hr_data, ppg_mems_data_alg.MEMS_Data, exposure_time);
        
        //LOG_PRINT("ret_HR %d  \n",ret);

        PxiAlg_HrGet(&hr);
        PxiAlg_GetSigGrade(&hr_grader);
     
        LOG_PRINT("hr = %f ,  hr_grade = %f  \n", hr,hr_grader);      
       
    }
    PxiAlg_Close();
    free(hr_pBuffer);

    return;
}
