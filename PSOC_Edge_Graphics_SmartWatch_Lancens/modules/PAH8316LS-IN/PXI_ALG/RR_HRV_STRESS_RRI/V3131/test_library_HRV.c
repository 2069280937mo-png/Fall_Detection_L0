// algorithm
//#include "pxialg_hrv.h"
#include "pxialg_hrv_v3.h"
// testpattern
#include "pah831x_testpattern_HRV.h"

// C language
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
//#include "main.h"
#include "pah831x_config.h"
#include "pxi_nrf_system_clock.h"
#include "pah831x_comm.h"



#define array_szie(arr) (sizeof(arr) / sizeof(arr[0]))

#define        TOTAL_CHANNEL              2
#define        HRV_ENABLE_LHR             1
#define        HRV_SAMPLING_RATE          20
#define        HRV_COLLECTION_SECONDS     180
static float   duration_total     =       0.0f;
static float   collect_duration   =       0.0f;




//============================================================================
// PUBLIC FUNCTION DEFINITIONS
//============================================================================
//#define LOG_FLOAT_MARKER "%d.%03d"

/**
 * @brief Macro for dissecting a float number into two numbers (integer and residuum).
 */
//#define LOG_FLOAT(val) (int32_t)(val),                                     \
                       (int32_t)(((val > 0) ? (val) - (int32_t)(val)       \
                       : (int32_t)(val) - (val))*1000)

void test_library_HRV(void)
{
    int i               = 0;
    int j               = 0;
    int32_t version     = 0;
   
    int     buffer_size = 0;
    void *pBuffer       = NULL;
    //int     time_s,time_e,time_c;
//    int  SDNN_ReadyFlag = 0;
    //NRF_LOG_FLUSH();
   
   
    version     = HHRVGetVersion();
    LOG_PRINT("version =%d \n",version);
   
    //buffer_size = HRVGetMemorySize(HRV_ENABLE_LHR, HRV_COLLECTION_SECONDS, HRV_SAMPLING_RATE);
    buffer_size = RESPGetMemorySize(HRV_ENABLE_LHR,0 ,HRV_COLLECTION_SECONDS, HRV_SAMPLING_RATE);
    LOG_PRINT("buffer_size = %d  \n", buffer_size);
    
    pBuffer = malloc(buffer_size);

    pxi_nrf_delay_ms(50);
    if (!pBuffer)
    {
        LOG_PRINT("HRVGetMemorySize(), failed to get memory size \n");
        return ;
    }
    pxi_nrf_delay_ms(50);
    if (!HHRVOpen(pBuffer))
    {
        LOG_PRINT("HRVOpen() failed. \n");  
         return;
    }
    HHRVSetRRIQualityMode(1);
    HHRVSetMemsScale(3);

    LOG_PRINT("ARRAY_SIZE = %d\n",array_szie(pah831x_rawdata_HRV));
//******************************************************************         
         //NRF_LOG_FLUSH();
    pxi_nrf_delay_ms(50);
     
    for(i = 0; i < (array_szie(pah831x_rawdata_HRV)); i ++)
    {

        float duration_new      = (float)duration_HRV[i];
        int   ppg_count_per_ch  = pah831x_rawdata_HRV[i][1];         
        float timeInterval      = duration_new / (ppg_count_per_ch/NF_PPG_CHANNEL);
//        int   HR_out = 0;
        //LOG_PRINT("timeInterval = "LOG_FLOAT_MARKER"  ",LOG_FLOAT(timeInterval));
        //log_printf("   ppg_num = %d  ",ppg_count_per_ch);
        //pxi_nrf_delay_ms(50);
 
        for( j = 0 ; j <(ppg_count_per_ch/NF_PPG_CHANNEL) ; j ++)
        {
        #if NF_PPG_CHANNEL==1
            int green1 = pah831x_rawdata_HRV[i][j+1];
       
            float raw_data=(float)green1;
        #else
            int green1 = pah831x_rawdata_HRV[i][NF_PPG_CHANNEL*j+2];
             
            int green2 = pah831x_rawdata_HRV[i][NF_PPG_CHANNEL*j+3];
             
            float raw_data = (float)green1 +(float) green2;
        
        #endif
            
//            HRVSetDiffTime(timeInterval,1);
//            HRVProcess(1, raw_data);
            
            HHRVProcess(1, raw_data, timeInterval);  
            duration_total+=timeInterval;
            

            {

                collect_duration += timeInterval;
              
                if (collect_duration > (HRV_COLLECTION_SECONDS * 1000))
                {
                    LOG_PRINT("collect_duration = "LOG_FLOAT_MARKER" \n", LOG_FLOAT(collect_duration));
                    LOG_PRINT("\n");
                    float RMSSD  = 0;
                    float SDNN  = 0;
                    int   HRAvg = 0;
                    //int   Anomaly_Flag=0;
                    HRAvg = HHRVGetHRAvg();
                    RMSSD = HHRVGetRMSSD() ;
                    SDNN = HHRVGetSDNN();
                    float tt=HHRVGetRRIQuality();
                    //Anomaly_Flag= HRVGetAnomalyFlag();
                    //LOG_PRINT("HRAvg = %d  SDNN = "LOG_FLOAT_MARKER"  HRV_Quality = "LOG_FLOAT_MARKER"  Anomaly_Flag= %d \n", HRAvg , LOG_FLOAT(SDNN),LOG_FLOAT(tt),Anomaly_Flag);
                    LOG_PRINT("HRAvg = %d  ,SDNN = "LOG_FLOAT_MARKER"  ,HRV_Quality = "LOG_FLOAT_MARKER"  \n", HRAvg , LOG_FLOAT(SDNN),LOG_FLOAT(tt));
                    LOG_PRINT("RMSSD = "LOG_FLOAT_MARKER"\n", LOG_FLOAT(RMSSD));
                    //pxi_nrf_delay_ms(50);
                    if(tt>0.4f)
                    {
                        LOG_PRINT("HRV_Quality Good\n");
                    }else
                    {
                        LOG_PRINT("HRV_Quality Weak\n");
                        
                    }
                    HHRVClose(); 
                    pxi_nrf_delay_ms(50);
                    free(pBuffer);
                    return ;
                }
            }
                 
//            HR_out = HRVGetHRAvg();
//            LOG_PRINT("total_duration = "LOG_FLOAT_MARKER" ",LOG_FLOAT(duration_total));
//            LOG_PRINT("  Ready = %d  ", HRVGetReadyFlag());
//            LOG_PRINT("  collect_duration = "LOG_FLOAT_MARKER" \n", LOG_FLOAT(collect_duration));
//            LOG_PRINT("  HR_out = %d \n", HR_out);

        }
        
    }
   
}    



   

   

