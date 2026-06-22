// algorithm
#include "pah8series_api_c.h"
// testpattern
#include "pah831x_testpattern_HRD.h"
// platform
#include <stdlib.h>

#include <math.h>  
#include "nrf_delay.h"


#include "pah831x_comm.h"


#define array_szie(arr) (sizeof(arr) / sizeof(arr[0]))



//============================================================================
// PUBLIC FUNCTION DEFINITIONS
//============================================================================
#define LOG_FLOAT_MARKER "%d.%03d"

#define ALG_GSENSOR_MODE 1
#define  PPG_IR_CH_NUM 0

#define   log_printf ALG_PRINT

#define  debug_printf ALG_PRINT
/**
 * @brief Macro for dissecting a float number into two numbers (integer and residuum).
 */
#define LOG_FLOAT(val) (int32_t)(val),                                     \
                       (int32_t)(((val > 0) ? (val) - (int32_t)(val)       \
                       : (int32_t)(val) - (val))*1000)


#if defined(ENABLE_PXI_ALG_HRD)
static void algorithm_param_set(pah8series_param_idx_t param, float value)
{
    pah8series_set_param(param, value);
    LOG_PRINT("Param[%02d] = %f \n", param, value);
}
#endif // ENABLE_PXI_ALG_HRD
void test_library_HRD(void)
{
    int i               = 0;
    int j               = 0;
    uint8_t ret         = 0;
    int     buffer_size = 0;
    void *pBuffer       = NULL;
    //int     time_s,time_e,time_c;
    int     ch_num      = 1;
    static float hr     = 0.0f;
    pah8series_data_t   pxialg_data;

    buffer_size = pah8series_query_open_size();
    log_printf("buffer_size = %d  \n", buffer_size);

    pBuffer = (void*)malloc(buffer_size);;

   
    if (!buffer_size)
    {
        log_printf("HRVGetMemorySize(), failed to get memory size \n");
        return ;
    }

    ret = pah8series_open(pBuffer);

    if(ret != MSG_SUCCESS)
    {
        log_printf("pah8series_open() failed, ret = %d \n", ret);
        return ;
    }

    log_printf("pah8series_version = %d \n", pah8series_version());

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


    log_printf("ARRAY_SIZE = %d\n",array_szie(PAH831x_rawdata_HRD));


    for(i = 0; i < (array_szie(PAH831x_rawdata_HRD)); i ++)
    {
        uint32_t  touch_flag         = PAH831x_rawdata_HRD[i][0];			   
        uint32_t  time               = duration_HRD[i];			  
         int       ppg_count_per_ch   = PAH831x_rawdata_HRD[i][1];	
        int       frame_number       = framenumbers_HRD[i]; 
        int       mems_number        =	PAH831x_mems_HRD[i][0];		 
        int32_t   RAW_DATA_CH1 [20]  = {0};
        int16_t   Mems_data_buf[100] = {0};

        for (j=0;j<ppg_count_per_ch; j++)
        {
            uint32_t  green1 = PAH831x_rawdata_HRD[i][j+2];
            RAW_DATA_CH1[j] = green1 ;
        }

         for (j=0;j<PAH831x_mems_HRD[i][0]; j++)
        {
            Mems_data_buf[j*3]  = PAH831x_mems_HRD[i][j*3+1];
            Mems_data_buf[j*3+1]= PAH831x_mems_HRD[i][j*3+2];
            Mems_data_buf[j*3+2]= PAH831x_mems_HRD[i][j*3+3]; 
        }

        pxialg_data.touch_flag         = touch_flag;
        pxialg_data.time               = time;
        pxialg_data.ppg_data           = (int32_t*)RAW_DATA_CH1;
        pxialg_data.nf_ppg_channel     = ch_num;
        pxialg_data.nf_ppg_per_channel = ppg_count_per_ch;
        pxialg_data.frame_count        = frame_number;
        pxialg_data.nf_mems            = mems_number;
        pxialg_data.mems_data          = Mems_data_buf;

        ret = pah8series_entrance(&pxialg_data); 

        //log_printf("ret = %d\n", ret);

        if (ret == MSG_HR_READY)
        {

            int hr_trust_level = 0;
            int16_t grade = 0;    
            pah8series_get_hr(&hr);
            pah8series_get_hr_trust_level(&hr_trust_level);
            pah8series_get_signal_grade(&grade);
            log_printf("hr = %d, hr_trust_level = %d, grade = %d \n", (int)hr, hr_trust_level, grade);
          //  NRF_LOG_FLUSH();
        }
        else
        {

           switch (ret)
           {

            case  MSG_SUCCESS:
                debug_printf("Algorithm entrance success. \n");

            break;
            case  MSG_ALG_NOT_OPEN:
                debug_printf("Algorithm is not initialized. \n");

            break;
            case MSG_MEMS_LEN_TOO_SHORT:
                debug_printf("MEMS data length is shorter than PPG data length. \n");

            break;
            case MSG_NO_TOUCH:
                debug_printf("PPG is no touch. \n");

            break;
            case MSG_PPG_LEN_TOO_SHORT:
                //debug_printf("PPG data length is too short. \n");
            break;
            case MSG_FRAME_LOSS:
                debug_printf("Frame count is not continuous. \n");

            break;
            default:
                debug_printf("Algorithm unhandle error = %d \n", ret);
            break;
            }
         } 
     }

    nrf_delay_ms(50);
    //NRF_LOG_FLUSH();
    free(pBuffer);	
    //return ;		 
}





   

   

