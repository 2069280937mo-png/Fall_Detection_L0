// algorithm
#include "pxialg_spo2.h"
// HR algorithm
#include "pxialg.h"
// testpattern
#include "pah831x_testpattern_V587_1.h"
// platform
#include <stdlib.h>


#include "pah831x_comm.h"
#include <math.h>
#include "nrf_delay.h"
// 添加FreeRTOS头文件支持
#include "FreeRTOS.h"
#include "task.h"

#define array_szie(arr) (sizeof(arr) / sizeof(arr[0]))

//#define  SAMPLES_PER_CHANNEL 25
#define  TOTAL_CHANNEL 4

#define   log_printf ALG_PRINT



static SpO2_mems_t  mems_data_raw[210];        //add item

typedef struct
{
    void *pBuffer;
    void *hr_pBuffer;
} pxialg_spo2_state;



void spo2_log_printf(char s, float f)
{
	log_printf("%s= "LOG_FLOAT_MARKER"   \n",s, LOG_FLOAT(f));
    	
}





	
void test_library_SPO2(void)
{
	int i               = 0;
	int j               = 0;
	int32_t version     = 0;
	uint8_t ReadyFlag   = 0;
	int     buffer_size = 0;
	void *pBuffer       = NULL;
	int     motion_flag = 0;
	float   motion_thr  = 0.0f;
	
         
    uint32_t         effective        = 0;           //add item for V560
   
   
   
    uint8_t          reset_flag       = 0;          // add item for Flow
    uint8_t          over_mems_flag   = 0;          // add item for Flow
    uint8_t          time_out_flag    = 0;          // add item for Flow
	
	uint8_t          posture_falg     = 0;

    
    
    // add for new flow
    int              mems_1_flag      =0;
    int              mems_2_flag      =0;
    int              mems_3_flag      =0;
    int              mems_4_flag      =0;
    float            before_spo2      =0.0f; 
    int              drop_count       =0;
    int              ascend_count     =0;
    static int32_t   mems_1           =0;
    static int32_t   mems_2           =0;
    static int32_t   mems_3           =0;
    static int32_t   mems_4           =0;
    static uint32_t  count_index      =0;  
    float            FirstSpO2        =0.0f; 
    float            Firsttime        =0.0f; 
    uint8_t          first_falg       =0;
    #define          window           9
    float            MEMS_data[window]={0};
    
    //int     time_s,time_e,time_c;
	static pxialg_spo2_state    _spo2_state;
	pah8series_data_t   pxialg_data;
	
	version     = SpO2_Version();
	log_printf("SPO2_version =%d \n",version);
	buffer_size = SpO2_OpenSize();
    
	log_printf("SPO2_size = %d  \n", buffer_size);
	pBuffer = malloc(buffer_size);
	

	nrf_delay_ms(50);
	if (!pBuffer)
    {
		log_printf("Out of memory. \n");
		return;
    }
	nrf_delay_ms(50);
    
	if (SpO2_Open(pBuffer) != SPO2_MSG_SUCCESS)
	{
        log_printf("SpO2_Open() failed. \n");
        free(pBuffer);
        return;
	}
	   //log_printf("pBuffer =%x \n",pBuffer);
	
    SpO2_SetInputRatioHighBound(98.0f);
    SpO2_SetInputRatioLowBound(88.0f);
    SpO2_SetInputModelScale(0.850000023841858f);

    SpO2_SetInputCoefHigh0(-222421.515625f);
    SpO2_SetInputCoefHigh1(6730.0947265625f);
    SpO2_SetInputCoefHigh2(-67.8570251464844f);
    SpO2_SetInputCoefHigh3(0.228081002831459f);

    SpO2_SetInputCoefMid0(685.031494140625f);
    SpO2_SetInputCoefMid1(-20.9844379425049f);
    SpO2_SetInputCoefMid2(0.233719006180763f);
    SpO2_SetInputCoefMid3(-0.000824999995529652f);

    SpO2_SetInputCoefLow0(47.5770835876465f);
    SpO2_SetInputCoefLow1(0.467613995075226f);
    SpO2_SetInputCoefLow2(-0.00219999998807907f);
    SpO2_SetInputCoefLow3(0.000020999999833293f);
        
    SpO2_SetIIRFilterRatio(0.5f);
    SpO2_SetInputCorrelationTh(0.850000023841858f);
    SpO2_SetInputRatioLow(0.05f);        

    SpO2_SetInputFlagCheckHr(1);
    SpO2_SetMotionDetectionLevel(2.0f);
    SpO2_Set_Update_Sec(1);
        
    SpO2_Set_Init_Low_SpO2_Constrain(0.0);  
    SpO2_SetOutputHighBound(100.0f);
    SpO2_SetOutputLowBound(60.0f);
				
    SpO2_Set_Keep_Init_SpO2_Bound(94.80f);    
    SpO2_Set_Keep_Init_SpO2_Count_Th(15.0f);  
    SpO2_Set_SpO2_Bias_Value(0.2f);           
    SpO2_Set_SpO2_Outlier_Smooth_Coef(5.5f);  
    SpO2_Set_SpO2_Decrease_Coef(0.5f);        
    SpO2_SetSkipDataLen(25);

    SpO2_Set_Flag_Hold_Breathe_Mode(0);
    SpO2_Set_Input_Correlation_Th2(0.85000022411346f);
    SpO2_Set_Correlation_Th2_Count(15);
    SpO2_Set_Init_Low_SpO2_Th(94.5f);
    SpO2_Set_Motion_Rms_Th(3000.0f);
    SpO2_Set_Motion_Rms_Th2(1500.0f);
    SpO2_Set_Motion_MEMS_Th(0.0f);
    SpO2_Set_T1(0.85f);
    SpO2_Set_Spo2_Force_Output_Second(30.0f);    
   //SpO2_SetChMapping(alg_ch, 3); // Swap Channel
    
    Spo2_Set_Force_Output_Value(97.50f);  // Good Signal Force SpO2
    Spo2_Set_Force_Output_Value2(95.00f); // Bad  Signal Force SpO2
    
    SpO2_Set_Init_Low_SpO2_Check_Sec(20);
    Spo2_Set_SpO2_First_Smooth_Th(95.0f);
    Spo2_Set_SpO2_First_Smooth_Sec(15);
    Spo2_Set_SpO2_Correlation_Smooth_Th(0.85f);
    SpO2_Set_Signal_Periodicity_Th(0.30f);

    
    
    
    
	/// static  Hr
	version = PxiAlg_Version();
	log_printf("HR_Version = %d \r\n", version);		
     
	uint32_t Query_Mem_Size = PxiAlg_Query_Mem_Size();
	log_printf("HR_Mem_Size = %d \r\n", Query_Mem_Size);
		
	_spo2_state.hr_pBuffer = malloc(Query_Mem_Size);
		 
	PxiAlg_Open_Mem(_spo2_state.hr_pBuffer);

				
	PxiAlg_SetQualityThreshold(0.35f); 
	PxiAlg_SetHRSmoothWeight(0.9f); 
	PxiAlg_SetProcWindow(5.0f, 5.0f); 
	PxiAlg_SetTimeoutLength(30.0f);
	PxiAlg_SetMemsScale(0);		      //MEMS 2/4/8/16G : 0/1/2/3
	PxiAlg_SetSkipSampleNum(10); 
	PxiAlg_SetMemsScaleBase(1, 0);	//MEMS 2/4/8/16G : 0/1/2/3
	PxiAlg_SetForceOutputLink(15, 90, 60, 1, 0.9f); 
	PxiAlg_SetNormalOutput(200, 40, 1); 
	PxiAlg_SetForceRipple(3, 1); 
	//PxiAlg_SetForceOutput(30, 120, 45);
	//PxiAlg_SetForceOutputTime(10);
	PxiAlg_SetPackage(2, 1);
		 

//-----------------------------------------------//
	//int32_t  index_count=0;
	int32_t  alg_count=0;
	//int32_t  data_buf_count = 0 ;
	//int32_t  meme_buf_count = 0 ;
	int32_t  mems_index_count = 0 ;
	//int32_t  data_buf_time = 0 ;
	//uint32_t ppg_time  = 0 ;
    
	log_printf("ARRAY_SIZE = %d\n",array_szie(PAH831x_rawdata_SPO2));
//******************************************************************		 
	// PD1
    float   pd1_spo2            = 0.0f;
    float   pd1_correlation     = 0.0f;
	float   pd1_trust_flag      = 0.0f;
	uint8_t pd1_no_value_reason = 0   ;
    float   pd1_ratio           = 0.0f;
    float   pd1_periodocity     = 0.0f;
    
    
    // PD2
    float   pd2_spo2            = 0.0f;
    float   pd2_correlation     = 0.0f;
	float   pd2_trust_flag      = 0.0f;
	uint8_t pd2_no_value_reason = 0   ;
    float   pd2_ratio           = 0.0f;
    float   pd2_periodocity     = 0.0f;
    
    // PD0
    float   pd0_spo2            = 0.0f;
    float   pd0_correlation     = 0.0f;
	float   pd0_trust_flag      = 0.0f;
	uint8_t pd0_no_value_reason = 0   ;
    float   pd0_ratio           = 0.0f;
    float   pd0_periodocity     = 0.0f;
    
    // PD3
    float   pd3_spo2            = 0.0f;
    float   pd3_correlation     = 0.0f;
	float   pd3_trust_flag      = 0.0f;
	uint8_t pd3_no_value_reason = 0   ;
    float   pd3_ratio           = 0.0f;
    float   pd3_periodocity     = 0.0f;
      
    float   Opt_SpO2   = 0   ;
    int     Opt_falg   = 0   ;
	float   MEMS_RMS   = 0.0f;
	float   MEMS_Mean_X= 0.0f;
	float   MEMS_Mean_Y= 0.0f;
	float   MEMS_Mean_Z= 0.0f;
	float   myHR       = 0.0f;
	int     ret_value  = 0   ;
	float   hr_grader  = 0.0f;
	uint8_t ready_flag = 0   ;
//*******************************************************************		 
		 
	nrf_delay_ms(10);
		 

	for( i = 0 ; i <array_szie(PAH831x_rawdata_SPO2) ; i ++)
	{
			  
		uint32_t  touch_flag         = PAH831x_rawdata_SPO2[i][0];			   
		uint32_t  time               = duration_SPO2[i];			  
		int       ppg_count_per_ch   = PAH831x_rawdata_SPO2[i][1];	
		int       frame_number       = frame_SPO2[i]; 
		int       mems_number        = PAH831x_mems_SPO2[i][0];		 
		int32_t   RAW_DATA [110]       = {0}; 
			  
        
        //log_printf("RAW_DATA =\n");
		for (j=0;j<ppg_count_per_ch; j++)
		{
            
			RAW_DATA[j] = PAH831x_rawdata_SPO2[i][j+2] ;
//			log_printf("%d , ", RAW_DATA[j]);

		}
				 

		for( j = 0 ; j <(PAH831x_mems_SPO2[i][0]) ; j ++)
		{
			mems_data_raw[j].data[0]=PAH831x_mems_SPO2[i][3*j+1];
			mems_data_raw[j].data[1]=PAH831x_mems_SPO2[i][3*j+2];
			mems_data_raw[j].data[2]=PAH831x_mems_SPO2[i][3*j+3]; 
			
		}
				 
				

		nrf_delay_ms(10);
		pxialg_data.touch_flag         = touch_flag;
		pxialg_data.time               = time;
		pxialg_data.ppg_data           = (int32_t*)RAW_DATA;
		pxialg_data.nf_ppg_channel     = NF_PPG_CHANNEL;
		pxialg_data.nf_ppg_per_channel = ppg_count_per_ch/NF_PPG_CHANNEL;
		pxialg_data.frame_count        = frame_number;
		pxialg_data.nf_mems            = mems_number;
		pxialg_data.mems_data          = (int16_t*)mems_data_raw;
				 
		//log_printf("frame_count =  %d  \n",frame_number);		 
 
		ret_value = PxiAlg_Entrance(&pxialg_data); 
				 
				 
		alg_count  = alg_count + PAH831x_rawdata_SPO2[i][1]/NF_PPG_CHANNEL ;
		nrf_delay_ms(10);
				 
		//if( ret_value == FLAG_DATA_READY) 
		if(PxiAlg_GetHrUpdateFlag())
		{
			PxiAlg_HrGet(&myHR);
			ready_flag = PxiAlg_GetReadyFlag();
			PxiAlg_GetSigGrade(&hr_grader);
//			log_printf("myHR = "LOG_FLOAT_MARKER" ",LOG_FLOAT(myHR));
//			nrf_delay_ms(100);
//          log_printf("myHR_opt = "LOG_FLOAT_MARKER" ",LOG_FLOAT(myHR_opt));
//			log_printf("grade = "LOG_FLOAT_MARKER"\n ",LOG_FLOAT(hr_grader));
//			nrf_delay_ms(100);
		}
			//ready_flag = PxiAlg_GetReadyFlag();
	        //PxiAlg_GetSigGrade(&hr_grader);
		 
		
		nrf_delay_ms(50);
		SpO2_SetHrValue(myHR);
		SpO2_SetMems(mems_data_raw, pxialg_data.nf_mems);
       TickType_t raw_tick_count_s = xTaskGetTickCount();
       uint32_t time_s = (uint32_t)(raw_tick_count_s * 1000 / configTICK_RATE_HZ);  // 转换为毫秒
//		ret_value = SpO2_Process(1, NF_PPG_CHANNEL, pxialg_data.ppg_data, pxialg_data.nf_ppg_per_channel);
		ret_value = SpO2_Process(1, NF_PPG_CHANNEL, pxialg_data.ppg_data, pxialg_data.nf_ppg_per_channel,pxialg_data.time );

         TickType_t raw_tick_count_e = xTaskGetTickCount();
         uint32_t time_e = (uint32_t)(raw_tick_count_e * 1000 / configTICK_RATE_HZ);  // 转换为毫秒
         uint32_t time_diff=time_e-time_s;
//         log_printf("process-time = %d \n",time_diff);
		SpO2_GetSpO2(&Opt_SpO2);
        Opt_falg=SpO2_GetFlagOptimalSpO2Info();
//		SpO2_GetReadyFlag(&ReadyFlag);
        
       
		SpO2_info_t    _spo2_detect_item;

        // CH1  
        SpO2_GetInfo_ByIndex(&_spo2_detect_item,0);
        pd1_spo2       =_spo2_detect_item.SpO2;
		pd1_correlation=_spo2_detect_item.Noise;
		pd1_trust_flag =_spo2_detect_item.Output[3];
		pd1_no_value_reason=_spo2_detect_item.Output[4];
        pd1_ratio=_spo2_detect_item.R_IR_Ratio;
        SpO2_GetPeriodicityByCh(0, &pd1_periodocity);

        //  CH2   
        SpO2_GetInfo_ByIndex(&_spo2_detect_item,1);
        pd2_spo2       =_spo2_detect_item.SpO2;
		pd2_correlation=_spo2_detect_item.Noise;
		pd2_trust_flag =_spo2_detect_item.Output[3];
		pd2_no_value_reason=_spo2_detect_item.Output[4];
        pd2_ratio     = _spo2_detect_item.R_IR_Ratio;
        SpO2_GetPeriodicityByCh(1, &pd2_periodocity);
    
        // CH3   
        SpO2_GetInfo_ByIndex(&_spo2_detect_item,2);
        pd0_spo2       =_spo2_detect_item.SpO2;
		pd0_correlation=_spo2_detect_item.Noise;
		pd0_trust_flag =_spo2_detect_item.Output[3];
		pd0_no_value_reason=_spo2_detect_item.Output[4];
        pd0_ratio=_spo2_detect_item.R_IR_Ratio;
        SpO2_GetPeriodicityByCh(2, &pd0_periodocity);
    
//        // PD3    
//        SpO2_GetInfo_ByIndex(&_spo2_detect_item,3);
//        pd3_spo2       =_spo2_detect_item.SpO2;
//		pd3_correlation=_spo2_detect_item.Noise;
//		pd3_trust_flag =_spo2_detect_item.Output[3];
//		pd3_no_value_reason=_spo2_detect_item.Output[4];
//        pd3_ratio=_spo2_detect_item.R_IR_Ratio;
        
        // Optimize_spo2
        //SpO2_GetSpO2(&Opt_SpO2);
        
		MEMS_RMS  =_spo2_detect_item.RMS;
		MEMS_Mean_X=_spo2_detect_item.xyz_mean[0];
		MEMS_Mean_Y=_spo2_detect_item.xyz_mean[1];
		MEMS_Mean_Z=_spo2_detect_item.xyz_mean[2];
	  

//		if(MEMS_RMS>motion_thr)
//			 motion_flag=1;
		
		
//		if(MEMS_Mean_Z<4000  && count_time>0)
//			 posture_falg=1;
//		else
//			 posture_falg=0;
				 
		nrf_delay_ms(10);
		if( ret_value == 0  && (alg_count>=25) )
		{        
				alg_count = alg_count -25;
				if (ReadyFlag > 0)
				{
				   log_printf("Ready = %d,", ReadyFlag);
////					nrf_delay_ms(10);
				   log_printf("myHR = "LOG_FLOAT_MARKER" ",LOG_FLOAT(myHR));
////					//log_printf("myHR_opt = "LOG_FLOAT_MARKER" ",LOG_FLOAT(myHR_opt));
////					nrf_delay_ms(10);
				   log_printf(",grade = "LOG_FLOAT_MARKER" ",LOG_FLOAT(hr_grader));
				   nrf_delay_ms(10);
////                    
                    log_printf(",CH1_spo2 = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd1_spo2));
					nrf_delay_ms(10);
                    log_printf(",CH1_trust_flag = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd1_trust_flag));
                    nrf_delay_ms(10);
                    log_printf(",CH1_correlation = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd1_correlation));
                    nrf_delay_ms(10);
                    log_printf(",CH1_ratio = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd1_ratio));
                    nrf_delay_ms(10);
                    log_printf(",CH1_perio = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd1_periodocity));
                    
                    
                    
                    
                    
                    log_printf(",CH2_spo2 = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd2_spo2));
					nrf_delay_ms(10);
                    log_printf(",CH2_trust_flag = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd2_trust_flag));
                    nrf_delay_ms(10);
                    log_printf(",CH2_correlation = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd2_correlation));
                    nrf_delay_ms(10);
                    log_printf(",CH2_ratio = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd2_ratio));
                    nrf_delay_ms(10);
                    log_printf(",CH2_perio = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd2_periodocity));
                    
                    
       
                    
                    log_printf(",CH3_spo2 = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd0_spo2));
					nrf_delay_ms(10);
                    log_printf(",CH3_trust_flag = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd0_trust_flag));
                    nrf_delay_ms(10);
                    log_printf(",CH3_correlation = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd0_correlation));
                    nrf_delay_ms(10);
                    log_printf(",CH3_ratio = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd0_ratio));
                    nrf_delay_ms(10);
                    log_printf(",CH3_perio = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd0_periodocity));

                    
////                    
////                    
//////                    
////                    log_printf(",pd21_ir2_r2_spo2 = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd3_spo2));
////					nrf_delay_ms(10);
////                    log_printf(",pd21_ir2_r2_trust_flag = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd3_trust_flag));
////                    nrf_delay_ms(10);
////                    log_printf(",pd21_ir2_r2_correlation = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd3_correlation));
////                    nrf_delay_ms(10);
////                    log_printf(",pd21_ir2_r2_ratio = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd3_ratio));
////                    nrf_delay_ms(10);
                    
                    
//                    log_printf(",MEMS_RMS    = "LOG_FLOAT_MARKER"  ",LOG_FLOAT(MEMS_RMS));
//					nrf_delay_ms(10);

					log_printf(",Optimize_spo2 = "LOG_FLOAT_MARKER"  ",LOG_FLOAT(Opt_SpO2));
                    nrf_delay_ms(10);
                    log_printf(",Optimize_flag =  %d \n", Opt_falg);

					nrf_delay_ms(10);
                    
	
//					log_printf(",Motion_falg  = %d \n" , motion_flag);
//					nrf_delay_ms(50);
//					log_printf(",Posture_falg  = %d " , posture_falg);
//					 nrf_delay_ms(50);

/*					
					if(no_value_reason==0)
					{
						log_printf(", Normal_Signal \n");
					}
					else if(no_value_reason==1)
					{
						log_printf(", Signal contain noise\n");
					}
					else if(no_value_reason==2)
					{
						log_printf(", No Detect PPG waveform\n");
					}
					else if(no_value_reason==3)
					{
						log_printf(", Open constrin mode\n");

					}		
					else if(no_value_reason==4)
					{
						log_printf(", Serious Motion\n");
					}						
					//log_printf(",MEMX_X  ="  LOG_FLOAT_MARKER"   " , LOG_FLOAT(MEMS_Mean_X));
					//nrf_delay_ms(50);
					//log_printf(",MEMX_Y  ="  LOG_FLOAT_MARKER"   " , LOG_FLOAT(MEMS_Mean_Y));
					//nrf_delay_ms(50);
					//log_printf(",MEMX_Z  ="  LOG_FLOAT_MARKER"   " , LOG_FLOAT(MEMS_Mean_Z));

*/	
					//log_printf("  ,count_time = %d ", count_time);
				}
				else
				{
					
                    log_printf("Ready = %d,", ReadyFlag);
////					nrf_delay_ms(10);
				log_printf("myHR = "LOG_FLOAT_MARKER" ",LOG_FLOAT(myHR));
////					//log_printf("myHR_opt = "LOG_FLOAT_MARKER" ",LOG_FLOAT(myHR_opt));
////					nrf_delay_ms(10);
					log_printf(",grade = "LOG_FLOAT_MARKER" ",LOG_FLOAT(hr_grader));
////					nrf_delay_ms(10);
////                    
                    log_printf(",CH1_spo2 = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd1_spo2));
					nrf_delay_ms(10);
                    log_printf(",CH1_trust_flag = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd1_trust_flag));
                    nrf_delay_ms(10);
                    log_printf(",CH1_correlation = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd1_correlation));
                    nrf_delay_ms(10);
                    log_printf(",CH1_ratio = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd1_ratio));
                    nrf_delay_ms(10);
                    log_printf(",CH1_perio = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd1_periodocity));
                    
                    
                    
                    
                    
                    
                    log_printf(",CH2_spo2 = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd2_spo2));
					nrf_delay_ms(10);
                    log_printf(",CH2_trust_flag = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd2_trust_flag));
                    nrf_delay_ms(10);
                    log_printf(",CH2_correlation = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd2_correlation));
                    nrf_delay_ms(10);
                    log_printf(",CH2_ratio = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd2_ratio));
                    nrf_delay_ms(10);
                    log_printf(",CH2_perio = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd2_periodocity));
                    
                    
                    
       
                    
                    log_printf(",CH3_spo2 = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd0_spo2));
					nrf_delay_ms(10);
                    log_printf(",CH3_trust_flag = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd0_trust_flag));
                    nrf_delay_ms(10);
                    log_printf(",CH3_correlation = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd0_correlation));
                    nrf_delay_ms(10);
                    log_printf(",CH3_ratio = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd0_ratio));
                    nrf_delay_ms(10);
                    log_printf(",CH3_perio = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd0_periodocity));
                    
////                    
//////                    
////                    log_printf(",pd3_spo2 = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd3_spo2));
////					nrf_delay_ms(10);
////                    log_printf(",pd3_trust_flag = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd3_trust_flag));
////                    nrf_delay_ms(10);
////                    log_printf(",pd3_correlation = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd3_correlation));
////                    nrf_delay_ms(10);
////                    log_printf(",pd3_ratio = "LOG_FLOAT_MARKER" ",LOG_FLOAT(pd3_ratio));
////                    nrf_delay_ms(10);
                    
                    
					log_printf(",Optimize_spo2 = "LOG_FLOAT_MARKER" ",LOG_FLOAT(Opt_SpO2));
                    log_printf(",Optimize_flag = %d   \n", Opt_falg);
					nrf_delay_ms(10);
                                        
                    
/*
					nrf_delay_ms(50); 
					if(no_value_reason==0)
					{
						log_printf(", Normal_Signal \n");
					}
					else if(no_value_reason==1)
					{
						log_printf(", Signal contain noise\n");
					}
					else if(no_value_reason==2)
					{
						log_printf(", No Detect PPG waveform\n");
					}
					else if(no_value_reason==3)
					{
						log_printf(", Open constrin mode\n");

					}		
					else if(no_value_reason==4)
					{
						log_printf(", Serious Motion\n");
					}						


					
					//log_printf(",MEMX_X  ="  LOG_FLOAT_MARKER"   " ,LOG_FLOAT( MEMS_Mean_X));
					//nrf_delay_ms(50);
					//log_printf(",MEMX_Y  ="  LOG_FLOAT_MARKER"   " , LOG_FLOAT(MEMS_Mean_Y));
					//nrf_delay_ms(50);
					//log_printf(",MEMX_Z  ="  LOG_FLOAT_MARKER"   " , LOG_FLOAT(MEMS_Mean_Z));
*/
				}
					 
//				float  new_spo2=mySpO2;
			
				
			#if defined(Optimize_SPO2_flow_qq) 
				MEMS_data[count_index%window]= MEMS_RMS; 
                count_index++;
               
                if(count_index>=window)
                {

                    for (int k=0; k<window ;k++)
                    {
                        if(MEMS_data[k] <=1500.00)
                        {
                            mems_1++;
                            //log_printf("mems_1    = %d   \n",mems_1);

                        }
                        else if(MEMS_data[k]>1500.00 && MEMS_data[k]<=3000.00)
                        {
                            mems_2++;
                            //log_printf("mems_2    = %d  \n",mems_2);

                        }
                        else if(MEMS_data[k]>3000.00 && MEMS_data[k]<6500.00)
                        {
                            mems_3++ ;
                            //log_printf("mems_3    = %d  \n",mems_3);

                        }
                        else if(MEMS_data[k] >=6500.00)
                        {
                            mems_4++ ;
                            //log_printf("mems_4    = %d  \n",mems_4);

                        }
                                
                    }
                    			
                    
                    if( (mems_1+mems_2)< (mems_3+mems_4))
                    {
                         if(mems_4>=1)
                         {
                            log_printf("mems_4_flag  => **Serious motion force stop. **\n");
                            mems_4_flag=1;
                         }
                         else if(mems_3>mems_4)
                         {
                             log_printf("mems_3_flag  => **Moderate motion suggest abandon data.** \n");
                             mems_3_flag=1;
                         }
                             
                    }
                    else
                    {
                         if(mems_1>mems_2)
                         {
                            log_printf("mems_1_flag  =>Relatively Static condition \n");
                            mems_1_flag=1;
                         }
                         else if(mems_1<=mems_2)
                         {
                             log_printf("mems_2_flag =>Slight motion suggest static. \n");
                             mems_2_flag=1;
                         }
                        
                    }
                    mems_1=0;
                    mems_2=0;
                    mems_3=0;
                    mems_4=0;
                    
                }
				if(new_spo2>0 && mems_4_flag==0)
                //if(new_spo2>0)    
				{
                     
                     if(first_falg==0)
				     {
						FirstSpO2   =new_spo2;
                        before_spo2= new_spo2; 
						first_falg=1;
                        Firsttime=count_index;
				     }
                     
                     if(FirstSpO2>=93)
                     {
                        //log_printf("  ,Opt_SPO2    = "LOG_FLOAT_MARKER"  ",LOG_FLOAT(new_spo2));
                        if( (new_spo2-before_spo2)<=-1.5)
                        {
                            drop_count++;
                        }
                        if(drop_count>=2 && new_spo2<=93)
                        {
                           log_printf("  ,Meet unexpect drop\n"); 
                           log_printf("  ,Opt_SPO2    = "LOG_FLOAT_MARKER"  \n",LOG_FLOAT(FirstSpO2)); 
                        }
                        else
                        {
                           log_printf("  ,Opt_SPO2    = "LOG_FLOAT_MARKER"  \n",LOG_FLOAT(new_spo2)); 
                           before_spo2=new_spo2;
                        }
                         
                     }
                     else
                     {
                        // before_spo2=new_spo2;
                         
                        if( (new_spo2-before_spo2)>1.5)
                        {
                            ascend_count++;
                        }
                        
                        
                        if(ascend_count>=2)
                        {
                           // wait extra 10sec to read spo2
                           log_printf("  ,Meet unexpect ascending wait extra 10sec to read spo2\n"); 
                           if((count_index-Firsttime) >=30)
                           {                               
                                log_printf("  ,Opt_SPO2    = "LOG_FLOAT_MARKER" \n ",LOG_FLOAT(new_spo2)); 
                           }
                        }
                        else
                        {
                         
                            if(trust_flag==1)
                            {
                                if(new_spo2>before_spo2)
                                {                                    
                                    before_spo2=new_spo2;
                                }                                    
                            }
                         
                            if((count_index-Firsttime) >=15)
                            {
                                if(new_spo2<93)
                                {
                                  log_printf("  ,Opt_SPO2    = "LOG_FLOAT_MARKER" \n ",LOG_FLOAT(before_spo2));
                                }
                            }                                
                        }
                         
                         
                     }
                     
	
				}
			#endif  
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

				
				 
				 nrf_delay_ms(40); 
		 }
	
		log_printf("Out of memory. \n");
		nrf_delay_ms(10);
		SpO2_Close();

    free(pBuffer);

    return;
}
